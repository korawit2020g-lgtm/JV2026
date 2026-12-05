#pragma once
#include <windows.h>
#include <tlhelp32.h>
#include <cctype>
#include <cstring>
#include <string>
#include "./GLContrlPcMsg2.h"
#include "../DxGlobalStage.h"

namespace GLClientGuard
{
    enum ViolationCode
    {
        VIOLATION_CHEAT_TOOL = 100,
        VIOLATION_DEBUGGER   = 101,
        VIOLATION_SPEEDHACK  = 102
    };

    namespace detail
    {
        inline std::string ToLower(const char* text)
        {
            std::string out;
            if (!text) return out;
            for (; *text; ++text) out.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(*text))));
            return out;
        }

        inline bool MatchesBlockedTool(const std::string& lower)
        {
            static const char* const kBlocked[] = {
                "cheatengine",
                "cheat engine",
                "x64dbg",
                "x32dbg",
                "ollydbg",
                "wpepro",
                "wpe pro",
                "artmoney",
                "speedgear"
            };
            for (size_t i = 0; i < sizeof(kBlocked) / sizeof(kBlocked[0]); ++i)
            {
                if (lower.find(kBlocked[i]) != std::string::npos) return true;
            }
            return false;
        }

        struct WindowScanContext
        {
            bool detected;
            std::string match;
        };

        inline BOOL CALLBACK EnumWindowProc(HWND hwnd, LPARAM lParam)
        {
            WindowScanContext* ctx = reinterpret_cast<WindowScanContext*>(lParam);
            if (!ctx || ctx->detected) return FALSE;
            if (!::IsWindowVisible(hwnd)) return TRUE;
            char title[256] = {0};
            if (::GetWindowTextA(hwnd, title, sizeof(title) - 1) > 0)
            {
                std::string low = ToLower(title);
                if (MatchesBlockedTool(low))
                {
                    ctx->detected = true;
                    ctx->match = title;
                    return FALSE;
                }
            }
            return TRUE;
        }

        inline bool ScanProcesses(std::string& outMatch)
        {
            HANDLE snap = ::CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
            if (snap == INVALID_HANDLE_VALUE) return false;
            PROCESSENTRY32 pe;
            pe.dwSize = sizeof(pe);
            bool found = false;
            if (::Process32First(snap, &pe))
            {
                do
                {
                    std::string low = ToLower(pe.szExeFile);
                    if (MatchesBlockedTool(low))
                    {
                        outMatch = pe.szExeFile;
                        found = true;
                        break;
                    }
                } while (::Process32Next(snap, &pe));
            }
            ::CloseHandle(snap);
            return found;
        }

        inline ULONGLONG WallClockMs()
        {
            FILETIME ft;
            ::GetSystemTimeAsFileTime(&ft);
            ULARGE_INTEGER uli;
            uli.LowPart = ft.dwLowDateTime;
            uli.HighPart = ft.dwHighDateTime;
            return uli.QuadPart / 10000ULL;
        }

        inline void TriggerViolation(ViolationCode code, const char* detailText, float v1, float v2)
        {
            static bool triggered = false;
            if (triggered) return;
            triggered = true;

            CDebugSet::ToFileWithTime("_security_guard.txt", "code=%d detail=%s v1=%.2f v2=%.2f",
                static_cast<int>(code), detailText ? detailText : "", v1, v2);

            GLMSG::SNET_VARIABLE_CHECK_RESULT msg;
            msg.emCheck = static_cast<EMVARIABLE_CHECK>(code);
            msg.fVar1 = v1;
            msg.fVar2 = v2;
            NETSENDTOFIELD(&msg);

            ::Sleep(120);
            ::MessageBoxA(NULL,
                "\xB5\xC3\xC7\xA8\xBE\xBA\xE2\xBB\xC3\xE1\xA1\xC3\xC1\xAA\xE8\xC7\xC2\xE0\xC5\xE8\xB9\xCB\xC3\xD7\xCD\xA1\xD2\xC3\xE1\xA1\xE9\xE4\xA2\xCB\xB9\xE8\xC7\xC2\xA4\xC7\xD2\xC1\xA8\xD3\x20\xC3\xD0\xBA\xBA\xA8\xD0\xBB\xD4\xB4\xB5\xD1\xC7\xE0\xA1\xC1\xCD\xD1\xB5\xE2\xB9\xC1\xD1\xB5\xD4",
                "\xC3\xD0\xBA\xBA\xBB\xE9\xCD\xA7\xA1\xD1\xB9\xA4\xC7\xD2\xC1\xBB\xC5\xCD\xB4\xC0\xD1\xC2",
                MB_OK | MB_ICONWARNING | MB_TOPMOST);
            ::ExitProcess(0);
        }
    }

    inline void Tick(float elapsed)
    {
        static float timer = 0.0f;
        static bool clockInit = false;
        static DWORD lastTick = 0;
        static ULONGLONG lastWall = 0;
        static LARGE_INTEGER lastQpc = {0};
        static LARGE_INTEGER qpcFreq = {0};
        static int driftStrikes = 0;

        if (elapsed > 0.0f && elapsed < 10.0f) timer += elapsed;
        if (timer < 3.0f) return;
        timer = 0.0f;

        // 1. Debugger check
        BOOL remoteDbg = FALSE;
        ::CheckRemoteDebuggerPresent(::GetCurrentProcess(), &remoteDbg);
        if (::IsDebuggerPresent() || remoteDbg)
        {
            detail::TriggerViolation(VIOLATION_DEBUGGER, "debugger", 1.0f, remoteDbg ? 1.0f : 0.0f);
            return;
        }

        // 2. Process & visible window scan for Cheat Engine / memory tools
        std::string match;
        if (detail::ScanProcesses(match))
        {
            detail::TriggerViolation(VIOLATION_CHEAT_TOOL, match.c_str(), 1.0f, 0.0f);
            return;
        }
        detail::WindowScanContext wctx = { false, "" };
        ::EnumWindows(detail::EnumWindowProc, reinterpret_cast<LPARAM>(&wctx));
        if (wctx.detected)
        {
            detail::TriggerViolation(VIOLATION_CHEAT_TOOL, wctx.match.c_str(), 2.0f, 0.0f);
            return;
        }

        // 3. Speedhack clock drift check (3 consecutive drifts > 35% vs wall clock)
        const DWORD nowTick = ::GetTickCount();
        const ULONGLONG nowWall = detail::WallClockMs();
        LARGE_INTEGER nowQpc = {0};
        ::QueryPerformanceCounter(&nowQpc);
        if (!clockInit)
        {
            ::QueryPerformanceFrequency(&qpcFreq);
            lastTick = nowTick;
            lastWall = nowWall;
            lastQpc = nowQpc;
            clockInit = true;
            return;
        }
        const double wallDelta = (nowWall > lastWall) ? static_cast<double>(nowWall - lastWall) : 0.0;
        const double tickDelta = static_cast<double>(static_cast<DWORD>(nowTick - lastTick));
        const double qpcDelta = (qpcFreq.QuadPart > 0 && nowQpc.QuadPart > lastQpc.QuadPart)
            ? (static_cast<double>(nowQpc.QuadPart - lastQpc.QuadPart) * 1000.0 / static_cast<double>(qpcFreq.QuadPart))
            : wallDelta;
        lastTick = nowTick;
        lastWall = nowWall;
        lastQpc = nowQpc;

        // Only evaluate normal 2s..15s intervals (ignore OS sleep/clock jumps)
        if (wallDelta >= 2000.0 && wallDelta <= 15000.0)
        {
            const double tickRatio = tickDelta / wallDelta;
            const double qpcRatio = qpcDelta / wallDelta;
            if (tickRatio > 1.35 || qpcRatio > 1.35)
            {
                if (++driftStrikes >= 3)
                {
                    detail::TriggerViolation(VIOLATION_SPEEDHACK, "speedhack_drift",
                        static_cast<float>(tickRatio), static_cast<float>(qpcRatio));
                    return;
                }
            }
            else
            {
                driftStrikes = 0;
            }
        }
    }
}
