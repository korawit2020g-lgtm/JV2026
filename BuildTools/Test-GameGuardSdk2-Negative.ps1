# Creates deliberately failing DLL fixtures only inside _Build\x64 tests.
# No test fixture is installed beside a game/server executable.
$ErrorActionPreference = 'Stop'
$sourceRoot = Split-Path -Parent $PSScriptRoot
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$installation = & $vswhere -latest -version '[18.0,19.0)' -products '*' -requires Microsoft.Component.MSBuild -property installationPath
if (!$installation) { throw 'Visual Studio 2026 is required.' }
$msbuild = Join-Path $installation 'MSBuild\Current\Bin\amd64\MSBuild.exe'
$propertiesJson = & $msbuild (Join-Path $sourceRoot 'Lib_Helper\Lib_Helper.vcxproj') /nologo /p:Configuration=Release /p:Platform=x64 "/p:SolutionDir=$sourceRoot\" '-getProperty:VCToolsInstallDir,IncludePath,LibraryPath'
if ($LASTEXITCODE -ne 0) { throw 'Unable to evaluate compiler environment.' }
$properties = ($propertiesJson | ConvertFrom-Json).Properties
$compilerDirectory = Join-Path $properties.VCToolsInstallDir 'bin\Hostx64\x64'
$compiler = Join-Path $compilerDirectory 'cl.exe'
$testDirectory = Join-Path $sourceRoot '_Build\x64\GameGuardNegativeTests'
New-Item -ItemType Directory -Path $testDirectory -Force | Out-Null
$originalPath = $env:PATH
$originalInclude = $env:INCLUDE
$originalLib = $env:LIB
try {
    $env:PATH = "$compilerDirectory;$originalPath"
    $env:INCLUDE = $properties.IncludePath
    $env:LIB = $properties.LibraryPath
    $testExecutable = Join-Path $testDirectory 'Validate-GameGuardNegative.exe'
    & $compiler /nologo /EHsc /MT /source-charset:.949 /execution-charset:.949 "/Fe$testExecutable" "/Fo$testDirectory\" (Join-Path $PSScriptRoot 'Validate-GameGuardNegative.cpp') (Join-Path $sourceRoot '_Library\x64\GameGuardSdk2Loader.cpp')
    if ($LASTEXITCODE -ne 0) { throw 'Negative-path harness compilation failed.' }

    $incompleteSource = Join-Path $testDirectory 'IncompleteBackend.cpp'
    [IO.File]::WriteAllText($incompleteSource, 'extern "C" __declspec(dllexport) unsigned long InitGameguardAuth(char*,unsigned long,int,int) { return 10; }')
    $errorSource = Join-Path $testDirectory 'ErrorBackend.cpp'
    [IO.File]::WriteAllText($errorSource, @'
#include <windows.h>
// Init always fails; the bridge must never call any authentication operation.
extern "C" __declspec(dllexport) unsigned long InitGameguardAuth(char*,unsigned long,int,int) { return 10; }
static void UnexpectedCall() { TerminateProcess(GetCurrentProcess(), 99); }
extern "C" __declspec(dllexport) void CleanupGameguardAuth() { UnexpectedCall(); }
extern "C" __declspec(dllexport) void* GGAuthCreateUser() { UnexpectedCall(); return nullptr; }
extern "C" __declspec(dllexport) unsigned long GGAuthDeleteUser(void*) { UnexpectedCall(); return 10; }
extern "C" __declspec(dllexport) unsigned long GGAuthInitUser(void*) { UnexpectedCall(); return 10; }
extern "C" __declspec(dllexport) unsigned long GGAuthCloseUser(void*) { UnexpectedCall(); return 10; }
extern "C" __declspec(dllexport) unsigned long GGAuthGetQuery(void*,void*) { UnexpectedCall(); return 10; }
extern "C" __declspec(dllexport) unsigned long GGAuthCheckAnswer(void*,void*) { UnexpectedCall(); return 10; }
'@)
    foreach ($case in @(
        @{ Name='Missing'; Expected=2 },
        @{ Name='InvalidImage'; Expected=2 },
        @{ Name='MissingExports'; Expected=3; Source=$incompleteSource },
        @{ Name='InitFailure'; Expected=10; Source=$errorSource }
    )) {
        $caseDirectory = Join-Path $testDirectory $case.Name
        New-Item -ItemType Directory -Path $caseDirectory -Force | Out-Null
        $caseExecutable = Join-Path $caseDirectory 'Validate-GameGuardNegative.exe'
        Copy-Item -LiteralPath $testExecutable -Destination $caseExecutable -Force
        $backend = Join-Path $caseDirectory 'GameGuardSdk2_x64.dll'
        if ($case.Name -eq 'InvalidImage') {
            [IO.File]::WriteAllText($backend, 'Deliberately invalid test image; not a vendor SDK.')
        } elseif ($case.ContainsKey('Source')) {
            & $compiler /nologo /EHsc /MT /LD "/Fe$backend" "/Fo$caseDirectory\" $case.Source /link "/IMPLIB:$caseDirectory\fixture.lib"
            if ($LASTEXITCODE -ne 0) { throw "Unable to compile $($case.Name) failure fixture." }
        }
        $process = Start-Process -FilePath $caseExecutable -ArgumentList ([string]$case.Expected) -WindowStyle Hidden -PassThru
        if (!$process.WaitForExit(10000)) {
            $process.Kill()
            throw "$($case.Name) negative test did not terminate within ten seconds."
        }
        if ($process.ExitCode -ne 0) { throw "$($case.Name) negative test failed: $($process.ExitCode)." }
        Write-Output "$($case.Name) failure path passed."
    }
} finally {
    $env:PATH = $originalPath
    $env:INCLUDE = $originalInclude
    $env:LIB = $originalLib
}
