// x64 bridge to the vendor's genuine GameGuard SDK 2.5 C API.
// This does not implement authentication: the vendor DLL must perform it.
// Deploy a matching x64 SDK 2.5 DLL as GameGuardSdk2_x64.dll beside the EXE.
// The legacy SDK 3 binary is incompatible with this protocol and is rejected.
#include <windows.h>
#include <cstring>
#include "../../_Include/ggsrv.h"

#if !defined(_WIN64)
#error This adapter is intended only for the x64 build.
#endif

namespace {
struct Sdk2Api {
    HMODULE module;
    bool initialized;
    unsigned long (__cdecl* initialize)(char*, unsigned long, int, int);
    void (__cdecl* cleanup)();
    LPGGAUTH (__cdecl* createUser)();
    unsigned long (__cdecl* deleteUser)(LPGGAUTH);
    unsigned long (__cdecl* initUser)(LPGGAUTH);
    unsigned long (__cdecl* closeUser)(LPGGAUTH);
    unsigned long (__cdecl* getQuery)(LPGGAUTH, PGG_AUTH_DATA);
    unsigned long (__cdecl* checkAnswer)(LPGGAUTH, PGG_AUTH_DATA);
    unsigned long (__cdecl* getState)(LPGGAUTH, PGG_CSAUTH_STATE);
    unsigned long (__cdecl* setState)(LPGGAUTH, PGG_CSAUTH_STATE);
    unsigned long (__cdecl* secureOrder)(LPGGAUTH);
    int (__cdecl* userInfo)(LPGGAUTH, char*, int);
    int (__cdecl* checkUpdated)(LPGGAUTH);
    unsigned long (__cdecl* updateTimer)();
    unsigned long (__cdecl* addProtocol)(char*);
    unsigned long (__cdecl* setVersionLimit)(unsigned long);
    unsigned long (__cdecl* setUpdateCondition)(int, int);
    int (__cdecl* moduleInfo)(char*, int);
};
Sdk2Api sdk = {};

template<class T> bool resolve(T& address, HMODULE module, const char* name) {
    address = reinterpret_cast<T>(GetProcAddress(module, name));
    return address != nullptr;
}

unsigned long loadSdk() {
    if(sdk.module) return ERROR_SUCCESS;
    char path[MAX_PATH] = {};
    const DWORD length = GetModuleFileNameA(nullptr, path, MAX_PATH);
    if(!length || length >= MAX_PATH) return ERROR_GGAUTH_FAIL_LOAD_DLL;
    char* separator = std::strrchr(path, '\\');
    if(!separator) return ERROR_GGAUTH_FAIL_LOAD_DLL;
    const char filename[] = "GameGuardSdk2_x64.dll";
    const size_t directoryLength = static_cast<size_t>(separator + 1 - path);
    if(directoryLength + sizeof(filename) > MAX_PATH) return ERROR_GGAUTH_FAIL_LOAD_DLL;
    std::memcpy(path + directoryLength, filename, sizeof(filename));
    HMODULE module = LoadLibraryExA(path, nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
    if(!module) return ERROR_GGAUTH_FAIL_LOAD_DLL;
    Sdk2Api candidate = {};
    candidate.module = module;
    const bool complete =
        resolve(candidate.initialize,module,"InitGameguardAuth") &&
        resolve(candidate.cleanup,module,"CleanupGameguardAuth") &&
        resolve(candidate.createUser,module,"GGAuthCreateUser") &&
        resolve(candidate.deleteUser,module,"GGAuthDeleteUser") &&
        resolve(candidate.initUser,module,"GGAuthInitUser") &&
        resolve(candidate.closeUser,module,"GGAuthCloseUser") &&
        resolve(candidate.getQuery,module,"GGAuthGetQuery") &&
        resolve(candidate.checkAnswer,module,"GGAuthCheckAnswer");
    if(!complete) { FreeLibrary(module); return ERROR_GGAUTH_FAIL_GET_PROC; }
    resolve(candidate.getState,module,"GGAuthGetState");
    resolve(candidate.setState,module,"GGAuthSetState");
    resolve(candidate.secureOrder,module,"GGAuthSetSecureOrder");
    resolve(candidate.userInfo,module,"GGAuthUserInfo");
    resolve(candidate.checkUpdated,module,"GGAuthCheckUpdated");
    resolve(candidate.updateTimer,module,"GGAuthUpdateTimer");
    resolve(candidate.addProtocol,module,"AddAuthProtocol");
    resolve(candidate.setVersionLimit,module,"SetGGVerLimit");
    resolve(candidate.setUpdateCondition,module,"SetUpdateCondition");
    resolve(candidate.moduleInfo,module,"ModuleInfo");
    sdk = candidate;
    // Retain the DLL until process exit, so user objects never reference an
    // unloaded code module during server teardown.
    return ERROR_SUCCESS;
}

unsigned long ready() {
    return sdk.initialized ? ERROR_SUCCESS : ERROR_GGAUTH_FAIL_BEFORE_INIT;
}
}

extern "C" unsigned long InitGameguardAuth(char* path, unsigned long active, int timer, int log) {
    const unsigned long loaded = loadSdk();
    if(loaded != ERROR_SUCCESS) return loaded;
    if(sdk.initialized) return ERROR_SUCCESS;
    const unsigned long result = sdk.initialize(path, active, timer, log);
    sdk.initialized = result == ERROR_SUCCESS;
    return result;
}
extern "C" void CleanupGameguardAuth() {
    if(sdk.initialized) { sdk.cleanup(); sdk.initialized = false; }
}
extern "C" unsigned long GGAuthUpdateTimer() {
    if(ready()) return ready();
    return sdk.updateTimer ? sdk.updateTimer() : ERROR_GGAUTH_FAIL_GET_PROC;
}
extern "C" unsigned long AddAuthProtocol(char* path) {
    if(ready()) return ready();
    return sdk.addProtocol ? sdk.addProtocol(path) : ERROR_GGAUTH_FAIL_GET_PROC;
}
extern "C" unsigned long SetGGVerLimit(unsigned long limit) {
    if(ready()) return ready();
    return sdk.setVersionLimit ? sdk.setVersionLimit(limit) : ERROR_GGAUTH_FAIL_GET_PROC;
}
extern "C" unsigned long SetUpdateCondition(int time, int condition) {
    if(ready()) return ready();
    return sdk.setUpdateCondition ? sdk.setUpdateCondition(time, condition) : ERROR_GGAUTH_FAIL_GET_PROC;
}
extern "C" int ModuleInfo(char* destination, int length) {
    if(ready() || !sdk.moduleInfo) return -1;
    return sdk.moduleInfo(destination, length);
}

CCSAuth2::CCSAuth2() : m_pProtocol(nullptr), m_bPrtcRef(ERROR_GGAUTH_FAIL_BEFORE_INIT), m_dwUserFlag(0) {
    std::memset(&m_GGVer,0,sizeof(m_GGVer));
    std::memset(&m_AuthQueryTmp,0,sizeof(m_AuthQueryTmp));
    std::memset(&m_AuthQuery,0,sizeof(m_AuthQuery));
    std::memset(&m_AuthAnswer,0,sizeof(m_AuthAnswer));
}
CCSAuth2::~CCSAuth2() { Close(); }
void CCSAuth2::Init() {
    Close();
    m_bPrtcRef = ready();
    if(m_bPrtcRef) return;
    LPGGAUTH user = sdk.createUser();
    if(!user) { m_bPrtcRef = ERROR_GGAUTH_FAIL_MEM_ALLOC; return; }
    m_bPrtcRef = sdk.initUser(user);
    if(m_bPrtcRef) { sdk.deleteUser(user); return; }
    m_pProtocol = reinterpret_cast<PGG_AUTH_PROTOCOL>(user);
}
void CCSAuth2::Close() {
    if(m_pProtocol && sdk.initialized) {
        sdk.closeUser(m_pProtocol);
        sdk.deleteUser(m_pProtocol);
    }
    m_pProtocol = nullptr;
    m_bPrtcRef = ERROR_GGAUTH_FAIL_BEFORE_INIT;
    std::memset(&m_AuthQuery,0,sizeof(m_AuthQuery));
    std::memset(&m_AuthAnswer,0,sizeof(m_AuthAnswer));
}
unsigned long CCSAuth2::GetAuthQuery() {
    if(!sdk.initialized) return ERROR_GGAUTH_FAIL_BEFORE_INIT;
    if(!m_pProtocol) Init();
    if(m_bPrtcRef) return m_bPrtcRef;
    return sdk.getQuery(m_pProtocol,&m_AuthQuery);
}
unsigned long CCSAuth2::CheckAuthAnswer() {
    if(!sdk.initialized || !m_pProtocol) return ERROR_GGAUTH_FAIL_BEFORE_INIT;
    return sdk.checkAnswer(m_pProtocol,&m_AuthAnswer);
}
unsigned long CCSAuth2::GetCSAuthState(PGG_CSAUTH_STATE state) {
    if(!sdk.initialized || !m_pProtocol) return ERROR_GGAUTH_FAIL_BEFORE_INIT;
    return sdk.getState ? sdk.getState(m_pProtocol,state) : ERROR_GGAUTH_FAIL_GET_PROC;
}
unsigned long CCSAuth2::SetCSAuthState(PGG_CSAUTH_STATE state) {
    if(!sdk.initialized || !m_pProtocol) return ERROR_GGAUTH_FAIL_BEFORE_INIT;
    return sdk.setState ? sdk.setState(m_pProtocol,state) : ERROR_GGAUTH_FAIL_GET_PROC;
}
unsigned long CCSAuth2::SetSecretOrder() {
    if(!sdk.initialized || !m_pProtocol) return ERROR_GGAUTH_FAIL_BEFORE_INIT;
    return sdk.secureOrder ? sdk.secureOrder(m_pProtocol) : ERROR_GGAUTH_FAIL_GET_PROC;
}
int CCSAuth2::Info(char* destination,int length) {
    if(!sdk.initialized || !m_pProtocol || !sdk.userInfo) return -1;
    return sdk.userInfo(m_pProtocol,destination,length);
}
int CCSAuth2::CheckUpdated() {
    if(!sdk.initialized || !m_pProtocol || !sdk.checkUpdated) return -1;
    return sdk.checkUpdated(m_pProtocol);
}
