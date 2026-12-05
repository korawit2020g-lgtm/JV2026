#pragma once
#include "GLDungeonConfig.h"
#include "../DbActionDungeon.h"
#include <map>
#include <set>
class GLCharAG;
class GLDungeonAgent
{
    struct GuidLess{bool operator()(const GUID& a,const GUID& b)const{return memcmp(&a,&b,sizeof(a))<0;}};
    struct Room
    {
        GLMSG::SNET_JDUNGEON_COMMAND command;GLMSG::SNET_JDUNGEON_STATUS status;
        DWORD phase,dbOperation,leaderUser;int channel,field;double age,heartbeat,statusAge,retry;
        bool dbBusy,allocated,closing,completed,dbCompleted,startSent;
        std::set<DWORD> entered,moving;
        Room():phase(JDungeon::Reserving),dbOperation(0),leaderUser(0),channel(0),field(0),age(0),heartbeat(0),statusAge(0),retry(0),dbBusy(false),allocated(false),closing(false),completed(false),dbCompleted(false),startSent(false){}
    };
    struct Cache{DWORD user,client,used[2],pending[2];double age;bool busy;Cache():user(0),client(0),age(1000),busy(false){memset(used,0,sizeof(used));memset(pending,0,sizeof(pending));}};
    struct Pending{SDungeonDbRequest db;DWORD request;bool roomJob;Pending():request(0),roomJob(false){}};
    GUID m_epoch;bool m_initialized;double m_heartbeat;
    std::map<GUID,Room,GuidLess> m_rooms;
    std::map<GUID,Pending,GuidLess> m_pending;
    std::map<DWORD,Cache> m_cache;
    std::map<DWORD,double> m_readyHosts;
    Room* FindCharacter(DWORD character);
    void Send(GLCharAG*,DWORD result=JDungeon::Ok,DWORD request=0);
    bool Queue(Pending&);
    void QueueRoom(Room&,DWORD operation);
    void Command(Room&,DWORD operation,DWORD target=0);
    bool Allocate(Room&);
    void Release(Room&);
    void Stop(Room&,DWORD reason);
    void RefreshMembers(Room&);
    bool Online(GLCharAG*)const;
    bool Roster(GLCharAG*,const JDungeon::Definition&,Room&,DWORD& error);
public:
    GLDungeonAgent();static GLDungeonAgent& Get();
    void FrameMove(float elapsed);void Reset();void Shutdown();
    HRESULT MsgProcess(NET_MSG_GENERIC*,DWORD gaea);
    HRESULT MsgField(NET_MSG_GENERIC*,DWORD fieldSlot);
    HRESULT MsgDBResult(NET_MSG_GENERIC*);
    bool Owns(SNATIVEID)const;
};
