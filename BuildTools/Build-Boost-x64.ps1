param([ValidateSet('Debug','Release')][string]$Configuration = 'Release')
$ErrorActionPreference = 'Stop'
$sdkRoot = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..\RanSDK'))
$boostRoot = Join-Path $sdkRoot 'Boost'
$sourcesRoot = Join-Path $boostRoot 'Sources'
New-Item -ItemType Directory -Path $sourcesRoot -Force | Out-Null
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$vs = & $vswhere -latest -version '[18.0,19.0)' -products '*' -requires Microsoft.Component.MSBuild -property installationPath
if(!$vs) { throw 'Visual Studio 2026 C++ tools are required.' }
$msbuild = Join-Path $vs 'MSBuild\Current\Bin\amd64\MSBuild.exe'
foreach($name in @('filesystem','chrono')) {
    $sourceDirectory = Join-Path $sourcesRoot "$name-boost-1.70.0"
    if(!(Test-Path -LiteralPath $sourceDirectory)) {
        $archive = Join-Path $sourcesRoot "$name-boost-1.70.0.zip"
        Invoke-WebRequest -Uri "https://codeload.github.com/boostorg/$name/zip/refs/tags/boost-1.70.0" -OutFile $archive
        Expand-Archive -LiteralPath $archive -DestinationPath $sourcesRoot -Force
    }
    $items = (Get-ChildItem -LiteralPath (Join-Path $sourceDirectory 'src') -Filter '*.cpp' | ForEach-Object { '    <ClCompile Include="' + $_.FullName + '" />' }) -join "`r`n"
    $runtime = if($Configuration -eq 'Debug') { 'MultiThreadedDebug' } else { 'MultiThreaded' }
    $suffix = if($Configuration -eq 'Debug') { 'sgd' } else { 's' }
    $project = Join-Path $sourcesRoot "boost_$name.x64.vcxproj"
    $text = @"
<?xml version="1.0" encoding="utf-8"?>
<Project DefaultTargets="Build" xmlns="http://schemas.microsoft.com/developer/msbuild/2003">
  <ItemGroup Label="ProjectConfigurations">
    <ProjectConfiguration Include="$Configuration|x64"><Configuration>$Configuration</Configuration><Platform>x64</Platform></ProjectConfiguration>
  </ItemGroup>
  <Import Project="`$(VCTargetsPath)\Microsoft.Cpp.Default.props" />
  <PropertyGroup Label="Configuration"><ConfigurationType>StaticLibrary</ConfigurationType><PlatformToolset>v145</PlatformToolset><WindowsTargetPlatformVersion>10.0</WindowsTargetPlatformVersion></PropertyGroup>
  <Import Project="`$(VCTargetsPath)\Microsoft.Cpp.props" />
  <PropertyGroup>
    <OutDir>$sdkRoot\_Lib\x64\$Configuration\</OutDir>
    <IntDir>$sdkRoot\_Build\x64\$Configuration\boost_$name\</IntDir>
    <TargetName>libboost_$name-vc145-mt-$suffix-x64-1_70</TargetName>
  </PropertyGroup>
  <ItemDefinitionGroup>
    <ClCompile>
      <AdditionalIncludeDirectories>$boostRoot;%(AdditionalIncludeDirectories)</AdditionalIncludeDirectories>
      <PreprocessorDefinitions>BOOST_ALL_NO_LIB;BOOST_FILESYSTEM_STATIC_LINK;BOOST_CHRONO_STATIC_LINK;_CRT_SECURE_NO_WARNINGS;%(PreprocessorDefinitions)</PreprocessorDefinitions>
      <RuntimeLibrary>$runtime</RuntimeLibrary><ExceptionHandling>Sync</ExceptionHandling><Optimization>MaxSpeed</Optimization><WarningLevel>Level3</WarningLevel>
    </ClCompile>
  </ItemDefinitionGroup>
  <ItemGroup>
$items
  </ItemGroup>
  <Import Project="`$(VCTargetsPath)\Microsoft.Cpp.targets" />
</Project>
"@
    [IO.File]::WriteAllText($project,$text,[Text.UTF8Encoding]::new($false))
    & $msbuild $project /t:Build "/p:Configuration=$Configuration" /p:Platform=x64 /nologo /v:quiet /clp:ErrorsOnly
    if($LASTEXITCODE) { exit $LASTEXITCODE }
}
