$ErrorActionPreference = 'Stop'
$sourceRoot = Split-Path -Parent $PSScriptRoot
$encoding = [Text.Encoding]::GetEncoding(28591)
$backupRoot = Join-Path $sourceRoot '_Backup\x64-source-odbc'
$changed = 0
foreach ($file in (Get-ChildItem -LiteralPath (Join-Path $sourceRoot 'Lib_Network') -File -Filter '*.cpp')) {
    $text = $encoding.GetString([IO.File]::ReadAllBytes($file.FullName))
    $indicators = [Collections.Generic.HashSet[string]]::new()
    foreach ($call in [regex]::Matches($text, '\bSQL(?:GetData|BindCol|BindParameter|RowCount)\s*\([^;]+?,\s*&\s*(\w+)\s*\)')) {
        [void]$indicators.Add($call.Groups[1].Value)
    }
    $updated = [regex]::Replace($text, '\bSQLINTEGER\s+([^;{}#\r\n]+);', {
        param($match)
        $ordinary = @()
        $lengths = @()
        foreach ($declaration in $match.Groups[1].Value.Split(',')) {
            $decl = $declaration.Trim()
            $variable = [regex]::Match($decl, '^(\w+)\s*(?:\[[^\]]*\])?\s*(?:=.*)?$')
            if (!$variable.Success) { return $match.Value }
            if ($indicators.Contains($variable.Groups[1].Value)) { $lengths += $decl }
            else { $ordinary += $decl }
        }
        if (!$lengths.Count) { return $match.Value }
        $result = if ($ordinary.Count) { 'SQLINTEGER ' + ($ordinary -join ', ') + '; ' } else { '' }
        return $result + 'SQLLEN ' + ($lengths -join ', ') + ';'
    })
    if ($updated -eq $text) { continue }
    $backup = Join-Path $backupRoot ('Lib_Network\' + $file.Name)
    if (!(Test-Path -LiteralPath $backup)) {
        New-Item -ItemType Directory -Path (Split-Path -Parent $backup) -Force | Out-Null
        Copy-Item -LiteralPath $file.FullName -Destination $backup
    }
    [IO.File]::WriteAllBytes($file.FullName, $encoding.GetBytes($updated))
    $changed++
}
Write-Output "Updated ODBC indicator declarations in $changed files; SQL_C_LONG data values remain SQLINTEGER."
