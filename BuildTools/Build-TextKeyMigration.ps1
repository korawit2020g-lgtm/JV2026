$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$build=Join-Path $root '_Build\x64\KeyRotation\Text'
New-Item -ItemType Directory -Path $build -Force | Out-Null
$project=Join-Path $build 'TextKeyMigration.vcxproj'
$units=@('Rijndael','RijndaelGS','RijndaelGSV4','StringFile','StringFileGS','StringFileGSV4','StringMemory','StringMemoryGS','StringMemoryGSV4') | ForEach-Object {'<ClCompile Include="'+$root+'\Lib_Engine\Common\'+$_+'.cpp" />'}
$text=@"
<?xml version="1.0" encoding="utf-8"?>
<Project DefaultTargets="Build" xmlns="http://schemas.microsoft.com/developer/msbuild/2003">
<ItemGroup Label="ProjectConfigurations"><ProjectConfiguration Include="Release|x64"><Configuration>Release</Configuration><Platform>x64</Platform></ProjectConfiguration></ItemGroup>
<Import Project="`$(VCTargetsPath)\Microsoft.Cpp.Default.props" />
<PropertyGroup Label="Configuration"><ConfigurationType>Application</ConfigurationType><PlatformToolset>v145</PlatformToolset><WindowsTargetPlatformVersion>10.0</WindowsTargetPlatformVersion><UseOfMfc>Static</UseOfMfc><CharacterSet>MultiByte</CharacterSet></PropertyGroup>
<Import Project="`$(VCTargetsPath)\Microsoft.Cpp.props" />
<Import Project="$root\_Props\vs2026_x64.props" />
<PropertyGroup><OutDir>$build\</OutDir><IntDir>$build\obj\</IntDir></PropertyGroup>
<ItemDefinitionGroup><ClCompile><AdditionalIncludeDirectories>%(AdditionalIncludeDirectories);$root\Lib_Engine;$root\..\RanSDK\ZLib\Source;$root\..\RanSDK\Boost;$root\..\RanSDK\DirectX\Packages\Microsoft.DXSDK.D3DX.9.29.952.8\build\native\include;$root\..\RanSDK\DirectX\Include</AdditionalIncludeDirectories><PreprocessorDefinitions>WIN32;NDEBUG;_MBCS;%(PreprocessorDefinitions)</PreprocessorDefinitions><RuntimeLibrary>MultiThreaded</RuntimeLibrary><ExceptionHandling>Sync</ExceptionHandling><LanguageStandard>stdcpp17</LanguageStandard><PrecompiledHeader>NotUsing</PrecompiledHeader></ClCompile><Link><AdditionalDependencies>$root\_Build\x64\Release\Lib_Engine\Lib_Engine.lib;$root\_Build\x64\Release\Lib_Helper\Lib_Helper.lib;advapi32.lib;%(AdditionalDependencies)</AdditionalDependencies><SubSystem>Console</SubSystem></Link></ItemDefinitionGroup>
<ItemGroup><ClCompile Include="$PSScriptRoot\TextKeyMigration.cpp" />$($units -join '')</ItemGroup>
<Import Project="`$(VCTargetsPath)\Microsoft.Cpp.targets" />
</Project>
"@
[IO.File]::WriteAllText($project,$text,[Text.UTF8Encoding]::new($false))
$msbuild='C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\amd64\MSBuild.exe'
& $msbuild $project /nologo /t:Build /p:Configuration=Release /p:Platform=x64 "/p:SolutionDir=$root\" /m:1 /p:CL_MPCount=2 /v:minimal *> (Join-Path $build 'build.log')
if($LASTEXITCODE){Get-Content -LiteralPath (Join-Path $build 'build.log') -Tail 70;exit $LASTEXITCODE}
foreach($dll in @('D3DX9_43.dll','BugTrap.dll')) {Copy-Item -LiteralPath (Join-Path $root ('_Bin\x64\Release\'+$dll)) -Destination $build -Force}
Write-Output ('Native text rotation tool built: '+(Join-Path $build 'TextKeyMigration.exe'))
