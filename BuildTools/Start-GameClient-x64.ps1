param([string]$RuntimeRoot = 'D:\Juver2010\jv2026-x64')
$ErrorActionPreference = 'Stop'
$runtimeDirectory = [IO.Path]::GetFullPath($RuntimeRoot)
$executable = Join-Path $runtimeDirectory 'GameClient.exe'
$argumentFile = Join-Path $runtimeDirectory '.launch-argument.txt'
if (!(Test-Path -LiteralPath $executable) -or !(Test-Path -LiteralPath $argumentFile)) {
    throw 'The x64 client and its local launch configuration must be prepared first.'
}
$launchArgument = [IO.File]::ReadAllText($argumentFile).Trim()
if (!$launchArgument -or $launchArgument -match '[\s"/]') {
    throw 'The configured launch argument is not a single valid game token.'
}
$process = Start-Process -FilePath $executable -ArgumentList $launchArgument -WorkingDirectory $runtimeDirectory -PassThru
[pscustomobject]@{ ProcessId = $process.Id; Executable = $executable }
