$ErrorActionPreference = 'Stop'
$sourceRoot = Split-Path -Parent $PSScriptRoot
$encoding = [Text.Encoding]::GetEncoding(28591)
$backupRoot = Join-Path $sourceRoot '_Backup\x64-source-jpeg'
foreach ($file in @('bmp2jpeg.cpp', 'DxGrapUtils.cpp')) {
    $relative = "Lib_Engine\DxCommon\$file"
    $path = Join-Path $sourceRoot $relative
    $text = $encoding.GetString([IO.File]::ReadAllBytes($path))
    if ($text.Contains('DxImageEncoding::BitmapToJpegWic')) { continue }
    $backup = Join-Path $backupRoot $relative
    New-Item -ItemType Directory -Path (Split-Path -Parent $backup) -Force | Out-Null
    Copy-Item -LiteralPath $path -Destination $backup
    $text = $text.Replace('#include "ijl.h"', "#include `"ijl.h`"`r`n#ifdef _WIN64`r`n#include `"WicJpeg.h`"`r`n#endif")
    $text = [regex]::Replace($text, '(#pragma comment\(lib, "\.\./=Library/ijl15.lib"\)[^\r\n]*)', "#ifndef _WIN64`r`n`$1`r`n#endif")
    $startPattern = '(BOOL BitmapToJPG\s*\( LPCTSTR lpszPathName, BOOL bBitmapDelete \)\s*\{)'
    $text = [regex]::Replace($text, $startPattern, "`$1`r`n#ifdef _WIN64`r`n    return DxImageEncoding::BitmapToJpegWic(lpszPathName, bBitmapDelete);`r`n#else")
    $text = [regex]::Replace($text, '(return bRes;\s*)(\})', "`$1`r`n#endif`r`n`$2", 1)
    [IO.File]::WriteAllBytes($path, $encoding.GetBytes($text))
}
