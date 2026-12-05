$ErrorActionPreference='Stop'
$source=Split-Path -Parent $PSScriptRoot
$build=Join-Path $source '_Build\x64\KeyRotation\EnvelopeWorker'
New-Item -ItemType Directory -Path $build -Force | Out-Null
$project=Join-Path $build 'RotateEnvelopeAssets.vcxproj'
$xml=@"
<Project DefaultTargets="Build" xmlns="http://schemas.microsoft.com/developer/msbuild/2003">
<ItemGroup Label="ProjectConfigurations"><ProjectConfiguration Include="Release|x64"><Configuration>Release</Configuration><Platform>x64</Platform></ProjectConfiguration></ItemGroup>
<Import Project="`$(VCTargetsPath)\Microsoft.Cpp.Default.props"/>
<PropertyGroup Label="Configuration"><ConfigurationType>Application</ConfigurationType><PlatformToolset>v145</PlatformToolset><WindowsTargetPlatformVersion>10.0</WindowsTargetPlatformVersion><UseOfMfc>Static</UseOfMfc><CharacterSet>MultiByte</CharacterSet></PropertyGroup>
<Import Project="`$(VCTargetsPath)\Microsoft.Cpp.props"/>
<Import Project="$source\_Props\vs2026_x64.props"/>
<PropertyGroup><OutDir>$build\</OutDir><IntDir>$build\obj\</IntDir></PropertyGroup>
<ItemDefinitionGroup><ClCompile><AdditionalIncludeDirectories>$source\..\RanSDK\DirectX\Packages\Microsoft.DXSDK.D3DX.9.29.952.8\build\native\include;%(AdditionalIncludeDirectories)</AdditionalIncludeDirectories><RuntimeLibrary>MultiThreaded</RuntimeLibrary><ExceptionHandling>Sync</ExceptionHandling><PrecompiledHeader>NotUsing</PrecompiledHeader></ClCompile><Link><SubSystem>Console</SubSystem><AdditionalDependencies>$source\_Build\x64\Release\Lib_Engine\Lib_Engine.lib;$source\_Build\x64\Release\Lib_Helper\Lib_Helper.lib;%(AdditionalDependencies)</AdditionalDependencies></Link></ItemDefinitionGroup>
<ItemGroup><ClCompile Include="$PSScriptRoot\RotateEnvelopeAssets.cpp"/><ClCompile Include="$source\Lib_Engine\Common\AssetKeyEnvelope.cpp"/></ItemGroup>
<Import Project="`$(VCTargetsPath)\Microsoft.Cpp.targets"/>
</Project>
"@
[IO.File]::WriteAllText($project,$xml,[Text.UTF8Encoding]::new($false))
& 'C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\amd64\MSBuild.exe' $project /nologo /t:Build /p:Configuration=Release /p:Platform=x64 "/p:SolutionDir=$source\" /v:minimal *> (Join-Path $build 'build.log')
if($LASTEXITCODE){Get-Content -LiteralPath (Join-Path $build 'build.log') -Tail 45;exit $LASTEXITCODE}
Write-Output (Join-Path $build 'RotateEnvelopeAssets.exe')
