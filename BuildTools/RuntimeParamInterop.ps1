param(
    [ValidateSet('encode','decode')][string]$Mode='encode',
    [Parameter(Mandatory=$true)][string]$InputPath,
    [Parameter(Mandatory=$true)][string]$OutputPath
)
$ErrorActionPreference='Stop'
$sourceRoot=Split-Path -Parent $PSScriptRoot
$vswhere=Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$vs=& $vswhere -latest -version '[18.0,19.0)' -products '*' -requires Microsoft.Component.MSBuild -property installationPath
$msbuild=Join-Path $vs 'MSBuild\Current\Bin\amd64\MSBuild.exe'
$buildRoot=Join-Path $sourceRoot '_Build\x64\ActualFormatInterop'
New-Item -ItemType Directory -Path $buildRoot -Force | Out-Null
$project=Join-Path $buildRoot 'RuntimeParamInterop.vcxproj'
$text=@"
<?xml version="1.0" encoding="utf-8"?>
<Project DefaultTargets="Build" xmlns="http://schemas.microsoft.com/developer/msbuild/2003">
  <ItemGroup Label="ProjectConfigurations"><ProjectConfiguration Include="Release|x64"><Configuration>Release</Configuration><Platform>x64</Platform></ProjectConfiguration></ItemGroup>
  <Import Project="`$(VCTargetsPath)\Microsoft.Cpp.Default.props" />
  <PropertyGroup Label="Configuration"><ConfigurationType>Application</ConfigurationType><PlatformToolset>v145</PlatformToolset><WindowsTargetPlatformVersion>10.0</WindowsTargetPlatformVersion><UseOfMfc>Static</UseOfMfc><CharacterSet>MultiByte</CharacterSet></PropertyGroup>
  <Import Project="`$(VCTargetsPath)\Microsoft.Cpp.props" />
  <Import Project="$sourceRoot\_Props\vs2026_x64.props" />
  <PropertyGroup><OutDir>$buildRoot\</OutDir><IntDir>$buildRoot\param-obj\</IntDir><TargetName>RuntimeParamInterop</TargetName></PropertyGroup>
  <ItemDefinitionGroup>
    <ClCompile><AdditionalIncludeDirectories>%(AdditionalIncludeDirectories);$sourceRoot\Lib_Engine;$sourceRoot\..\RanSDK\DirectX\Packages\Microsoft.DXSDK.D3DX.9.29.952.8\build\native\include;$sourceRoot\..\RanSDK\DirectX\Include</AdditionalIncludeDirectories><PreprocessorDefinitions>WIN32;NDEBUG;_MBCS;%(PreprocessorDefinitions)</PreprocessorDefinitions><RuntimeLibrary>MultiThreaded</RuntimeLibrary><ExceptionHandling>Sync</ExceptionHandling><PrecompiledHeader>NotUsing</PrecompiledHeader></ClCompile>
    <Link><AdditionalDependencies>$sourceRoot\_Build\x64\Release\Lib_Engine\Lib_Engine.lib;$sourceRoot\_Build\x64\Release\Lib_Helper\Lib_Helper.lib;%(AdditionalDependencies)</AdditionalDependencies><SubSystem>Console</SubSystem></Link>
  </ItemDefinitionGroup>
  <ItemGroup><ClCompile Include="$PSScriptRoot\RuntimeParamInterop.cpp" /><ClCompile Include="$sourceRoot\Lib_Engine\Common\Rijndael.cpp" /><ClCompile Include="$sourceRoot\Lib_Engine\Common\StringFile.cpp" /></ItemGroup>
  <Import Project="`$(VCTargetsPath)\Microsoft.Cpp.targets" />
</Project>
"@
[IO.File]::WriteAllText($project,$text,[Text.UTF8Encoding]::new($false))
& $msbuild $project /t:Build /p:Configuration=Release /p:Platform=x64 "/p:SolutionDir=$sourceRoot\" /nologo /v:quiet /clp:ErrorsOnly
if($LASTEXITCODE) { exit $LASTEXITCODE }
& (Join-Path $buildRoot 'RuntimeParamInterop.exe') $Mode $InputPath $OutputPath
exit $LASTEXITCODE
