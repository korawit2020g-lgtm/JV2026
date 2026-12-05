#include "stdafx.h"
#include "GLDungeonClient.h"
#include "GLGaeaClient.h"
#include "GLCharacter.h"
#include "GLAutoPilotC.h"
#include "GLLandManClient.h"
#include "../DxGlobalStage.h"
#include <float.h>
#include <cmath>
#include <limits.h>

namespace
{
    bool DungeonMapValid(SNATIVEID map)
    {return map.wMainID<65535 && map.wSubID<65535;}
    bool DungeonDefinitionValid(const JDungeon::DefinitionView& definition)
    {
        return definition.id && definition.minLevel && definition.minLevel<65535 &&
            definition.memberLimit && definition.memberLimit<=JDungeon::MaxMembers &&
            definition.dailyLimit && definition.dailyLimit<=65535 &&
            definition.duration && definition.duration<=86400 &&
            definition.rewardPoints<=INT_MAX && definition.used<=INT_MAX &&
            definition.pendingRewards<=INT_MAX && definition.name[0] &&
            memchr(definition.name,0,sizeof(definition.name))!=NULL;
    }
    bool DungeonStateValid(const GLMSG::SNET_JDUNGEON_STATE& state)
    {
        if(state.version!=JDungeon::Version || state.count>JDungeon::MaxDefinitions ||
            state.phase>JDungeon::Closed || state.result>JDungeon::Denied ||
            state.waves>JDungeon::MaxWaves || state.wave>state.waves || state.remaining>86400) return false;
        bool found=state.dungeon==0;
        for(DWORD i=0;i<state.count;++i)
        {
            if(!DungeonDefinitionValid(state.definitions[i])) return false;
            for(DWORD j=0;j<i;++j) if(state.definitions[i].id==state.definitions[j].id) return false;
            if(state.definitions[i].id==state.dungeon) found=true;
        }
        if(!found) return false;
        if(state.phase>=JDungeon::Creating && state.phase<=JDungeon::Reward &&
            (!state.dungeon || !JDungeon::Nonzero(state.room))) return false;
        if(state.phase>=JDungeon::Entering && state.phase<=JDungeon::Reward &&
            !DungeonMapValid(state.instanceMap)) return false;
        return true;
    }
}

