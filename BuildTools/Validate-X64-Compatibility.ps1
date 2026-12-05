$ErrorActionPreference = 'Stop'
$sourceRoot = Split-Path -Parent $PSScriptRoot
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$installation = & $vswhere -latest -version '[18.0,19.0)' -products '*' -requires Microsoft.Component.MSBuild -property installationPath
if (!$installation) { throw 'Visual Studio 2026 with C++ tools is required.' }
$msbuild = Join-Path $installation 'MSBuild\Current\Bin\amd64\MSBuild.exe'
$project = Join-Path $sourceRoot 'Lib_Helper\Lib_Helper.vcxproj'
$propertiesJson = & $msbuild $project /nologo /p:Configuration=Release /p:Platform=x64 "/p:SolutionDir=$sourceRoot\" '-getProperty:VCToolsInstallDir,IncludePath,LibraryPath'
if ($LASTEXITCODE -ne 0) { throw 'Unable to evaluate the x64 compiler environment.' }
$properties = ($propertiesJson | ConvertFrom-Json).Properties
$compilerDirectory = Join-Path $properties.VCToolsInstallDir 'bin\Hostx64\x64'
$compiler = Join-Path $compilerDirectory 'cl.exe'
$outputDirectory = Join-Path $sourceRoot '_Build\x64\CompatValidation'
$helperLibrary = Join-Path $sourceRoot '_Build\x64\Release\Lib_Helper\Lib_Helper.lib'
if (!(Test-Path -LiteralPath $helperLibrary)) { throw 'Build Lib_Helper Release|x64 before running this validation.' }
New-Item -ItemType Directory -Path $outputDirectory -Force | Out-Null
$originalPath = $env:PATH
$originalInclude = $env:INCLUDE
$originalLib = $env:LIB
try {
    $env:PATH = "$compilerDirectory;$originalPath"
    $env:INCLUDE = $properties.IncludePath
    $env:LIB = $properties.LibraryPath
    foreach ($test in @('LegacyHash', 'WicJpeg', 'Helper-x64')) {
        $name = "Validate-$test"
        $source = Join-Path $PSScriptRoot "$name.cpp"
        $executable = Join-Path $outputDirectory "$name.exe"
        $object = Join-Path $outputDirectory "$name.obj"
        $arguments = @('/nologo', '/EHsc', '/MT', '/std:c++14', '/D_MBCS',
            '/source-charset:.949', '/execution-charset:.949',
            "/I$sourceRoot\_Include\VS2026", "/Fe$executable", "/Fo$object", $source)
        if ($test -eq 'Helper-x64') { $arguments += @('/link', $helperLibrary, 'comctl32.lib') }
        & $compiler @arguments
        if ($LASTEXITCODE -ne 0) { throw "$name compilation failed." }
        if ($test -eq 'WicJpeg') { & $executable $outputDirectory } else { & $executable }
        if ($LASTEXITCODE -ne 0) { throw "$name validation failed." }
        Write-Output "$name passed."
    }
} finally {
    $env:PATH = $originalPath
    $env:INCLUDE = $originalInclude
    $env:LIB = $originalLib
}
