param([switch]$ResumeOwnedSetup)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Data
$setupRoot = $PSScriptRoot
$sourceRoot = [IO.Path]::GetFullPath((Join-Path $setupRoot '..\..'))
$sqlRoot = Join-Path $sourceRoot '=Document\Database'
$instance = '.\SQLEXPRESS'
$manifestPath = Join-Path $setupRoot 'setup-state.json'
$logPath = Join-Path $setupRoot 'setup.log'
$encoding = New-Object Text.UTF8Encoding($false)
$options = [Text.RegularExpressions.RegexOptions]::IgnoreCase -bor [Text.RegularExpressions.RegexOptions]::CultureInvariant
$sources = @(
    @{File='RanUser (1).sql'; Original='RanUser'; Target='Juver2026X64_RanUser'},
    @{File='RanGame1.sql'; Original='RanGame1'; Target='Juver2026X64_RanGame'},
    @{File='RanLog (1).sql'; Original='RanLog'; Target='Juver2026X64_RanLog'},
    @{File='RanShop.sql'; Original='RanShop'; Target='Juver2026X64_RanShop'}
)
$nameMap = @{
    RanUser='Juver2026X64_RanUser'; RanGame='Juver2026X64_RanGame'; RanGame1='Juver2026X64_RanGame'
    RanLog='Juver2026X64_RanLog'; RanShop='Juver2026X64_RanShop'
}
$state = @{SetupId=[Guid]::NewGuid().ToString(); Instance=$instance; Created=@(); Applied=@(); Complete=$false}
if (Test-Path -LiteralPath $manifestPath) {
    $loaded = Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
    $state.SetupId = $loaded.SetupId
    $state.Created = @($loaded.Created)
    $state.Applied = @($loaded.Applied)
    $state.Complete = [bool]$loaded.Complete
}
function Log($message) {
    $line = [DateTime]::Now.ToString('o',[Globalization.CultureInfo]::InvariantCulture) + ' ' + $message
    [IO.File]::AppendAllText($logPath,$line+[Environment]::NewLine,$encoding)
    Write-Output $message
}
function Save-State {
    [IO.File]::WriteAllText($manifestPath,($state|ConvertTo-Json -Depth 8),$encoding)
}
function Open-Connection($database) {
    $connection = New-Object System.Data.SqlClient.SqlConnection("Server=$instance;Database=$database;Integrated Security=True;Encrypt=False;Connect Timeout=10;Application Name=Juver2026X64Setup")
    $connection.Open()
    return $connection
}
function Scalar($connection,$sql) {
    $command = $connection.CreateCommand()
    $command.CommandText = $sql
    $command.CommandTimeout = 60
    try { return $command.ExecuteScalar() } finally { $command.Dispose() }
}
function Execute($connection,$sql) {
    $command = $connection.CreateCommand()
    $command.CommandText = $sql
    $command.CommandTimeout = 120
    try { [void]$command.ExecuteNonQuery() } finally { $command.Dispose() }
}
$master = Open-Connection 'master'
$owned = @{}
$connections = @{}
try {
    Log ('SQL instance '+$instance+' version '+(Scalar $master "SELECT CAST(SERVERPROPERTY('ProductVersion') AS nvarchar(128))"))
    foreach ($source in $sources) {
        $target = $source.Target
        $exists = Scalar $master "SELECT COUNT(*) FROM sys.databases WHERE name=N'$target'"
        if ($exists -eq 0) {
            Execute $master "CREATE DATABASE [$target]"
            Execute $master "ALTER DATABASE [$target] SET RECOVERY SIMPLE; ALTER DATABASE [$target] SET AUTO_CLOSE OFF"
            $connection = Open-Connection $target
            Execute $connection "EXEC sys.sp_addextendedproperty @name=N'Juver2026X64_SetupId',@value=N'$($state.SetupId)'"
            $connections[$target] = $connection
            $owned[$target] = $true
            $state.Created = @($state.Created) + $target
            Save-State
            Log "Created new isolated database $target using SQL Server default data paths."
        } elseif ($ResumeOwnedSetup -and @($state.Created) -contains $target -and !$state.Complete) {
            $connection = Open-Connection $target
            $ownerTag = Scalar $connection "SELECT CAST(value AS nvarchar(128)) FROM sys.extended_properties WHERE class=0 AND name=N'Juver2026X64_SetupId'"
            if ($ownerTag -ne $state.SetupId) { $connection.Dispose(); throw "Ownership marker differs for $target; refusing to modify it." }
            $connections[$target] = $connection
            $owned[$target] = $true
            Log "Resuming only this setup's newly created database $target."
        } else {
            Log "Existing database $target left unchanged; inspection/reuse only."
        }
    }
    $batches = @()
    foreach ($source in $sources) {
        if (!$owned.ContainsKey($source.Target)) { continue }
        $original = [IO.File]::ReadAllText((Join-Path $sqlRoot $source.File))
        $active = $false
        $index = 0
        $rewritten = New-Object Text.StringBuilder
        foreach ($batch in [regex]::Split($original,'(?im)^\s*GO\s*(?:--[^\r\n]*)?\r?$')) {
            $index++
            if ([string]::IsNullOrWhiteSpace($batch)) { continue }
            $use = [regex]::Match($batch,'^\s*USE\s+\[([^\]]+)\]\s*$', $options)
            if ($use.Success) { $active = $use.Groups[1].Value -eq $source.Original; continue }
            if (!$active) { continue }
            $sql = [regex]::Replace($batch,'\b(RanGame1|RanGame|RanUser|RanLog|RanShop)\b', [Text.RegularExpressions.MatchEvaluator]{param($m) $nameMap[$m.Value]},$options)
            # The isolated empty test database uses PRIMARY for all tables.
            $sql = $sql.Replace('[SECONDARY]','[PRIMARY]')
            if ([regex]::IsMatch($sql,'(?im)^\s*(?:CREATE|ALTER|DROP|BACKUP|RESTORE)\s+(?:DATABASE|LOGIN)\b|\b(?:xp_cmdshell|sp_configure)\b')) {
                throw "Unexpected server/database-level command in $($source.File) batch $index"
            }
            [void]$rewritten.Append($sql).Append("`r`nGO`r`n")
            $isRoutine = [regex]::IsMatch($sql,'(?im)^\s*CREATE\s+(?:PROC(?:EDURE)?|VIEW|FUNCTION|TRIGGER)\b') -or
                [regex]::IsMatch($sql,'(?im)^\s*EXEC\s+sys\.sp_addextendedproperty\b')
            $batches += @{Key=($source.File+'#'+$index); Target=$source.Target; Sql=$sql; Routine=$isRoutine; File=$source.File; Index=$index}
        }
        [IO.File]::WriteAllText((Join-Path $setupRoot ($source.Target+'.schema.sql')),$rewritten.ToString(),$encoding)
    }
    $failures = @()
    # Create all tables before cross-database stored procedures and views.
    foreach ($routinePhase in @($false,$true)) {
        foreach ($batch in $batches | Where-Object { $_.Routine -eq $routinePhase }) {
            if (@($state.Applied) -contains $batch.Key) { continue }
            try {
                Execute $connections[$batch.Target] $batch.Sql
                $state.Applied = @($state.Applied) + $batch.Key
                Save-State
            } catch {
                $failure = "$($batch.Target) / $($batch.File) batch $($batch.Index): $($_.Exception.Message)"
                Log $failure
                $failures += $failure
            }
        }
    }
    foreach ($source in $sources) {
        $connection = Open-Connection $source.Target
        try {
            $tables = Scalar $connection 'SELECT COUNT(*) FROM sys.tables'
            $procedures = Scalar $connection 'SELECT COUNT(*) FROM sys.procedures WHERE is_ms_shipped=0'
            Log "$($source.Target): $tables tables, $procedures stored procedures."
        } finally { $connection.Dispose() }
    }
    if ($failures.Count) { throw "$($failures.Count) schema batches failed; review setup.log. No existing databases were overwritten or dropped." }
    if ($owned.Count -eq 4) { $state.Complete = $true; Save-State }
    Log 'Setup complete. No accounts or credentials were created.'
} finally {
    foreach ($connection in $connections.Values) { $connection.Dispose() }
    $master.Dispose()
}
