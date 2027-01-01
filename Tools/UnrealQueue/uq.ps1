# Shared queue for Unreal: every build, headless run and editor that a Claude session starts goes through it.
# There are no background processes: a build or a run lives inside the call that started it and dies with it. A place in the
# queue is a folder on disk, so it survives the moment between two calls. Only an open editor outlives its call.
# Arguments are words or key=value (never -name: PowerShell splits "-x:y"). Works on Windows PowerShell 5.1 and pwsh.
$ErrorActionPreference = 'Stop'
$Script:OnWindows = $env:OS -eq 'Windows_NT'
$Words = @($args)
$Script:CallStarted = [DateTime]::UtcNow

$Settings = @{
    Engine       = 'C:\Program Files\Epic Games\UE_5.8'
    McpPort      = 8000
    PollSeconds  = 5
    CallMinutes  = 9.5   # one call ends before the 10 minute limit of the sessions' tools
    QueueMinutes = 60    # a job gives up when it could not start for this long
    HoldSeconds  = 45    # a place holds up those behind it for this long between two calls of its session
    AwayMinutes  = 5     # a place whose session does not call for this long is dropped
    MaxTests     = 2     # headless runs side by side
    TestMemoryGb = 6     # free memory a second headless run needs (one takes about 4.5)
    KeepDays     = 7
    # Need: a job starts only when its call has this many minutes left; Idle: minutes without a new log line = hung (0 = not watched)
    build  = @{ Need = 5; Idle = 8 }      # usually 1-3 minutes
    test   = @{ Need = 9; Idle = 5 }      # both suites: 6-8 minutes
    run    = @{ Need = 5; Idle = 0 }
    EditorMinutes = 30   # after that an editor is asked to close as soon as somebody waits for it
}
if ($env:UQ_ENGINE) { $Settings.Engine = $env:UQ_ENGINE }
if ($env:UQ_POLL) { $Settings.PollSeconds = [double]$env:UQ_POLL }
$Root = $env:UQ_DIR
if (-not $Root) { $Root = Join-Path ([Environment]::GetFolderPath('LocalApplicationData')) 'UnrealQueue' }
$JobsDir = Join-Path $Root 'jobs'
$HistoryFile = Join-Path $Root 'history.txt'

$Usage = @'
uq.ps1 status                                       who holds Unreal, who is next
uq.ps1 build  <worktree> name=<thread> [target=]    build the editor target
uq.ps1 test   <worktree> name=<thread> [filter=]    headless tests (default: both full suites)
uq.ps1 editor <worktree> name=<thread> [minutes=] [livecoding=yes]   editor with Unreal MCP; end it with "done <id>"
                                                    livecoding=yes: hot compile inside it, but every build waits for it
uq.ps1 run    <worktree> name=<thread> command="<command line>" [kind=build|test]   anything else that starts Unreal
uq.ps1 wait   <id>                                  go on after exit code 75: same place in the queue
uq.ps1 done   <id> name=<thread> [force=yes]        close your editor (force: lose what is not saved)
uq.ps1 cancel | extend <id> name=<thread> [minutes=]
Common options: need=<minutes the work may take> idle=<minutes without log> queue=<minutes to wait for a turn> max=<minutes per call> extra="<more arguments>"
Call it in the foreground with a tool timeout of 10 minutes: the work ends with the call.
Exit codes: 0 succeeded (editor: ready), 1 failed, 2 wrong usage, 75 no turn yet or not enough time left: call "wait <id>" again AT ONCE.
'@

# ---------- small helpers ----------
function Get-Now { [DateTimeOffset]::UtcNow.ToUnixTimeSeconds() }
function Get-MinutesLeft { $Max - ([DateTime]::UtcNow - $Script:CallStarted).TotalMinutes }
function Get-Age([double]$Since) { [Math]::Round(((Get-Now) - $Since) / 60, 1) }
function Stop-Usage([string]$Message) { [Console]::Out.WriteLine("$Message`n`n$Usage"); exit 2 }

function Write-Json([string]$Path, $Value) {
    $Temp = "$Path.$PID.tmp"
    [IO.File]::WriteAllText($Temp, ($Value | ConvertTo-Json -Depth 5))
    for ($Try = 0; ; $Try++) {
        try {
            if (Test-Path -LiteralPath $Path) { [IO.File]::Replace($Temp, $Path, [NullString]::Value) } else { [IO.File]::Move($Temp, $Path) }
            return
        } catch { if ($Try -ge 20) { throw }; Start-Sleep -Milliseconds 50 }
    }
}

function Read-Json([string]$Path) {
    for ($Try = 0; $Try -lt 20; $Try++) {
        try { return [IO.File]::ReadAllText($Path) | ConvertFrom-Json } catch { Start-Sleep -Milliseconds 50 }
    }
    return $null
}

