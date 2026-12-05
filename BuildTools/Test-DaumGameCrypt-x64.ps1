$ErrorActionPreference='Stop'
$sourceRoot=Split-Path -Parent $PSScriptRoot
$vswhere=Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$vs=& $vswhere -latest -version '[18.0,19.0)' -products '*' -requires Microsoft.Component.MSBuild -property installationPath
$msbuild=Join-Path $vs 'MSBuild\Current\Bin\amd64\MSBuild.exe'
& $msbuild (Join-Path $sourceRoot 'Lib_Network\Lib_Network.vcxproj') /t:ClCompile /p:Configuration=Release /p:Platform=x64 "/p:SolutionDir=$sourceRoot\" /p:SelectedFiles=DaumGameCrypt.cpp /p:BuildProjectReferences=false /nologo /v:quiet /clp:ErrorsOnly
if($LASTEXITCODE) { exit $LASTEXITCODE }
& $msbuild (Join-Path $sourceRoot 'Lib_Network\Lib_Network.vcxproj') /t:ClCompile /p:Configuration=Release /p:Platform=x64 "/p:SolutionDir=$sourceRoot\" /p:SelectedFiles=DaumGameAuth.cpp /p:BuildProjectReferences=false /nologo /v:quiet /clp:ErrorsOnly
if($LASTEXITCODE) { exit $LASTEXITCODE }
$buildRoot=Join-Path $sourceRoot '_Build\x64\DaumCryptSmoke'
New-Item -ItemType Directory -Path $buildRoot -Force | Out-Null
$project=Join-Path $buildRoot 'DaumCryptSmoke.vcxproj'
$text=@"
<?xml version="1.0" encoding="utf-8"?>
<Project DefaultTargets="Build" xmlns="http://schemas.microsoft.com/developer/msbuild/2003">
  <ItemGroup Label="ProjectConfigurations"><ProjectConfiguration Include="Release|x64"><Configuration>Release</Configuration><Platform>x64</Platform></ProjectConfiguration></ItemGroup>
  <Import Project="`$(VCTargetsPath)\Microsoft.Cpp.Default.props" />
  <PropertyGroup Label="Configuration"><ConfigurationType>Application</ConfigurationType><PlatformToolset>v145</PlatformToolset><WindowsTargetPlatformVersion>10.0</WindowsTargetPlatformVersion><UseOfMfc>Static</UseOfMfc><CharacterSet>MultiByte</CharacterSet></PropertyGroup>
  <Import Project="`$(VCTargetsPath)\Microsoft.Cpp.props" />
  <PropertyGroup><OutDir>$buildRoot\</OutDir><IntDir>$buildRoot\obj\</IntDir></PropertyGroup>
  <ItemDefinitionGroup>
    <ClCompile><AdditionalIncludeDirectories>$sourceRoot\_Build\x64\Release\Lib_Import;%(AdditionalIncludeDirectories)</AdditionalIncludeDirectories><PreprocessorDefinitions>WIN32;NDEBUG;_MBCS;%(PreprocessorDefinitions)</PreprocessorDefinitions><RuntimeLibrary>MultiThreaded</RuntimeLibrary><ExceptionHandling>Sync</ExceptionHandling></ClCompile>
    <Link><AdditionalDependencies>$sourceRoot\_Build\x64\Release\Lib_Network\DaumGameCrypt.obj;$sourceRoot\_Build\x64\Release\Lib_Network\DaumGameAuth.obj;$sourceRoot\_Build\x64\Release\Lib_Network\StdAfx.obj;comsupp.lib;ole32.lib;oleaut32.lib;%(AdditionalDependencies)</AdditionalDependencies><SubSystem>Console</SubSystem></Link>
  </ItemDefinitionGroup>
  <ItemGroup><ClCompile Include="$PSScriptRoot\daum-crypt-x64-smoke.cpp" /></ItemGroup>
  <Import Project="`$(VCTargetsPath)\Microsoft.Cpp.targets" />
</Project>
"@
[IO.File]::WriteAllText($project,$text,[Text.UTF8Encoding]::new($false))
& $msbuild $project /t:Build /p:Configuration=Release /p:Platform=x64 /nologo /v:quiet /clp:ErrorsOnly
if($LASTEXITCODE) { exit $LASTEXITCODE }
& (Join-Path $buildRoot 'DaumCryptSmoke.exe')
exit $LASTEXITCODE