GLDungeonClient::GLDungeonClient(){Reset();}
GLDungeonClient& GLDungeonClient::Get(){static GLDungeonClient client;return client;}
void GLDungeonClient::ClearReady()
{
    memset(&m_readyRoom,0,sizeof(m_readyRoom));m_readyMap=SNATIVEID(false);
    m_retry=0;m_readySent=false;
}
void GLDungeonClient::Reset()
{
    m_state=GLMSG::SNET_JDUNGEON_STATE();m_request=m_entryRequest=0;
    m_remaining=m_requestAge=m_botPause=0;
    m_haveState=m_waiting=m_badProtocol=m_timedOut=false;
    m_entryPending=m_entryAcknowledged=false;ClearReady();
}
void GLDungeonClient::PauseAutoBot()
{
    GLCharacter* character=GLGaeaClient::GetInstance().GetCharacter();
    GLAutoPilotC* pilot=character?character->m_pAutoPilot:NULL;
    if(pilot && pilot->m_bActive && m_botPause<=0)
    {
        pilot->Configure(FALSE,pilot->m_config);
        pilot->Reset();m_botPause=2;
    }
}
void GLDungeonClient::Send(DWORD dungeon,DWORD action)
{
    if(action>JDungeon::Claim || (action!=JDungeon::Info && !dungeon)) return;
    if(m_waiting && action!=JDungeon::Info) return;
    GLMSG::SNET_JDUNGEON_REQUEST request;
    if(++m_request==0) ++m_request;
    request.request=m_request;request.action=action;request.dungeon=dungeon;
    m_waiting=true;m_timedOut=false;m_requestAge=0;
    if(action==JDungeon::Enter || action==JDungeon::Rejoin)
    {
        m_entryRequest=m_request;m_entryPending=true;m_entryAcknowledged=false;
        ClearReady();PauseAutoBot();
    }
    NETSEND(&request);
}
void GLDungeonClient::MsgProcess(NET_MSG_GENERIC* message)
{
    if(!message || message->nType!=NET_MSG_GCTRL_JDUNGEON_STATE) return;
    if(message->dwSize!=sizeof(GLMSG::SNET_JDUNGEON_STATE)) {m_badProtocol=true;return;}
    GLMSG::SNET_JDUNGEON_STATE next;
    memcpy(&next,message,sizeof(next));
    if(!DungeonStateValid(next)) {m_badProtocol=true;return;}
    // request=0 is an authoritative room push; nonzero replies must match
    // the latest local request. Ignore delayed responses from an older click.
    if(next.request && next.request!=m_request) return;
    const bool newRoom=!JDungeon::Same(next.room,m_state.room) || !(next.instanceMap==m_state.instanceMap);
    if(newRoom) ClearReady();
    if(m_entryPending && (next.request==m_entryRequest || next.phase==JDungeon::Entering))
        m_entryAcknowledged=true;
    if(next.phase==JDungeon::Entering) {m_entryPending=true;m_entryAcknowledged=true;}
    if(next.phase==JDungeon::Running && m_entryAcknowledged && m_readySent &&
        JDungeon::Same(m_readyRoom,next.room)) m_entryPending=false;
    if(next.phase==JDungeon::None || next.phase==JDungeon::Closed || next.phase==JDungeon::Reward)
    {m_entryPending=false;m_entryAcknowledged=false;ClearReady();}
    m_state=next;m_remaining=static_cast<double>(next.remaining);
    m_haveState=true;m_badProtocol=false;m_timedOut=false;
    if(!next.request || next.request==m_request) {m_waiting=false;m_requestAge=0;}
    if(next.phase==JDungeon::Reserving || next.phase==JDungeon::Creating || next.phase==JDungeon::Entering)
        PauseAutoBot();
}
DWORD GLDungeonClient::RemainingSeconds() const
{
    if(!_finite(m_remaining) || m_remaining<=0) return 0;
    return static_cast<DWORD>(ceil(m_remaining<86400?m_remaining:86400));
}
void GLDungeonClient::FrameMove(float elapsed)
{
    if(!_finite(elapsed) || elapsed<0 || elapsed>86400) return;
    const double step=static_cast<double>(elapsed);
    if(m_remaining>0) m_remaining=m_remaining>step?m_remaining-step:0;
    if(m_botPause>0) m_botPause=m_botPause>step?m_botPause-step:0;
    if(m_waiting)
    {
        m_requestAge+=step;
        if(m_requestAge>=30) {m_waiting=false;m_timedOut=true;}
    }
    if(!m_haveState || m_badProtocol) return;
    const DWORD phase=m_state.phase;
    if(phase==JDungeon::Reserving || phase==JDungeon::Creating || phase==JDungeon::Entering) PauseAutoBot();
    const bool waitingEntry=phase==JDungeon::Entering ||
        (m_entryPending && (phase==JDungeon::Creating || phase==JDungeon::Running));
    if(!waitingEntry || !JDungeon::Nonzero(m_state.room) || !DungeonMapValid(m_state.instanceMap)) return;
    // This method is called only from the loaded DxGameStage world tick.
    // Never confirm from a GUI update, a map-load callback or a guessed map.
    if(DxGlobalStage::GetInstance().GetActiveStage()!=DxGlobalStage::GetInstance().GetGameStage()) return;
    PLANDMANCLIENT map=GLGaeaClient::GetInstance().GetActiveMap();
    if(!map || !(map->GetMapID()==m_state.instanceMap)) return;
    if(!JDungeon::Same(m_readyRoom,m_state.room) || !(m_readyMap==m_state.instanceMap))
    {ClearReady();m_readyRoom=m_state.room;m_readyMap=m_state.instanceMap;}
    m_retry-=step;
    if(m_retry>0) return;
    GLMSG::SNET_JDUNGEON_READY ready;ready.room=m_state.room;ready.instanceMap=m_state.instanceMap;
    NETSENDTOFIELD(&ready);m_readySent=true;m_retry=2;
}
