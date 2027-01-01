# Checks uq.ps1 with sleeping commands instead of Unreal, in a queue folder of its own: safe to run beside real work.
# Without arguments its parts run side by side; "uq.tests.ps1 <part>" runs one.
$ErrorActionPreference = 'Stop'
$Part = [string]$args[0]
if (-not $Part) {
    $Runs = foreach ($Name in 'turns', 'calls', 'limits', 'editor') {
        $Out = [IO.Path]::GetTempFileName()
        $Run = Start-Process -FilePath (Get-Process -Id $PID).Path -ArgumentList "-NoProfile -ExecutionPolicy Bypass -File `"$PSCommandPath`" $Name" -PassThru -RedirectStandardOutput $Out
        [void]$Run.Handle    # without it Windows PowerShell loses the exit code
        [pscustomobject]@{ Run = $Run; Out = $Out }
    }
    $Failed = 0
    foreach ($One in $Runs) {
        $One.Run.WaitForExit()
        if ($One.Run.ExitCode -ne 0) { $Failed++ }
        Get-Content $One.Out; Remove-Item $One.Out
    }
    exit $Failed
}
$Script:Failures = 0
$OnWindows = $env:OS -eq 'Windows_NT'
$Base = Join-Path ([IO.Path]::GetTempPath()) "uq tests $PID"
$env:UQ_DIR = Join-Path $Base 'queue'
$env:UQ_POLL = '0.5'
$env:UQ_ENGINE = $Base
$env:UQ_IGNORE_OUTSIDERS = '1'
$env:UQ_TEST_EDITOR = '40'
foreach ($Name in 'One', 'Two', 'Three') {
    New-Item -ItemType Directory -Force -Path (Join-Path $Base $Name) | Out-Null
    [IO.File]::WriteAllText((Join-Path $Base "$Name/Game.uproject"), '{}')
}
$Shell = (Get-Process -Id $PID).Path
$Queue = Join-Path $PSScriptRoot 'uq.ps1'
$Script:Calls = 0

function Invoke-Queue { $Text = & $Shell -NoProfile -ExecutionPolicy Bypass -File $Queue @args | Out-String; $Script:Code = $LASTEXITCODE; return $Text }
# Another session: its call runs beside the test. Returns the process; Get-Id waits for the job it makes.
function Start-Call([string[]]$Words) {
    $Script:Calls++
    $Quoted = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', $Queue) + $Words | ForEach-Object { "`"$_`"" }
    return Start-Process -FilePath $Shell -ArgumentList ($Quoted -join ' ') -PassThru -RedirectStandardOutput (Join-Path $Base "call$($Script:Calls).txt")
}
function Get-Sleep([int]$Seconds) { if ($OnWindows) { "(ping -n $($Seconds + 1) 127.0.0.1 >nul)" } else { "sleep $Seconds" } }
function Get-Work([string]$Tree, [string]$Kind, [int]$Seconds) { 'run', (Join-Path $Base $Tree), "name=$Tree", "kind=$Kind", "command=$(Get-Sleep $Seconds)" }
function Get-Ids { @(Get-ChildItem (Join-Path $env:UQ_DIR 'jobs') -ErrorAction SilentlyContinue | Sort-Object Name | Where-Object { Test-Path -LiteralPath (Join-Path $_.FullName 'job.json') } | ForEach-Object { $_.Name }) }
function Start-Work([string]$Tree, [string]$Kind, [int]$Seconds, [string[]]$More = @()) {
    $Before = @(Get-Ids).Count
    $Call = Start-Call ((Get-Work $Tree $Kind $Seconds) + $More)
    for ($Try = 0; $Try -lt 100 -and @(Get-Ids).Count -eq $Before; $Try++) { Start-Sleep -Milliseconds 100 }
    return [pscustomobject]@{ Call = $Call; Id = @(Get-Ids)[-1] }
}
function Get-State([string]$Id) {
    for ($Try = 0; $Try -lt 20; $Try++) { try { return [IO.File]::ReadAllText((Join-Path $env:UQ_DIR "jobs/$Id/status.json")) | ConvertFrom-Json } catch { Start-Sleep -Milliseconds 50 } }
    throw "No status of $Id"
}
function Wait-State([string]$Id, [string]$State) { for ($Try = 0; $Try -lt 100 -and (Get-State $Id).state -ne $State; $Try++) { Start-Sleep -Milliseconds 100 }; (Get-State $Id).state -eq $State }
function Get-Id([string]$Text) { if ($Text -match '\[([\d-]+)\]') { $Matches[1] } else { throw "No job id in: $Text" } }
# A killed process nobody has collected is still listed on Linux.
function Test-Running([int]$Id) {
    if ($OnWindows) { return [bool](Get-Process -Id $Id -ErrorAction SilentlyContinue) }
    return [string](ps -o stat= -p $Id) -match '^[^Z]'
}
function Assert([string]$What, [bool]$Good) { if ($Good) { "ok    $What" } else { $Script:Failures++; "FAIL  $What" } }

try {
    if ($Part -eq 'turns') {
        $A = Start-Work One build 7; [void](Wait-State $A.Id 'running')
        $B = Start-Work Two build 1; $C = Start-Work Three test 1
        Assert 'a headless run passes the waiting build' (Wait-State $C.Id 'succeeded')
        Assert 'two builds do not run together' ((Get-State $A.Id).state -eq 'running' -and (Get-State $B.Id).state -eq 'queued')
        $Text = Invoke-Queue status
        Assert 'status names the holder and the next one' ($Text -match "RUNNING.*'One'" -and $Text -match "NEXT 1.*'Two'")
        $B.Call.WaitForExit()
        Assert 'the next one starts as soon as the place is free' ((Get-State $B.Id).state -eq 'succeeded' -and (Get-State $B.Id).started -ge (Get-State $A.Id).ended)
    }
    if ($Part -eq 'calls') {
        $A = Start-Work One build 61; [void](Wait-State $A.Id 'running')
        $Words = Get-Work Two build 1
        $Text = Invoke-Queue @Words max=0.12
        $Id = Get-Id $Text
        Assert 'a call without a turn ends with code 75 and keeps the place' ($Script:Code -eq 75 -and $Text -match "wait $Id" -and (Get-State $Id).state -eq 'queued')
        Stop-Process -Id $A.Call.Id -Force
        Invoke-Queue wait $Id | Out-Null
        Assert 'a holder whose call died frees the place, the same place goes on' ($Script:Code -eq 0 -and (Get-State $Id).state -eq 'succeeded')
        if ($OnWindows) {
            $Left = @(Get-CimInstance Win32_Process -Filter "Name='PING.EXE'" | Where-Object { $_.CommandLine -match '-n 62 ' })
            Assert 'its work died with the call' ($Left.Count -eq 0)
        } else { pkill -f 'sleep 61' }
    }
    if ($Part -eq 'limits') {
        $Words = Get-Work One build 60
        $Text = Invoke-Queue @Words max=0.15
        Assert 'work longer than its call is stopped' ($Script:Code -eq 1 -and $Text -match 'timed-out')
        $Words = Get-Work One test 60
        $Text = Invoke-Queue @Words idle=0.03
        Assert 'work with a silent log is stopped as hung' ($Script:Code -eq 1 -and $Text -match 'hung')
        $Text = Invoke-Queue run (Join-Path $Base 'One') name=One kind=build 'command=exit 3'
        Assert 'a failing command is reported' ($Script:Code -eq 1 -and $Text -match 'exit code 3')

        $A = Start-Work One build 60; [void](Wait-State $A.Id 'running')
        $Words = Get-Work Two build 1
        $Text = Invoke-Queue @Words queue=0.03
        Assert 'a job without a turn gives up' ($Script:Code -eq 1 -and $Text -match 'gave-up')
        Invoke-Queue cancel $A.Id name=Two | Out-Null
        Assert 'a stranger cannot cancel' ($Script:Code -eq 2 -and (Get-State $A.Id).state -eq 'running')
        Invoke-Queue cancel $A.Id name=One | Out-Null
        Assert 'the owner can cancel' (Wait-State $A.Id 'cancelled')
    }
    if ($Part -eq 'editor') {
        $Text = Invoke-Queue editor (Join-Path $Base 'One') name=One minutes=0.12
        $Id = Get-Id $Text
        Start-Sleep 8
        Assert 'an editor outlives its call and its time while nobody waits' ($Script:Code -eq 0 -and (Invoke-Queue status) -match "RUNNING  editor of 'One'")
        $Words = Get-Work Two build 1
        $Text = Invoke-Queue @Words
        Assert 'a waiting build asks an editor past its time to close' ($Script:Code -eq 0 -and $Text -match 'asked it to close')
        $Id = Get-Id (Invoke-Queue editor (Join-Path $Base 'One') name=One)
        $StatusFile = Join-Path $env:UQ_DIR "jobs/$Id/status.json"
        $Before = [IO.File]::ReadAllText($StatusFile)
        $Reused = $Before | ConvertFrom-Json
        $Reused.processStarted -= 1000
        [IO.File]::WriteAllText($StatusFile, ($Reused | ConvertTo-Json))
        Invoke-Queue done $Id name=One force=yes | Out-Null
        Assert 'a program that got the PID of a closed editor is left alone' (Test-Running $Reused.editor)
        [IO.File]::WriteAllText($StatusFile, $Before)
        Remove-Item (Join-Path $env:UQ_DIR "jobs/$Id/ended") -ErrorAction SilentlyContinue
        Invoke-Queue done $Id name=One | Out-Null
        Assert 'the owner closes its editor' ((Get-State $Id).state -eq 'closed' -and (Invoke-Queue status) -match 'is free')

        if ($OnWindows) {
            # A fake Build.bat: the build verb itself runs, without UnrealBuildTool.
            $Batches = Join-Path $Base 'Engine/Build/BatchFiles'
            New-Item -ItemType Directory -Force -Path $Batches | Out-Null
            [IO.File]::WriteAllText((Join-Path $Batches 'Build.bat'), '@exit /b 0')
            $Id = Get-Id (Invoke-Queue editor (Join-Path $Base 'One') name=One)
            $Text = Invoke-Queue build (Join-Path $Base 'Two') name=Two max=9 need=1 queue=0.05
            Assert 'a build passes an editor without Live Coding' ($Script:Code -eq 0 -and (Get-State $Id).state -eq 'running')
            $Words = Get-Work Two build 1
            $Text = Invoke-Queue @Words need=1 queue=0.05
            Assert 'a build command that may hot reload waits for any editor' ($Script:Code -eq 1 -and $Text -match 'open editor blocks')
            Invoke-Queue done $Id name=One | Out-Null
            $Id = Get-Id (Invoke-Queue editor (Join-Path $Base 'One') name=One livecoding=yes)
            $Text = Invoke-Queue build (Join-Path $Base 'Two') name=Two need=1 queue=0.05
            Assert 'a build waits for an editor with Live Coding' ($Script:Code -eq 1 -and $Text -match 'open editor blocks')
            Invoke-Queue done $Id name=One | Out-Null
        }
    }
} finally {
    Start-Sleep 1
    Remove-Item -LiteralPath $Base -Recurse -Force -ErrorAction SilentlyContinue
}
"$Part`: $Script:Failures failed"
exit $Script:Failures
