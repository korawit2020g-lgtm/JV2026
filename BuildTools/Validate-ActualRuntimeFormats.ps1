$ErrorActionPreference='Stop'
$sourceRoot=Split-Path -Parent $PSScriptRoot
$vswhere=Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$vs=& $vswhere -latest -version '[18.0,19.0)' -products '*' -requires Microsoft.Component.MSBuild -property installationPath
$msbuild=Join-Path $vs 'MSBuild\Current\Bin\amd64\MSBuild.exe'
$buildRoot=Join-Path $sourceRoot '_Build\x64\ActualFormatInterop'
New-Item -ItemType Directory -Path $buildRoot -Force | Out-Null
$project=Join-Path $buildRoot 'ActualRuntimeFormats.vcxproj'
$text=@"
<?xml version="1.0" encoding="utf-8"?>
<Project DefaultTargets="Build" xmlns="http://schemas.microsoft.com/developer/msbuild/2003">
  <ItemGroup Label="ProjectConfigurations"><ProjectConfiguration Include="Release|x64"><Configuration>Release</Configuration><Platform>x64</Platform></ProjectConfiguration></ItemGroup>
  <Import Project="`$(VCTargetsPath)\Microsoft.Cpp.Default.props" />
  <PropertyGroup Label="Configuration"><ConfigurationType>Application</ConfigurationType><PlatformToolset>v145</PlatformToolset><WindowsTargetPlatformVersion>10.0</WindowsTargetPlatformVersion><UseOfMfc>Static</UseOfMfc><CharacterSet>MultiByte</CharacterSet></PropertyGroup>
  <Import Project="`$(VCTargetsPath)\Microsoft.Cpp.props" />
  <Import Project="$sourceRoot\_Props\vs2026_x64.props" />
  <PropertyGroup><OutDir>$buildRoot\</OutDir><IntDir>$buildRoot\obj\</IntDir></PropertyGroup>
  <ItemDefinitionGroup>
    <ClCompile><AdditionalIncludeDirectories>$sourceRoot\..\RanSDK\DirectX\Packages\Microsoft.DXSDK.D3DX.9.29.952.8\build\native\include;%(AdditionalIncludeDirectories)</AdditionalIncludeDirectories><PreprocessorDefinitions>WIN32;NDEBUG;_MBCS;%(PreprocessorDefinitions)</PreprocessorDefinitions><RuntimeLibrary>MultiThreaded</RuntimeLibrary><ExceptionHandling>Sync</ExceptionHandling></ClCompile>
    <Link><AdditionalDependencies>$sourceRoot\_Build\x64\Release\Lib_Engine\Lib_Engine.lib;$sourceRoot\_Build\x64\Release\Lib_Helper\Lib_Helper.lib;%(AdditionalDependencies)</AdditionalDependencies><SubSystem>Console</SubSystem></Link>
  </ItemDefinitionGroup>
  <ItemGroup><ClCompile Include="$PSScriptRoot\Validate-ActualRuntimeFormats.cpp" /></ItemGroup>
  <Import Project="`$(VCTargetsPath)\Microsoft.Cpp.targets" />
</Project>
"@
[IO.File]::WriteAllText($project,$text,[Text.UTF8Encoding]::new($false))
& $msbuild $project /t:Build /p:Configuration=Release /p:Platform=x64 "/p:SolutionDir=$sourceRoot\" /nologo /v:quiet /clp:ErrorsOnly
if($LASTEXITCODE) { exit $LASTEXITCODE }
Copy-Item -LiteralPath (Join-Path $sourceRoot '..\RanSDK\DirectX\Bin\x64\D3DX9_43.dll') -Destination $buildRoot -Force
& (Join-Path $buildRoot 'ActualRuntimeFormats.exe')
exit $LASTEXITCODE
