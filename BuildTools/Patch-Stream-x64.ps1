$ErrorActionPreference = 'Stop'
$sourceRoot = Split-Path -Parent $PSScriptRoot
$encoding = [Text.Encoding]::GetEncoding(28591)
$backupRoot = Join-Path $sourceRoot '_Backup\x64-source-stream'
function Edit-LegacyFile([string]$relative, [scriptblock]$edit) {
    $path = Join-Path $sourceRoot $relative
    $text = $encoding.GetString([IO.File]::ReadAllBytes($path))
    $updated = & $edit $text
    if ($updated -eq $text) { return }
    $backup = Join-Path $backupRoot $relative
    if (!(Test-Path -LiteralPath $backup)) {
        New-Item -ItemType Directory -Path (Split-Path -Parent $backup) -Force | Out-Null
        Copy-Item -LiteralPath $path -Destination $backup
    }
    [IO.File]::WriteAllBytes($path, $encoding.GetBytes($updated))
}
Edit-LegacyFile 'Lib_Engine\Common\BaseStream.h' {
    param($text)
    if ($text.Contains('The file format stores sizes as 32-bit DWORDs')) { return $text }
    $extra = @'
#ifdef _WIN64
    // The file format stores sizes as 32-bit DWORDs on both architectures.
    BOOL operator << (size_t value)
    {
        if (value > MAXDWORD) { SetLastError(ERROR_ARITHMETIC_OVERFLOW); return FALSE; }
        return operator << (static_cast<DWORD>(value));
    }
    BOOL operator >> (size_t& value)
    {
        DWORD stored = 0;
        const BOOL result = operator >> (stored);
        if (result) value = stored;
        return result;
    }
#endif
'@
    return $text.Replace("class basestream`r`n{", "class basestream`r`n{`r`npublic:`r`n$($extra.Replace("`n","`r`n"))`r`n")
}
foreach ($relative in @('Lib_Engine\Common\SerialFile.h', 'Lib_Engine\Common\SerialMemory.h', 'Lib_Engine\Common\ByteStream.h')) {
    Edit-LegacyFile $relative {
        param($text)
        if ($text.Contains('using basestream::operator <<')) { return $text }
        $pattern = '(class \w+ : public basestream\s*\{)'
        return [regex]::Replace($text, $pattern, "`$1`r`npublic:`r`n#ifdef _WIN64`r`n    using basestream::operator <<;`r`n    using basestream::operator >>;`r`n#endif`r`n", 1)
    }
}
Edit-LegacyFile 'Lib_Client\G-Logic\GLClubMan.h' {
    param($text)
    if ($text.Contains('#ifndef _WIN64' + "`r`n" + 'typedef CLUBS::reverse_iterator')) { return $text }
    return [regex]::Replace($text, '(typedef CLUBS::reverse_iterator[^\r\n]+)', "#ifndef _WIN64`r`n`$1`r`n#endif", 1)
}
