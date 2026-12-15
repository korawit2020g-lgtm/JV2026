#include "stdafx.h"
#include "GLDungeonField.h"
#include "GLGaeaServer.h"
#include "GLChar.h"
#include "GLLandMan.h"
#include "GLCrowData.h"
#include "GLServerBots.h"
#include "../../Lib_Engine/NaviMesh/NavigationPath.h"
#include <algorithm>
#include <cmath>
#include <float.h>
#include <limits.h>
#include <set>

namespace
{
    const size_t NativeRoomLimit=128;
    const DWORD WaveCrowLimit=512;
    const double HeartbeatTimeout=45.0,AdmissionTimeout=120.0;
    bool Finite(const D3DXVECTOR3& p){return _finite(p.x)&&_finite(p.y)&&_finite(p.z);}
    bool NativeMap(SNATIVEID map){return map.IsValidNativeID()&&map.wMainID<MAXLANDMID&&map.wSubID<MAXLANDSID;}
    bool Snap(NavigationMesh* nav,const D3DXVECTOR3& wanted,D3DXVECTOR3& point,DWORD& cell)
    {
        if(!nav||nav->TotalCells()<=0||!Finite(wanted))return false;
        D3DXVECTOR3 upper=wanted+D3DXVECTOR3(0,100,0),lower=wanted-D3DXVECTOR3(0,100,0);
        BOOL found=FALSE;cell=UINT_MAX;nav->IsCollision(upper,lower,point,cell,found);
        if(!found)
        {
            point=nav->SnapPointToMesh(&cell,wanted);const D3DXVECTOR3 delta=point-wanted;
            if(!Finite(point)||D3DXVec3LengthSq(&delta)>100.f*100.f)return false;
        }
        return cell<(DWORD)nav->TotalCells()&&Finite(point);
    }
    bool GatePosition(GLLandMan* land,DWORD gateID,size_t member,D3DXVECTOR3& point)
    {
        if(!land)return false;PDXLANDGATE gate=land->GetLandGateMan().FindLandGate(gateID);
        if(!gate||!gate->GetStartPNum()||!gate->GetStartPos())return false;
        DWORD cell=UINT_MAX;const D3DXVECTOR3 candidate=gate->GetStartPos()[member%gate->GetStartPNum()];
        return Snap(land->GetNavi(),candidate,point,cell);
    }
    bool Reachable(GLLandMan* land,const D3DXVECTOR3& origin,const D3DXVECTOR3& wanted,D3DXVECTOR3& point)
    {
        NavigationMesh* nav=land?land->GetNavi():NULL;DWORD from=UINT_MAX,to=UINT_MAX;D3DXVECTOR3 start;
        if(!Snap(nav,origin,start,from)||!Snap(nav,wanted,point,to))return false;
        const D3DXVECTOR3 delta=point-wanted;if(D3DXVec3LengthSq(&delta)>20.f*20.f)return false;
        if(nav->LineOfSightTest(from,start,to,point))return true;
        NavigationPath path;float distance=0;
        return nav->BuildNavigationPath(path,from,start,to,point,&distance)&&_finite(distance)&&distance<=10000.f;
    }
    bool SameRoster(const std::vector<JDungeon::Member>& roster,const GLMSG::SNET_JDUNGEON_COMMAND& command)
    {
        if(roster.size()!=command.memberCount)return false;
        for(size_t i=0;i<roster.size();++i)
            if(roster[i].user!=command.members[i].user||roster[i].character!=command.members[i].character)return false;
        return true;
    }
    const JDungeon::Member* Member(const std::vector<JDungeon::Member>& roster,DWORD character)
    {
        for(size_t i=0;i<roster.size();++i)if(roster[i].character==character)return &roster[i];return NULL;
    }
    DWORD Seconds(double value){return value>0?static_cast<DWORD>((std::min)(ceil(value),2147483647.0)):0;}
    DWORD Eligible(GLChar* actor,DWORD user,const JDungeon::Definition* definition)
    {
        if(!actor||!definition||actor->GetUserID()!=user||!actor->m_pLandMan||GLServerBots::IsSyntheticCharacterID(actor->m_dwCharID))return JDungeon::Invalid;
        if(actor->m_wLevel<definition->minLevel)return JDungeon::Level;
        if(!actor->IsValidBody()||actor->m_sPMarket.IsOpen()||actor->m_sTrade.Valid()||actor->m_sCONFTING.IsCONFRONTING()||GLServerBots::GetInstance().IsOffline(actor->m_dwGaeaID))return JDungeon::Busy;
        return JDungeon::Ok;
    }
}

