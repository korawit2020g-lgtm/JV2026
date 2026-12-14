#pragma once
#include "../../Lib_Network/s_NetGlobal.h"
#include "./GLCharDefine.h"

enum { GLSERVERBOT_WIRE_VERSION = 1, GLSERVERBOT_COMMAND_BYTES = 256,
    GLSERVERBOT_REPLY_BYTES = 512 };
enum { GLOFFLINE_WIRE_VERSION = 2 };
// Client -> Field request modes (SNETPC_OFFLINE_MODE_REQ / FB)
enum GLOfflineMode { GLOFFLINE_DISABLED = 0, GLOFFLINE_AFK = 1, GLOFFLINE_HUNT = 2 };
// Field -> Agent internal wire modes (SNET_OFFLINE_AGENT_STATE)
enum GLOfflineAgentMode { GLOFFLINE_AGENT_CLEAR = 0, GLOFFLINE_AGENT_HUNT = 1, GLOFFLINE_AGENT_AFK = 2 };
#pragma pack(push, 1)
namespace GLMSG
{
    struct SNET_FAKEAI_GUILD_STATE
    {
        NET_MSG_GENERIC nmg;
        DWORD guildID, masterCharID, rank, markVersion;
        char name[CHAR_SZNAME], masterName[CHAR_SZNAME];
        DWORD aryMark[EMCLUB_MARK_SX * EMCLUB_MARK_SY];
        BYTE active;
        SNET_FAKEAI_GUILD_STATE()
        {
            memset(this,0,sizeof(*this));
            nmg.dwSize=sizeof(*this); nmg.nType=NET_MSG_GCTRL_FAKEAI_GUILD_STATE;
        }
    };
    // Field -> Agent only. Uses GLOfflineAgentMode: 0=clear, 1=hunt, 2=standing AFK.
    struct SNET_OFFLINE_AGENT_STATE
    {
        NET_MSG_GENERIC nmg;
        DWORD dwGaeaID, dwUserID, dwCharID, request;
        BYTE mode;
        SNET_OFFLINE_AGENT_STATE()
        {
            memset(this,0,sizeof(*this));
            nmg.dwSize=sizeof(*this); nmg.nType=NET_MSG_GCTRL_OFFLINE_AGENT_STATE;
        }
    };
    struct SNETPC_OFFLINE_MODE_REQ
    {
        NET_MSG_GENERIC nmg;
        DWORD version, mode, request;
        SNETPC_OFFLINE_MODE_REQ() : version(GLOFFLINE_WIRE_VERSION), mode(GLOFFLINE_DISABLED), request(0)
        { nmg.dwSize=sizeof(*this); nmg.nType=NET_MSG_GCTRL_OFFLINE_MODE_REQ; }
    };
    struct SNETPC_OFFLINE_MODE_FB
    {
        NET_MSG_GENERIC nmg;
        DWORD version, result, mode, request;
        char message[GLSERVERBOT_REPLY_BYTES];
        SNETPC_OFFLINE_MODE_FB() : version(GLOFFLINE_WIRE_VERSION), result(1), mode(GLOFFLINE_DISABLED), request(0)
        { nmg.dwSize=sizeof(*this); nmg.nType=NET_MSG_GCTRL_OFFLINE_MODE_FB; memset(message,0,sizeof(message)); }
    };
    struct SNETPC_FAKEAI_COMMAND
    {
        NET_MSG_GENERIC nmg;
        DWORD version;
        char command[GLSERVERBOT_COMMAND_BYTES];
        SNETPC_FAKEAI_COMMAND() : version(GLSERVERBOT_WIRE_VERSION)
        { nmg.dwSize=sizeof(*this); nmg.nType=NET_MSG_GCTRL_FAKEAI_COMMAND; memset(command,0,sizeof(command)); }
    };
    struct SNETPC_FAKEAI_FB
    {
        NET_MSG_GENERIC nmg;
        DWORD version, result;
        char message[GLSERVERBOT_REPLY_BYTES];
        SNETPC_FAKEAI_FB() : version(GLSERVERBOT_WIRE_VERSION), result(1)
        { nmg.dwSize=sizeof(*this); nmg.nType=NET_MSG_GCTRL_FAKEAI_FB; memset(message,0,sizeof(message)); }
    };
}
#pragma pack(pop)
static_assert(sizeof(GLMSG::SNET_FAKEAI_GUILD_STATE) <= NET_DATA_BUFSIZE, "SNET_FAKEAI_GUILD_STATE exceeds NET_DATA_BUFSIZE");
static_assert(sizeof(GLMSG::SNET_OFFLINE_AGENT_STATE) <= NET_DATA_BUFSIZE, "SNET_OFFLINE_AGENT_STATE exceeds NET_DATA_BUFSIZE");
static_assert(sizeof(GLMSG::SNETPC_OFFLINE_MODE_REQ) <= NET_DATA_BUFSIZE, "SNETPC_OFFLINE_MODE_REQ exceeds NET_DATA_BUFSIZE");
static_assert(sizeof(GLMSG::SNETPC_OFFLINE_MODE_FB) <= NET_DATA_BUFSIZE, "SNETPC_OFFLINE_MODE_FB exceeds NET_DATA_BUFSIZE");
static_assert(sizeof(GLMSG::SNETPC_FAKEAI_COMMAND) <= NET_DATA_BUFSIZE, "SNETPC_FAKEAI_COMMAND exceeds NET_DATA_BUFSIZE");
static_assert(sizeof(GLMSG::SNETPC_FAKEAI_FB) <= NET_DATA_BUFSIZE, "SNETPC_FAKEAI_FB exceeds NET_DATA_BUFSIZE");
