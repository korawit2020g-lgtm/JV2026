$ErrorActionPreference='Stop'
$source=Split-Path -Parent $PSScriptRoot
$build=Join-Path $source '_Build\x64\KeyRotation\EnvelopeTest'
New-Item -ItemType Directory -Path $build -Force | Out-Null
$project=Join-Path $build 'EnvelopeTest.vcxproj'
$xml=@"
<Project DefaultTargets="Build" xmlns="http://schemas.microsoft.com/developer/msbuild/2003">
<ItemGroup Label="ProjectConfigurations"><ProjectConfiguration Include="Release|x64"><Configuration>Release</Configuration><Platform>x64</Platform></ProjectConfiguration></ItemGroup>
<Import Project="`$(VCTargetsPath)\Microsoft.Cpp.Default.props"/>
<PropertyGroup Label="Configuration"><ConfigurationType>Application</ConfigurationType><PlatformToolset>v145</PlatformToolset><WindowsTargetPlatformVersion>10.0</WindowsTargetPlatformVersion></PropertyGroup>
<Import Project="`$(VCTargetsPath)\Microsoft.Cpp.props"/>
<Import Project="$source\_Props\vs2026_x64.props"/>
<PropertyGroup><OutDir>$build\</OutDir><IntDir>$build\obj\</IntDir></PropertyGroup>
<ItemDefinitionGroup><ClCompile><RuntimeLibrary>MultiThreaded</RuntimeLibrary><ExceptionHandling>Sync</ExceptionHandling><PrecompiledHeader>NotUsing</PrecompiledHeader></ClCompile><Link><SubSystem>Console</SubSystem></Link></ItemDefinitionGroup>
<ItemGroup><ClCompile Include="$PSScriptRoot\Test-AssetKeyEnvelope-x64.cpp"/><ClCompile Include="$source\Lib_Engine\Common\AssetKeyEnvelope.cpp"/></ItemGroup>
<Import Project="`$(VCTargetsPath)\Microsoft.Cpp.targets"/>
</Project>
"@
[IO.File]::WriteAllText($project,$xml,[Text.UTF8Encoding]::new($false))
& 'C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\amd64\MSBuild.exe' $project /nologo /t:Build /p:Configuration=Release /p:Platform=x64 "/p:SolutionDir=$source\" /v:minimal *> (Join-Path $build 'build.log')
if($LASTEXITCODE){Get-Content -LiteralPath (Join-Path $build 'build.log') -Tail 45;exit $LASTEXITCODE}
& (Join-Path $build 'EnvelopeTest.exe') $build
exit $LASTEXITCODE
