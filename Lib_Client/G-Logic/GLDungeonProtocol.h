#pragma once
#include "GLContrlBaseMsg.h"

namespace JDungeon
{
    enum { Version=1, MaxMembers=8, MaxDefinitions=2, MaxWaves=32, MaxSpawns=32 };
    enum Action { Info=0,Enter=1,Rejoin=2,Leave=3,Claim=4 };
    enum Phase { None=0,Reserving,Creating,Entering,Running,Reward,Closed };
    enum Result { Ok=0,Disabled,Invalid,Level,Party,Busy,Limit,Storage,Map,Load,Timeout,Empty,Denied };
    enum FieldOp { Prepare=1,Move=2,Start=3,Close=4,Heartbeat=5,Exit=6 };
    enum AckOp { Prepared=1,Entered=2,Deleted=3,Started=4,Exited=5,EpochReady=6,ResetQuota=7 };
    inline bool Same(const GUID& a,const GUID& b) { return memcmp(&a,&b,sizeof(GUID))==0; }
    inline bool Nonzero(const GUID& a) { static const GUID zero={0};return !Same(a,zero); }
    #pragma pack(push,1)
    struct Member { DWORD user,character; Member():user(0),character(0){} };
    struct DefinitionView
    {
        DWORD id,minLevel,memberLimit,dailyLimit,duration,rewardPoints,used,pendingRewards;
        char name[64];
        DefinitionView():id(0),minLevel(0),memberLimit(0),dailyLimit(0),duration(0),rewardPoints(0),used(0),pendingRewards(0)
        { memset(name,0,sizeof(name)); }
    };
    #pragma pack(pop)
}
namespace GLMSG
{
    #pragma pack(push,1)
    struct SNET_JDUNGEON_REQUEST
    {
        NET_MSG_GENERIC nmg;DWORD version,request,action,dungeon;
        SNET_JDUNGEON_REQUEST():version(JDungeon::Version),request(0),action(JDungeon::Info),dungeon(0)
        { nmg.dwSize=sizeof(*this);nmg.nType=NET_MSG_GCTRL_JDUNGEON_REQUEST; }
    };
    struct SNET_JDUNGEON_STATE
    {
        NET_MSG_GENERIC nmg;DWORD version,request,result,count,phase,dungeon,wave,waves,alive,remaining;
        GUID room;SNATIVEID baseMap,instanceMap;
        JDungeon::DefinitionView definitions[JDungeon::MaxDefinitions];
        SNET_JDUNGEON_STATE():version(JDungeon::Version),request(0),result(JDungeon::Ok),count(0),phase(JDungeon::None),dungeon(0),wave(0),waves(0),alive(0),remaining(0),baseMap(false),instanceMap(false)
        { memset(&room,0,sizeof(room));nmg.dwSize=sizeof(*this);nmg.nType=NET_MSG_GCTRL_JDUNGEON_STATE; }
    };
    struct SNET_JDUNGEON_COMMAND
    {
        NET_MSG_GENERIC nmg;DWORD version,operation,dungeon,fingerprint,memberCount;
        GUID epoch,room;SNATIVEID baseMap,instanceMap;
        DWORD leaderCharacter,party;JDungeon::Member members[JDungeon::MaxMembers];
        SNET_JDUNGEON_COMMAND():version(JDungeon::Version),operation(0),dungeon(0),fingerprint(0),memberCount(0),baseMap(false),instanceMap(false),leaderCharacter(0),party(PARTY_NULL)
        { memset(&epoch,0,sizeof(epoch));memset(&room,0,sizeof(room));nmg.dwSize=sizeof(*this);nmg.nType=NET_MSG_GCTRL_JDUNGEON_COMMAND; }
    };
    struct SNET_JDUNGEON_ACK
    {
        NET_MSG_GENERIC nmg;DWORD version,operation,dungeon,success,result,character;
        GUID epoch,room;SNATIVEID instanceMap;
        SNET_JDUNGEON_ACK():version(JDungeon::Version),operation(0),dungeon(0),success(0),result(JDungeon::Invalid),character(0),instanceMap(false)
        { memset(&epoch,0,sizeof(epoch));memset(&room,0,sizeof(room));nmg.dwSize=sizeof(*this);nmg.nType=NET_MSG_GCTRL_JDUNGEON_ACK; }
    };
    struct SNET_JDUNGEON_STATUS
    {
        NET_MSG_GENERIC nmg;DWORD version,dungeon,phase,wave,waves,alive,remaining,completed;
        GUID epoch,room;SNATIVEID instanceMap;
        SNET_JDUNGEON_STATUS():version(JDungeon::Version),dungeon(0),phase(JDungeon::None),wave(0),waves(0),alive(0),remaining(0),completed(0),instanceMap(false)
        { memset(&epoch,0,sizeof(epoch));memset(&room,0,sizeof(room));nmg.dwSize=sizeof(*this);nmg.nType=NET_MSG_GCTRL_JDUNGEON_STATUS; }
    };
    struct SNET_JDUNGEON_READY
    {
        NET_MSG_GENERIC nmg;DWORD version;GUID room;SNATIVEID instanceMap;
        SNET_JDUNGEON_READY():version(JDungeon::Version),instanceMap(false)
        { memset(&room,0,sizeof(room));nmg.dwSize=sizeof(*this);nmg.nType=NET_MSG_GCTRL_JDUNGEON_READY; }
    };
    #pragma pack(pop)
}
static_assert(sizeof(GLMSG::SNET_JDUNGEON_COMMAND)<=NET_DATA_BUFSIZE,"Dungeon packet exceeds native transport");
