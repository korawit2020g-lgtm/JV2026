$ErrorActionPreference = 'Stop'
$sourceRoot = Split-Path -Parent $PSScriptRoot
$solutionPath = Join-Path $sourceRoot 'RanOnline.sln'
$solutionText = [IO.File]::ReadAllText($solutionPath)
$projects = [regex]::Matches($solutionText, 'Project\("\{8BC9CEB8-8B4A-11D0-8D11-00A0C91BC942\}"\) = "([^"]+)", "([^"]+)", "(\{[^}]+\})"')
$backupRoot = Join-Path $sourceRoot ('_Backup\VS2026-x64-' + (Get-Date -Format 'yyyyMMdd-HHmmss'))
New-Item -ItemType Directory -Path $backupRoot -Force | Out-Null
Copy-Item -LiteralPath $solutionPath -Destination (Join-Path $backupRoot 'RanOnline.sln')
$ns = 'http://schemas.microsoft.com/developer/msbuild/2003'
$encoding = [Text.UTF8Encoding]::new($false)

function Test-BaseCondition($node) {
    if ($node -isnot [Xml.XmlElement]) { return $false }
    $condition = $node.GetAttribute('Condition')
    return $condition.Contains("'Debug|Win32'") -or $condition.Contains("'Release|Win32'")
}

foreach ($project in $projects) {
    $relativePath = $project.Groups[2].Value
    $projectPath = Join-Path $sourceRoot $relativePath
    $backupPath = Join-Path $backupRoot $relativePath
    New-Item -ItemType Directory -Path (Split-Path -Parent $backupPath) -Force | Out-Null
    Copy-Item -LiteralPath $projectPath -Destination $backupPath
    $doc = [Xml.XmlDocument]::new()
    $doc.PreserveWhitespace = $true
    $doc.Load($projectPath)
    if ($doc.SelectSingleNode('//*[local-name()="ProjectConfiguration" and @Include="Release|x64"]')) {
        throw "x64 already configured: $projectPath"
    }
    $configNodes = @($doc.SelectNodes('//*[local-name()="ProjectConfiguration"]'))
    foreach ($node in $configNodes) {
        if ($node.GetAttribute('Include') -in @('Debug|Win32', 'Release|Win32')) {
            $clone = $node.CloneNode($true)
            $clone.SetAttribute('Include', $clone.GetAttribute('Include').Replace('|Win32', '|x64'))
            $clone.Platform = 'x64'
            [void]$node.ParentNode.InsertAfter($clone, $node)
        }
    }
    $conditionNodes = @($doc.SelectNodes('//*[@Condition]') | Where-Object { Test-BaseCondition $_ })
    foreach ($node in $conditionNodes) {
        $hasSelectedAncestor = $false
        for ($ancestor = $node.ParentNode; $ancestor -is [Xml.XmlElement]; $ancestor = $ancestor.ParentNode) {
            if (Test-BaseCondition $ancestor) { $hasSelectedAncestor = $true; break }
        }
        if ($hasSelectedAncestor) { continue }
        $clone = $node.CloneNode($true)
        foreach ($element in @($clone) + @($clone.SelectNodes('.//*'))) {
            if ($element.HasAttribute('Condition')) {
                $element.SetAttribute('Condition', $element.GetAttribute('Condition').Replace('|Win32', '|x64'))
            }
            if ($element.LocalName -eq 'TargetMachine' -and $element.InnerText -eq 'MachineX86') { $element.InnerText = 'MachineX64' }
            if ($element.LocalName -eq 'DebugInformationFormat' -and $element.InnerText -eq 'EditAndContinue') { $element.InnerText = 'ProgramDatabase' }
        }
        if ($clone.LocalName -eq 'PropertyGroup' -and $clone.GetAttribute('Label') -eq 'Configuration') {
            foreach ($pair in @(@('PlatformToolset', 'v145'), @('WindowsTargetPlatformVersion', '10.0'))) {
                $setting = $clone.SelectSingleNode('*[local-name()="' + $pair[0] + '"]')
                if (!$setting) { $setting = $doc.CreateElement($pair[0], $ns); [void]$clone.AppendChild($setting) }
                $setting.InnerText = $pair[1]
            }
        }
        [void]$node.ParentNode.InsertAfter($clone, $node)
    }
    $targetsImport = $doc.SelectSingleNode('/*/*[local-name()="Import" and contains(@Project,"Microsoft.Cpp.targets")]')
    $x64Import = $doc.CreateElement('Import', $ns)
    $x64Import.SetAttribute('Project', '..\_Props\vs2026_x64.props')
    $x64Import.SetAttribute('Condition', "'`$(Platform)'=='x64'")
    [void]$targetsImport.ParentNode.InsertBefore($x64Import, $targetsImport)
    $settings = [Xml.XmlWriterSettings]::new()
    $settings.Encoding = $encoding
    $settings.Indent = $false
    $settings.NewLineHandling = [Xml.NewLineHandling]::None
    $writer = [Xml.XmlWriter]::Create($projectPath, $settings)
    try { $doc.Save($writer) } finally { $writer.Dispose() }
}

$solutionText = [regex]::Replace($solutionText, '(GlobalSection\(SolutionConfigurationPlatforms\) = preSolution\r?\n)', {
    param($match)
    $match.Value + "`t`tRelease|x64 = Release|x64`r`n`t`tDebug|x64 = Debug|x64`r`n"
}, 1)
$entries = foreach ($project in $projects) {
    $guid = $project.Groups[3].Value
    foreach ($config in @('Debug', 'Release')) {
        "`t`t$guid.$config|x64.ActiveCfg = $config|x64`r`n`t`t$guid.$config|x64.Build.0 = $config|x64`r`n"
    }
}
$solutionText = [regex]::Replace($solutionText, '(GlobalSection\(ProjectConfigurationPlatforms\) = postSolution\r?\n)', {
    param($match)
    $match.Value + ($entries -join '')
}, 1)
[IO.File]::WriteAllText($solutionPath, $solutionText, $encoding)
Write-Output "Configured $($projects.Count) projects for Debug/Release x64 with v145. Backup: $backupRoot"
