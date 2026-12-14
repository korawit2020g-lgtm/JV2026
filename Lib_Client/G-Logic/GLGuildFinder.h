#pragma once

// Guild search is read-only. Applications notify the online leader; membership
// still goes through the existing permission-checked invitation flow.
#include "../../Lib_Network/s_NetGlobal.h"
#include "./GLCharDefine.h"
#include <vector>

struct SGuildFinderRow
{
    DWORD clubId;
    DWORD memberCount;
    DWORD memberLimit;
    BOOL leaderOnline;
    DWORD markVersion;
    DWORD clubRank;
    char clubName[CHAR_SZNAME];
    char leaderName[CHAR_SZNAME];
    SGuildFinderRow() : clubId(0), memberCount(0), memberLimit(0), leaderOnline(FALSE), markVersion(0), clubRank(0)
    { ZeroMemory(clubName, sizeof(clubName)); ZeroMemory(leaderName, sizeof(leaderName)); }
};
extern std::vector<SGuildFinderRow> gGuildFinderRows;

namespace GLMSG
{
    struct SNET_GUILDFINDER_SEARCH
    {
        NET_MSG_GENERIC nmg;
        SNET_GUILDFINDER_SEARCH() { nmg.dwSize=sizeof(*this); nmg.nType=NET_MSG_GCTRL_GUILDFINDER_SEARCH; }
    };
    struct SNET_GUILDFINDER_ROW
    {
        NET_MSG_GENERIC nmg; SGuildFinderRow row;
        SNET_GUILDFINDER_ROW() { nmg.dwSize=sizeof(*this); nmg.nType=NET_MSG_GCTRL_GUILDFINDER_ROW; }
    };
    struct SNET_GUILDFINDER_DONE
    {
        NET_MSG_GENERIC nmg;
        SNET_GUILDFINDER_DONE() { nmg.dwSize=sizeof(*this); nmg.nType=NET_MSG_GCTRL_GUILDFINDER_DONE; }
    };
    struct SNET_GUILDFINDER_APPLY
    {
        NET_MSG_GENERIC nmg; DWORD clubId;
        SNET_GUILDFINDER_APPLY() : clubId(0) { nmg.dwSize=sizeof(*this); nmg.nType=NET_MSG_GCTRL_GUILDFINDER_APPLY; }
    };
    enum EGuildFinderStatus { GFS_INVALID=0, GFS_SENT=1, GFS_OFFLINE=2, GFS_FULL=3, GFS_ALREADY_MEMBER=4, GFS_SCHOOL=5, GFS_COOLDOWN=6, GFS_NOTICE=7 };
    struct SNET_GUILDFINDER_STATUS
    {
        NET_MSG_GENERIC nmg; DWORD status; char name[CHAR_SZNAME];
        SNET_GUILDFINDER_STATUS() : status(GFS_INVALID) { nmg.dwSize=sizeof(*this); nmg.nType=NET_MSG_GCTRL_GUILDFINDER_STATUS; ZeroMemory(name,sizeof(name)); }
    };
}
