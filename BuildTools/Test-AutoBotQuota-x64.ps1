$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$build=Join-Path $root '_Build\x64\AutoBotQuotaTests'
New-Item -ItemType Directory -Path $build -Force | Out-Null
$project=Join-Path $build 'AutoBotQuotaTests.vcxproj'
$xml=@"
<?xml version="1.0" encoding="utf-8"?>
<Project DefaultTargets="Build" xmlns="http://schemas.microsoft.com/developer/msbuild/2003">
<ItemGroup Label="ProjectConfigurations"><ProjectConfiguration Include="Release|x64"><Configuration>Release</Configuration><Platform>x64</Platform></ProjectConfiguration></ItemGroup>
<Import Project="`$(VCTargetsPath)\Microsoft.Cpp.Default.props" />
<PropertyGroup Label="Configuration"><ConfigurationType>Application</ConfigurationType><PlatformToolset>v145</PlatformToolset><WindowsTargetPlatformVersion>10.0</WindowsTargetPlatformVersion><CharacterSet>MultiByte</CharacterSet></PropertyGroup>
<Import Project="`$(VCTargetsPath)\Microsoft.Cpp.props" />
<PropertyGroup><OutDir>$build\</OutDir><IntDir>$build\obj\</IntDir></PropertyGroup>
<ItemDefinitionGroup><ClCompile><RuntimeLibrary>MultiThreaded</RuntimeLibrary><ExceptionHandling>Sync</ExceptionHandling><PreprocessorDefinitions>NOMINMAX;WIN32_LEAN_AND_MEAN;%(PreprocessorDefinitions)</PreprocessorDefinitions></ClCompile><Link><SubSystem>Console</SubSystem></Link></ItemDefinitionGroup>
<ItemGroup><ClCompile Include="$PSScriptRoot\Test-AutoBotQuota-x64.cpp" /></ItemGroup>
<Import Project="`$(VCTargetsPath)\Microsoft.Cpp.targets" />
</Project>
"@
[IO.File]::WriteAllText($project,$xml,[Text.UTF8Encoding]::new($false))
& 'C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\amd64\MSBuild.exe' $project /nologo /p:Configuration=Release /p:Platform=x64 /v:minimal *> (Join-Path $build 'build.log')
if($LASTEXITCODE){Get-Content -LiteralPath (Join-Path $build 'build.log') -Tail 35;exit $LASTEXITCODE}
$fixture=Join-Path $build ('isolated-'+[Guid]::NewGuid().ToString('N'))
& (Join-Path $build 'AutoBotQuotaTests.exe') $fixture | Tee-Object -FilePath (Join-Path $build 'test.log')
exit $LASTEXITCODE
