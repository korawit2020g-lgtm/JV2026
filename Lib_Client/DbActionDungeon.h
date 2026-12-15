#pragma once
#include "../Lib_Network/s_CDbAction.h"
#include "G-Logic/GLDungeonProtocol.h"
namespace JDungeon { enum DbOp { DbInfo=1,DbReserve=2,DbBegin=3,DbFinish=4,DbCancel=5,DbClaim=6,DbReset=7 }; }
struct SDungeonDbRequest
{
    GUID job,room;DWORD operation,client,user,character,dungeon,limit,reward,duration,count;
    char serverKey[49];JDungeon::Member members[JDungeon::MaxMembers];
    SDungeonDbRequest():operation(0),client(0),user(0),character(0),dungeon(0),limit(0),reward(0),duration(0),count(0)
    {memset(&job,0,sizeof(job));memset(&room,0,sizeof(room));memset(serverKey,0,sizeof(serverKey));}
};
struct SDungeonDbResult
{
    NET_MSG_GENERIC nmg;GUID job,room;DWORD operation,result,topup,online,used[2],pending[2];
    SDungeonDbResult():operation(0),result(JDungeon::Storage),topup(0),online(0)
    {nmg.dwSize=sizeof(*this);nmg.nType=NET_MSG_GCTRL_JDUNGEON_DB_RESULT;memset(&job,0,sizeof(job));memset(&room,0,sizeof(room));memset(used,0,sizeof(used));memset(pending,0,sizeof(pending));}
};
class CDungeonDbAction:public CDbAction
{
    SDungeonDbRequest m_request;
public:
    explicit CDungeonDbAction(const SDungeonDbRequest& r):CDbAction(r.client),m_request(r){}
    virtual int Execute(CServer*);
};
