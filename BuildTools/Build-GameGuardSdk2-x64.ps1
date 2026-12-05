param([ValidateSet('Debug','Release')][string]$Configuration='Release')
$ErrorActionPreference='Stop'
$sourceRoot=Split-Path -Parent $PSScriptRoot
$vswhere=Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$vs=& $vswhere -latest -version '[18.0,19.0)' -products '*' -requires Microsoft.Component.MSBuild -property installationPath
$msbuild=Join-Path $vs 'MSBuild\Current\Bin\amd64\MSBuild.exe'
$buildRoot=Join-Path $sourceRoot '_Build\x64\GameGuardSdk2'
New-Item -ItemType Directory -Path $buildRoot -Force | Out-Null
$project=Join-Path $buildRoot 'ggsrvlib.vcxproj'
$runtime=if($Configuration -eq 'Debug') { 'MultiThreadedDebug' } else { 'MultiThreaded' }
$text=@"
<?xml version="1.0" encoding="utf-8"?>
<Project DefaultTargets="Build" xmlns="http://schemas.microsoft.com/developer/msbuild/2003">
  <ItemGroup Label="ProjectConfigurations"><ProjectConfiguration Include="$Configuration|x64"><Configuration>$Configuration</Configuration><Platform>x64</Platform></ProjectConfiguration></ItemGroup>
  <Import Project="`$(VCTargetsPath)\Microsoft.Cpp.Default.props" />
  <PropertyGroup Label="Configuration"><ConfigurationType>StaticLibrary</ConfigurationType><PlatformToolset>v145</PlatformToolset><WindowsTargetPlatformVersion>10.0</WindowsTargetPlatformVersion></PropertyGroup>
  <Import Project="`$(VCTargetsPath)\Microsoft.Cpp.props" />
  <PropertyGroup><OutDir>$sourceRoot\_Library\x64\$Configuration\</OutDir><IntDir>$buildRoot\$Configuration\</IntDir><TargetName>ggsrvlib</TargetName></PropertyGroup>
  <ItemDefinitionGroup><ClCompile><RuntimeLibrary>$runtime</RuntimeLibrary><Optimization>MaxSpeed</Optimization><WarningLevel>Level4</WarningLevel><ExceptionHandling>Sync</ExceptionHandling></ClCompile></ItemDefinitionGroup>
  <ItemGroup><ClCompile Include="$sourceRoot\_Library\x64\GameGuardSdk2Loader.cpp" /></ItemGroup>
  <Import Project="`$(VCTargetsPath)\Microsoft.Cpp.targets" />
</Project>
"@
[IO.File]::WriteAllText($project,$text,[Text.UTF8Encoding]::new($false))
& $msbuild $project /t:Build "/p:Configuration=$Configuration" /p:Platform=x64 /nologo /v:quiet /clp:ErrorsOnly
exit $LASTEXITCODE
