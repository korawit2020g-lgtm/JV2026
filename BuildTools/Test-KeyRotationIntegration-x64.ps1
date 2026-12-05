param([switch]$CompileOnly,[string]$PreviewLog,[string]$MasterRoot='D:\Juver2010\jv2026',[string]$InspectManifest,[string]$RccManifest,[switch]$BuildOnly)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$build=Join-Path $root '_Build\x64\KeyRotation\Integration'
New-Item -ItemType Directory -Path $build -Force | Out-Null
$project=Join-Path $build 'KeyRotationIntegration.vcxproj'
$text=@"
<?xml version="1.0" encoding="utf-8"?>
<Project DefaultTargets="Build" xmlns="http://schemas.microsoft.com/developer/msbuild/2003">
<ItemGroup Label="ProjectConfigurations"><ProjectConfiguration Include="Release|x64"><Configuration>Release</Configuration><Platform>x64</Platform></ProjectConfiguration></ItemGroup>
<Import Project="`$(VCTargetsPath)\Microsoft.Cpp.Default.props" />
<PropertyGroup Label="Configuration"><ConfigurationType>Application</ConfigurationType><PlatformToolset>v145</PlatformToolset><WindowsTargetPlatformVersion>10.0</WindowsTargetPlatformVersion><UseOfMfc>Static</UseOfMfc><CharacterSet>MultiByte</CharacterSet></PropertyGroup>
<Import Project="`$(VCTargetsPath)\Microsoft.Cpp.props" />
<Import Project="$root\_Props\vs2026_x64.props" />
<PropertyGroup><OutDir>$build\</OutDir><IntDir>$build\obj\</IntDir></PropertyGroup>
<ItemDefinitionGroup><ClCompile><AdditionalIncludeDirectories>`$(WindowsSDK_IncludePath);$root\Lib_Engine;$root\_Include;$root\..\RanSDK\BugTrap;$root\..\RanSDK\Boost;$root\..\RanSDK\ZLib\Source;$root\..\RanSDK\DirectX\Packages\Microsoft.DXSDK.D3DX.9.29.952.8\build\native\include;$root\..\RanSDK\DirectX\Include;%(AdditionalIncludeDirectories)</AdditionalIncludeDirectories><PreprocessorDefinitions>WIN32;NDEBUG;_MBCS;%(PreprocessorDefinitions)</PreprocessorDefinitions><RuntimeLibrary>MultiThreaded</RuntimeLibrary><ExceptionHandling>Sync</ExceptionHandling></ClCompile><Link><AdditionalDependencies>$root\_Build\x64\Release\Lib_Engine\Lib_Engine.lib;$root\_Build\x64\Release\Lib_Helper\Lib_Helper.lib;%(AdditionalDependencies)</AdditionalDependencies><SubSystem>Console</SubSystem></Link></ItemDefinitionGroup>
<ItemGroup><ClCompile Include="$PSScriptRoot\Test-KeyRotationIntegration-x64.cpp" /></ItemGroup>
<Import Project="`$(VCTargetsPath)\Microsoft.Cpp.targets" />
</Project>
"@
[IO.File]::WriteAllText($project,$text,[Text.UTF8Encoding]::new($false))
$msbuild='C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\amd64\MSBuild.exe'
$target=if($CompileOnly){'/t:ClCompile'}else{'/t:Build'}
& $msbuild $project /nologo $target /p:Configuration=Release /p:Platform=x64 "/p:SolutionDir=$root\" /v:minimal *> (Join-Path $build 'build.log')
if($LASTEXITCODE){Get-Content -LiteralPath (Join-Path $build 'build.log') -Tail 45;exit $LASTEXITCODE}
if($CompileOnly){Write-Output 'KEYSET native adapter fixture compiled.';exit 0}
if($BuildOnly){Write-Output 'KEYSET native adapter fixture built; execution deferred.';exit 0}
Copy-Item -LiteralPath (Join-Path $root '..\RanSDK\DirectX\Bin\x64\D3DX9_43.dll') -Destination $build -Force
Copy-Item -LiteralPath (Join-Path $root '_Bin\x64\Release\BugTrap.dll') -Destination $build -Force
$fixtureArgs=@((Join-Path $build ('proof-'+[DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss'))))
if($InspectManifest){$fixtureArgs=@('--inspect',$InspectManifest)}
if($RccManifest){$fixtureArgs=@('--rcc',$RccManifest)}
if($PreviewLog){
    $rows=@(Get-Content -LiteralPath $PreviewLog | ForEach-Object {$record=$_|ConvertFrom-Json;if($record.family -eq 'rcc'){(Join-Path $MasterRoot $record.path)+"`t"+$record.stagedFile}})
    if($rows.Count -ne 8){throw 'Expected exactly eight staged RCC archive mappings'}
    $manifest=Join-Path $build 'actual-rcc.tsv'
    [IO.File]::WriteAllLines($manifest,$rows,[Text.UTF8Encoding]::new($false))
    $fixtureArgs+=$manifest
}
& (Join-Path $build 'KeyRotationIntegration.exe') @fixtureArgs | Tee-Object -FilePath (Join-Path $build 'test.log')
exit $LASTEXITCODE
