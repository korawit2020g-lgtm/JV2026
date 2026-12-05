// Generates an isolated local development configuration with the same model,
// encrypted serializer and machine binding used by ServerSetting.
#include "../Lib_Network/stdafx.h"
#include "../Lib_Network/s_CCfg.h"
#include "../Lib_Engine/Core/NSRPath.h"
#include "../Lib_Helper/RPCID/RPCID.h"
#include "../Lib_Engine/Hash/MD52.h"
#include <cstdio>

static CWinApp app;

struct Role
{
    const char* executable;
    int type;
    int servicePort;
    int controlPort;
};

static void Endpoint(G_SERVER_INFO* endpoint, const char* name, int type, int port, int control)
{
    StringCchCopy(endpoint->szServerName, SERVER_NAME_LENGTH + 1, name);
    StringCchCopy(endpoint->szServerIP, MAX_IP_LENGTH + 1, "127.0.0.1");
    endpoint->ulServerIP = inet_addr("127.0.0.1");
    endpoint->nServerType = type;
    endpoint->nServerGroup = 1;
    endpoint->nServerNumber = 0;
    endpoint->nServicePort = port;
    endpoint->nControlPort = control;
}

static void DatabaseSettings(CCfg* cfg)
{
    // SQLConnect uses these unique x64 trusted USER DSNs. No SQL passwords are
    // generated, copied from templates, logged, or stored in these dev files.
    cfg->SetUserOdbcName("Juver2026X64_RanUser");
    cfg->SetUserOdbcDatabase("Juver2026X64_RanUser");
    cfg->SetUserOdbcUser(""); cfg->SetUserOdbcPass("");
    cfg->SetUserOdbcPoolSize(1); cfg->SetUserOdbcResponseTime(5);
    cfg->SetGameOdbcName("Juver2026X64_RanGame");
    cfg->SetGameOdbcDatabase("Juver2026X64_RanGame");
    cfg->SetGameOdbcUser(""); cfg->SetGameOdbcPass("");
    cfg->SetGameOdbcPoolSize(1); cfg->SetGameOdbcResponseTime(5);
    cfg->SetLogOdbcName("Juver2026X64_RanLog");
    cfg->SetLogOdbcDatabase("Juver2026X64_RanLog");
    cfg->SetLogOdbcUser(""); cfg->SetLogOdbcPass("");
    cfg->SetLogOdbcPoolSize(1); cfg->SetLogOdbcResponseTime(5);
    cfg->SetShopOdbcName("Juver2026X64_RanShop");
    cfg->SetShopOdbcDatabase("Juver2026X64_RanShop");
    cfg->SetShopOdbcUser(""); cfg->SetShopOdbcPass("");
    cfg->SetShopOdbcPoolSize(1); cfg->SetShopOdbcResponseTime(5);
}

static bool Validate(CCfg* cfg, const Role& role, const std::string hashes[5])
{
    const F_SERVER_INFO* field = cfg->GetFieldServer(0, 0);
    return cfg->GetServerType() == role.type && cfg->GetServicePort() == role.servicePort
        && cfg->GetServerGroup() == 1 && cfg->GetServerNumber() == 0
        && cfg->GetControlPort() == role.controlPort && cfg->GetServiceProvider() == SP_MINCOMS
        && cfg->GetServerVersion() == 1 && cfg->GetPatchVersion() == 1
        && !cfg->GemeGuardAuth() && !cfg->getUseProxy() && !cfg->IsTestServer()
        && strcmp(cfg->GetServerIP(), "127.0.0.1") == 0
        && strcmp(cfg->GetAgentIP(), "127.0.0.1") == 0
        && strcmp(cfg->GetSessionServerIP(), "127.0.0.1") == 0
        && cfg->GetSessionServerPort() == 32001 && cfg->GetLoginServer()->nServicePort == 32002
        && cfg->GetServerMaxClient() == 140 && cfg->GetServerChannelMaxClient() == 140
        && cfg->GetServerChannelNumber() == 1 && cfg->GetServerChannel() == 0
        && field && field->nServicePort == 32004 && strcmp(field->szServerIP, "127.0.0.1") == 0
        && strcmp(cfg->GetUserOdbcName(), "Juver2026X64_RanUser") == 0
        && strcmp(cfg->GetGameOdbcName(), "Juver2026X64_RanGame") == 0
        && strcmp(cfg->GetLogOdbcName(), "Juver2026X64_RanLog") == 0
        && strcmp(cfg->GetShopOdbcName(), "Juver2026X64_RanShop") == 0
        && !*cfg->GetUserOdbcUser() && !*cfg->GetUserOdbcPass()
        && !*cfg->GetGameOdbcUser() && !*cfg->GetGameOdbcPass()
        && !*cfg->GetLogOdbcUser() && !*cfg->GetLogOdbcPass()
        && !*cfg->GetShopOdbcUser() && !*cfg->GetShopOdbcPass()
        && hashes[0] == cfg->getHashCPU() && hashes[1] == cfg->getHashLAN()
        && hashes[2] == cfg->getHashDISK() && hashes[3] == cfg->getHashPCNAME()
        && hashes[4] == cfg->getHashCOMBINED();
}