# Reads a log that another process is still writing.
function Read-Log([string]$Path) {
    if (-not $Path -or -not (Test-Path -LiteralPath $Path)) { return @() }
    $Stream = New-Object IO.FileStream($Path, [IO.FileMode]::Open, [IO.FileAccess]::Read, ([IO.FileShare]::ReadWrite -bor [IO.FileShare]::Delete))
    $Reader = New-Object IO.StreamReader($Stream)
    try { return @($Reader.ReadToEnd() -split "`r?`n") } finally { $Reader.Dispose() }
}

function Get-LogSize($Job) {
    $Size = 0
    foreach ($Path in @($Job.out, $Job.log)) {
        # A fresh FileInfo: a directory listing shows a stale size while the file is open.
        if ($Path) { $Info = New-Object IO.FileInfo($Path); if ($Info.Exists) { $Size += $Info.Length } }
    }
    return $Size
}

# The operating system drops this lock when its holder dies.
function Invoke-Locked([scriptblock]$Body) {
    $File = Join-Path $Root 'lock'
    $Handle = $null
    for ($Try = 0; -not $Handle; $Try++) {
        try { $Handle = [IO.File]::Open($File, 'OpenOrCreate', 'ReadWrite', 'None') }
        catch { if ($Try -ge 600) { throw "The queue lock is busy for a minute: $File" }; Start-Sleep -Milliseconds 100 }
    }
    try { & $Body } finally { $Handle.Dispose() }
}

# ---------- processes ----------
function Get-StartTime([int]$Id) {
    try { return ([DateTimeOffset](Get-Process -Id $Id).StartTime).ToUnixTimeSeconds() } catch { return 0 }
}
function Test-Alive([int]$Id, [double]$Started) {
    if (-not $Id) { return $false }
    $Actual = Get-StartTime $Id
    return ($Actual -gt 0) -and ([Math]::Abs($Actual - $Started) -le 3)
}

function Get-AllProcesses {
    if ($Script:OnWindows) {
        return @(Get-CimInstance Win32_Process -Property ProcessId, ParentProcessId, Name, CommandLine | ForEach-Object {
            [pscustomobject]@{ Id = [int]$_.ProcessId; Parent = [int]$_.ParentProcessId; Name = $_.Name; Line = [string]$_.CommandLine } })
    }
    return @(ps -eo pid=,ppid=,comm=,args= | ForEach-Object {
        $Part = $_.Trim() -split '\s+', 4
        [pscustomobject]@{ Id = [int]$Part[0]; Parent = [int]$Part[1]; Name = $Part[2]; Line = [string]$Part[3] } })
}

function Get-Descendants($All, [int[]]$Roots) {
    $Found = @{}
    foreach ($Id in $Roots) { if ($Id) { $Found[$Id] = $true } }
    do {
        $Before = $Found.Count
        foreach ($Process in $All) { if ($Found.ContainsKey($Process.Parent)) { $Found[$Process.Id] = $true } }
    } while ($Found.Count -ne $Before)
    return $Found
}

# Unreal processes that no running job of the queue has started: the user's editor, or a session that went around the queue.
function Get-Outsiders($Running) {
    if ($env:UQ_IGNORE_OUTSIDERS) { return @() }
    $All = Get-AllProcesses
    $Own = Get-Descendants $All @($Running | ForEach-Object { $_.status.caller; $_.status.editor })
    foreach ($Process in $All) {
        if ($Own.ContainsKey($Process.Id)) { continue }
        $Kind = $null
        if ($Process.Name -match '^UnrealEditor(-Win64-\w+)?(\.exe)?$') { $Kind = 'editor' }
        elseif ($Process.Name -match '^UnrealEditor.*-Cmd(\.exe)?$') { $Kind = 'test' }
        elseif ($Process.Name -match '^(dotnet|UnrealBuildTool)(\.exe)?$' -and $Process.Line -match 'UnrealBuildTool') { $Kind = 'build' }
        if ($Kind) {
            $Project = if ($Process.Line -match '([^\\/"]+)[\\/][^\\/"]+\.uproject') { $Matches[1] } else { 'unknown project' }
            [pscustomobject]@{ Kind = $Kind; Id = $Process.Id; Project = $Project }
        }
    }
}

# A process older than the root is no child of it, only of an earlier process with the same id.
function Stop-Tree([int]$Id) {
    $Since = Get-StartTime $Id
    if (-not $Since) { return }
    $Started = @{}
    foreach ($Key in (Get-Descendants (Get-AllProcesses) @($Id)).Keys) { $Started[$Key] = Get-StartTime $Key }
    foreach ($Key in $Started.Keys) {
        if ($Started[$Key] -ge $Since - 1 -and (Test-Alive $Key $Started[$Key])) { try { Stop-Process -Id $Key -Force } catch { } }
    }
}

