$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$build=Join-Path $root '_Build\x64\KeyRotation\FileCryptModesTest'
New-Item -ItemType Directory -Path $build -Force | Out-Null
$project=Join-Path $build 'FileCryptModesTest.vcxproj'
$text=@"
<?xml version="1.0" encoding="utf-8"?>
<Project DefaultTargets="Build" xmlns="http://schemas.microsoft.com/developer/msbuild/2003">
<ItemGroup Label="ProjectConfigurations"><ProjectConfiguration Include="Release|x64"><Configuration>Release</Configuration><Platform>x64</Platform></ProjectConfiguration></ItemGroup>
<Import Project="`$(VCTargetsPath)\Microsoft.Cpp.Default.props" />
<PropertyGroup Label="Configuration"><ConfigurationType>Application</ConfigurationType><PlatformToolset>v145</PlatformToolset><WindowsTargetPlatformVersion>10.0</WindowsTargetPlatformVersion><UseOfMfc>Static</UseOfMfc><CharacterSet>MultiByte</CharacterSet></PropertyGroup>
<Import Project="`$(VCTargetsPath)\Microsoft.Cpp.props" />
<Import Project="$root\_Props\vs2026_x64.props" />
<PropertyGroup><OutDir>$build\</OutDir><IntDir>$build\obj\</IntDir></PropertyGroup>
<ItemDefinitionGroup><ClCompile><PreprocessorDefinitions>WIN32;NDEBUG;_MBCS;%(PreprocessorDefinitions)</PreprocessorDefinitions><RuntimeLibrary>MultiThreaded</RuntimeLibrary><ExceptionHandling>Sync</ExceptionHandling><LanguageStandard>stdcpp17</LanguageStandard></ClCompile><Link><AdditionalDependencies>$root\_Build\x64\Release\Lib_Engine\Lib_Engine.lib;$root\_Build\x64\Release\Lib_Helper\Lib_Helper.lib;bcrypt.lib;%(AdditionalDependencies)</AdditionalDependencies><SubSystem>Console</SubSystem></Link></ItemDefinitionGroup>
<ItemGroup><ClCompile Include="$PSScriptRoot\Test-FileCryptModes-x64.cpp" /><ClCompile Include="$root\Lib_Engine\Common\AssetKeyEnvelope.cpp" /></ItemGroup>
<Import Project="`$(VCTargetsPath)\Microsoft.Cpp.targets" />
</Project>
"@
[IO.File]::WriteAllText($project,$text,[Text.UTF8Encoding]::new($false))
$msbuild='C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\amd64\MSBuild.exe'
& $msbuild $project /nologo /t:Build /p:Configuration=Release /p:Platform=x64 "/p:SolutionDir=$root\" /v:minimal *> (Join-Path $build 'build.log')
if($LASTEXITCODE){Get-Content -LiteralPath (Join-Path $build 'build.log') -Tail 50;exit $LASTEXITCODE}
& (Join-Path $build 'FileCryptModesTest.exe') $build
exit $LASTEXITCODE
