// Tests failure paths only. No fixture in this test authenticates a user.
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include "../_Include/ggsrv.h"

static int failures = 0;
static void Check(bool condition, const char* message)
{
    if (!condition) { std::fprintf(stderr, "FAIL: %s\n", message); ++failures; }
}

int main(int argc, char** argv)
{
    static_assert(sizeof(void*) == 8, "x64 test required");
    static_assert(sizeof(GG_AUTH_DATA) == 16, "vendor SDK2 query layout must remain fixed");
    static_assert(sizeof(GG_CSAUTH_STATE) == 12, "vendor SDK2 state layout must remain fixed");
    if (argc != 2) return 2;
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOOPENFILEERRORBOX);
    const unsigned long expected = static_cast<unsigned long>(std::strtoul(argv[1], NULL, 10));
    const ULONGLONG started = GetTickCount64();
    Check(InitGameguardAuth(const_cast<char*>(""), 1000, FALSE, 0) == expected,
        "SDK load/initialization returns exact failure code");
    Check(GetTickCount64() - started < 3000, "failed initialization returns promptly");
    GG_CSAUTH_STATE state = {};
    {
        CCSAuth2 user;
        user.Init();
        Check(user.GetAuthQuery() == ERROR_GGAUTH_FAIL_BEFORE_INIT, "query fails closed");
        Check(user.CheckAuthAnswer() == ERROR_GGAUTH_FAIL_BEFORE_INIT, "answer fails closed");
        Check(user.GetCSAuthState(&state) == ERROR_GGAUTH_FAIL_BEFORE_INIT, "state read fails closed");
        Check(user.SetCSAuthState(&state) == ERROR_GGAUTH_FAIL_BEFORE_INIT, "state write fails closed");
        Check(user.SetSecretOrder() == ERROR_GGAUTH_FAIL_BEFORE_INIT, "secure order fails closed");
        Check(user.Info(NULL, 0) == -1, "user info reports uninitialized state");
        Check(user.CheckUpdated() == -1, "update check reports uninitialized state");
        user.Close();
    }
    Check(GGAuthUpdateTimer() == ERROR_GGAUTH_FAIL_BEFORE_INIT, "timer fails closed");
    Check(AddAuthProtocol(NULL) == ERROR_GGAUTH_FAIL_BEFORE_INIT, "protocol addition fails closed");
    Check(SetGGVerLimit(0) == ERROR_GGAUTH_FAIL_BEFORE_INIT, "version limit fails closed");
    Check(SetUpdateCondition(0, 0) == ERROR_GGAUTH_FAIL_BEFORE_INIT, "update condition fails closed");
    Check(ModuleInfo(NULL, 0) == -1, "module info reports uninitialized state");
    CleanupGameguardAuth();
    Check(InitGameguardAuth(const_cast<char*>(""), 1000, FALSE, 0) == expected,
        "retry after failure remains closed");
    CleanupGameguardAuth();
    if (failures == 0) std::puts("GameGuard SDK2 negative-path validation passed");
    return failures == 0 ? 0 : 1;
}
