param(
    [string]$RuntimeDirectory = 'D:\Juver2010\jv2026-x64',
    [ValidateRange(5,600)][int]$StartupTimeoutSeconds = 120,
    [switch]$ShowWindows,
    [switch]$Hidden,
    [switch]$KeepOnFailure,
    [switch]$PlanOnly
)
. (Join-Path $PSScriptRoot 'DevServerRuntime.Common.ps1')
if ($ShowWindows -and $Hidden) {throw 'Choose ShowWindows or Hidden, not both.'}
$runtime = Get-DevRuntimeRoot $RuntimeDirectory
$roles = Get-DevServerRoles $runtime
$statePath = Join-Path $runtime 'run\devservers-processes.json'
$mutex = Enter-DevServerControl
$state = $null
$began = [DateTime]::UtcNow
try {
    if (Test-Path -LiteralPath $statePath) {
        $previous = [IO.File]::ReadAllText($statePath) | ConvertFrom-Json
        foreach ($record in @($previous.processes)) {
            if (Get-DevOwnedProcess $record $runtime) {throw 'Recorded development servers are still running. Use Stop-DevServers-x64.ps1 first.'}
        }
    }
    $ports = @($roles | ForEach-Object {$_.ServicePort; $_.ControlPort})
    $occupied = @(Get-NetTCPConnection -State Listen -ErrorAction SilentlyContinue | Where-Object {$_.LocalPort -in $ports})
    if ($occupied.Count) {
        $details = ($occupied | ForEach-Object {"$($_.LocalPort) (PID $($_.OwningProcess))"}) -join ', '
        throw "Development ports are occupied: $details. Existing services were left untouched."
    }
    $controller = Join-Path $runtime 'tools\DevServerControl.exe'
    if (!(Test-Path -LiteralPath $controller -PathType Leaf)) {throw 'Run Build-DevServerTools-x64.ps1 to stage the guarded controller.'}
    if ($PlanOnly) {$roles | Format-Table Name,ServicePort,ControlPort,ImagePath -AutoSize; return}
    if (Test-Path -LiteralPath $statePath) {
        $stamp = [DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss',[Globalization.CultureInfo]::InvariantCulture)
        Copy-Item -LiteralPath $statePath -Destination ($statePath + '.' + $stamp + '.history')
    }
    $state = [pscustomobject][ordered]@{
        schemaVersion=1; runtimeDirectory=$runtime; startedUtc=$began.ToString('o',[Globalization.CultureInfo]::InvariantCulture)
        updatedUtc=$began.ToString('o',[Globalization.CultureInfo]::InvariantCulture); phase='starting'
        gameplayReady=$false; readiness='Only service listeners are checked; login and gameplay require separate validation.'
        errorSummary=$null; processes=@()
    }
    Save-DevServerState $statePath $state
    foreach ($role in $roles) {
        Write-Output "Starting $($role.Name); waiting for its own loopback listener on port $($role.ServicePort)."
        $style = if ($Hidden) {'Hidden'} else {'Normal'}
        $process = Start-Process -FilePath $role.ImagePath -ArgumentList 'start' -WorkingDirectory $runtime -WindowStyle $style -PassThru
        $record = [pscustomobject][ordered]@{
            name=$role.Name; pid=$process.Id; imagePath=$role.ImagePath
            creationFileTimeUtc=$process.StartTime.ToUniversalTime().ToFileTimeUtc().ToString([Globalization.CultureInfo]::InvariantCulture)
            startedUtc=[DateTime]::UtcNow.ToString('o',[Globalization.CultureInfo]::InvariantCulture)
            servicePort=$role.ServicePort; controlPort=$role.ControlPort; status='starting'; exitCode=$null
        }
        $state.processes = @($state.processes) + $record
        Save-DevServerState $statePath $state
        $deadline = [DateTime]::UtcNow.AddSeconds($StartupTimeoutSeconds)
        do {
            if (!(Get-DevOwnedProcess $record $runtime)) {
                $process.Refresh()
                $record.exitCode = if ($process.HasExited) {$process.ExitCode} else {$null}
                throw "$($role.Name) exited before opening its listener (exit code $($record.exitCode))."
            }
            $listeners = @(Get-NetTCPConnection -LocalPort $role.ServicePort -State Listen -ErrorAction SilentlyContinue)
            $ready = @($listeners | Where-Object {$_.OwningProcess -eq $record.pid -and $_.LocalAddress -eq '127.0.0.1'})
            if ($ready.Count) {break}
            if (@($listeners | Where-Object {$_.OwningProcess -ne $record.pid}).Count) {
                throw "Port $($role.ServicePort) was opened by a different process; that process was left untouched."
            }
            Start-Sleep -Milliseconds 400
        } while ([DateTime]::UtcNow -lt $deadline)
        if (!$ready.Count) {throw "$($role.Name) did not open its loopback listener within $StartupTimeoutSeconds seconds."}
        $record.status = 'listening'
        $state.updatedUtc = [DateTime]::UtcNow.ToString('o',[Globalization.CultureInfo]::InvariantCulture)
        Save-DevServerState $statePath $state
        Write-Output "$($role.Name) is listening (PID $($record.pid))."
    }
    $state.phase = 'listening'
    Save-DevServerState $statePath $state
    Write-Output "All four owned service listeners are available. Process ownership and exit status are recorded in $statePath."
    Write-Output 'This check does not establish successful login or gameplay.'
} catch {
    $startupError = $_.Exception.Message
    if ($state) {
        $state.phase = 'startup-failed'; $state.errorSummary = $startupError
        Save-DevServerState $statePath $state
        Show-DevStartupDiagnostics $runtime $began
        if (!$KeepOnFailure) {
            Write-Warning 'Startup failed; requesting clean exit of only the processes created by this launch.'
            $cleanup = @(Stop-DevOwnedRecords $state $runtime $statePath 20)
            $cleanup | Where-Object {$_ -is [string]} | Write-Output
        }
    }
    throw $startupError
} finally {
    $mutex.ReleaseMutex(); $mutex.Dispose()
}
