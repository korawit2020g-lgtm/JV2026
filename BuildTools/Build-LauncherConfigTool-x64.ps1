[CmdletBinding()]
param([string]$MSBuildPath='C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\amd64\MSBuild.exe')
$ErrorActionPreference='Stop'
$sourceRoot=(Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..')).Path+'\'
$outputRoot=Join-Path $sourceRoot '_Build\x64\LauncherConfigTool'
$engineLibrary=Join-Path $sourceRoot '_Build\x64\Release\Lib_Engine\Lib_Engine.lib'
if(-not(Test-Path -LiteralPath $engineLibrary)){throw 'Build current Release x64 Lib_Engine first.'}
if(-not(Test-Path -LiteralPath $MSBuildPath)){throw 'VS2026 amd64 MSBuild not found.'}
New-Item -ItemType Directory -Path $outputRoot -Force | Out-Null
$project=@'
<?xml version="1.0" encoding="utf-8"?>
<Project DefaultTargets="Build" xmlns="http://schemas.microsoft.com/developer/msbuild/2003">
 <ItemGroup Label="ProjectConfigurations"><ProjectConfiguration Include="Release|x64"><Configuration>Release</Configuration><Platform>x64</Platform></ProjectConfiguration></ItemGroup>
 <Import Project="$(VCTargetsPath)\Microsoft.Cpp.Default.props" />
 <PropertyGroup Label="Configuration"><ConfigurationType>Application</ConfigurationType><PlatformToolset>v145</PlatformToolset><WindowsTargetPlatformVersion>10.0</WindowsTargetPlatformVersion><UseOfMfc>Static</UseOfMfc><CharacterSet>MultiByte</CharacterSet></PropertyGroup>
 <Import Project="$(VCTargetsPath)\Microsoft.Cpp.props" />
 <Import Project="__SOURCE___Props\common_release.props" /><Import Project="__SOURCE___Props\vs2026_x64.props" />
 <PropertyGroup><OutDir>__OUT__\</OutDir><IntDir>__OUT__\obj\</IntDir><TargetName>LauncherConfigTool</TargetName><LinkIncremental>false</LinkIncremental></PropertyGroup>
 <ItemDefinitionGroup><ClCompile><AdditionalIncludeDirectories>$(WindowsSDK_IncludePath);__SOURCE__Launcher;__SOURCE__Lib_Client;__SOURCE__Lib_ClientUI;__SOURCE__Lib_Engine;__SOURCE__..\RanSDK\DirectX\Include;__SOURCE__..\RanSDK\Boost;__SOURCE__..\RanSDK\LuaPlus\Source;__SOURCE__..\RanSDK\LuaPlus\Source\src;__SOURCE__..\RanSDK\OggVorbis\Include;__SOURCE__..\RanSDK\LZO\lzo;__SOURCE__..\RanSDK\LZO\lzo\include;__SOURCE__..\RanSDK\Freetype\Include;__SOURCE__..\RanSDK\libcpuid\libcpuid;__SOURCE___Include;__SOURCE__..\RanSDK\ZLib\Source;%(AdditionalIncludeDirectories)</AdditionalIncludeDirectories><PreprocessorDefinitions>WIN32;NDEBUG;_MBCS;KR_PARAM;BUILD_BASE;%(PreprocessorDefinitions)</PreprocessorDefinitions><RuntimeLibrary>MultiThreaded</RuntimeLibrary><ExceptionHandling>Sync</ExceptionHandling><FunctionLevelLinking>true</FunctionLevelLinking><PrecompiledHeader>NotUsing</PrecompiledHeader></ClCompile><Link><AdditionalDependencies>__SOURCE___Build\x64\Release\Lib_Engine\Lib_Engine.lib;%(AdditionalDependencies)</AdditionalDependencies><SubSystem>Console</SubSystem><OptimizeReferences>true</OptimizeReferences></Link></ItemDefinitionGroup>
 <ItemGroup><ClCompile Include="__SOURCE__BuildTools\LauncherConfigTool.cpp" /><ClCompile Include="__SOURCE__Launcher\RLauncher.cpp" /><ClCompile Include="__SOURCE__Launcher\RLauncherLoad.cpp" /></ItemGroup>
 <Import Project="$(VCTargetsPath)\Microsoft.Cpp.targets" />
</Project>
'@
$project=$project.Replace('__SOURCE__',[Security.SecurityElement]::Escape($sourceRoot)).Replace('__OUT__',[Security.SecurityElement]::Escape($outputRoot))
$projectPath=Join-Path $outputRoot 'LauncherConfigTool.vcxproj'
[IO.File]::WriteAllText($projectPath,$project,[Text.UTF8Encoding]::new($false))
$logPath=Join-Path $outputRoot 'build.log'
& $MSBuildPath $projectPath "/p:SolutionDir=$sourceRoot" /p:Configuration=Release /p:Platform=x64 /p:BuildProjectReferences=false /p:CL_MPCount=2 /m:1 /v:minimal /fl "/flp:logfile=$logPath"
if($LASTEXITCODE -ne 0){throw "LauncherConfigTool build failed; see $logPath"}
Get-Item -LiteralPath (Join-Path $outputRoot 'LauncherConfigTool.exe') | Select-Object FullName,Length,LastWriteTime
