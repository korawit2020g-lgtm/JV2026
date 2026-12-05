#pragma once
#include "../../Lib_Engine/G-Logic/GLDefine.h"
#include "../../Lib_Network/s_NetGlobal.h"

// Versioned, pointer-free prototype configuration. Server validates every value.
enum { GLAUTOBOT_SKILL_SLOTS = 40, GLAUTOBOT_CONFIG_VERSION = 2 };
#pragma pack(push,4)
struct GLAutoPilotConfig
{
    DWORD version;
    float huntRadius;
    BOOL followLeader;
    BOOL autoReskill;
    SNATIVEID attackSkills[GLAUTOBOT_SKILL_SLOTS];
    SNATIVEID supportSkills[GLAUTOBOT_SKILL_SLOTS];
    WORD petFoodX, petFoodY;
    WORD buffCardX, buffCardY;
    SNATIVEID petFoodID, buffCardID;
    LONGLONG petFoodInstance, buffCardInstance;
    GLAutoPilotConfig() : version(GLAUTOBOT_CONFIG_VERSION), huntRadius(100.0f),
        followLeader(FALSE), autoReskill(TRUE), petFoodX(0xffff), petFoodY(0xffff),
        buffCardX(0xffff), buffCardY(0xffff), petFoodInstance(0), buffCardInstance(0)
    {
        petFoodID.ResetNativeID();buffCardID.ResetNativeID();
        for (int i=0;i<GLAUTOBOT_SKILL_SLOTS;++i) { attackSkills[i].ResetNativeID(); supportSkills[i].ResetNativeID(); }
    }
};
static_assert(sizeof(SNATIVEID)==4,"AutoBot skill IDs retain DWORD wire size");
enum GLAutoBotResult { GLAUTOBOT_OK=0, GLAUTOBOT_INVALID=1, GLAUTOBOT_NOT_MAP=2,
    GLAUTOBOT_QUOTA=3, GLAUTOBOT_STORAGE=4, GLAUTOBOT_ACCOUNT_BUSY=5, GLAUTOBOT_DISABLED=6 };

namespace GLMSG
{
    struct SNETPC_AUTOBOT_CONFIG
    {
        NET_MSG_GENERIC nmg;
        BOOL active;
        GLAutoPilotConfig config;
        SNETPC_AUTOBOT_CONFIG() : active(FALSE)
        { nmg.dwSize=sizeof(*this); nmg.nType=NET_MSG_GCTRL_AUTOBOT_CONFIG; }
    };
    static_assert(sizeof(SNETPC_AUTOBOT_CONFIG) <= NET_DATA_BUFSIZE, "AutoBot configuration exceeds packet size");
    struct SNETPC_AUTOBOT_MARKER
    {
        NET_MSG_GENERIC nmg;
        DWORD version, actor, character, map;
        BOOL active;
        SNETPC_AUTOBOT_MARKER() : version(1), actor(0), character(0), map(0), active(FALSE)
        { nmg.dwSize=sizeof(*this); nmg.nType=NET_MSG_GCTRL_AUTOBOT_MARKER; }
    };
    static_assert(sizeof(SNETPC_AUTOBOT_MARKER)<=NET_DATA_BUFSIZE,"AutoBot marker exceeds packet size");
    struct SNETPC_AUTOBOT_STATE
    {
        NET_MSG_GENERIC nmg;
        DWORD result;
        BOOL active;
        DWORD remainingSeconds;
        DWORD bangkokDay;
        GLAutoPilotConfig config;
        SNETPC_AUTOBOT_STATE() : result(GLAUTOBOT_DISABLED), active(FALSE), remainingSeconds(0), bangkokDay(0)
        { nmg.dwSize=sizeof(*this); nmg.nType=NET_MSG_GCTRL_AUTOBOT_STATE; }
    };
}
#pragma pack(pop)
