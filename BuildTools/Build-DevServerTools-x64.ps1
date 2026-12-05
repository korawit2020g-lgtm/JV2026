param([string]$RuntimeDirectory = 'D:\Juver2010\jv2026-x64')
. (Join-Path $PSScriptRoot 'DevServerRuntime.Common.ps1')
$runtime = Get-DevRuntimeRoot $RuntimeDirectory
$sourceRoot = Split-Path -Parent $PSScriptRoot
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$installation = & $vswhere -latest -version '[18.0,19.0)' -products '*' -requires Microsoft.Component.MSBuild -property installationPath
if (!$installation) {throw 'Visual Studio 2026 with C++ tools is required.'}
$msbuild = Join-Path $installation 'MSBuild\Current\Bin\amd64\MSBuild.exe'
$propertiesJson = & $msbuild (Join-Path $sourceRoot 'Lib_Helper\Lib_Helper.vcxproj') /nologo /p:Configuration=Release /p:Platform=x64 "/p:SolutionDir=$sourceRoot\" '-getProperty:VCToolsInstallDir,IncludePath,LibraryPath'
if ($LASTEXITCODE -ne 0) {throw 'Unable to evaluate the x64 compiler environment.'}
$properties = ($propertiesJson | ConvertFrom-Json).Properties
$compilerDirectory = Join-Path $properties.VCToolsInstallDir 'bin\Hostx64\x64'
$buildDirectory = Join-Path $sourceRoot '_Build\x64\DevRuntimeTools'
$toolsDirectory = Join-Path $runtime 'tools'
New-Item -ItemType Directory -Path $buildDirectory,$toolsDirectory -Force | Out-Null
if ((Get-Item -LiteralPath $toolsDirectory).Attributes -band [IO.FileAttributes]::ReparsePoint) {throw 'The runtime tools directory must not be a link.'}
$originalPath = $env:PATH; $originalInclude = $env:INCLUDE; $originalLib = $env:LIB
try {
    $env:PATH = "$compilerDirectory;$originalPath"; $env:INCLUDE = $properties.IncludePath; $env:LIB = $properties.LibraryPath
    $executable = Join-Path $buildDirectory 'DevServerControl.exe'
    & (Join-Path $compilerDirectory 'cl.exe') /nologo /EHsc /MT "/Fe$executable" "/Fo$buildDirectory\DevServerControl.obj" (Join-Path $PSScriptRoot 'DevServerControl.cpp') /link user32.lib
    if ($LASTEXITCODE -ne 0) {throw 'Guarded server controller compilation failed.'}
    Copy-Item -LiteralPath $executable -Destination $toolsDirectory -Force
    foreach ($name in @('DevServerRuntime.Common.ps1','Start-DevServers-x64.ps1','Stop-DevServers-x64.ps1')) {
        Copy-Item -LiteralPath (Join-Path $PSScriptRoot $name) -Destination $toolsDirectory -Force
    }
    Write-Output "Guarded development server launch/control tools staged in $toolsDirectory. No servers were started."
} finally {
    $env:PATH = $originalPath; $env:INCLUDE = $originalInclude; $env:LIB = $originalLib
}
