#pragma once

// Optional, process-bounded diagnostics: no character names, accounts or hashes.
namespace SkillDiag
{
inline bool Enabled()
{
    static const bool enabled = []() -> bool {
        char value[4] = {0};
        const DWORD length = GetEnvironmentVariableA("JUV_SKILL_DIAG", value, sizeof(value));
        return length == 1 && value[0] == '1';
    }();
    return enabled;
}

inline void Trace(const char* stage, unsigned mainId, unsigned subId, int detail)
{
    if (!Enabled()) return;
    static volatile LONG events = 0;
    if (InterlockedIncrement(&events) > 256) return;
    CDebugSet::ToLogFile("[SKILL_DIAG] stage=%s skill=%u/%u detail=%d", stage, mainId, subId, detail);
}
}
