$ErrorActionPreference = 'Stop'
$sourceRoot = Split-Path -Parent $PSScriptRoot
$encoding = [Text.Encoding]::GetEncoding(28591)
$backupRoot = Join-Path $sourceRoot '_Backup\x64-source-network'
function Edit-File([string]$relative, [scriptblock]$edit) {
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
foreach ($name in @('Agent', 'Field', 'Session', 'Login')) {
    $threadSuffix = if ($name -eq 'Login') { '' } else { 'Thread' }
    Edit-File "Lib_Network\s_C${name}Server${threadSuffix}.cpp" {
        param($text)
        if ($text.Contains('ULONG_PTR completionKey')) { return $text }
        $text = [regex]::Replace($text, '(DWORD\s+dwClient\s*=\s*-1;)', "`$1`r`n        ULONG_PTR completionKey = 0;")
        $text = [regex]::Replace($text, '\(LPDWORD\)\s*&dwClient', '&completionKey')
        $text = [regex]::Replace($text, '(GetQueuedCompletionStatus\([^;]+;)', "`$1`r`n            if (completionKey > MAXDWORD)`r`n            {`r`n                if (pPerIoData) ReleaseOperationData(pPerIoData);`r`n                continue;`r`n            }`r`n            dwClient = static_cast<DWORD>(completionKey);")
        return $text
    }
}
Edit-File 'Lib_Network\s_CConsoleMessage.cpp' {
    param($text)
    return $text.Replace('DWORD dwRetCode = 0;', 'DWORD_PTR dwRetCode = 0;')
}
Edit-File 'Lib_Network\s_CClientConsoleMsg.cpp' {
    param($text)
    return $text.Replace('DWORD dwRetCode;', 'DWORD_PTR dwRetCode = 0;')
}
Edit-File 'Lib_Network\s_CSystemInfo.cpp' {
    param($text)
    if ($text.Contains('return static_cast<DWORD>(__rdtsc())')) { return $text }
    $text = $text.Replace('#include "stdafx.h"', "#include `"stdafx.h`"`r`n#include <intrin.h>")
    return [regex]::Replace($text, '(DWORD CSystemInfo::DetermineTimeStamp\(void\)\s*\{)[\s\S]*?(\r?\n\})', "`$1`r`n    // The existing speed calculation intentionally uses the low 32 timestamp bits.`r`n    return static_cast<DWORD>(__rdtsc());`$2", 1)
}
foreach ($name in @('Agent', 'Field')) {
    Edit-File "Lib_Network\s_C${name}Server.cpp" {
        param($text)
        if ($text.Contains('GameGuard is enabled but its x64 SDK2 backend is unavailable')) { return $text }
        return $text.Replace('m_bGameGuardInit = false;', @'
m_bGameGuardInit = false;
#ifdef _WIN64
        if (CCfg::GetInstance()->GemeGuardAuth())
        {
            CConsoleMessage::GetInstance()->WriteFile("ERROR: GameGuard is enabled but its x64 SDK2 backend is unavailable.");
            return NET_ERROR;
        }
#endif
'@.Replace("`n", "`r`n"))
    }
}
