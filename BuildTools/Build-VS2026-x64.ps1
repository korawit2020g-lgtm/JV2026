param(
    [ValidateSet('Debug', 'Release')]
    [string]$Configuration = 'Release',
    [string[]]$Projects = @(),
    [switch]$GameAndServers,
    [ValidateRange(1, 16)][int]$CompilerProcesses = 4,
    [switch]$SkipDependencies
)
$ErrorActionPreference = 'Stop'
if ($GameAndServers) { $Projects = @('GameClient', 'ServerAgent', 'ServerField', 'ServerLogin', 'ServerSession') }
$sourceRoot = Split-Path -Parent $PSScriptRoot
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$installPath = & $vswhere -latest -version '[18.0,19.0)' -products '*' -requires Microsoft.Component.MSBuild -property installationPath
if (!$installPath) { throw 'Visual Studio 2026 with MSBuild is required.' }
$msbuild = Join-Path $installPath 'MSBuild\Current\Bin\amd64\MSBuild.exe'
if (!$SkipDependencies) {
    $powerShell = (Get-Process -Id $PID).Path
    foreach ($helper in @('Build-RanSDK-x64.ps1', 'Build-Boost-x64.ps1', 'Build-GameGuardSdk2-x64.ps1')) {
        & $powerShell -NoProfile -File (Join-Path $PSScriptRoot $helper) -Configuration $Configuration
        if ($LASTEXITCODE -ne 0) { throw "$helper failed with exit code $LASTEXITCODE" }
    }
    & $powerShell -NoProfile -File (Join-Path $PSScriptRoot 'Prepare-DirectX-x64.ps1')
    if ($LASTEXITCODE -ne 0) { throw 'DirectX x64 preparation failed.' }
}
$logDirectory = Join-Path $sourceRoot '_Build\x64'
New-Item -ItemType Directory -Path $logDirectory -Force | Out-Null
$logPath = Join-Path $logDirectory "VS2026-$Configuration-x64.log"
$target = '/t:Build'
if ($Projects.Count) {
    # MSBuild solution targets include the solution-folder hierarchy.
    $solutionText = [IO.File]::ReadAllText((Join-Path $sourceRoot 'RanOnline.sln'))
    $byGuid = @{}
    $byName = @{}
    foreach ($entry in [regex]::Matches($solutionText, 'Project\("\{[^}]+\}"\) = "([^"]+)", "[^"]+", "(\{[^}]+\})"')) {
        $byGuid[$entry.Groups[2].Value] = $entry.Groups[1].Value
        $byName[$entry.Groups[1].Value] = $entry.Groups[2].Value
    }
    $parents = @{}
    $nested = [regex]::Match($solutionText, 'GlobalSection\(NestedProjects\)[\s\S]*?EndGlobalSection').Value
    foreach ($entry in [regex]::Matches($nested, '(\{[^}]+\})\s*=\s*(\{[^}]+\})')) {
        $parents[$entry.Groups[1].Value] = $entry.Groups[2].Value
    }
    $targets = foreach ($name in $Projects) {
        if (!$byName.ContainsKey($name)) { throw "Unknown solution project: $name" }
        $guid = $byName[$name]
        $qualified = $name
        while ($parents.ContainsKey($guid)) {
            $guid = $parents[$guid]
            $qualified = $byGuid[$guid] + '\' + $qualified
        }
        $qualified
    }
    $target = '/t:' + ($targets -join ';')
}
& $msbuild (Join-Path $sourceRoot 'RanOnline.sln') $target "/p:Configuration=$Configuration" /p:Platform=x64 "/p:CL_MPCount=$CompilerProcesses" /m:2 /nologo '/clp:ErrorsOnly;Summary' /fl "/flp:logfile=$logPath;verbosity=normal"
$buildExitCode = $LASTEXITCODE
if ($buildExitCode -eq 0) {
    $runtimeDirectory = Join-Path $sourceRoot "_Bin\x64\$Configuration"
    New-Item -ItemType Directory -Path $runtimeDirectory -Force | Out-Null
    $sdkRoot = Join-Path (Split-Path -Parent $sourceRoot) 'RanSDK'
    foreach ($runtime in @("_Lib\x64\$Configuration\BugTrap.dll", 'DirectX\Bin\x64\D3DX9_43.dll', 'DirectX\Bin\x64\D3DCompiler_43.dll', 'CV\Lib\VirtualizerSDK64.dll')) {
        Copy-Item -LiteralPath (Join-Path $sdkRoot $runtime) -Destination $runtimeDirectory -Force
    }
}
exit $buildExitCode
