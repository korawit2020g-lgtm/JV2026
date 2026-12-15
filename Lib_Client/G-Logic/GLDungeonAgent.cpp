#include "stdafx.h"
#include "GLDungeonAgent.h"
#include "GLAgentServer.h"
#include "GLAgentOfflineState.h"
#include "../../Lib_Engine/Core/NSRParam.h"
#include <objbase.h>
#include <memory>
#include <cmath>

GLDungeonAgent::GLDungeonAgent():m_initialized(false),m_heartbeat(0){memset(&m_epoch,0,sizeof(m_epoch));}
GLDungeonAgent& GLDungeonAgent::Get(){static GLDungeonAgent value;return value;}
bool GLDungeonAgent::Online(GLCharAG* p)const
{
    GLAgentServer& a=GLAgentServer::GetInstance();return p&&p->m_dwUserID&&p->m_dwUserID<=INT_MAX&&p->m_dwCharID&&p->m_dwCharID<=INT_MAX&&
      a.GetChar(p->m_dwGaeaID)==p&&!p->m_bOffVend&&!p->m_sPMarket.IsOpen()&&!GLAgentOfflineState::IsRetainedGaea(p->m_dwGaeaID)&&a.GetMsgServer()&&a.GetMsgServer()->IsSlotOnline(p->m_dwClientID);
}
namespace
{
    void MirrorDungeonMap(DWORD character,SNATIVEID map)
    {
        GLAgentServer& a=GLAgentServer::GetInstance();GLCharAG* p=a.GetCharID(character);if(!p)return;
        GLAGLandMan* old=a.GetByMapID(p->m_sCurMapID);GLAGLandMan* next=a.GetByMapID(map);if(!next)return;
        if(old)old->DropOutPC(p->m_dwGaeaID);p->m_sCurMapID=map;p->m_sNextMapID=map;next->DropPC(p->m_dwGaeaID);
    }
}
GLDungeonAgent::Room* GLDungeonAgent::FindCharacter(DWORD character)
{for(auto i=m_rooms.begin();i!=m_rooms.end();++i)for(DWORD n=0;n<i->second.command.memberCount;++n)if(i->second.command.members[n].character==character)return &i->second;return NULL;}
bool GLDungeonAgent::Owns(SNATIVEID id)const
{for(auto i=m_rooms.begin();i!=m_rooms.end();++i)if(i->second.allocated&&i->second.command.instanceMap==id)return true;return false;}
void GLDungeonAgent::Reset(){m_rooms.clear();m_pending.clear();m_cache.clear();m_readyHosts.clear();m_initialized=false;m_heartbeat=0;memset(&m_epoch,0,sizeof(m_epoch));}
void GLDungeonAgent::Shutdown()
{
    GLDBMan* db=GLAgentServer::GetInstance().GetDBMan();
    for(auto i=m_rooms.begin();i!=m_rooms.end();++i)
    {
        Room& room=i->second;room.closing=true;room.phase=JDungeon::Closed;
        if(room.allocated)Command(room,JDungeon::Close);
        if(!db)continue;
        SDungeonDbRequest request;request.operation=JDungeon::DbCancel;request.room=room.command.room;
        request.user=room.leaderUser;request.character=room.command.leaderCharacter;request.dungeon=room.command.dungeon;
        StringCchCopyA(request.serverKey,sizeof(request.serverKey),JDungeon::Config::Get().ServerKey().c_str());
        if(FAILED(CoCreateGuid(&request.job)))continue;
        CDungeonDbAction* action=new(std::nothrow) CDungeonDbAction(request);if(action)db->AddJob(action);
    }
}
void GLDungeonAgent::Send(GLCharAG* p,DWORD result,DWORD request)
{
    if(!Online(p))return;GLMSG::SNET_JDUNGEON_STATE out;out.request=request;out.result=result;
    const auto& defs=JDungeon::Config::Get().All();out.count=(DWORD)(std::min)(defs.size(),(size_t)JDungeon::MaxDefinitions);
    Cache& cache=m_cache[p->m_dwCharID];
    for(DWORD i=0;i<out.count;++i){const auto& d=defs[i];auto& v=out.definitions[i];v.id=d.id;v.minLevel=d.minLevel;v.memberLimit=d.memberLimit;v.dailyLimit=d.dailyLimit;v.duration=d.duration;v.rewardPoints=d.rewardPoints;StringCchCopyA(v.name,sizeof(v.name),d.name);v.used=(std::min)(cache.used[d.id-1],d.dailyLimit);v.pendingRewards=cache.pending[d.id-1];}
    Room* r=FindCharacter(p->m_dwCharID);if(r){out.phase=r->phase;out.dungeon=r->command.dungeon;out.room=r->command.room;out.baseMap=r->command.baseMap;out.instanceMap=r->command.instanceMap;
        out.wave=r->status.wave;out.waves=r->status.waves;out.alive=r->status.alive;out.remaining=r->status.remaining;
        if(!r->closing&&r->moving.count(p->m_dwCharID))out.phase=JDungeon::Entering;}
    GLAgentServer::GetInstance().SENDTOCLIENT(p->m_dwClientID,&out);
}
bool GLDungeonAgent::Queue(Pending& pending)
{
    GLDBMan* db=GLAgentServer::GetInstance().GetDBMan();if(!db||m_pending.size()>=10000||FAILED(CoCreateGuid(&pending.db.job)))return false;
    StringCchCopyA(pending.db.serverKey,sizeof(pending.db.serverKey),JDungeon::Config::Get().ServerKey().c_str());
    std::unique_ptr<CDungeonDbAction> action(new(std::nothrow) CDungeonDbAction(pending.db));if(!action)return false;
    if(!m_pending.insert(std::make_pair(pending.db.job,pending)).second)return false;db->AddJob(action.release());return true;
}
void GLDungeonAgent::QueueRoom(Room& r,DWORD op)
{
    r.dbOperation=op;if(r.dbBusy)return;Pending p;p.roomJob=true;p.db.room=r.command.room;p.db.operation=op;p.db.dungeon=r.command.dungeon;
    const auto* d=JDungeon::Config::Get().Find(r.command.dungeon);if(!d)return;
    p.db.user=r.leaderUser;p.db.character=r.command.leaderCharacter;p.db.limit=d->dailyLimit;p.db.reward=d->rewardPoints;p.db.duration=d->duration;p.db.count=r.command.memberCount;
    for(DWORD n=0;n<p.db.count;++n)p.db.members[n]=r.command.members[n];
    r.dbBusy=Queue(p);r.retry=r.dbBusy?0:5;
}
void GLDungeonAgent::Command(Room& r,DWORD op,DWORD target)
{
    auto command=r.command;command.operation=op;if(target)command.leaderCharacter=target;
    GLAgentServer::GetInstance().SENDTOFIELDSVR(r.channel,r.field,&command);
}
bool GLDungeonAgent::Allocate(Room& r)
{
    GLAgentServer& a=GLAgentServer::GetInstance();const int sid=a.m_sInsertInstantMapId.InsertInduMapID();if(sid<=0||sid>=MAXLANDSID||sid==SNATIVEID::ID_NULL)return false;
    r.command.instanceMap=SNATIVEID(r.command.baseMap.wMainID,(WORD)sid);
    SMAPNODE* base=a.m_sMapList.FindMapNode(r.command.baseMap);
    std::unique_ptr<GLAGLandMan> land(new(std::nothrow) GLAGLandMan);
    if(!base||!land||a.GetByMapID(r.command.instanceMap)||a.m_sMapList.FindMapNode(r.command.instanceMap)||!land->LoadFile(base->strFile.c_str()))
    {a.m_sInsertInstantMapId.DeleteInstantMapID(sid);r.command.instanceMap=SNATIVEID(false);return false;}
    SMAPNODE node=*base;node.sNativeID=r.command.instanceMap;node.bInstantMap=TRUE;
    if(!a.m_sMapList.InsertMapList(node)){a.m_sInsertInstantMapId.DeleteInstantMapID(sid);return false;}
    land->SetMapID(r.command.instanceMap,base->bPeaceZone!=FALSE,base->bPKZone!=FALSE);land->SetInstantMap(TRUE,GAEAID_NULL,PARTY_NULL);land->SetFlags(base);
    a.m_pLandMan[r.command.instanceMap.wMainID][r.command.instanceMap.wSubID]=land.release();a.m_vecInstantMapId.push_back(r.command.instanceMap.dwID);
    r.allocated=true;return true;
}
void GLDungeonAgent::Release(Room& r)
{
    if(!r.allocated)return;GLAgentServer& a=GLAgentServer::GetInstance();SNATIVEID id=r.command.instanceMap;
    const auto* d=JDungeon::Config::Get().Find(r.command.dungeon);if(d)for(DWORD n=0;n<r.command.memberCount;++n){auto p=a.GetCharID(r.command.members[n].character);if(p&&p->m_dwUserID==r.command.members[n].user&&p->m_sCurMapID==id)MirrorDungeonMap(p->m_dwCharID,d->exitMap);}
    GLAGLandMan* land=a.GetByMapID(id);if(land){for(auto i=land->m_setPC.begin();i!=land->m_setPC.end();++i){GLCharAG* p=a.GetChar(*i);if(p&&p->m_sCurMapID==id)return;}delete land;a.m_pLandMan[id.wMainID][id.wSubID]=NULL;}
    a.m_sMapList.EraseMapList(id);auto& ids=a.m_vecInstantMapId;ids.erase(std::remove(ids.begin(),ids.end(),id.dwID),ids.end());a.m_sInsertInstantMapId.DeleteInstantMapID(id.wSubID);r.allocated=false;
}
void GLDungeonAgent::Stop(Room& r,DWORD reason)
{
    if(!r.closing){r.closing=true;r.phase=JDungeon::Closed;for(DWORD n=0;n<r.command.memberCount;++n)Send(GLAgentServer::GetInstance().GetCharID(r.command.members[n].character),reason);}
    if(!r.completed&&!r.dbBusy&&r.dbOperation!=JDungeon::DbCancel)QueueRoom(r,JDungeon::DbCancel);
    if(r.allocated)Command(r,JDungeon::Close);
}
bool GLDungeonAgent::Roster(GLCharAG* leader,const JDungeon::Definition& d,Room& room,DWORD& error)
{
    GLAgentServer& a=GLAgentServer::GetInstance();std::vector<DWORD> actors;
    if(leader->GetPartyID()!=PARTY_NULL){GLPARTY* party=a.GetParty(leader->GetPartyID());if(!party||!party->ISMASTER(leader->m_dwGaeaID)){error=JDungeon::Party;return false;}actors=party->m_cMEMBER;room.command.party=leader->GetPartyID();}
    else actors.push_back(leader->m_dwGaeaID);
    if(actors.size()<d.minMembers||actors.size()>d.memberLimit){error=JDungeon::Party;return false;}
    DWORD field=a.GetFieldServer(const_cast<SNATIVEID&>(d.baseMap));SNATIVEID exit=d.exitMap;
    if(field>=FIELDSERVER_MAX||a.GetFieldServer(exit)!=field||leader->m_dwCurFieldSvr!=field){error=JDungeon::Map;return false;}
    room.channel=leader->m_nChannel;room.field=(int)field;std::set<DWORD> users,characters;
    for(size_t i=0;i<actors.size();++i)
    {
        GLCharAG* p=a.GetChar(actors[i]);if(!Online(p)||p->m_sCurMapID!=leader->m_sCurMapID||p->m_dwCurFieldSvr!=field||p->m_nChannel!=room.channel||p->m_sCurMapID.wSubID)
        {error=JDungeon::Party;return false;}
        if(!users.insert(p->m_dwUserID).second||!characters.insert(p->m_dwCharID).second||FindCharacter(p->m_dwCharID)){error=JDungeon::Busy;return false;}
        for(auto r=m_rooms.begin();r!=m_rooms.end();++r)for(DWORD m=0;m<r->second.command.memberCount;++m)if(r->second.command.members[m].user==p->m_dwUserID){error=JDungeon::Busy;return false;}
        auto& member=room.command.members[room.command.memberCount++];member.user=p->m_dwUserID;member.character=p->m_dwCharID;
    }
    room.command.leaderCharacter=leader->m_dwCharID;room.leaderUser=leader->m_dwUserID;room.command.baseMap=d.baseMap;room.command.dungeon=d.id;return true;
}
HRESULT GLDungeonAgent::MsgProcess(NET_MSG_GENERIC* nmg,DWORD gaea)
{
    if(!nmg||nmg->dwSize!=sizeof(GLMSG::SNET_JDUNGEON_REQUEST))return E_FAIL;const auto& q=*(GLMSG::SNET_JDUNGEON_REQUEST*)nmg;
    GLCharAG* p=GLAgentServer::GetInstance().GetChar(gaea);if(!Online(p)||q.version!=JDungeon::Version||q.action>JDungeon::Claim)return E_FAIL;
    if(!JDungeon::Config::Get().Load()){Send(p,JDungeon::Disabled,q.request);return S_FALSE;}FrameMove(0);
    Cache& cache=m_cache[p->m_dwCharID];if(cache.user!=p->m_dwUserID||cache.client!=p->m_dwClientID){cache=Cache();cache.user=p->m_dwUserID;cache.client=p->m_dwClientID;}
    if(q.action==JDungeon::Info||q.action==JDungeon::Claim)
    {
        const auto& defs=JDungeon::Config::Get().All();for(size_t n=0;n<defs.size();++n){SNATIVEID base=defs[n].baseMap;DWORD field=GLAgentServer::GetInstance().GetFieldServer(base);if(field>=FIELDSERVER_MAX)continue;DWORD host=p->m_nChannel*MAX_CHANNEL_NUMBER+field;if(m_readyHosts.find(host)==m_readyHosts.end()){m_readyHosts[host]=1000;GLMSG::SNET_JDUNGEON_COMMAND ping;ping.operation=JDungeon::Heartbeat;ping.epoch=m_epoch;ping.fingerprint=JDungeon::Config::Get().Fingerprint();GLAgentServer::GetInstance().SENDTOFIELDSVR(p->m_nChannel,field,&ping);}}

        if(cache.busy){Send(p,JDungeon::Busy,q.request);return S_FALSE;}
        if(q.action==JDungeon::Info&&cache.age<1){Send(p,JDungeon::Ok,q.request);return S_OK;}
        if(q.action==JDungeon::Claim&&!JDungeon::Config::Get().Find(q.dungeon)){Send(p,JDungeon::Invalid,q.request);return E_FAIL;}
        Pending job;job.request=q.request;job.db.operation=q.action==JDungeon::Info?JDungeon::DbInfo:JDungeon::DbClaim;job.db.user=p->m_dwUserID;job.db.character=p->m_dwCharID;job.db.client=p->m_dwClientID;job.db.dungeon=q.dungeon;
        cache.busy=Queue(job);if(!cache.busy)Send(p,JDungeon::Storage,q.request);return S_OK;
    }
    Room* r=FindCharacter(p->m_dwCharID);
    if(q.action==JDungeon::Rejoin)
    {
        if(!r||r->closing||r->phase!=JDungeon::Running||p->m_nChannel!=r->channel||p->m_dwCurFieldSvr!=(DWORD)r->field){Send(p,JDungeon::Denied,q.request);return S_FALSE;}
        r->entered.erase(p->m_dwCharID);r->moving.insert(p->m_dwCharID);Send(p,JDungeon::Ok,q.request);Command(*r,JDungeon::Move,p->m_dwCharID);return S_OK;
    }
    if(q.action==JDungeon::Leave)
    {if(!r||!r->allocated){Send(p,JDungeon::Empty,q.request);return S_FALSE;}Command(*r,JDungeon::Exit,p->m_dwCharID);r->moving.erase(p->m_dwCharID);return S_OK;}
    if(r){Send(p,JDungeon::Busy,q.request);return S_FALSE;}
    const auto* d=JDungeon::Config::Get().Find(q.dungeon);if(!d){Send(p,JDungeon::Invalid,q.request);return E_FAIL;}
    Room fresh;DWORD error=JDungeon::Ok;if(!Roster(p,*d,fresh,error)){Send(p,error,q.request);return S_FALSE;}
    DWORD host=fresh.channel*MAX_CHANNEL_NUMBER+fresh.field;
    if(m_readyHosts.find(host)==m_readyHosts.end())
    {m_readyHosts[host]=1000;GLMSG::SNET_JDUNGEON_COMMAND ping;ping.operation=JDungeon::Heartbeat;ping.epoch=m_epoch;ping.fingerprint=JDungeon::Config::Get().Fingerprint();GLAgentServer::GetInstance().SENDTOFIELDSVR(fresh.channel,fresh.field,&ping);Send(p,JDungeon::Busy,q.request);return S_FALSE;}
    if(m_readyHosts[host]>15){Send(p,JDungeon::Busy,q.request);return S_FALSE;}
    if(m_rooms.size()>=256||FAILED(CoCreateGuid(&fresh.command.room))){Send(p,JDungeon::Busy,q.request);return S_FALSE;}
    fresh.command.epoch=m_epoch;fresh.command.fingerprint=JDungeon::Config::Get().Fingerprint();
    Room& created=m_rooms.insert(std::make_pair(fresh.command.room,fresh)).first->second;QueueRoom(created,JDungeon::DbReserve);for(DWORD n=0;n<created.command.memberCount;++n)Send(GLAgentServer::GetInstance().GetCharID(created.command.members[n].character),JDungeon::Ok,q.request);return S_OK;
}
void GLDungeonAgent::RefreshMembers(Room& r)
{
    for(DWORD n=0;n<r.command.memberCount;++n)
    {GLCharAG* p=GLAgentServer::GetInstance().GetCharID(r.command.members[n].character);if(!Online(p)||p->m_dwUserID!=r.command.members[n].user)continue;
        Pending job;job.db.operation=JDungeon::DbInfo;job.db.user=p->m_dwUserID;job.db.character=p->m_dwCharID;job.db.client=p->m_dwClientID;Cache& c=m_cache[p->m_dwCharID];c.user=p->m_dwUserID;c.client=p->m_dwClientID;if(!c.busy)c.busy=Queue(job);}
}
HRESULT GLDungeonAgent::MsgDBResult(NET_MSG_GENERIC* nmg)
{
    if(!nmg||nmg->dwSize!=sizeof(SDungeonDbResult))return E_FAIL;const auto& out=*(SDungeonDbResult*)nmg;auto it=m_pending.find(out.job);if(it==m_pending.end()||it->second.db.operation!=out.operation||!JDungeon::Same(it->second.db.room,out.room))return E_FAIL;
    Pending pending=it->second;m_pending.erase(it);
    if(!pending.roomJob)
    {
        GLCharAG* p=GLAgentServer::GetInstance().GetCharID(pending.db.character);if(!Online(p)||p->m_dwUserID!=pending.db.user||p->m_dwClientID!=pending.db.client)return S_FALSE;
        Cache& cache=m_cache[p->m_dwCharID];cache.busy=false;cache.age=0;
        if(out.result==JDungeon::Ok||out.result==JDungeon::Empty){for(int i=0;i<2;++i){cache.used[i]=out.used[i];cache.pending[i]=out.pending[i];}
            p->m_dwPPoints=out.topup;p->m_dwVPoints=out.online;GLMSG::SNETPC_RETRIEVE_POINTS_FB wallet;wallet.emFB=EMREQ_RETRIEVE_POINTS_OK;wallet.PPoints=out.topup;wallet.VPoints=out.online;GLAgentServer::GetInstance().SENDTOFIELD(p->m_dwClientID,&wallet);GLAgentServer::GetInstance().SENDTOCLIENT(p->m_dwClientID,&wallet);}
        Send(p,out.result,pending.request);return S_OK;
    }
    auto ri=m_rooms.find(out.room);if(ri==m_rooms.end())return S_FALSE;Room& r=ri->second;r.dbBusy=false;
    if(out.result==JDungeon::Storage){r.retry=5;return S_FALSE;}
    if(out.result!=JDungeon::Ok){Stop(r,out.result);r.dbOperation=0;if(!r.allocated)m_rooms.erase(ri);return S_FALSE;}
    if(out.operation==JDungeon::DbReserve)
    {
        if(r.closing){QueueRoom(r,JDungeon::DbCancel);return S_OK;}
        bool valid=true;for(DWORD n=0;n<r.command.memberCount;++n){auto p=GLAgentServer::GetInstance().GetCharID(r.command.members[n].character);valid=valid&&Online(p)&&p->m_dwUserID==r.command.members[n].user&&p->m_dwCurFieldSvr==(DWORD)r.field&&p->m_nChannel==r.channel;}
        if(!valid||!Allocate(r)){Stop(r,JDungeon::Map);return S_FALSE;}r.phase=JDungeon::Creating;r.age=0;r.dbOperation=0;Command(r,JDungeon::Prepare);RefreshMembers(r);
    }
    else if(out.operation==JDungeon::DbBegin){r.dbOperation=0;if(r.closing){QueueRoom(r,JDungeon::DbCancel);}else{r.startSent=true;Command(r,JDungeon::Start);}}
    else if(out.operation==JDungeon::DbFinish){r.dbOperation=0;r.dbCompleted=true;r.completed=true;r.phase=JDungeon::Reward;r.age=0;RefreshMembers(r);}
    else if(out.operation==JDungeon::DbCancel){r.dbOperation=0;if(!r.allocated)m_rooms.erase(ri);}
    return S_OK;
}
HRESULT GLDungeonAgent::MsgField(NET_MSG_GENERIC* nmg,DWORD slot)
{
    if(!nmg||slot>=NET_RESERVED_SLOT||slot==NET_RESERVED_SESSION)return E_FAIL;
    if(nmg->nType==NET_MSG_GCTRL_JDUNGEON_ACK&&nmg->dwSize==sizeof(GLMSG::SNET_JDUNGEON_ACK))
    {
        const auto& ack=*(GLMSG::SNET_JDUNGEON_ACK*)nmg;
        if(ack.version!=JDungeon::Version)return E_FAIL;
        if(ack.operation==JDungeon::ResetQuota&&ack.success&&ack.character!=0&&ack.dungeon<=JDungeon::MaxDefinitions)
        {
            GLCharAG* p=GLAgentServer::GetInstance().GetCharID(ack.character);
            if(!Online(p))return S_FALSE;
            Cache& cache=m_cache[p->m_dwCharID];
            if(cache.user!=p->m_dwUserID||cache.client!=p->m_dwClientID){cache=Cache();cache.user=p->m_dwUserID;cache.client=p->m_dwClientID;}
            Pending job;job.db.operation=JDungeon::DbReset;job.db.user=p->m_dwUserID;job.db.character=p->m_dwCharID;job.db.client=p->m_dwClientID;job.db.dungeon=ack.dungeon;
            cache.busy=Queue(job);
            if(!cache.busy)Send(p,JDungeon::Storage);
            return S_OK;
        }
        if(!JDungeon::Same(ack.epoch,m_epoch))return E_FAIL;
        if(ack.operation==JDungeon::EpochReady&&!JDungeon::Nonzero(ack.room)&&ack.success&&ack.result==JDungeon::Ok){auto h=m_readyHosts.find(slot);if(h!=m_readyHosts.end())h->second=0;return S_OK;}
        auto i=m_rooms.find(ack.room);if(i==m_rooms.end())return E_FAIL;Room& r=i->second;
        if((DWORD)(r.channel*MAX_CHANNEL_NUMBER+r.field)!=slot||ack.instanceMap!=r.command.instanceMap||ack.dungeon!=r.command.dungeon)return E_FAIL;
        r.statusAge=0;
        if(ack.operation==JDungeon::Deleted&&ack.success){if(!r.closing)return E_FAIL;Release(r);if(!r.allocated&&!r.dbBusy&&!r.dbOperation)m_rooms.erase(i);return S_OK;}
        if(ack.operation==JDungeon::Exited&&ack.success){bool member=false;for(DWORD n=0;n<r.command.memberCount;++n)member=member||r.command.members[n].character==ack.character;if(!member)return E_FAIL;const auto* d=JDungeon::Config::Get().Find(r.command.dungeon);if(d)MirrorDungeonMap(ack.character,d->exitMap);}
        if(r.closing)return S_FALSE;
        if(!ack.success){Stop(r,ack.result);return S_FALSE;}
        if(ack.operation==JDungeon::Prepared&&r.phase==JDungeon::Creating){r.phase=JDungeon::Entering;r.age=0;for(DWORD n=0;n<r.command.memberCount;++n){DWORD c=r.command.members[n].character;r.moving.insert(c);Send(GLAgentServer::GetInstance().GetCharID(c));Command(r,JDungeon::Move,c);}}
        else if(ack.operation==JDungeon::Entered){bool member=false;for(DWORD n=0;n<r.command.memberCount;++n)member=member||r.command.members[n].character==ack.character;if(!member)return E_FAIL;MirrorDungeonMap(ack.character,r.command.instanceMap);r.entered.insert(ack.character);r.moving.erase(ack.character);if(r.phase==JDungeon::Entering&&r.entered.size()==r.command.memberCount&&!r.dbBusy&&!r.startSent)QueueRoom(r,JDungeon::DbBegin);Send(GLAgentServer::GetInstance().GetCharID(ack.character));}
        else if(ack.operation==JDungeon::Started&&r.startSent){r.phase=JDungeon::Running;r.age=0;}
        else if(ack.operation==JDungeon::Exited){r.entered.erase(ack.character);r.moving.erase(ack.character);Send(GLAgentServer::GetInstance().GetCharID(ack.character));}
        return S_OK;
    }
    if(nmg->nType==NET_MSG_GCTRL_JDUNGEON_STATUS&&nmg->dwSize==sizeof(GLMSG::SNET_JDUNGEON_STATUS))
    {
        const auto& status=*(GLMSG::SNET_JDUNGEON_STATUS*)nmg;if(status.version!=JDungeon::Version||!JDungeon::Same(status.epoch,m_epoch)||status.phase>JDungeon::Closed||status.waves>JDungeon::MaxWaves||status.wave>status.waves||status.alive>512||status.remaining>86400)return E_FAIL;
        auto i=m_rooms.find(status.room);if(i==m_rooms.end())return E_FAIL;Room& r=i->second;if((DWORD)(r.channel*MAX_CHANNEL_NUMBER+r.field)!=slot||status.instanceMap!=r.command.instanceMap||status.dungeon!=r.command.dungeon)return E_FAIL;
        r.statusAge=0;r.status=status;if(r.closing)return S_FALSE;
        if(status.phase==JDungeon::Reward&&r.startSent){if(status.completed){if(!r.dbCompleted&&!r.dbBusy)QueueRoom(r,JDungeon::DbFinish);}else Stop(r,JDungeon::Timeout);}
        for(DWORD n=0;n<r.command.memberCount;++n)Send(GLAgentServer::GetInstance().GetCharID(r.command.members[n].character));return S_OK;
    }
    return E_FAIL;
}
void GLDungeonAgent::FrameMove(float elapsed)
{
    if(!JDungeon::Config::Get().Load())return;if(!m_initialized){if(FAILED(CoCreateGuid(&m_epoch)))return;m_initialized=true;}
    if(!std::isfinite(elapsed)||elapsed<0||elapsed>60)elapsed=0;
    m_heartbeat+=elapsed;for(auto c=m_cache.begin();c!=m_cache.end();++c)c->second.age+=elapsed;for(auto h=m_readyHosts.begin();h!=m_readyHosts.end();++h)h->second+=elapsed;
    if(m_heartbeat>=5){m_heartbeat=0;for(auto h=m_readyHosts.begin();h!=m_readyHosts.end();++h){GLMSG::SNET_JDUNGEON_COMMAND ping;ping.operation=JDungeon::Heartbeat;ping.epoch=m_epoch;ping.fingerprint=JDungeon::Config::Get().Fingerprint();GLAgentServer::GetInstance().SENDTOFIELDSVR(h->first/MAX_CHANNEL_NUMBER,h->first%MAX_CHANNEL_NUMBER,&ping);}}
    for(auto i=m_rooms.begin();i!=m_rooms.end();)
    {
        Room& r=i->second;r.age+=elapsed;r.statusAge+=elapsed;r.heartbeat+=elapsed;r.retry=(std::max)(0.0,r.retry-elapsed);
        if(r.dbOperation&&!r.dbBusy&&r.retry<=0)QueueRoom(r,r.dbOperation);
        if(!r.closing&&((r.phase==JDungeon::Creating||r.phase==JDungeon::Entering)&&r.age>120))Stop(r,JDungeon::Load);
        if(!r.closing&&r.phase==JDungeon::Running&&r.statusAge>30)Stop(r,JDungeon::Timeout);
        const auto* d=JDungeon::Config::Get().Find(r.command.dungeon);
        if(!r.closing&&r.phase==JDungeon::Reward&&r.dbCompleted&&d&&r.age>=d->exitDelay)Stop(r,JDungeon::Ok);
        if(r.heartbeat>=3){r.heartbeat=0;if(r.closing&&r.allocated)Command(r,JDungeon::Close);else if(r.phase==JDungeon::Creating)Command(r,JDungeon::Prepare);else if(r.phase==JDungeon::Entering){for(auto c=r.moving.begin();c!=r.moving.end();++c)Command(r,JDungeon::Move,*c);if(r.startSent)Command(r,JDungeon::Start);}}
        if(r.closing&&!r.allocated&&!r.dbBusy&&!r.dbOperation){i=m_rooms.erase(i);continue;}++i;
    }
}
