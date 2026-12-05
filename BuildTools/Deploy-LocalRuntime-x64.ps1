param(
    [string]$RuntimeRoot = 'D:\Juver2010\jv2026-x64',
    [ValidateSet('Release','Debug')][string]$Configuration = 'Release'
)
$ErrorActionPreference = 'Stop'
$sourceRoot = Split-Path -Parent $PSScriptRoot
$runtimeDirectory = [IO.Path]::GetFullPath($RuntimeRoot)
if (!(Test-Path -LiteralPath $runtimeDirectory -PathType Container)) { throw 'Prepare the isolated runtime folder first.' }
if ((Split-Path -Leaf $runtimeDirectory) -ne 'jv2026-x64') { throw 'This helper deploys only to the isolated jv2026-x64 runtime.' }
$binaryRoot = Join-Path $sourceRoot "_Bin\x64\$Configuration"
$names = @('GameClient.exe','ServerSession.exe','ServerLogin.exe','ServerAgent.exe','ServerField.exe','BugTrap.dll','D3DX9_43.dll','D3DCompiler_43.dll','VirtualizerSDK64.dll')
foreach ($name in $names) {
    $inputFile = Join-Path $binaryRoot $name
    $bytes = [IO.File]::ReadAllBytes($inputFile)
    $pe = [BitConverter]::ToInt32($bytes, 0x3c)
    if ([BitConverter]::ToUInt16($bytes, $pe + 4) -ne 0x8664) { throw "$name is not AMD64." }
    Copy-Item -LiteralPath $inputFile -Destination (Join-Path $runtimeDirectory $name) -Force
}
foreach ($name in @('Start-GameClient-x64.ps1')) {
    $inputFile = Join-Path $PSScriptRoot $name
    if (Test-Path -LiteralPath $inputFile) { Copy-Item -LiteralPath $inputFile -Destination $runtimeDirectory -Force }
}
$wrappers = @{
    'Play-x64.cmd' = 'Start-GameClient-x64.ps1" -RuntimeRoot "%~dp0.'
    'Start-Servers-x64.cmd' = 'tools\Start-DevServers-x64.ps1" -RuntimeDirectory "%~dp0.'
    'Stop-Servers-x64.cmd' = 'tools\Stop-DevServers-x64.ps1" -RuntimeDirectory "%~dp0.'
}
foreach ($name in $wrappers.Keys) {
    $body = "@echo off`r`npowershell.exe -NoLogo -NoProfile -File `"%~dp0$($wrappers[$name])`"`r`nif errorlevel 1 pause`r`n"
    [IO.File]::WriteAllText((Join-Path $runtimeDirectory $name), $body, [Text.ASCIIEncoding]::new())
}
$records = foreach ($name in $names) {
    $file = Get-Item -LiteralPath (Join-Path $runtimeDirectory $name)
    [pscustomobject]@{ File=$name; Architecture='AMD64'; Bytes=$file.Length; Sha256=(Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash }
}
$records | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $runtimeDirectory 'build-info.json') -Encoding utf8
Write-Output "Deployed verified AMD64 binaries to $runtimeDirectory"
