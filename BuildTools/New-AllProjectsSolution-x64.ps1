$ErrorActionPreference = 'Stop'
$sourceRoot = Split-Path -Parent $PSScriptRoot
$original = [IO.File]::ReadAllText((Join-Path $sourceRoot 'RanOnline.sln'))
$projects = @([regex]::Matches($original, '(?ms)^Project\("[^\r\n]+\r?\n.*?^EndProject[^\r\n]*') | ForEach-Object { $_.Value.TrimEnd() })
if ($projects.Count -ne 50) { throw "Expected 45 C++ projects and 5 solution folders, found $($projects.Count)." }
$native = @([regex]::Matches($original, 'Project\("\{8BC9CEB8-8B4A-11D0-8D11-00A0C91BC942\}"\) = "([^"]+)", "([^"]+)", "(\{[^}]+\})"'))
if ($native.Count -ne 45) { throw 'Unexpected C++ project count.' }
$nested = [regex]::Match($original, '(?ms)^\s*GlobalSection\(NestedProjects\) = postSolution.*?^\s*EndGlobalSection').Value.Trim()
$lines = [Collections.Generic.List[string]]::new()
foreach ($line in @('Microsoft Visual Studio Solution File, Format Version 12.00','# Visual Studio Version 18','VisualStudioVersion = 18.10.12224.181','MinimumVisualStudioVersion = 18.0.0.0')) { $lines.Add($line) }
foreach ($project in $projects) { $lines.Add($project) }
$lines.Add('Global')
$lines.Add("`tGlobalSection(SolutionConfigurationPlatforms) = preSolution")
$lines.Add("`t`tRelease|x64 = Release|x64")
$lines.Add("`tEndGlobalSection")
$lines.Add("`tGlobalSection(ProjectConfigurationPlatforms) = postSolution")
foreach ($project in $native) {
    $id = $project.Groups[3].Value
    $lines.Add("`t`t$id.Release|x64.ActiveCfg = Release|x64")
    $lines.Add("`t`t$id.Release|x64.Build.0 = Release|x64")
}
$lines.Add("`tEndGlobalSection")
$lines.Add("`tGlobalSection(SolutionProperties) = preSolution")
$lines.Add("`t`tHideSolutionNode = FALSE")
$lines.Add("`tEndGlobalSection")
$lines.Add("`t$nested")
$lines.Add('EndGlobal')
$destination = Join-Path $sourceRoot 'RanOnline.All.VS2026.x64.sln'
[IO.File]::WriteAllText($destination, ($lines -join "`r`n") + "`r`n", [Text.UTF8Encoding]::new($false))
Write-Output "Prepared Release x64 solution with all 45 C++ projects: $destination"