# ---------- jobs ----------
function Get-JobDir([string]$Id) { Join-Path $JobsDir $Id }

function Get-Job([string]$Id) {
    $Dir = Get-JobDir $Id
    if (-not (Test-Path -LiteralPath (Join-Path $Dir 'job.json'))) { return $null }
    $Job = Read-Json (Join-Path $Dir 'job.json')
    $Status = Read-Json (Join-Path $Dir 'status.json')
    if (-not $Job -or -not $Status) { return $null }
    if ($Status.state -eq 'running' -and -not (Test-Alive $(if ($Status.editor) { $Status.editor } else { $Status.caller }) $Status.processStarted)) {
        $Status.state = 'lost'; $Status.message = if ($Status.editor) { 'the editor is closed' } else { 'the call it ran in is gone' }
    }
    if ($Status.state -eq 'queued' -and ((Get-Now) - $Status.seen) -gt $Settings.AwayMinutes * 60) {
        $Status.state = 'lost'; $Status.message = "its session did not call for $($Settings.AwayMinutes) min"
    }
    $Job | Add-Member -NotePropertyName status -NotePropertyValue $Status -Force
    return $Job
}

function Get-ActiveJobs {
    if (-not (Test-Path -LiteralPath $JobsDir)) { return @() }
    foreach ($Dir in (Get-ChildItem -LiteralPath $JobsDir -Directory | Sort-Object Name)) {
        if (Test-Path -LiteralPath (Join-Path $Dir.FullName 'ended')) { continue }
        $Job = Get-Job $Dir.Name
        if ($Job -and $Job.status.state -in 'queued', 'running') { $Job }
    }
}

function Get-Title($Job) { "$($Job.kind) of '$($Job.name)' [$($Job.id)]" }

# Why two jobs cannot run together; nothing when they can.
function Get-Conflict($Job, $Other) {
    $Kinds = @($Job.kind, $Other.kind)
    if ($Job.worktree -eq $Other.worktree) { return 'same worktree' }
    if ($Job.kind -eq $Other.kind -and $Job.kind -ne 'test') { return "one $($Job.kind) at a time" }
    # UnrealBuildTool looks for the Live Coding mutex of UnrealEditor.exe, which all projects share; headless runs create none.
    # An editor opened without Live Coding creates none either. A build beside it must not hot reload: UnrealBuildTool would see
    # a running UnrealEditor.exe and write suffixed modules. Commands without the switches wait as before.
    if ($Kinds -contains 'build' -and $Kinds -contains 'editor') {
        $Build, $Editor = if ($Job.kind -eq 'build') { $Job, $Other } else { $Other, $Job }
        if ($Editor.command -notmatch '(^|\s)-LiveCoding=0(\s|$)' -or $Build.command -notmatch '(^|\s)-NoHotReload(\s|$)') {
            return 'an open editor blocks builds: Live Coding or hot reload'
        }
    }
}

function Get-OutsiderConflict($Job, $Outsider) {
    if ($Job.kind -eq 'build' -and $Outsider.Kind -in 'editor', 'build') { return $true }
    if ($Job.kind -eq 'editor' -and $Outsider.Kind -in 'editor', 'build') { return $true }
    return ($Outsider.Project -eq (Split-Path $Job.worktree -Leaf))
}

function Get-FreeMemoryGb {
    if (-not $Script:OnWindows) { return 1000 }
    return (Get-CimInstance Win32_OperatingSystem -Property FreePhysicalMemory).FreePhysicalMemory / 1MB
}

# What a queued job waits for; nothing when it may start. A job held only by an outsider does not hold up those behind it,
# and neither does one whose session is away.
function Get-Blocker($Job, $Active, $Outsiders) {
    $Running = @($Active | Where-Object { $_.status.state -eq 'running' })
    foreach ($Other in $Running) {
        $Why = Get-Conflict $Job $Other
        if ($Why) { return "$(Get-Title $Other), running $(Get-Age $Other.status.started) min: $Why" }
    }
    foreach ($Outsider in $Outsiders) {
        if (Get-OutsiderConflict $Job $Outsider) {
            return "OUTSIDE the queue: $($Outsider.Kind) of $($Outsider.Project), PID $($Outsider.Id) (not ours, do not close it)"
        }
    }
    if ($Job.kind -eq 'editor' -and -not $env:UQ_IGNORE_OUTSIDERS -and (Test-Port)) { return "port $($Settings.McpPort) is taken, Unreal MCP would not start" }
    if ($Job.kind -eq 'test') {
        $Headless = @($Running | Where-Object { $_.kind -eq 'test' }).Count + @($Outsiders | Where-Object { $_.Kind -eq 'test' }).Count
        if ($Headless -ge $Settings.MaxTests) { return "$Headless headless runs are on already" }
        if ($Headless -and (Get-FreeMemoryGb) -lt $Settings.TestMemoryGb) { return "memory: less than $($Settings.TestMemoryGb) GB is free for a second headless run" }
    }
    foreach ($Other in $Active) {
        if ($Other.id -eq $Job.id) { break }
        if ($Other.status.state -ne 'queued' -or -not (Get-Conflict $Job $Other)) { continue }
        if (@($Outsiders | Where-Object { Get-OutsiderConflict $Other $_ }).Count) { continue }
        if (((Get-Now) - $Other.status.seen) -gt $Settings.HoldSeconds) { continue }
        return "$(Get-Title $Other) is earlier in the queue"
    }
}