int main(int argc, char** argv)
{
    if (argc != 3)
    {
        std::fprintf(stderr, "Usage: Generate-DevServerConfig <isolated-runtime-directory> <template-directory>\n");
        return 2;
    }
    char resolved[MAX_PATH] = {};
    if (!GetFullPathNameA(argv[1], MAX_PATH, resolved, NULL)
        || _stricmp(resolved, "D:\\Juver2010\\jv2026-x64") != 0)
    {
        std::fprintf(stderr, "Refusing to write outside the isolated jv2026-x64 runtime.\n");
        return 3;
    }
    if (!AfxWinInit(GetModuleHandle(NULL), NULL, GetCommandLine(), 0)) return 4;
    WSADATA winsock = {};
    if (WSAStartup(MAKEWORD(2, 2), &winsock)) return 5;
    const std::string runtime = resolved;
    const std::string runtimeMarker = runtime + "\\Generate-DevServerConfig.exe";
    RPATH::SetPath(runtimeMarker.c_str(), TRUE);
    // These are the exact expressions in ServerSetting/PageBasic.cpp's Build
    // Hash action and CServer::CheckRPCIDHash. They preserve the existing guard.
    const std::string hashes[] = {md5(RPCID::getStringCPU()), md5(RPCID::getStringLAN()),
        md5(RPCID::getStringDISK()), md5(RPCID::getStringPCNAME()), md5(RPCID::getStringCombined())};
    const Role roles[] = {
        {"ServerSession", NET_SERVER_SESSION, 32001, 32101},
        {"ServerLogin", NET_SERVER_LOGIN, 32002, 32102},
        {"ServerAgent", NET_SERVER_AGENT, 32003, 32103},
        {"ServerField", NET_SERVER_FIELD, 32004, 32104}
    };
    int status = 0;
    for (const Role& role : roles)
    {
        CCfg::ReleaseInstance();
        CCfg* cfg = CCfg::GetInstance();
        const std::string input = std::string(argv[2]) + "\\" + role.executable + ".cfg";
        if (cfg->Import(input.c_str()) != 0)
        {
            std::fprintf(stderr, "%s template import failed.\n", role.executable); status = 6; break;
        }
        cfg->SetServerName((std::string("Juver2026X64_") + role.executable).c_str());
        cfg->SetServerType(role.type); cfg->SetServerGroup(1); cfg->SetServerNumber(0);
        cfg->SetServerField(0); cfg->SetServerChannel(0); cfg->SetServerChannelNumber(1);
        cfg->SetServerMaxClient(140); cfg->SetServerChannelMaxClient(140); cfg->SetMaxFieldNumber(0);
        cfg->SetServerIP("127.0.0.1"); cfg->SetAgentIP("127.0.0.1");
        cfg->SetServicePort(role.servicePort); cfg->SetControlPort(role.controlPort);
        cfg->SetServiceProvider(SP_MINCOMS); cfg->SetServerVersion(1); cfg->SetPatchVersion(1);
        cfg->SetMaxThread(2); cfg->SetUserEventThread(false);
        cfg->SetTestServer(false); // Use normal account/character logic in the isolated databases.
        cfg->SetGameGuardAuth(false); // Explicit private, loopback-only dev configuration.
        cfg->setUseProxy(false); cfg->setProxyIP("");
        Endpoint(cfg->GetSessionServer(), "Juver2026X64Session", NET_SERVER_SESSION, 32001, 32101);
        Endpoint(cfg->GetLoginServer(), "Juver2026X64Login", NET_SERVER_LOGIN, 32002, 32102);
        F_SERVER_INFO* fields = cfg->GetFieldServerArray();
        for (int index = 0; index < MAX_CHANNEL_NUMBER * FIELDSERVER_MAX; ++index)
            fields[index] = F_SERVER_INFO();
        StringCchCopy(fields[0].szServerName, SERVER_NAME_LENGTH + 1, "Juver2026X64Field");
        StringCchCopy(fields[0].szServerIP, MAX_IP_LENGTH + 1, "127.0.0.1");
        fields[0].ulServerIP = inet_addr("127.0.0.1"); fields[0].nServicePort = 32004;
        DatabaseSettings(cfg);
        cfg->setHashCPU(hashes[0].c_str()); cfg->setHashLAN(hashes[1].c_str());
        cfg->setHashDISK(hashes[2].c_str()); cfg->setHashPCNAME(hashes[3].c_str());
        cfg->setHashCOMBINED(hashes[4].c_str());
        cfg->setHashINFORMATION("Local x64 development configuration; generated on this machine.");
        const std::string filename = std::string(role.executable) + ".scfg";
        if (!Validate(cfg, role, hashes) || !cfg->Save_File(filename.c_str()))
        {
            std::fprintf(stderr, "%s validation/save failed.\n", role.executable); status = 7; break;
        }
        CCfg::ReleaseInstance();
        cfg = CCfg::GetInstance();
        if (!cfg->Load_File(filename.c_str()) || !Validate(cfg, role, hashes))
        {
            std::fprintf(stderr, "%s encrypted roundtrip validation failed.\n", role.executable); status = 8; break;
        }
        std::printf("%s.scfg saved and validated: encrypted VERSION7, loopback:%d, genuine machine binding.\n",
            role.executable, role.servicePort);
    }
    CCfg::ReleaseInstance();
    WSACleanup();
    return status;
}
