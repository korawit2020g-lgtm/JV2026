param(
    [string]$RuntimeDirectory = 'D:\Juver2010\jv2026-x64',
    [ValidateRange(1,300)][int]$ExitTimeoutSeconds = 30,
    [switch]$PlanOnly
)
. (Join-Path $PSScriptRoot 'DevServerRuntime.Common.ps1')
$runtime = Get-DevRuntimeRoot $RuntimeDirectory
$statePath = Join-Path $runtime 'run\devservers-processes.json'
$mutex = Enter-DevServerControl
try {
    if (!(Test-Path -LiteralPath $statePath)) {Write-Output 'No launcher-owned development server processes are recorded.'; return}
    $state = [IO.File]::ReadAllText($statePath) | ConvertFrom-Json
    if (![string]::Equals([string]$state.runtimeDirectory, $runtime, [StringComparison]::OrdinalIgnoreCase) -or $state.schemaVersion -ne 1) {
        throw 'The process ownership file does not describe this development runtime.'
    }
    if ($PlanOnly) {
        $state.processes | Select-Object name,pid,imagePath,creationFileTimeUtc,status | Format-Table -AutoSize
        return
    }
    $results = @(Stop-DevOwnedRecords $state $runtime $statePath $ExitTimeoutSeconds)
    $results | Where-Object {$_ -is [string]} | Write-Output
    $remaining = @($results | Where-Object {$_ -is [int]} | Select-Object -Last 1)
    if ($remaining.Count -and $remaining[0] -gt 0) {throw "$($remaining[0]) owned process(es) still require attention; none was forcibly terminated."}
    Write-Output 'Recorded development servers have stopped or are already absent. Other processes were left untouched.'
} finally {
    $mutex.ReleaseMutex(); $mutex.Dispose()
}
