$ErrorActionPreference = 'Stop'
$sdkRoot = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..\RanSDK'))
$packageRoot = Join-Path $sdkRoot 'DirectX\Packages\Microsoft.DXSDK.D3DX.9.29.952.8'
if(!(Test-Path -LiteralPath (Join-Path $packageRoot 'build\native\release\lib\x64\d3dx9.lib'))) {
    New-Item -ItemType Directory -Path $packageRoot -Force | Out-Null
    $archive = Join-Path $packageRoot 'package.zip'
    Invoke-WebRequest -Uri 'https://api.nuget.org/v3-flatcontainer/microsoft.dxsdk.d3dx/9.29.952.8/microsoft.dxsdk.d3dx.9.29.952.8.nupkg' -OutFile $archive
    Expand-Archive -LiteralPath $archive -DestinationPath $packageRoot -Force
}
$legacyLibraryRoot = Join-Path ${env:ProgramFiles(x86)} 'Microsoft DirectX SDK (March 2008)\Lib\x64'
if(!(Test-Path -LiteralPath $legacyLibraryRoot)) { throw 'The installed DirectX SDK x64 libraries are required for legacy DxErr and X-File APIs.' }
$libraryOutput = Join-Path $sdkRoot 'DirectX\Lib\x64'
$binaryOutput = Join-Path $sdkRoot 'DirectX\Bin\x64'
New-Item -ItemType Directory -Path $libraryOutput,$binaryOutput -Force | Out-Null
foreach($file in @('d3d9.lib','dinput8.lib','dsound.lib','dxguid.lib','d3dxof.lib','DxErr.lib')) {
    Copy-Item -LiteralPath (Join-Path $legacyLibraryRoot $file) -Destination $libraryOutput -Force
}
Copy-Item -LiteralPath (Join-Path $packageRoot 'build\native\release\lib\x64\d3dx9.lib') -Destination $libraryOutput -Force
Copy-Item -LiteralPath (Join-Path $packageRoot 'build\native\debug\lib\x64\d3dx9d.lib') -Destination $libraryOutput -Force
foreach($file in @('D3DX9_43.dll','D3DCompiler_43.dll')) {
    Copy-Item -LiteralPath (Join-Path $packageRoot "build\native\release\bin\x64\$file") -Destination $binaryOutput -Force
}
Write-Output "x64 DirectX libraries: $libraryOutput"
Write-Output "x64 DirectX runtime DLLs: $binaryOutput"
