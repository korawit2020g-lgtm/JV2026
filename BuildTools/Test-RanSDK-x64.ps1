$ErrorActionPreference = 'Stop'
$sourceRoot = Split-Path -Parent $PSScriptRoot
& (Join-Path $PSScriptRoot 'Build-GameGuardSdk2-x64.ps1')
if($LASTEXITCODE) { exit $LASTEXITCODE }
$sdkRoot = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..\RanSDK'))
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$vs = & $vswhere -latest -version '[18.0,19.0)' -products '*' -requires Microsoft.Component.MSBuild -property installationPath
$msbuild = Join-Path $vs 'MSBuild\Current\Bin\amd64\MSBuild.exe'
$output = Join-Path $sdkRoot '_Build\x64\SDKSmoke'
New-Item -ItemType Directory -Path $output -Force | Out-Null
$project = Join-Path $output 'SDKSmoke.vcxproj'
$text = @"
<?xml version="1.0" encoding="utf-8"?>
<Project DefaultTargets="Build" xmlns="http://schemas.microsoft.com/developer/msbuild/2003">
  <ItemGroup Label="ProjectConfigurations"><ProjectConfiguration Include="Release|x64"><Configuration>Release</Configuration><Platform>x64</Platform></ProjectConfiguration></ItemGroup>
  <Import Project="`$(VCTargetsPath)\Microsoft.Cpp.Default.props" />
  <PropertyGroup Label="Configuration"><ConfigurationType>Application</ConfigurationType><PlatformToolset>v145</PlatformToolset><WindowsTargetPlatformVersion>10.0</WindowsTargetPlatformVersion></PropertyGroup>
  <Import Project="`$(VCTargetsPath)\Microsoft.Cpp.props" />
  <PropertyGroup><OutDir>$output\</OutDir><IntDir>$output\obj\</IntDir></PropertyGroup>
  <ItemDefinitionGroup>
    <ClCompile>
      <AdditionalIncludeDirectories>$sdkRoot\DirectX\Packages\Microsoft.DXSDK.D3DX.9.29.952.8\build\native\include;$sdkRoot\ZLib\Source;$sdkRoot\LZO\lzo\include;$sdkRoot\libcpuid\libcpuid;$sdkRoot\Freetype\Include;$sdkRoot\LuaPlus\Source;$sdkRoot\LuaPlus\Source\src;$sdkRoot\Boost;$sdkRoot\CryptoPP\CryptoPP;%(AdditionalIncludeDirectories)</AdditionalIncludeDirectories>
      <PreprocessorDefinitions>WIN32;LUAPLUS_LIB;LUA_WIDESTRING;LUA_WIDESTRING_FILE;LUA_OPNAMES;BOOST_ALL_NO_LIB;BOOST_FILESYSTEM_STATIC_LINK;BOOST_CHRONO_STATIC_LINK;%(PreprocessorDefinitions)</PreprocessorDefinitions>
      <RuntimeLibrary>MultiThreaded</RuntimeLibrary><ExceptionHandling>Sync</ExceptionHandling><Optimization>MaxSpeed</Optimization><WarningLevel>Level3</WarningLevel>
    </ClCompile>
    <Link><AdditionalLibraryDirectories>$sdkRoot\_Lib\x64\Release;$sourceRoot\_Library\x64\Release;$sdkRoot\DirectX\Lib\x64;%(AdditionalLibraryDirectories)</AdditionalLibraryDirectories><AdditionalDependencies>ggsrvlib.lib;zlibstatic.lib;lzolib.lib;libcpuid.lib;freetype.lib;luaplus.lib;cryptlib.lib;libboost_filesystem-vc145-mt-s-x64-1_70.lib;libboost_chrono-vc145-mt-s-x64-1_70.lib;d3dx9.lib;dxguid.lib;DxErr.lib;legacy_stdio_definitions.lib;advapi32.lib;%(AdditionalDependencies)</AdditionalDependencies><SubSystem>Console</SubSystem></Link>
  </ItemDefinitionGroup>
  <ItemGroup><ClCompile Include="$PSScriptRoot\sdk-x64-smoke.cpp" /></ItemGroup>
  <Import Project="`$(VCTargetsPath)\Microsoft.Cpp.targets" />
</Project>
"@
[IO.File]::WriteAllText($project,$text,[Text.UTF8Encoding]::new($false))
& $msbuild $project /t:Build /p:Configuration=Release /p:Platform=x64 /nologo /v:quiet /clp:ErrorsOnly
if($LASTEXITCODE) { exit $LASTEXITCODE }
Copy-Item -LiteralPath (Join-Path $sdkRoot '_Lib\x64\Release\BugTrap.dll') -Destination $output -Force
foreach($dll in @('D3DX9_43.dll','D3DCompiler_43.dll')) {
    Copy-Item -LiteralPath (Join-Path $sdkRoot "DirectX\Bin\x64\$dll") -Destination $output -Force
}
& (Join-Path $output 'SDKSmoke.exe') (Join-Path $PSScriptRoot 'Fixtures\skeleton-animation.x')
exit $LASTEXITCODE
