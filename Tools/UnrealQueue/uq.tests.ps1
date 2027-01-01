# Checks uq.ps1 with sleeping commands instead of Unreal, in a queue folder of its own: safe to run beside real work.
$ErrorActionPreference = 'Stop'
$Script:Failures = 0
$Base = Join-Path ([IO.Path]::GetTempPath()) "uq tests $PID"
$env:UQ_DIR = Join-Path $Base 'queue'
$env:UQ_POLL = '0.5'
$env:UQ_ENGINE = $Base
$env:UQ_IGNORE_OUTSIDERS = '1'
foreach ($Name in 'One', 'Two', 'Three') { New-Item -ItemType Directory -Force -Path (Join-Path $Base $Name) | Out-Null }
$Shell = (Get-Process -Id $PID).Path
$Queue = Join-Path $PSScriptRoot 'uq.ps1'

function Invoke-Queue { $Text = & $Shell -NoProfile -ExecutionPolicy Bypass -File $Queue @args | Out-String; $Script:Code = $LASTEXITCODE; return $Text }
function Get-Sleep([int]$Seconds) { if ($env:OS -eq 'Windows_NT') { "(ping -n $($Seconds + 1) 127.0.0.1 >nul)" } else { "sleep $Seconds" } }
function Add-Sleep([string]$Tree, [string]$Kind, [int]$Seconds, [string[]]$More = @()) {
    $Text = Invoke-Queue run (Join-Path $Base $Tree) "name=$Tree" "kind=$Kind" "command=$(Get-Sleep $Seconds)" max=0 @More
    if ($Text -notmatch '\[([\d-]+)\]') { throw "No job id in: $Text" }
    return $Matches[1]
}
function Get-State([string]$Id) { Get-Content -Raw (Join-Path $env:UQ_DIR "jobs/$Id/status.json") | ConvertFrom-Json }
function Assert([string]$What, [bool]$Good) { if ($Good) { "ok    $What" } else { $Script:Failures++; "FAIL  $What" } }

try {
    $A = Add-Sleep One build 8; $B = Add-Sleep Two build 1; $C = Add-Sleep Three test 1
    Start-Sleep 4
    Assert 'two builds do not run together' ((Get-State $A).state -eq 'running' -and (Get-State $B).state -eq 'queued')
    Assert 'a headless run passes the waiting build' ((Get-State $C).state -ne 'queued')
    $Text = Invoke-Queue status
    Assert 'status names the holder and the next one' ($Text -match "RUNNING.*'One'" -and $Text -match "NEXT 1.*'Two'")
    $Text = Invoke-Queue wait $B max=0
    Assert 'an unfinished wait says so with code 75' ($Script:Code -eq 75 -and $Text -match "wait $B")
    $Text = Invoke-Queue wait $B
    Assert 'the next job starts by itself and succeeds' ($Script:Code -eq 0 -and (Get-State $B).started -ge (Get-State $A).ended)

    $A = Add-Sleep One build 60 @('limit=0.05'); $B = Add-Sleep Two build 1
    Invoke-Queue wait $B | Out-Null
    Assert 'a job over its limit is stopped and frees the place' ((Get-State $A).state -eq 'timed-out' -and $Script:Code -eq 0)

    $A = Add-Sleep One test 60 @('idle=0.05')
    Invoke-Queue wait $A | Out-Null
    Assert 'a job with a silent log is stopped as hung' ($Script:Code -eq 1 -and (Get-State $A).state -eq 'hung')

    $A = Add-Sleep One build 20; Start-Sleep 3; $B = Add-Sleep Two build 1
    $Holder = (Get-State $A).supervisor
    if (-not $Holder) { throw "The supervisor of $A did not start" }
    Stop-Process -Id $Holder -Force
    Invoke-Queue wait $B | Out-Null
    Assert 'a dead holder frees the place' ($Script:Code -eq 0)

    $A = Add-Sleep One build 20; Start-Sleep 3; $B = Add-Sleep Two build 1 @('queue=0.05')
    Invoke-Queue wait $B | Out-Null
    Assert 'a job without a turn gives up' ($Script:Code -eq 1 -and (Get-State $B).state -eq 'gave-up')
    Invoke-Queue cancel $A name=Two | Out-Null
    Assert 'a stranger cannot cancel' ($Script:Code -eq 2 -and (Get-State $A).state -eq 'running')
    Invoke-Queue cancel $A name=One | Out-Null
    Assert 'the owner can cancel' ((Get-State $A).state -eq 'cancelled')

    $A = Add-Sleep One editor 60 @('limit=0.05'); Start-Sleep 7
    Assert 'an editor past its time stays while nobody waits' ((Get-State $A).state -eq 'running')
    $B = Add-Sleep Two build 1
    Invoke-Queue wait $B | Out-Null
    Assert 'a waiting build closes it' ($Script:Code -eq 0 -and (Get-State $A).state -eq 'timed-out')

    $Text = Invoke-Queue run (Join-Path $Base 'One') name=One kind=build 'command=exit 3'
    Assert 'a failing command is reported' ($Script:Code -eq 1 -and $Text -match 'exit code 3')
} finally {
    Start-Sleep 1
    Remove-Item -LiteralPath $Base -Recurse -Force -ErrorAction SilentlyContinue
}
"$Script:Failures failed"
exit $Script:Failures