GLDungeonField& GLDungeonField::Get(){static GLDungeonField field;return field;}
bool GLDungeonField::Owns(SNATIVEID map)const{return m_rooms.find(map.dwID)!=m_rooms.end();}
bool GLDungeonField::CanDelete(SNATIVEID map)const
{std::map<DWORD,Room>::const_iterator i=m_rooms.find(map.dwID);return i!=m_rooms.end()&&i->second.closing;}
bool GLDungeonField::IsMember(DWORD character,SNATIVEID map)const
{std::map<DWORD,Room>::const_iterator i=m_rooms.find(map.dwID);return i!=m_rooms.end()&&!i->second.closing&&Member(i->second.members,character)!=NULL;}
void GLDungeonField::Ack(const Room& room,DWORD operation,DWORD character,bool success,DWORD result)
{
    GLMSG::SNET_JDUNGEON_ACK reply;reply.operation=operation;reply.dungeon=room.dungeon;reply.success=success?1:0;
    reply.result=result;reply.character=character;reply.epoch=room.epoch;reply.room=room.token;reply.instanceMap=room.instance;
    GLGaeaServer::GetInstance().SENDTOAGENT(&reply);
    CDebugSet::ToFileWithTime("_jdungeon_field.txt","ACK op:%u dungeon:%u map:%u,%u nonce:%08lX char:%u success:%u result:%u",
        operation,room.dungeon,room.instance.wMainID,room.instance.wSubID,room.token.Data1,character,reply.success,result);
}
void GLDungeonField::EpochAck()
{
    GLMSG::SNET_JDUNGEON_ACK reply;reply.operation=JDungeon::EpochReady;reply.epoch=m_epoch;
    reply.success=1;reply.result=JDungeon::Ok;GLGaeaServer::GetInstance().SENDTOAGENT(&reply);
}
bool GLDungeonField::RequestResetQuota(DWORD character,DWORD dungeon)
{
    if(!character||dungeon>JDungeon::MaxDefinitions)return false;
    GLMSG::SNET_JDUNGEON_ACK req;
    req.operation=JDungeon::ResetQuota;
    req.dungeon=dungeon;
    req.character=character;
    req.epoch=m_epoch;
    req.success=1;
    req.result=JDungeon::Ok;
    GLGaeaServer::GetInstance().SENDTOAGENT(&req);
    CDebugSet::ToFileWithTime("_jdungeon_field.txt","RESET_QUOTA char:%u dungeon:%u",character,dungeon);
    return true;
}
void GLDungeonField::Report(const Room& room)
{
    GLMSG::SNET_JDUNGEON_STATUS status;status.epoch=room.epoch;status.room=room.token;status.dungeon=room.dungeon;
    status.instanceMap=room.instance;status.phase=room.phase;
    const JDungeon::Definition* definition=JDungeon::Config::Get().Find(room.dungeon);
    status.waves=definition?static_cast<DWORD>(definition->waves.size()):0;
    status.wave=(std::min)(room.wave+((definition&&definition->afterClear&&room.spawned)?1:0),status.waves);
    status.alive=CountAlive(room);status.remaining=Seconds(room.remaining);status.completed=room.completed?1:0;
    GLGaeaServer::GetInstance().SENDTOAGENT(&status);
}
DWORD GLDungeonField::CountAlive(const Room& room)const
{
    GLLandMan* land=GLGaeaServer::GetInstance().GetByMapID(room.instance);if(!land)return 0;
    DWORD alive=0;for(size_t i=0;i<room.crows.size();++i){GLCrow* crow=land->GetCrow(room.crows[i]);if(crow&&crow->GetNowHP())++alive;}return alive;
}
bool GLDungeonField::Prepare(const GLMSG::SNET_JDUNGEON_COMMAND& command)
{
    GLGaeaServer& server=GLGaeaServer::GetInstance();Room room;room.epoch=command.epoch;room.token=command.room;
    room.dungeon=command.dungeon;room.base=command.baseMap;room.instance=command.instanceMap;
    const JDungeon::Definition* definition=JDungeon::Config::Get().Find(command.dungeon);
    if(!definition||!JDungeon::Nonzero(command.room)||!NativeMap(command.baseMap)||!NativeMap(command.instanceMap)||
        command.instanceMap.wMainID!=command.baseMap.wMainID||command.instanceMap.wSubID==0||command.instanceMap==command.baseMap||
        command.baseMap!=definition->baseMap||command.memberCount<definition->minMembers||command.memberCount>definition->memberLimit||
        command.memberCount>JDungeon::MaxMembers||!command.leaderCharacter)
    {Ack(room,JDungeon::Prepared,0,false,JDungeon::Invalid);return false;}
    std::set<DWORD> users,characters;bool leader=false;
    for(DWORD i=0;i<command.memberCount;++i)
    {
        const JDungeon::Member& member=command.members[i];
        if(!member.user||member.user>INT_MAX||!member.character||member.character>INT_MAX||
            !users.insert(member.user).second||!characters.insert(member.character).second)
        {Ack(room,JDungeon::Prepared,0,false,JDungeon::Invalid);return false;}
        const DWORD eligible=Eligible(server.GetCharID(member.character),member.user,definition);
        if(eligible!=JDungeon::Ok){Ack(room,JDungeon::Prepared,member.character,false,eligible);return false;}
        GLChar* actor=server.GetCharID(member.character);SMAPNODE* source=server.FindMapNode(actor->m_sMapID);
        if(!source||source->dwFieldSID!=server.GetFieldSvrID()||(Owns(actor->m_sMapID)&&actor->m_sMapID!=room.instance)){Ack(room,JDungeon::Prepared,member.character,false,JDungeon::Map);return false;}
        leader=leader||member.character==command.leaderCharacter;room.members.push_back(member);room.ready[member.character]=false;
    }
    if(!leader){Ack(room,JDungeon::Prepared,0,false,JDungeon::Invalid);return false;}
    std::map<DWORD,Room>::iterator old=m_rooms.find(room.instance.dwID);
    if(old!=m_rooms.end())
    {
        const bool same=JDungeon::Same(old->second.token,command.room)&&JDungeon::Same(old->second.epoch,command.epoch)&&
            old->second.dungeon==command.dungeon&&!old->second.closing&&SameRoster(old->second.members,command)&&server.GetByMapID(room.instance)!=NULL;
        Ack(room,JDungeon::Prepared,0,same,same?JDungeon::Ok:JDungeon::Busy);return same;
    }
    if(m_rooms.size()>=NativeRoomLimit||server.GetByMapID(room.instance)||server.FindMapNode(room.instance))
    {Ack(room,JDungeon::Prepared,0,false,JDungeon::Busy);return false;}
    SMAPNODE* baseNode=server.FindMapNode(room.base);SMAPNODE* exitNode=server.FindMapNode(definition->exitMap);
    GLLandMan* base=server.GetByMapID(room.base);if(!base)base=server.GetInstantMapByMapID(room.base);
    GLLandMan* exitLand=server.GetByMapID(definition->exitMap);
    if(!baseNode||!exitNode||baseNode->dwFieldSID!=server.GetFieldSvrID()||exitNode->dwFieldSID!=server.GetFieldSvrID()||
        !base||!GatePosition(base,definition->entryGate,0,room.entryPosition)||!GatePosition(exitLand,definition->exitGate,0,room.exitPosition))
    {Ack(room,JDungeon::Prepared,0,false,JDungeon::Map);return false;}
    room.exitMap=definition->exitMap;room.exitGate=definition->exitGate;room.createdAt=m_clock;room.lastHeartbeat=m_clock;
    m_rooms.insert(std::make_pair(room.instance.dwID,room));
    if(FAILED(server.CreateInstantMap(room.base,room.instance,0,PARTY_NULL)))
    {m_rooms.erase(room.instance.dwID);Ack(room,JDungeon::Prepared,0,false,JDungeon::Load);return false;}
    GLLandMan* land=server.GetByMapID(room.instance);
    if(!land){m_rooms[room.instance.dwID].closing=true;Ack(room,JDungeon::Prepared,0,false,JDungeon::Load);return false;}
    while(land->DropOutCrow()){}
    if(land->GetMobSchMan()){land->GetMobSchMan()->CleanUp();land->GetMobSchMan()->SetLandMan(land);}
    Ack(m_rooms[room.instance.dwID],JDungeon::Prepared,0,true,JDungeon::Ok);return true;
}
bool GLDungeonField::MoveMember(Room& room,DWORD character,bool exit)
{
    const JDungeon::Member* member=Member(room.members,character);if(!member)return false;
    GLGaeaServer& server=GLGaeaServer::GetInstance();GLChar* actor=server.GetCharID(character);
    if(!actor||actor->GetUserID()!=member->user||!actor->m_pLandMan||GLServerBots::IsSyntheticCharacterID(character))return false;
    const SNATIVEID target=exit?room.exitMap:room.instance;if(exit&&actor->m_sMapID!=room.instance)return true;
    if(!exit&&room.closing)return false;SMAPNODE* source=server.FindMapNode(actor->m_sMapID);
    if(!source||source->dwFieldSID!=server.GetFieldSvrID())return false;
    if(!exit&&actor->m_sMapID==room.instance&&room.ready[character])
    {
        std::map<DWORD,std::pair<DWORD,DWORD> >::const_iterator previous=room.pendingReady.find(character);
        if(previous!=room.pendingReady.end()&&previous->second.first==actor->m_dwClientID&&previous->second.second==actor->m_dwGaeaID)
        {Ack(room,JDungeon::Entered,character,true,JDungeon::Ok);return true;}
    }
    D3DXVECTOR3 position=room.exitPosition;const JDungeon::Definition* definition=JDungeon::Config::Get().Find(room.dungeon);
    if(!exit)
    {
        if(Eligible(actor,member->user,definition)!=JDungeon::Ok)return false;size_t index=0;while(index<room.members.size()&&room.members[index].character!=character)++index;
        if(!GatePosition(server.GetByMapID(room.instance),definition->entryGate,index,position))return false;
    }
    if(actor->m_sMapID!=target&&!server.TyrannyMoveMap(character,target,position,TRUE,FALSE,NATIVEID_NULL(),!exit))return false;
    if(actor->m_sMapID!=target)return false;
    if(exit){room.ready[character]=false;room.pendingReady.erase(character);return true;}
    room.ready[character]=false;room.pendingReady[character]=std::make_pair(actor->m_dwClientID,actor->m_dwGaeaID);
    if(room.phase==JDungeon::Creating)room.phase=JDungeon::Entering;
    GLMSG::SNETREQ_CREATE_INSTANT_MAP_FB moved;moved.emFB=EMCHAR_CREATE_INSTANT_MAP_OK;
    moved.sBaseMapID=room.base;moved.sInstantMapID=room.instance;moved.vPos=actor->m_vPos;server.SENDTOAGENT(actor->m_dwClientID,&moved);
    CDebugSet::ToFileWithTime("_jdungeon_field.txt","ENTRY_SENT dungeon:%u map:%u,%u nonce:%08lX char:%u awaiting-client-ready:1",
        room.dungeon,room.instance.wMainID,room.instance.wSubID,room.token.Data1,character);return true;
}
bool GLDungeonField::SpawnWave(Room& room)
{
    const JDungeon::Definition* definition=JDungeon::Config::Get().Find(room.dungeon);
    GLLandMan* land=GLGaeaServer::GetInstance().GetByMapID(room.instance);
    if(!definition||!land||room.wave>=definition->waves.size())return false;
    const JDungeon::Wave& wave=definition->waves[room.wave];
    if(!_finite(wave.spread)||wave.spread<0||wave.spread>1000||wave.spawns.empty()||wave.spawns.size()>JDungeon::MaxSpawns)return false;
    struct Planned{SNATIVEID crow;D3DXVECTOR3 position;Planned(SNATIVEID id,const D3DXVECTOR3& p):crow(id),position(p){}};
    std::vector<Planned> plan;
    for(size_t i=0;i<wave.spawns.size();++i)
    {
        const JDungeon::Spawn& spawn=wave.spawns[i];
        if(!spawn.crow.IsValidNativeID()||!GLCrowDataMan::GetInstance().GetCrowData(spawn.crow)||!spawn.count||
            spawn.count>WaveCrowLimit||plan.size()+spawn.count>WaveCrowLimit||!Finite(spawn.offset))return false;
        for(DWORD n=0;n<spawn.count;++n)
        {
            D3DXVECTOR3 position;bool valid=false;
            for(int attempt=0;attempt<12&&!valid;++attempt)
            {
                D3DXVECTOR3 desired=room.entryPosition+spawn.offset;
                if(wave.spread>0){const float angle=(float(rand())/RAND_MAX)*D3DX_PI*2.f,radius=sqrtf(float(rand())/RAND_MAX)*wave.spread;desired.x+=cosf(angle)*radius;desired.z+=sinf(angle)*radius;}
                valid=Reachable(land,room.entryPosition,desired,position);
            }
            if(!valid)return false;plan.push_back(Planned(spawn.crow,position));
        }
    }
    const size_t begin=room.crows.size();
    for(size_t i=0;i<plan.size();++i)
    {
        const DWORD id=land->DropCrow(plan[i].crow,plan[i].position.x,plan[i].position.z);GLCrow* crow=id==UINT_MAX?NULL:land->GetCrow(id);
        if(!crow){for(size_t j=begin;j<room.crows.size();++j){land->DropOutCrow(room.crows[j]);room.crowWaves.erase(room.crows[j]);}room.crows.resize(begin);return false;}
        D3DXVECTOR3 position=plan[i].position;crow->SetPosition(position);room.crows.push_back(id);room.crowWaves[id]=room.wave;
    }
    room.spawned=true;room.waveElapsed=0;room.waveStarted[room.wave]=room.elapsed;
    CDebugSet::ToFileWithTime("_jdungeon_field.txt","WAVE dungeon:%u map:%u,%u nonce:%08lX wave:%u count:%u",
        room.dungeon,room.instance.wMainID,room.instance.wSubID,room.token.Data1,room.wave+1,(DWORD)plan.size());return room.crows.size()>begin;
}
void GLDungeonField::Finish(Room& room,bool completed,DWORD reason)
{
    if(room.phase==JDungeon::Reward||room.closing)return;const JDungeon::Definition* definition=JDungeon::Config::Get().Find(room.dungeon);
    room.phase=JDungeon::Reward;room.completed=completed;room.remaining=definition?definition->exitDelay:0;room.reportAt=m_clock;
    if(!completed){GLLandMan* land=GLGaeaServer::GetInstance().GetByMapID(room.instance);if(land)for(size_t i=0;i<room.crows.size();++i)land->DropOutCrow(room.crows[i]);room.crows.clear();}
    Report(room);CDebugSet::ToFileWithTime("_jdungeon_field.txt","FINISH dungeon:%u map:%u,%u nonce:%08lX completed:%u result:%u",
        room.dungeon,room.instance.wMainID,room.instance.wSubID,room.token.Data1,completed?1:0,reason);
}
void GLDungeonField::CloseRoom(Room& room,DWORD reason)
{
    if(!room.closing){room.closing=true;room.phase=JDungeon::Closed;room.remaining=0;Report(room);
        CDebugSet::ToFileWithTime("_jdungeon_field.txt","CLOSE dungeon:%u map:%u,%u nonce:%08lX result:%u",room.dungeon,room.instance.wMainID,room.instance.wSubID,room.token.Data1,reason);}
}
void GLDungeonField::Evacuate(Room& room)
{
    GLGaeaServer& server=GLGaeaServer::GetInstance();GLLandMan* land=server.GetByMapID(room.instance);if(!land)return;
    std::vector<DWORD> characters;for(GLCHARNODE* n=land->m_GlobPCList.m_pHead;n;n=n->pNext)if(n->Data)characters.push_back(n->Data->m_dwCharID);
    for(size_t i=0;i<characters.size();++i)
    {
        GLChar* actor=server.GetCharID(characters[i]);if(!actor||actor->m_sMapID!=room.instance)continue;
        bool moved=Member(room.members,characters[i])?MoveMember(room,characters[i],true):
            !!server.TyrannyMoveMap(characters[i],room.exitMap,room.exitPosition,TRUE,FALSE,NATIVEID_NULL());
        if(moved&&Member(room.members,characters[i]))Ack(room,JDungeon::Exited,characters[i],true,JDungeon::Ok);
        if(!moved&&room.dropping.insert(characters[i]).second)server.ReserveDropOutPC(actor->m_dwGaeaID);
    }
}
HRESULT GLDungeonField::MsgProcess(NET_MSG_GENERIC* message,DWORD client,DWORD gaea)
{
    if(!message)return E_INVALIDARG;
    if(message->nType==NET_MSG_GCTRL_JDUNGEON_READY)
    {
        if(message->dwSize!=sizeof(GLMSG::SNET_JDUNGEON_READY))return E_INVALIDARG;
        const GLMSG::SNET_JDUNGEON_READY& ready=*(GLMSG::SNET_JDUNGEON_READY*)message;GLChar* actor=GLGaeaServer::GetInstance().GetChar(gaea);
        std::map<DWORD,Room>::iterator found=m_rooms.find(ready.instanceMap.dwID);
        if(ready.version!=JDungeon::Version||!actor||actor->m_dwClientID!=client||found==m_rooms.end()||found->second.closing||
            actor->m_sMapID!=ready.instanceMap||!JDungeon::Same(found->second.token,ready.room))return E_ACCESSDENIED;
        Room& room=found->second;const JDungeon::Member* member=Member(room.members,actor->m_dwCharID);
        std::map<DWORD,std::pair<DWORD,DWORD> >::const_iterator pending=room.pendingReady.find(actor->m_dwCharID);
        if(!member||member->user!=actor->GetUserID()||pending==room.pendingReady.end()||pending->second.first!=client||pending->second.second!=gaea)return E_ACCESSDENIED;
        room.ready[actor->m_dwCharID]=true;Ack(room,JDungeon::Entered,actor->m_dwCharID,true,JDungeon::Ok);return S_OK;
    }
    if(message->nType!=NET_MSG_GCTRL_JDUNGEON_COMMAND||client!=0||gaea!=0||message->dwSize!=sizeof(GLMSG::SNET_JDUNGEON_COMMAND))return E_ACCESSDENIED;
    const GLMSG::SNET_JDUNGEON_COMMAND& command=*(GLMSG::SNET_JDUNGEON_COMMAND*)message;
    if(command.version!=JDungeon::Version||!JDungeon::Nonzero(command.epoch))return E_INVALIDARG;
    JDungeon::Config& config=JDungeon::Config::Get();if(!config.Load()||command.fingerprint!=config.Fingerprint())return E_FAIL;
    if(command.operation==JDungeon::Heartbeat)
    {
        if(JDungeon::Nonzero(command.room)||command.memberCount)return E_INVALIDARG;
        if(!JDungeon::Nonzero(m_epoch)&&m_rooms.empty())m_epoch=command.epoch;
        if(!JDungeon::Same(command.epoch,m_epoch))
        {
            if(JDungeon::Nonzero(m_pendingEpoch)&&!JDungeon::Same(m_pendingEpoch,command.epoch))return E_ACCESSDENIED;
            m_pendingEpoch=command.epoch;for(std::map<DWORD,Room>::iterator i=m_rooms.begin();i!=m_rooms.end();++i)CloseRoom(i->second,JDungeon::Denied);
            if(m_rooms.empty()){m_epoch=m_pendingEpoch;memset(&m_pendingEpoch,0,sizeof(m_pendingEpoch));EpochAck();}
        }
        else if(!JDungeon::Nonzero(m_pendingEpoch))
        {for(std::map<DWORD,Room>::iterator i=m_rooms.begin();i!=m_rooms.end();++i)i->second.lastHeartbeat=m_clock;EpochAck();}
        return S_OK;
    }
    if(!JDungeon::Same(command.epoch,m_epoch)||JDungeon::Nonzero(m_pendingEpoch)||!JDungeon::Nonzero(command.room))return E_ACCESSDENIED;
    if(command.operation==JDungeon::Prepare)return Prepare(command)?S_OK:E_FAIL;
    std::map<DWORD,Room>::iterator found=m_rooms.find(command.instanceMap.dwID);
    if(found==m_rooms.end())
    {
        if(command.operation==JDungeon::Close&&NativeMap(command.instanceMap)&&command.instanceMap.wSubID!=0)
        {Room absent;absent.epoch=command.epoch;absent.token=command.room;absent.dungeon=command.dungeon;absent.instance=command.instanceMap;
            const bool gone=GLGaeaServer::GetInstance().GetByMapID(command.instanceMap)==NULL;Ack(absent,JDungeon::Deleted,0,gone,gone?JDungeon::Ok:JDungeon::Denied);return gone?S_OK:E_FAIL;}
        return E_FAIL;
    }
    Room& room=found->second;
    if(!JDungeon::Same(room.token,command.room)||room.dungeon!=command.dungeon||room.base!=command.baseMap)
    {if(command.operation==JDungeon::Close){Room rejected;rejected.epoch=command.epoch;rejected.token=command.room;rejected.dungeon=command.dungeon;rejected.instance=command.instanceMap;Ack(rejected,JDungeon::Deleted,0,false,JDungeon::Denied);}return E_ACCESSDENIED;}
    switch(command.operation)
    {
    case JDungeon::Move:
        if(room.closing)return E_FAIL;if(!MoveMember(room,command.leaderCharacter,false)){Ack(room,JDungeon::Entered,command.leaderCharacter,false,JDungeon::Map);return E_FAIL;}return S_OK;
    case JDungeon::Start:
        {
            if(room.closing)return E_FAIL;if(room.phase==JDungeon::Running){Ack(room,JDungeon::Started,0,true,JDungeon::Ok);return S_OK;}
            const JDungeon::Definition* definition=config.Find(room.dungeon);
            for(size_t i=0;i<room.members.size();++i)
            {
                GLChar* actor=GLGaeaServer::GetInstance().GetCharID(room.members[i].character);
                const DWORD eligible=Eligible(actor,room.members[i].user,definition);
                if(eligible!=JDungeon::Ok){Ack(room,JDungeon::Started,room.members[i].character,false,eligible);return E_FAIL;}
                if(!room.ready[room.members[i].character]||!actor||actor->GetUserID()!=room.members[i].user||actor->m_sMapID!=room.instance)
                {Ack(room,JDungeon::Started,0,false,JDungeon::Busy);return E_FAIL;}
            }
            if(room.phase!=JDungeon::Entering||!definition){Ack(room,JDungeon::Started,0,false,JDungeon::Invalid);return E_FAIL;}
            room.phase=JDungeon::Running;room.elapsed=room.waveElapsed=0;room.wave=0;room.spawned=room.completed=false;
            room.nextWaveAt=definition->waves.empty()?0:definition->waves[0].delay;room.remaining=definition->duration;Ack(room,JDungeon::Started,0,true,JDungeon::Ok);Report(room);return S_OK;
        }
    case JDungeon::Exit:
        {const bool moved=MoveMember(room,command.leaderCharacter,true);Ack(room,JDungeon::Exited,command.leaderCharacter,moved,moved?JDungeon::Ok:JDungeon::Map);return moved?S_OK:E_FAIL;}
    case JDungeon::Close:CloseRoom(room,JDungeon::Ok);return S_OK;
    default:return E_INVALIDARG;
    }
}
void GLDungeonField::FrameMove(float elapsed)
{
    if(!_finite(elapsed)||elapsed<0)return;m_clock+=elapsed;GLGaeaServer& server=GLGaeaServer::GetInstance();
    for(std::map<DWORD,Room>::iterator i=m_rooms.begin();i!=m_rooms.end();)
    {
        Room& room=i->second;GLLandMan* land=server.GetByMapID(room.instance);
        if(!land){Ack(room,JDungeon::Deleted,0,true,JDungeon::Ok);std::map<DWORD,Room>::iterator dead=i++;m_rooms.erase(dead);continue;}
        if(m_clock-room.lastHeartbeat>HeartbeatTimeout)CloseRoom(room,JDungeon::Timeout);
        if((room.phase==JDungeon::Creating||room.phase==JDungeon::Entering)&&m_clock-room.createdAt>AdmissionTimeout)CloseRoom(room,JDungeon::Timeout);
        if(room.closing){Evacuate(room);++i;continue;}
        const JDungeon::Definition* definition=JDungeon::Config::Get().Find(room.dungeon);
        if(!definition){CloseRoom(room,JDungeon::Disabled);++i;continue;}
        if(room.phase==JDungeon::Running)
        {
            room.elapsed+=elapsed;room.waveElapsed+=elapsed;room.remaining=(std::max)(0.0,double(definition->duration)-room.elapsed);
            if(room.remaining<=0)Finish(room,false,JDungeon::Timeout);
            else if(room.wave>=definition->waves.size()&&definition->afterClear)Finish(room,true,JDungeon::Ok);
            else
            {
                // Retire dead identifiers before native slots can be recycled by a later wave.
                for(size_t c=0;c<room.crows.size();)
                {
                    GLCrow* crow=land->GetCrow(room.crows[c]);
                    if(!crow||!crow->GetNowHP()){room.crowWaves.erase(room.crows[c]);room.crows.erase(room.crows.begin()+c);}
                    else ++c;
                }
                bool timedOut=false;
                for(std::map<DWORD,DWORD>::const_iterator c=room.crowWaves.begin();c!=room.crowWaves.end();++c)
                {
                    const DWORD index=c->second;
                    if(index<definition->waves.size()&&definition->waves[index].timeLimit&&room.elapsed-room.waveStarted[index]>=definition->waves[index].timeLimit){timedOut=true;break;}
                }
                if(timedOut)Finish(room,false,JDungeon::Timeout);
                else if(definition->afterClear)
                {
                    const JDungeon::Wave& wave=definition->waves[room.wave];
                    if(!room.spawned){if(room.waveElapsed>=wave.delay&&!SpawnWave(room))Finish(room,false,JDungeon::Load);}
                    else if(room.crows.empty()){++room.wave;room.spawned=false;room.waveElapsed=0;if(room.wave>=definition->waves.size())Finish(room,true,JDungeon::Ok);}
                }
                else
                {
                    // roomTime uses delays between wave starts; earlier living waves may overlap.
                    if(room.wave<definition->waves.size()&&room.elapsed>=room.nextWaveAt)
                    {
                        if(!SpawnWave(room))Finish(room,false,JDungeon::Load);
                        else {++room.wave;if(room.wave<definition->waves.size())room.nextWaveAt=room.elapsed+definition->waves[room.wave].delay;}
                    }
                    if(room.phase==JDungeon::Running&&room.wave>=definition->waves.size()&&room.crows.empty())Finish(room,true,JDungeon::Ok);
                }
            }
        }
        else if(room.phase==JDungeon::Reward)room.remaining=(std::max)(0.0,room.remaining-elapsed);
        if(m_clock-room.reportAt>=1){room.reportAt=m_clock;Report(room);}++i;
    }
    if(JDungeon::Nonzero(m_pendingEpoch)&&m_rooms.empty()){m_epoch=m_pendingEpoch;memset(&m_pendingEpoch,0,sizeof(m_pendingEpoch));EpochAck();}
}
void GLDungeonField::BeforeDelete(SNATIVEID map)
{
    std::map<DWORD,Room>::iterator found=m_rooms.find(map.dwID);if(found!=m_rooms.end())CloseRoom(found->second,JDungeon::Ok);
    // ACK on a later frame only after the native GetByMapID is actually NULL.
}
void GLDungeonField::SanitizeSave(SCHARDATA2& data)const
{
    GLChar* actor=GLGaeaServer::GetInstance().GetCharID(data.m_dwCharID);
    if(!actor||actor->GetUserID()!=data.GetUserID())return;
    std::map<DWORD,Room>::const_iterator found=m_rooms.find(actor->m_sMapID.dwID);if(found==m_rooms.end())return;
    const Room& room=found->second;
    data.m_sStartMapID=room.exitMap;data.m_dwStartGate=room.exitGate;data.m_vStartPos=room.exitPosition;
    data.m_sSaveMapID=room.exitMap;data.m_vSavePos=room.exitPosition;data.m_sLastCallMapID=room.exitMap;data.m_vLastCallPos=room.exitPosition;
}
void GLDungeonField::Reset()
{m_rooms.clear();memset(&m_epoch,0,sizeof(m_epoch));memset(&m_pendingEpoch,0,sizeof(m_pendingEpoch));m_clock=0;}
