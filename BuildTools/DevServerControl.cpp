// Controls only the four isolated development servers through their existing
// server-controller IPC command. Never terminates processes forcibly.
#include <windows.h>
#include <cwchar>
#include <cstdio>
#include <string>
#include <vector>

struct Dialogs { DWORD pid; std::vector<HWND> windows; };
static BOOL CALLBACK CollectDialog(HWND window, LPARAM data)
{
    Dialogs& dialogs = *reinterpret_cast<Dialogs*>(data);
    DWORD pid = 0;
    GetWindowThreadProcessId(window, &pid);
    wchar_t name[64] = {};
    if (pid == dialogs.pid && GetClassNameW(window, name, 64) && wcscmp(name, L"#32770") == 0)
        dialogs.windows.push_back(window);
    return TRUE;
}

static int Result(DWORD pid, const char* status, DWORD error = 0, DWORD exitCode = STILL_ACTIVE)
{
    std::printf("{\"pid\":%lu,\"status\":\"%s\",\"error\":%lu,\"exitCode\":%lu}\n",
        pid, status, error, exitCode);
    return strcmp(status, "exited") == 0 || strcmp(status, "already-exited") == 0 ? 0 : 1;
}

int wmain(int argc, wchar_t** argv)
{
    if (argc != 5) return Result(0, "invalid-arguments", ERROR_INVALID_PARAMETER);
    wchar_t* end = NULL;
    const unsigned long number = wcstoul(argv[1], &end, 10);
    if (!number || !end || *end) return Result(0, "invalid-pid", ERROR_INVALID_PARAMETER);
    const DWORD pid = static_cast<DWORD>(number);
    const ULONGLONG expectedCreation = _wcstoui64(argv[2], &end, 10);
    if (!expectedCreation || !end || *end) return Result(pid, "invalid-creation-time", ERROR_INVALID_PARAMETER);
    const unsigned long wait = wcstoul(argv[4], &end, 10);
    if (!wait || wait > 300000 || !end || *end) return Result(pid, "invalid-wait", ERROR_INVALID_PARAMETER);
    const wchar_t* allowed[] = {L"ServerSession.exe",L"ServerLogin.exe",L"ServerAgent.exe",L"ServerField.exe"};
    const std::wstring directory = L"D:\\Juver2010\\jv2026-x64\\";
    bool allowedImage = false;
    for (const wchar_t* filename : allowed)
        if (_wcsicmp(argv[3], (directory + filename).c_str()) == 0) allowedImage = true;
    if (!allowedImage) return Result(pid, "image-not-allowed", ERROR_ACCESS_DENIED);

    HANDLE process = OpenProcess(SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!process)
    {
        const DWORD error = GetLastError();
        return Result(pid, error == ERROR_INVALID_PARAMETER ? "already-exited" : "open-failed", error);
    }
    wchar_t actualImage[1024] = {};
    DWORD imageLength = 1024;
    FILETIME created = {}, exited = {}, kernel = {}, user = {};
    if (!QueryFullProcessImageNameW(process, 0, actualImage, &imageLength)
        || _wcsicmp(actualImage, argv[3]) != 0)
    {
        CloseHandle(process); return Result(pid, "image-mismatch", ERROR_ACCESS_DENIED);
    }
    if (!GetProcessTimes(process, &created, &exited, &kernel, &user))
    {
        const DWORD error = GetLastError(); CloseHandle(process); return Result(pid, "time-query-failed", error);
    }
    const ULONGLONG actualCreation = (static_cast<ULONGLONG>(created.dwHighDateTime) << 32) | created.dwLowDateTime;
    if (actualCreation != expectedCreation)
    {
        CloseHandle(process); return Result(pid, "creation-time-mismatch", ERROR_ACCESS_DENIED);
    }
    if (WaitForSingleObject(process, 0) == WAIT_OBJECT_0)
    {
        DWORD code = 0; GetExitCodeProcess(process, &code); CloseHandle(process); return Result(pid, "exited", 0, code);
    }
    Dialogs dialogs = {pid,{}};
    EnumWindows(CollectDialog, reinterpret_cast<LPARAM>(&dialogs));
    if (dialogs.windows.size() != 1)
    {
        CloseHandle(process); return Result(pid, "ambiguous-dialogs", ERROR_INVALID_WINDOW_HANDLE);
    }
    // Lib_Network/ServerControllerMsgDefine.h: RAN_MSG_EXIT = WM_USER + 502.
    DWORD_PTR reply = 0;
    const ULONGLONG started = GetTickCount64();
    const bool sent = !!SendMessageTimeoutW(dialogs.windows[0], WM_USER + 502, 0, 0,
        SMTO_ABORTIFHUNG | SMTO_BLOCK, min(static_cast<DWORD>(wait), 5000UL), &reply);
    const DWORD sendError = sent ? ERROR_SUCCESS : GetLastError();
    const ULONGLONG elapsed = GetTickCount64() - started;
    const DWORD remaining = elapsed >= wait ? 0 : static_cast<DWORD>(wait - elapsed);
    if (WaitForSingleObject(process, remaining) != WAIT_OBJECT_0)
    {
        CloseHandle(process); return Result(pid, "exit-timeout", sendError ? sendError : WAIT_TIMEOUT);
    }
    DWORD code = 0;
    GetExitCodeProcess(process, &code);
    CloseHandle(process);
    return Result(pid, "exited", 0, code);
}
