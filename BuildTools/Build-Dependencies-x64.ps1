param([ValidateSet('Debug','Release')][string]$Configuration='Release')
$ErrorActionPreference='Stop'
& (Join-Path $PSScriptRoot 'Build-RanSDK-x64.ps1') -Configuration $Configuration
if($LASTEXITCODE) { exit $LASTEXITCODE }
& (Join-Path $PSScriptRoot 'Build-Boost-x64.ps1') -Configuration $Configuration
if($LASTEXITCODE) { exit $LASTEXITCODE }
& (Join-Path $PSScriptRoot 'Prepare-DirectX-x64.ps1')
if($LASTEXITCODE) { exit $LASTEXITCODE }
& (Join-Path $PSScriptRoot 'Build-GameGuardSdk2-x64.ps1') -Configuration $Configuration
exit $LASTEXITCODE