function Get-UsualMinutes($Job) {
    if (-not (Test-Path -LiteralPath $HistoryFile)) { return $null }
    $Values = @(Read-Log $HistoryFile | ForEach-Object { , ($_ -split "`t") } |
        Where-Object { $_.Count -eq 3 -and $_[0] -eq $Job.kind -and $_[1] -eq $Job.label } | Select-Object -Last 9 |
        ForEach-Object { [double]::Parse($_[2], [Globalization.CultureInfo]::InvariantCulture) } | Sort-Object)
    if ($Values.Count) { return $Values[[Math]::Floor($Values.Count / 2)] }
}

# ---------- work inside the call ----------
function Save-Status($Job) { Write-Json (Join-Path (Get-JobDir $Job.id) 'status.json') $Job.status }

function Complete-Job($Job, [string]$State, [string]$Message) {
    $Job.status.state = $State; $Job.status.message = $Message; $Job.status.ended = Get-Now
    Save-Status $Job
    [IO.File]::WriteAllText((Join-Path (Get-JobDir $Job.id) 'ended'), $State)
    if ($State -eq 'succeeded') {
        $Minutes = (($Job.status.ended - $Job.status.started) / 60).ToString('0.0', [Globalization.CultureInfo]::InvariantCulture)
        Invoke-Locked { [IO.File]::AppendAllText($HistoryFile, "$($Job.kind)`t$($Job.label)`t$Minutes`n") }
    }
}

function Test-Flag($Job, [string]$Flag) { Test-Path -LiteralPath (Join-Path (Get-JobDir $Job.id) $Flag) }

# True when it is this job's turn; otherwise the call has ended the job or has to be repeated.
function Wait-Turn($Job) {
    $Shown = $null
    while ($true) {
        if (Test-Flag $Job 'cancel') { Complete-Job $Job 'cancelled' 'cancelled while waiting'; return $false }
        $Enough = (Get-MinutesLeft) -ge [Math]::Min($Job.need, $Max - 0.5)
        $Blocker = Invoke-Locked {
            $Active = @(Get-ActiveJobs)
            $Outsiders = @(Get-Outsiders @($Active | Where-Object { $_.status.state -eq 'running' }))
            $Found = Get-Blocker $Job $Active $Outsiders
            $Job.status.seen = Get-Now
            $Job.status.message = [string]$Found
            if (-not $Found -and $Enough) {
                $Job.status.state = 'running'; $Job.status.started = Get-Now
                $Job.status.caller = $PID; $Job.status.processStarted = Get-StartTime $PID
            }
            Save-Status $Job
            $Found
        }
        if (-not $Blocker) {
            if (-not $Enough) { Exit-Unfinished $Job 'It is your turn, but this call has too little time left for the work.' }
            return $true
        }
        Request-EditorClose $Job
        $Key = $Blocker -replace 'running [\d.,]+ min', ''
        if ($Key -ne $Shown) { "$(Get-Title $Job): $(Get-Progress $Job)" | Out-Host; $Shown = $Key }
        if ((Get-Age $Job.created) -ge $Job.queue) {
            Complete-Job $Job 'gave-up' "did not get a turn in $($Job.queue) min, held by: $Blocker"; return $false
        }
        if ((Get-MinutesLeft) -le 0.1) { Exit-Unfinished $Job (Get-Progress $Job) }
        Start-Sleep -Seconds $Settings.PollSeconds
    }
}

function Exit-Unfinished($Job, [string]$Why) {
    "NOT STARTED YET. $Why`nCall at once, in the foreground, the place is kept for $($Settings.HoldSeconds) s: wait $($Job.id)" | Out-Host
    exit 75
}

