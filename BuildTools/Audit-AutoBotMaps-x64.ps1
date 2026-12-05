param([string]$RuntimeRoot='D:\Juver2010\jv2026')
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$build=Join-Path $root '_Build\x64\AutoBotMapAudit'
New-Item -ItemType Directory -Path $build -Force | Out-Null
$project=Join-Path $build 'AutoBotMapAudit.vcxproj'
$includes=@("$root\_Include\VS2026",'$(WindowsSDK_IncludePath)',"$root\Lib_Client\G-Logic","$root\Lib_Client","$root\_Include","$root\..\RanSDK\BugTrap","$root\..\RanSDK\DirectX\Include","$root\..\RanSDK\ZLib\Source","$root\..\RanSDK\Boost","$root\..\RanSDK\OggVorbis\Include","$root\..\RanSDK\LZO\lzo\include","$root\..\RanSDK\LuaPlus\Source","$root\..\RanSDK\LuaPlus\Source\src","$root\..\RanSDK\Freetype\Include") -join ';'
$xml=@"
<Project DefaultTargets="Build" xmlns="http://schemas.microsoft.com/developer/msbuild/2003">
<ItemGroup Label="ProjectConfigurations"><ProjectConfiguration Include="Release|x64"><Configuration>Release</Configuration><Platform>x64</Platform></ProjectConfiguration></ItemGroup>
<Import Project="`$(VCTargetsPath)\Microsoft.Cpp.Default.props" />
<PropertyGroup Label="Configuration"><ConfigurationType>Application</ConfigurationType><PlatformToolset>v145</PlatformToolset><WindowsTargetPlatformVersion>10.0</WindowsTargetPlatformVersion><UseOfMfc>Static</UseOfMfc><CharacterSet>MultiByte</CharacterSet></PropertyGroup>
<Import Project="`$(VCTargetsPath)\Microsoft.Cpp.props" /><Import Project="$root\_Props\vs2026_x64.props" />
<PropertyGroup><OutDir>$build\</OutDir><IntDir>$build\obj\</IntDir><TargetName>AutoBotMapAudit</TargetName></PropertyGroup>
<ItemDefinitionGroup><ClCompile><AdditionalIncludeDirectories>$includes;%(AdditionalIncludeDirectories)</AdditionalIncludeDirectories><PreprocessorDefinitions>WIN32;NDEBUG;_MBCS;KR_PARAM;BUILD_BASE;%(PreprocessorDefinitions)</PreprocessorDefinitions><RuntimeLibrary>MultiThreaded</RuntimeLibrary><ExceptionHandling>Sync</ExceptionHandling><FunctionLevelLinking>true</FunctionLevelLinking><PrecompiledHeader>NotUsing</PrecompiledHeader></ClCompile><Link><AdditionalDependencies>$root\_Build\x64\Release\Lib_Engine\Lib_Engine.lib;%(AdditionalDependencies)</AdditionalDependencies><SubSystem>Console</SubSystem><OptimizeReferences>true</OptimizeReferences></Link></ItemDefinitionGroup>
<ItemGroup><ClCompile Include="$PSScriptRoot\Audit-AutoBotMaps-x64.cpp" /><ClCompile Include="$root\Lib_Client\G-Logic\GLMapNode.cpp" /></ItemGroup>
<Import Project="`$(VCTargetsPath)\Microsoft.Cpp.targets" /></Project>
"@
[IO.File]::WriteAllText($project,$xml,[Text.UTF8Encoding]::new($false))
& 'C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\amd64\MSBuild.exe' $project /nologo /p:Configuration=Release /p:Platform=x64 "/p:SolutionDir=$root\" /p:CL_MPCount=2 /v:minimal *> (Join-Path $build 'build.log')
if($LASTEXITCODE){Get-Content -LiteralPath (Join-Path $build 'build.log') -Tail 35;exit $LASTEXITCODE}
foreach($dll in @('D3DX9_43.dll','D3DCompiler_43.dll','BugTrap.dll','VirtualizerSDK64.dll')){
    $file=Join-Path $RuntimeRoot $dll
    if(Test-Path -LiteralPath $file){Copy-Item -LiteralPath $file -Destination $build -Force}
}
& (Join-Path $build 'AutoBotMapAudit.exe') (Join-Path $RuntimeRoot 'data\glogic\mapslist.mst') (Join-Path $build 'maps.private.tsv') | Tee-Object -FilePath (Join-Path $build 'test.log')
exit $LASTEXITCODE
