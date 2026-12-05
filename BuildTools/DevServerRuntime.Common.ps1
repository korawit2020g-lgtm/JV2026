$ErrorActionPreference = 'Stop'

function Get-DevRuntimeRoot([string]$Directory) {
    $resolved = [IO.Path]::GetFullPath($Directory).TrimEnd('\')
    if (![string]::Equals($resolved, 'D:\Juver2010\jv2026-x64', [StringComparison]::OrdinalIgnoreCase)) {
        throw 'Only the isolated D:\Juver2010\jv2026-x64 runtime is supported.'
    }
    $item = Get-Item -LiteralPath $resolved
    if (!$item.PSIsContainer -or ($item.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
        throw 'The isolated runtime must be an existing ordinary directory.'
    }
    return $resolved
}

function Get-DevServerRoles([string]$Runtime) {
    $manifestPath = Join-Path $Runtime 'cfg\localdev-manifest.json'
    $metadata = [IO.File]::ReadAllText($manifestPath) | ConvertFrom-Json
    if ($metadata.address -ne '127.0.0.1' -or $metadata.serverGroup -ne 1) {
        throw 'The development configuration must use loopback and server group 1.'
    }
    $allowed = @('ServerSession','ServerLogin','ServerAgent','ServerField')
    $roles = foreach ($name in $allowed) {
        $matching = @($metadata.roles | Where-Object {$_.Name -eq $name})
        if ($matching.Count -ne 1) {throw "Missing or duplicate development role: $name"}
        $role = $matching[0]
        if ($role.Service -lt 1 -or $role.Service -gt 65535 -or $role.Control -lt 1 -or $role.Control -gt 65535) {
            throw "Invalid development ports for $name."
        }
        $image = Join-Path $Runtime ($name + '.exe')
        if (!(Test-Path -LiteralPath $image -PathType Leaf)) {throw "Missing x64 executable: $image"}
        if (!(Test-Path -LiteralPath (Join-Path $Runtime ('cfg\' + $name + '.scfg')) -PathType Leaf)) {
            throw "Missing encrypted development configuration for $name."
        }
        [pscustomobject]@{Name=$name; ServicePort=[int]$role.Service; ControlPort=[int]$role.Control; ImagePath=$image}
    }
    return @($roles)
}

function Enter-DevServerControl {
    $mutex = [Threading.Mutex]::new($false, 'Local\Juver2026X64-DevServerControl')
    try {$acquired = $mutex.WaitOne(0)} catch [Threading.AbandonedMutexException] {$acquired = $true}
    if (!$acquired) {$mutex.Dispose(); throw 'Another development server control operation is running.'}
    return $mutex
}

function Save-DevServerState([string]$Path, $State) {
    $parent = Split-Path -Parent $Path
    New-Item -ItemType Directory -Path $parent -Force | Out-Null
    $temporary = $Path + '.new'
    [IO.File]::WriteAllText($temporary, ($State | ConvertTo-Json -Depth 7), [Text.UTF8Encoding]::new($false))
    Move-Item -LiteralPath $temporary -Destination $Path -Force
}

function Get-DevOwnedProcess($Record, [string]$Runtime) {
    if ($Record.name -notin @('ServerSession','ServerLogin','ServerAgent','ServerField')) {return $null}
    $expected = Join-Path $Runtime ($Record.name + '.exe')
    if (![string]::Equals([string]$Record.imagePath, $expected, [StringComparison]::OrdinalIgnoreCase)) {return $null}
    $process = Get-Process -Id ([int]$Record.pid) -ErrorAction SilentlyContinue
    if (!$process) {return $null}
    try {
        if (![string]::Equals($process.Path, $expected, [StringComparison]::OrdinalIgnoreCase)) {return $null}
        $created = $process.StartTime.ToUniversalTime().ToFileTimeUtc().ToString([Globalization.CultureInfo]::InvariantCulture)
        if ($created -cne [string]$Record.creationFileTimeUtc) {return $null}
        return $process
    } catch {return $null}
}

function Stop-DevOwnedRecords($State, [string]$Runtime, [string]$StatePath, [int]$TimeoutSeconds) {
    $controller = Join-Path $Runtime 'tools\DevServerControl.exe'
    if (!(Test-Path -LiteralPath $controller -PathType Leaf)) {throw 'Missing guarded DevServerControl.exe. Run Build-DevServerTools-x64.ps1.'}
    $records = @($State.processes)
    [array]::Reverse($records)
    $remaining = 0
    foreach ($record in $records) {
        $owned = Get-DevOwnedProcess $record $Runtime
        if (!$owned) {
            $candidate = Get-Process -Id ([int]$record.pid) -ErrorAction SilentlyContinue
            $record.status = if ($candidate) {'ownership-mismatch-untouched'} else {'already-exited'}
            if ($candidate) {Write-Warning "$($record.name): PID ownership changed; left untouched."}
            Save-DevServerState $StatePath $State
            continue
        }
        Write-Output "Requesting $($record.name) exit through its server-controller command (PID $($record.pid))."
        try {
            $output = & $controller ([string]$record.pid) ([string]$record.creationFileTimeUtc) ([string]$record.imagePath) ([string]($TimeoutSeconds * 1000))
            $controlCode = $LASTEXITCODE
            $result = ($output -join "`n") | ConvertFrom-Json
            $record.status = [string]$result.status
            $record.exitCode = if ($result.status -eq 'exited') {[long]$result.exitCode} else {$null}
            if ($controlCode -ne 0 -and (Get-DevOwnedProcess $record $Runtime)) {
                ++$remaining
                Write-Warning "$($record.name): $($record.status); process was not terminated forcibly."
            } else {Write-Output "$($record.name): $($record.status), exit code $($record.exitCode)."}
        } catch {
            $record.status = 'control-error'
            if (Get-DevOwnedProcess $record $Runtime) {++$remaining}
            Write-Warning "$($record.name): could not confirm clean exit; process was left untouched."
        }
        Save-DevServerState $StatePath $State
    }
    $State.phase = if ($remaining) {'attention-required'} else {'stopped'}
    $State.updatedUtc = [DateTime]::UtcNow.ToString('o',[Globalization.CultureInfo]::InvariantCulture)
    Save-DevServerState $StatePath $State
    return $remaining
}

function Show-DevStartupDiagnostics([string]$Runtime, [DateTime]$SinceUtc) {
    $files = @()
    foreach ($relative in @('Logs','RanGaming\ErrorLog')) {
        $directory = Join-Path $Runtime $relative
        if (Test-Path -LiteralPath $directory) {
            $files += @(Get-ChildItem -LiteralPath $directory -File -Recurse -ErrorAction SilentlyContinue |
                Where-Object {$_.LastWriteTimeUtc -ge $SinceUtc} | Sort-Object LastWriteTimeUtc -Descending | Select-Object -First 3)
        }
    }
    if (!$files.Count) {Write-Warning 'No new startup log files were found; inspect the server status windows.'; return}
    foreach ($file in @($files | Sort-Object FullName -Unique | Select-Object -First 4)) {
        Write-Warning ('Startup log: ' + $file.FullName)
        $lines = @(Get-Content -LiteralPath $file.FullName -Tail 35 -ErrorAction SilentlyContinue |
            Where-Object {$_ -match '(?i)error|failed|cannot|can.t|missing'} | Select-Object -Last 8)
        foreach ($line in $lines) {
            if ($line -match '(?i)passw|passwd|\bpwd\b|user_verify|token|secret|game_launch_param|pcid|hwid|hash') {
                Write-Warning '[Sensitive diagnostic omitted; inspect the local log.]'
            } else {Write-Warning $line.Substring(0,[Math]::Min(300,$line.Length))}
        }
    }
}
