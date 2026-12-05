# Developer packaging helper. The resulting GUI runs without Visual Studio.
[CmdletBinding()]
param(
    [string]$ServerRoot=(Join-Path (Split-Path -Parent (Split-Path -Parent $PSScriptRoot)) 'Packages\Juver2026-x64\Server'),
    [string]$MSBuild,
    [switch]$SkipBuild
)
$ErrorActionPreference='Stop'
Set-StrictMode -Version 2.0
$source=Split-Path -Parent $PSScriptRoot
if(!$SkipBuild){
    if(!$MSBuild){
        $vswhere=Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
        if(!(Test-Path -LiteralPath $vswhere)){throw 'Specify -MSBuild or install the Visual Studio Installer.'}
        $MSBuild=@(& $vswhere -latest -products '*' -requires Microsoft.Component.MSBuild -find 'MSBuild\Current\Bin\amd64\MSBuild.exe')[0]
    }
    if(!$MSBuild -or !(Test-Path -LiteralPath $MSBuild)){throw 'MSBuild was not found.'}
    & $MSBuild (Join-Path $source 'ServerSetting\ServerSetting.vcxproj') /t:Build /p:Configuration=Release /p:Platform=x64 ("/p:SolutionDir=$source\") /p:BuildProjectReferences=false /p:CL_MPCount=4 /m:2 /nologo '/clp:ErrorsOnly;Summary'
    if($LASTEXITCODE -ne 0){throw 'ServerSetting x64 build failed.'}
}
$binaryRoot=Join-Path $source '_Bin\x64\Release'
$files=@('ServerSetting.exe','BugTrap.dll','D3DX9_43.dll','D3DCompiler_43.dll','VirtualizerSDK64.dll')
foreach($name in $files){
    $file=Join-Path $binaryRoot $name
    if(!(Test-Path -LiteralPath $file)){throw ('Missing x64 tool dependency: '+$name)}
    $bytes=[IO.File]::ReadAllBytes($file)
    if($bytes.Length -lt 64){throw ('Invalid PE file: '+$name)}
    $offset=[BitConverter]::ToInt32($bytes,0x3c)
    if($offset -lt 0 -or $offset+6 -gt $bytes.Length -or [BitConverter]::ToUInt32($bytes,$offset) -ne 0x4550 -or [BitConverter]::ToUInt16($bytes,$offset+4) -ne 0x8664){throw ('Expected AMD64 PE: '+$name)}
}
$destination=Join-Path ([IO.Path]::GetFullPath($ServerRoot)) 'Tools'
[void](New-Item -ItemType Directory -Force -Path $destination)
foreach($name in $files){Copy-Item -LiteralPath (Join-Path $binaryRoot $name) -Destination (Join-Path $destination $name) -Force}
foreach($name in @('Open-ServerSetting.ps1','New-ServerConfigTemplates.ps1')){
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot $name) -Destination (Join-Path $destination $name) -Force
}
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'Portable-ServerConfig-README.md') -Destination (Join-Path $destination 'README.md') -Force
Write-Output 'Packaged the genuine x64 ServerSetting GUI, four x64 DLLs and operator-only scripts. No config was generated and no process was started.'