# Windows kills everything in this job object when the process of the call dies, however it dies.
function New-KillGroup {
    if (-not $Script:OnWindows) { return $null }
    Add-Type -Namespace UnrealQueue -Name Native -MemberDefinition @'
[DllImport("kernel32.dll", CharSet = CharSet.Unicode)] public static extern IntPtr CreateJobObject(IntPtr Attributes, string Name);
[DllImport("kernel32.dll", SetLastError = true)] public static extern bool SetInformationJobObject(IntPtr Job, int Class, byte[] Info, int Length);
[DllImport("kernel32.dll", SetLastError = true)] public static extern bool AssignProcessToJobObject(IntPtr Job, IntPtr Process);
'@
    $Group = [UnrealQueue.Native]::CreateJobObject([IntPtr]::Zero, $null)
    # JOBOBJECT_EXTENDED_LIMIT_INFORMATION (64 bit): LimitFlags at 16 = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE
    $Info = New-Object byte[] 144
    [BitConverter]::GetBytes([int]0x2000).CopyTo($Info, 16)
    if (-not [UnrealQueue.Native]::SetInformationJobObject($Group, 9, $Info, $Info.Length)) { throw 'The job object refused its limits' }
    return $Group
}

function Start-Work($Job) {
    $Group = New-KillGroup
    $Info = New-Object Diagnostics.ProcessStartInfo
    $Info.UseShellExecute = $false
    $Info.WorkingDirectory = $Job.worktree
    $Info.CreateNoWindow = $true
    if ($Script:OnWindows) { $Info.FileName = 'cmd.exe'; $Info.Arguments = "/d /s /c `"$($Job.command) > `"$($Job.out)`" 2>&1`"" }
    else { $Info.FileName = '/bin/sh'; $Info.ArgumentList.Add('-c'); $Info.ArgumentList.Add("( $($Job.command) ) > '$($Job.out)' 2>&1") }
    $Process = [Diagnostics.Process]::Start($Info)
    if ($Group -and -not [UnrealQueue.Native]::AssignProcessToJobObject($Group, $Process.Handle) -and -not $Process.HasExited) {
        Stop-Tree $Process.Id; throw 'The work could not be tied to this call'
    }
    return $Process
}

function Test-Port {
    $Client = New-Object Net.Sockets.TcpClient
    try { return $Client.ConnectAsync('127.0.0.1', $Settings.McpPort).Wait(1000) } catch { return $false } finally { $Client.Dispose() }
}

# Why a running job must end now.
function Get-StopReason($Job, $Clock) {
    if (Test-Flag $Job 'cancel') { return 'cancelled' }
    if ((Get-MinutesLeft) -le 0.1) { return 'timed-out' }
    if ($Job.idle -gt 0 -and $Clock.Quiet -ge $Job.idle * 60) { return 'hung' }
}

function Watch-Work($Job, $Process) {
    $Clock = @{ Quiet = 0.0; Size = -1; Last = [DateTime]::UtcNow }
    while (-not $Process.WaitForExit([int]($Settings.PollSeconds * 1000))) {
        $Clock.Quiet += [Math]::Min(([DateTime]::UtcNow - $Clock.Last).TotalSeconds, 30)
        $Clock.Last = [DateTime]::UtcNow
        $Size = Get-LogSize $Job
        if ($Size -ne $Clock.Size) { $Clock.Size = $Size; $Clock.Quiet = 0.0 }
        $Reason = Get-StopReason $Job $Clock
        if ($Reason) { Stop-Tree $Process.Id; return $Reason }
    }
    return 'exited'
}

function Get-TestResults($Job) {
    $Result = @{ Passed = 0; Failed = @() }
    foreach ($Line in (Read-Log $Job.log)) {
        if ($Line -notmatch 'Test Completed\. Result=\{?(\w+)\}?.*?Path=\{([^}]*)\}') { continue }
        if ($Matches[1] -in 'Success', 'Passed') { $Result.Passed++ } elseif ($Matches[1] -ne 'Skipped') { $Result.Failed += $Matches[2] }
    }
    return $Result
}

function Complete-Work($Job, [string]$Reason, $Process) {
    switch ($Reason) {
        'cancelled' { return Complete-Job $Job 'cancelled' 'cancelled while running' }
        'timed-out' { return Complete-Job $Job 'timed-out' "stopped: the call ran out of time after $(Get-Age $Job.status.started) min. A build goes on where it stopped when repeated; split tests with filter=" }
        'hung' { return Complete-Job $Job 'hung' "stopped: no new log line for $($Job.idle) min" }
    }
    $Code = $Process.ExitCode
    $Message = "exit code $Code"
    $Good = $Code -eq 0
    if ($Job.log -and $Job.kind -eq 'test') {
        $Tests = Get-TestResults $Job
        $Message = "$($Tests.Passed) tests passed, $($Tests.Failed.Count) failed, exit code $Code"
        $Good = $Good -and $Tests.Passed -gt 0 -and -not $Tests.Failed.Count
    }
    Complete-Job $Job $(if ($Good) { 'succeeded' } else { 'failed' }) $Message
}

# ---------- editor: the only thing that outlives its call ----------
function Close-Editor($Job) {
    # Windows reuses process ids: the start time tells our editor from another program.
    if (-not (Test-Alive $Job.status.editor $Job.status.processStarted)) { return }
    try { $Process = Get-Process -Id $Job.status.editor } catch { return }
    if ($env:UQ_TEST_EDITOR) { Stop-Process -Id $Process.Id -Force } else { [void]$Process.CloseMainWindow() }
}

# Asks an editor past its time to close, as a click on its cross would: unsaved changes keep it open with the usual question.
function Request-EditorClose($Job) {
    foreach ($Other in (Get-ActiveJobs)) {
        if (-not $Other.status.editor -or $Other.status.state -ne 'running' -or -not (Get-Conflict $Job $Other)) { continue }
        $ExtendFile = Join-Path (Get-JobDir $Other.id) 'extend'
        $Minutes = $Other.minutes + $(if (Test-Path -LiteralPath $ExtendFile) { Read-Json $ExtendFile } else { 0 })
        if ((Get-Age $Other.status.started) -lt $Minutes -or (Test-Flag $Other 'asked')) { continue }
        [IO.File]::WriteAllText((Join-Path (Get-JobDir $Other.id) 'asked'), $Job.id)
        "$(Get-Title $Other) is past its $Minutes min: asked it to close" | Out-Host
        Close-Editor $Other
    }
}

# Unreal MCP takes its port seconds before the main window exists; until then the editor answers nobody and ignores a close request.
function Test-EditorReady($Job) {
    return (Test-Port) -and @(@(Read-Log $Job.log) -match 'Total Editor Startup Time').Count -gt 0
}

function Open-Editor($Job) {
    if ($env:UQ_TEST_EDITOR -and $Script:OnWindows) { $Process = Start-Process -FilePath 'powershell.exe' -WindowStyle Hidden -ArgumentList "-NoProfile -Command Start-Sleep $env:UQ_TEST_EDITOR" -PassThru }
    elseif ($env:UQ_TEST_EDITOR) { $Process = Start-Process -FilePath '/bin/sh' -ArgumentList '-c', "`"exec sleep $env:UQ_TEST_EDITOR >/dev/null 2>&1`"" -PassThru }
    else { $Process = Start-Process -FilePath (Join-Path $Settings.Engine 'Engine/Binaries/Win64/UnrealEditor.exe') -ArgumentList $Job.command -WorkingDirectory $Job.worktree -PassThru }
    Invoke-Locked { $Job.status.editor = $Process.Id; $Job.status.processStarted = Get-StartTime $Process.Id; Save-Status $Job }
    while (-not ($env:UQ_TEST_EDITOR -or (Test-EditorReady $Job))) {
        if ($Process.HasExited) { Complete-Job $Job 'failed' 'the editor closed before it was ready'; return }
        if ((Get-MinutesLeft) -le 0.1) { "The editor is open, but it is not ready yet: look at $($Job.log)" | Out-Host; exit 1 }
        Start-Sleep -Seconds 2
    }
    "$(Get-Title $Job): the editor is ready, Unreal MCP on port $($Settings.McpPort). After $($Job.minutes) min it is asked to close as soon as somebody waits for it. End it with: done $($Job.id) name=`"$($Job.name)`"" | Out-Host
    exit 0
}

# ---------- commands ----------
# Without this a headless run takes the port of Unreal MCP away from the editor.
$NoMcp = '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocolEngine.ModelContextProtocolSettings]:bAutoStartServer=False'

function Get-CommandLine([string]$Verb, [string]$Project, [string]$Log, $Options) {
    $Extra = [string]$Options.extra
    $Batch = Join-Path $Settings.Engine 'Engine/Build/BatchFiles/Build.bat'
    $Binaries = Join-Path $Settings.Engine 'Engine/Binaries/Win64'
    switch ($Verb) {
        'build' { return "`"$Batch`" $($Options.target) Win64 Development `"-Project=$Project`" -WaitMutex -NoHotReload $Extra" }
        'test' { return "`"$(Join-Path $Binaries 'UnrealEditor-Cmd.exe')`" `"$Project`" `"-ExecCmds=Automation RunTests $($Options.filter);Quit`" -unattended -nopause -NullRHI `"$NoMcp`" `"-abslog=$Log`" $Extra" }
        'editor' {
            $LiveCoding = if ($Options.livecoding -eq 'yes') { '' } else { '-LiveCoding=0' }
            return "`"$Project`" `"-abslog=$Log`" $LiveCoding $Extra"
        }
        'run' { return [string]$Options.command }
    }
}

function Remove-OldJobs {
    $Oldest = [DateTime]::UtcNow.AddDays(-$Settings.KeepDays).ToString('yyyyMMdd')
    Get-ChildItem -LiteralPath $JobsDir -Directory | Where-Object { $_.Name -lt $Oldest } | ForEach-Object { Remove-Item -LiteralPath $_.FullName -Recurse -Force -ErrorAction SilentlyContinue }
}

function Add-Job([string]$Verb, [string]$Path, $Options) {
    if (-not $Options.name) { Stop-Usage 'name=<thread> is required.' }
    if (-not $Path -or -not (Test-Path -LiteralPath $Path)) { Stop-Usage "No such worktree: $Path" }
    $Worktree = (Resolve-Path -LiteralPath $Path).ProviderPath.TrimEnd('\', '/')
    $ProjectFile = Get-ChildItem -LiteralPath $Worktree -Filter *.uproject | Select-Object -First 1
    if ($Verb -eq 'run') { if (-not $Options.command) { Stop-Usage 'command="..." is required.' } }
    elseif (-not $ProjectFile) { Stop-Usage "No .uproject in $Worktree" }
    if (-not $Options.target -and $ProjectFile) { $Options.target = "$($ProjectFile.BaseName)Editor" }
    if (-not $Options.filter) { $Options.filter = 'TypicalShooter.+HarhalHexagonalGrid.' }
    $Kind = if ($Verb -ne 'run') { $Verb } elseif ($Options.kind) { $Options.kind } else { 'test' }
    if ($Kind -notin 'build', 'test' -and $Verb -ne 'editor') { Stop-Usage "Unknown kind: $Kind" }

    New-Item -ItemType Directory -Force -Path $JobsDir | Out-Null
    Remove-OldJobs
    $Pick = { param($Key, $Default) if ($null -ne $Options[$Key]) { [double]::Parse($Options[$Key], [Globalization.CultureInfo]::InvariantCulture) } else { $Default } }
    $Defaults = if ($Verb -eq 'editor') { @{ Need = 5; Idle = 0 } } else { $Settings[$Verb] }
    $Need = & $Pick 'need' $Defaults.Need
    $Idle = & $Pick 'idle' $Defaults.Idle
    $Minutes = & $Pick 'minutes' $Settings.EditorMinutes
    $Queue = & $Pick 'queue' $Settings.QueueMinutes
    $Id = Invoke-Locked {
        do { $Name = [DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss-fff'); Start-Sleep -Milliseconds 2 } while (Test-Path -LiteralPath (Get-JobDir $Name))
        $Dir = Get-JobDir $Name
        New-Item -ItemType Directory -Path $Dir | Out-Null
        $Log = if ($Verb -eq 'run') { $Options.log } else { Join-Path $Dir 'unreal.log' }
        if ($Verb -eq 'build') { $Log = $null }
        $Label = switch ($Verb) { 'test' { $Options.filter } 'build' { Split-Path $Worktree -Leaf } default { $Verb } }
        $Job = [ordered]@{
            id = $Name; name = $Options.name; kind = $Kind; label = $Label; worktree = $Worktree; created = Get-Now
            need = $Need; idle = $Idle; minutes = $Minutes; queue = $Queue; log = $Log; out = (Join-Path $Dir 'out.txt')
            command = (Get-CommandLine $Verb $(if ($ProjectFile) { $ProjectFile.FullName }) $Log $Options)
        }
        Write-Json (Join-Path $Dir 'status.json') ([ordered]@{ state = 'queued'; message = ''; caller = 0; editor = 0; processStarted = 0; seen = Get-Now; started = 0; ended = 0 })
        Write-Json (Join-Path $Dir 'job.json') $Job
        $Name
    }
    return $Id
}

function Show-Result($Job) {
    "$(Get-Title $Job): $($Job.status.state). $($Job.status.message)"
    if ($Job.status.state -ne 'succeeded') {
        if ($Job.log -and $Job.kind -eq 'test') { (Get-TestResults $Job).Failed | Select-Object -First 40 | ForEach-Object { "  failed: $_" } }
        $Lines = Read-Log $Job.out
        $Errors = @($Lines | Where-Object { $_ -match '(?i)\berror\b' } | Select-Object -First 15)
        if (-not $Errors.Count) { $Errors = @($Lines | Where-Object { $_ } | Select-Object -Last 10) }
        $Errors | ForEach-Object { "  $_" }
    }
    "output: $($Job.out)"
    if ($Job.log) { "log: $($Job.log)" }
}

function Get-Progress($Job) {
    if ($Job.status.state -eq 'queued') { return "waiting $(Get-Age $Job.created) of at most $($Job.queue) min for: $($Job.status.message)" }
    $Usual = Get-UsualMinutes $Job
    $UsualText = if ($null -ne $Usual) { ", usually $Usual" } else { '' }
    return "running $(Get-Age $Job.status.started) min$UsualText"
}

function Invoke-Job([string]$Id) {
    $Job = Get-Job $Id
    if (-not $Job) { Stop-Usage "No such job: $Id" }
    if ($Job.status.state -eq 'running') { "$(Get-Title $Job) is running already" | Out-Host; exit 1 }
    if ($Job.status.state -eq 'queued' -and (Wait-Turn $Job)) {
        try {
            $Process = $null
            if ($Job.kind -eq 'editor') { Open-Editor $Job }
            else { $Process = Start-Work $Job; Complete-Work $Job (Watch-Work $Job $Process) $Process }
        } catch {
            if ($Process -and -not $Process.HasExited) { Stop-Tree $Process.Id }
            Complete-Job $Job 'failed' "queue error: $_ $($_.ScriptStackTrace)"
        }
    }
    Show-Result $Job | Out-Host
    exit $(if ($Job.status.state -eq 'succeeded') { 0 } else { 1 })
}

function Show-Status {
    $Active = @(Get-ActiveJobs)
    $Running = @($Active | Where-Object { $_.status.state -eq 'running' })
    $Outsiders = @(Get-Outsiders $Running)
    if (-not $Active.Count -and -not $Outsiders.Count) { 'Unreal is free, the queue is empty.'; return }
    foreach ($Job in $Running) { "RUNNING  $(Get-Title $Job) in $(Split-Path $Job.worktree -Leaf): $(Get-Progress $Job)" }
    foreach ($Outsider in $Outsiders) { "OUTSIDE  $($Outsider.Kind) of $($Outsider.Project), PID $($Outsider.Id): not started through the queue" }
    $Place = 0
    foreach ($Job in $Active) { if ($Job.status.state -eq 'queued') { $Place++; "NEXT $Place   $(Get-Title $Job) in $(Split-Path $Job.worktree -Leaf): $(Get-Progress $Job)" } }
}

function Stop-Editor($Job, [bool]$Force) {
    if ($Job.status.state -ne 'running') { "$(Get-Title $Job): $($Job.status.state). $($Job.status.message)"; return }
    Close-Editor $Job
    for ($Try = 0; $Try -lt 30 -and (Get-Job $Job.id).status.state -eq 'running'; $Try++) { Start-Sleep -Seconds 1 }
    if ((Get-Job $Job.id).status.state -eq 'running') {
        if (-not $Force) { 'The editor is still open, probably with unsaved changes: save them and repeat, or add force=yes to lose them.'; exit 1 }
        Stop-Tree $Job.status.editor
    }
    Complete-Job $Job 'closed' 'ended by its session'
    "$(Get-Title $Job): closed"
}

# Only the session that asked for a job may end or extend it.
function Set-JobFlag([string]$Flag, [string]$Id, $Options) {
    $Job = Get-Job $Id
    if (-not $Job) { Stop-Usage "No such job: $Id" }
    if ($Options.name -ne $Job.name) { Stop-Usage "This job belongs to '$($Job.name)'." }
    if ($Job.status.editor -and $Flag -ne 'extend') { Stop-Editor $Job ($Options.force -eq 'yes'); return }
    if ($Flag -eq 'done') { 'Only an open editor needs this.'; return }
    if ($Flag -eq 'extend') {
        if (-not $Options.minutes) { Stop-Usage 'minutes=<n> is required.' }
        $File = Join-Path (Get-JobDir $Id) 'extend'
        $Before = if (Test-Path -LiteralPath $File) { Read-Json $File } else { 0 }
        Write-Json $File ($Before + [double]$Options.minutes)
        "Extended by $($Options.minutes) min."
        return
    }
    if ($Job.status.state -eq 'queued') { Complete-Job $Job 'cancelled' 'cancelled while waiting' }
    [IO.File]::WriteAllText((Join-Path (Get-JobDir $Id) $Flag), '')
    "$(Get-Title $Job): $Flag"
}

$Options = @{}
$Plain = @()
foreach ($Word in $Words) {
    if ([string]$Word -match '(?s)^(name|target|filter|minutes|need|idle|queue|max|extra|command|kind|log|force|livecoding)=(.*)$') { $Options[$Matches[1]] = $Matches[2] } else { $Plain += [string]$Word }
}
$Verb = [string]$Plain[0]
$Subject = [string]$Plain[1]
if ($Plain.Count -gt 2) { Stop-Usage "Unknown words: $($Plain[2..($Plain.Count - 1)] -join ' ')" }
New-Item -ItemType Directory -Force -Path $Root | Out-Null
$Max = if ($null -ne $Options.max) { [double]$Options.max } else { $Settings.CallMinutes }

switch ($Verb) {
    'status' { Show-Status }
    { $_ -in 'build', 'test', 'editor', 'run' } { Invoke-Job (Add-Job $Verb $Subject $Options) }
    'wait' { Invoke-Job $Subject }
    { $_ -in 'done', 'cancel', 'extend' } { Set-JobFlag $Verb $Subject $Options }
    default { Stop-Usage "Unknown command: $Verb" }
}
