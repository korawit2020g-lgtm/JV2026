[CmdletBinding()]
param([string]$SourceRoot=(Split-Path -Parent $PSScriptRoot))
$ErrorActionPreference='Stop'
Set-StrictMode -Version 2
$root=[IO.Path]::GetFullPath($SourceRoot)
$build=Join-Path $root '_Build\x64\GroundItemOwnershipTests'
New-Item -ItemType Directory -Path $build -Force | Out-Null
$sdk=[IO.Path]::GetFullPath((Join-Path $root '..\RanSDK'))
$includes=@("$root\_Include\VS2026",'$(WindowsSDK_IncludePath)',"$root\_Build\x64\Release\Lib_Import","$root\Lib_Client","$root\Lib_Client\G-Logic","$root\Lib_ClientUI","$root\_Include","$sdk\BugTrap","$sdk\DirectX\Include","$sdk\ZLib\Source","$sdk\OggVorbis\Include","$sdk\LZO\lzo\include","$sdk\LZO\lzo","$sdk\Boost","$sdk\LuaPlus\Source","$sdk\LuaPlus\Source\src","$sdk\libcpuid\libcpuid","$sdk\CV\Include\C","$sdk\ETC\Include","$sdk\Freetype\Include") -join ';'
$libs=@('Lib_Network','Lib_Client','Lib_ClientUI','Lib_Engine','Lib_Helper')|ForEach-Object{Join-Path $root "_Build\x64\Release\$_\$_.lib"}
foreach($lib in $libs){if(-not(Test-Path -LiteralPath $lib -PathType Leaf)){throw "Build Release x64 prerequisites first: $lib"}}
$deps=$libs -join ';'
$project=Join-Path $build 'GroundItemOwnershipTests.vcxproj'
$xml=@"
<Project DefaultTargets="Build" xmlns="http://schemas.microsoft.com/developer/msbuild/2003">
<ItemGroup Label="ProjectConfigurations"><ProjectConfiguration Include="Release|x64"><Configuration>Release</Configuration><Platform>x64</Platform></ProjectConfiguration></ItemGroup>
<Import Project="`$(VCTargetsPath)\Microsoft.Cpp.Default.props" />
<PropertyGroup Label="Configuration"><ConfigurationType>Application</ConfigurationType><PlatformToolset>v145</PlatformToolset><WindowsTargetPlatformVersion>10.0</WindowsTargetPlatformVersion><UseOfMfc>Static</UseOfMfc><CharacterSet>MultiByte</CharacterSet></PropertyGroup>
<Import Project="`$(VCTargetsPath)\Microsoft.Cpp.props" /><Import Project="$root\_Props\vs2026_x64.props" />
<PropertyGroup><OutDir>$build\</OutDir><IntDir>$build\obj\</IntDir></PropertyGroup>
<ItemDefinitionGroup><ClCompile><AdditionalIncludeDirectories>$includes;%(AdditionalIncludeDirectories)</AdditionalIncludeDirectories><PreprocessorDefinitions>WIN32;NDEBUG;_MBCS;KR_PARAM;BUILD_BASE;%(PreprocessorDefinitions)</PreprocessorDefinitions><RuntimeLibrary>MultiThreaded</RuntimeLibrary><ExceptionHandling>Sync</ExceptionHandling><FunctionLevelLinking>true</FunctionLevelLinking><PrecompiledHeader>NotUsing</PrecompiledHeader></ClCompile><Link><AdditionalDependencies>$deps;%(AdditionalDependencies)</AdditionalDependencies><SubSystem>Console</SubSystem><OptimizeReferences>true</OptimizeReferences></Link></ItemDefinitionGroup>
<ItemGroup><ClCompile Include="$PSScriptRoot\Test-GroundItemOwnership-x64.cpp" /><ClCompile Include="$root\Lib_Client\G-Logic\GLLandMan.cpp" /></ItemGroup>
<Import Project="`$(VCTargetsPath)\Microsoft.Cpp.targets" /></Project>
"@
[IO.File]::WriteAllText($project,$xml,[Text.UTF8Encoding]::new($false))
$vswhere=Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$msbuild=@(& $vswhere -latest -products '*' -requires Microsoft.Component.MSBuild -find 'MSBuild\Current\Bin\amd64\MSBuild.exe')|Select-Object -First 1
if(-not $msbuild){throw 'Visual Studio x64 MSBuild was not found.'}
& $msbuild $project /nologo /p:Configuration=Release /p:Platform=x64 "/p:SolutionDir=$root\" /p:BuildProjectReferences=false /p:CL_MPCount=2 /m:1 /v:minimal *> (Join-Path $build 'build.log')
if($LASTEXITCODE){Get-Content -LiteralPath (Join-Path $build 'build.log') -Tail 45;exit $LASTEXITCODE}
foreach($name in @('BugTrap.dll','D3DCompiler_43.dll','D3DX9_43.dll','VirtualizerSDK64.dll')){Copy-Item -LiteralPath (Join-Path $root "_Bin\x64\Release\$name") -Destination (Join-Path $build $name) -Force}
& (Join-Path $build 'GroundItemOwnershipTests.exe') | Tee-Object -FilePath (Join-Path $build 'test.log')
exit $LASTEXITCODE
