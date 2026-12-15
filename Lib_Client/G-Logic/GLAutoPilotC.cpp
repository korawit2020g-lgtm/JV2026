#include "stdafx.h"
#include "../../Lib_Engine/Core/NSRParam.h"
#include "../../Lib_ClientUI/Interface/InnerInterface.h"
#include "../../Lib_ClientUI/Interface/UITextControl.h"
#include "../../Lib_ClientUI/Interface/GameTextControl.h"
#include "./GLCharacter.h"
#include "./DxGlobalStage.h"
#include "./GLAutoPilotClock.h"
#include "./GLAutoPilotSafety.h"
#include "./GLAutoBotMarker.h"
#include "./GLGaeaClient.h"
#include "./GLLandManClient.h"
#include "./GLAutoPilotC.h"
#include "./GLPartyClient.h"
#include "./GLSkill.h"
#include "./GLItemMan.h"
#include <float.h>
#include <vector>
namespace {
bool EffectActive(GLCharacter* actor,SNATIVEID id) {
 PGLSKILL skill=GLSkillMan::GetInstance().GetData(id);
 SNATIVEID sub=skill?skill->m_sEXT_DATA.idMultiTargetSkill:NATIVEID_NULL();
 for(int i=0;i<SKILLFACT_SIZE;++i){SNATIVEID active=actor->m_sSKILLFACT[i].sNATIVEID;if(active.IsValidNativeID()&&(active==id||(sub.IsValidNativeID()&&active==sub)))return true;}
 for(int i=0;i<FITEMFACT_SIZE;++i){SNATIVEID active=actor->GetCharData().m_sFITEMFACT[i].sNATIVEID;if(active.IsValidNativeID()&&(active==id||(sub.IsValidNativeID()&&active==sub)))return true;}
 return false;
}
bool SkillFits(PGLSKILL skill,bool support) {
 if(!skill)return false;
 return support?(skill->m_sBASIC.emROLE!=SKILL::EMROLE_PASSIVE&&skill->m_sBASIC.emIMPACT_SIDE==SIDE_OUR&&skill->m_sBASIC.emIMPACT_TAR==TAR_SELF):
 (skill->m_sBASIC.emROLE!=SKILL::EMROLE_PASSIVE&&skill->m_sBASIC.emIMPACT_SIDE==SIDE_ENEMY);
}
}
GLAutoPilotC::GLAutoPilotC(GLCharacter* actor)
 : GLAutoPilot(),m_pChar(actor),m_bValidTarget(FALSE),m_remaining(8*3600),m_result(GLAUTOBOT_OK),m_stateTick(0),m_supportTimer(0),m_followTimer(0),m_following(false)
 , m_dwTrackedTargetID(EMTARGET_NULL), m_vLastCheckPos(0,0,0), m_fStuckCheckTimer(0), m_fStuckDuration(0), m_fLastTargetDist(FLT_MAX), m_nDetourSide(1), m_bDetourIssued(false), m_bDetourPending(false), m_vDetourPos(0,0,0)
{m_sTargetID.RESET();m_sSkillRun.ResetNativeID();}
GLAutoPilotC::~GLAutoPilotC(){}
void GLAutoPilotC::Reset(){
 m_sTargetID.RESET();m_bValidTarget=FALSE;m_sSkillRun.ResetNativeID();m_following=false;m_supportTimer=m_followTimer=0;
 m_blockedTargets.clear();m_dwTrackedTargetID=EMTARGET_NULL;m_fStuckCheckTimer=0;m_fStuckDuration=0;m_fLastTargetDist=FLT_MAX;m_bDetourIssued=false;m_bDetourPending=false;
 GLAutoPilot::Reset();
}
void GLAutoPilotC::BlockTarget(DWORD dwGaeaID, DWORD dwDurationMs) {
 if (dwGaeaID == EMTARGET_NULL) return;
 m_blockedTargets[dwGaeaID] = GLAutoBotClock::Milliseconds() + dwDurationMs;
}
bool GLAutoPilotC::IsTargetBlocked(DWORD dwGaeaID) const {
 auto it = m_blockedTargets.find(dwGaeaID);
 if (it == m_blockedTargets.end()) return false;
 return GLAutoBotClock::Milliseconds() < it->second;
}
void GLAutoPilotC::ClearBlockedTargets() { m_blockedTargets.clear(); }
void GLAutoPilotC::PruneBlockedTargets() {
 const ULONGLONG now = GLAutoBotClock::Milliseconds();
 for (auto it = m_blockedTargets.begin(); it != m_blockedTargets.end(); ) {
  if (now >= it->second) it = m_blockedTargets.erase(it);
  else ++it;
 }
}
bool GLAutoPilotC::ConsumeDetour(D3DXVECTOR3& outPos) {
 if (!m_bDetourPending) return false;
 m_bDetourPending = false;
 outPos = m_vDetourPos;
 return true;
}
void GLAutoPilotC::NotifyObstacleBlocked() {
 if (!m_pChar || !m_bValidTarget) return;
 // Accelerate stuck recovery when line-of-sight is blocked by a pillar/wall
 m_fStuckDuration += 0.35f;
}
DWORD GLAutoPilotC::RemainingSeconds()const {ULONGLONG seconds=m_bActive&&m_stateTick?(GLAutoBotClock::Milliseconds()-m_stateTick)/1000:0;return seconds>=m_remaining?0:m_remaining-static_cast<DWORD>(seconds);}
void GLAutoPilotC::Configure(BOOL enabled,const GLAutoPilotConfig& config) {
 if(!m_pChar)return;
 if(enabled&&(!RPARAM::bUseAutoPilot||!GLGaeaClient::GetInstance().GetActiveMap()||!GLGaeaClient::GetInstance().GetActiveMap()->isUseAutoPilot()))return;
 if(enabled&&(!GLAutoPilotFinite(config.huntRadius)||config.huntRadius<=0||config.huntRadius>RPARAM::fAutoPilotRangeMax))return;
 GLMSG::SNETPC_AUTOBOT_CONFIG request;request.active=enabled;request.config=config;NETSENDTOFIELD(&request);
}
void GLAutoPilotC::Set(BOOL enabled,float radius){GLAutoPilotConfig config=m_config;config.huntRadius=radius;Configure(enabled,config);}
void GLAutoPilotC::QueryState(){GLMSG::SNETPC_AUTOBOT_CONFIG request;request.active=-1;NETSENDTOFIELD(&request);}
SNATIVEID GLAutoPilotC::NextSkill(bool support,SNATIVEID current) {
 std::vector<SNATIVEID> choices;choices.push_back(NATIVEID_NULL());if(!m_pChar)return choices[0];
 const auto& skills=m_pChar->GetCharData().m_ExpSkills;
 for(auto i=skills.begin();i!=skills.end();++i)if(SkillFits(GLSkillMan::GetInstance().GetData(i->second.sNativeID),support))choices.push_back(i->second.sNativeID);
 for(size_t i=0;i<choices.size();++i)if(choices[i]==current)return choices[(i+1)%choices.size()];return choices[0];
}
void GLAutoPilotC::NextItemSlot(bool pet,GLAutoPilotConfig& config) {
 WORD& x=pet?config.petFoodX:config.buffCardX;WORD& y=pet?config.petFoodY:config.buffCardY;
 SNATIVEID& id=pet?config.petFoodID:config.buffCardID;LONGLONG& instance=pet?config.petFoodInstance:config.buffCardInstance;
 std::vector<SINVENITEM*> choices;choices.push_back(NULL);
 if(m_pChar){GLInventory::CELL_MAP* items=m_pChar->GetCharData().m_cInventory.GetItemList();for(GLInventory::CELL_MAP::iterator i=items->begin();i!=items->end();++i){
 SINVENITEM* item=i->second;SITEM* data=item?GLItemMan::GetInstance().GetItem(item->sItemCustom.sNativeID):NULL;
 if(data&&(pet?(data->sBasicOp.emItemType==ITEM_PET_FOOD&&data->sDrugOp.emDrug==ITEM_DRUG_HP&&data->sDrugOp.wCureVolume>0):((data->sBasicOp.emItemType==ITEM_FOOD||data->sBasicOp.emItemType==ITEM_BUFF_CARD)&&GLSkillMan::GetInstance().GetData(data->sSkillBookOp.sSkill_ID)!=NULL)))choices.push_back(item);
 }}
 size_t selected=0;for(size_t i=1;i<choices.size();++i)if(choices[i]->wPosX==x&&choices[i]->wPosY==y&&choices[i]->sItemCustom.sNativeID==id&&choices[i]->sItemCustom.lnGenNum==instance){selected=i;break;}
 SINVENITEM* next=choices[(selected+1)%choices.size()];if(next){x=next->wPosX;y=next->wPosY;id=next->sItemCustom.sNativeID;instance=next->sItemCustom.lnGenNum;}else{x=y=0xffff;id.ResetNativeID();instance=0;}
}
void GLAutoPilotC::TickTargetTracking(float elapsed, bool bQuestHunt) {
 if (!m_pChar) return;
 PruneBlockedTargets();
 if (!m_bValidTarget) return;

 GLCOPY* target = GLGaeaClient::GetInstance().GetCopyActor(m_sTargetID);
 D3DXVECTOR3 distance = target ? (target->GetPosition() - m_vPos) : D3DXVECTOR3(0, 0, 0);
 const bool outOfRange = !bQuestHunt && (D3DXVec3LengthSq(&distance) > m_fRange * m_fRange);
 if (!target || (target->GetCrow() != CROW_MOB && target->GetCrow() != CROW_SUMMON) ||
     target->IsACTION(GLAT_DIE) || target->IsACTION(GLAT_FALLING) || outOfRange) {
  m_sTargetID.RESET();
  m_bValidTarget = FALSE;
  m_dwTrackedTargetID = EMTARGET_NULL;
  m_fStuckDuration = 0.0f;
  m_fStuckCheckTimer = 0.0f;
  m_bDetourIssued = false;
  m_bDetourPending = false;
  return;
 }

 m_sTargetID.vPos = target->GetPosition(); // Aim and approach the moving target's current position.
 const D3DXVECTOR3 curPos = m_pChar->GetPosition();
 D3DXVECTOR3 toTarget = m_sTargetID.vPos - curPos;
 toTarget.y = 0.0f;
 const float curDist = D3DXVec3Length(&toTarget);

 if (m_dwTrackedTargetID != m_sTargetID.dwID) {
  m_dwTrackedTargetID = m_sTargetID.dwID;
  m_vLastCheckPos = curPos;
  m_fLastTargetDist = curDist;
  m_fStuckCheckTimer = 0.0f;
  m_fStuckDuration = 0.0f;
  m_bDetourIssued = false;
  m_bDetourPending = false;
 } else if (m_pChar->IsACTION(GLAT_ATTACK) || m_pChar->IsACTION(GLAT_SKILL)) {
  m_vLastCheckPos = curPos;
  m_fLastTargetDist = curDist;
  m_fStuckCheckTimer = 0.0f;
  m_fStuckDuration = 0.0f;
  m_bDetourIssued = false;
 } else {
  const float checkInterval = bQuestHunt ? 0.30f : 0.45f;
  const float detourAt = bQuestHunt ? 0.90f : 1.60f;
  const float blockAt = bQuestHunt ? 2.00f : 3.20f;
  const DWORD blockMs = bQuestHunt ? 4000 : 6000;

  m_fStuckCheckTimer += elapsed;
  if (m_fStuckCheckTimer >= checkInterval) {
   D3DXVECTOR3 moved = curPos - m_vLastCheckPos;
   moved.y = 0.0f;
   const float movedDist = D3DXVec3Length(&moved);
   const bool madeProgress = (movedDist >= 6.0f) || (curDist < m_fLastTargetDist - 3.0f);
   if (madeProgress) {
    m_fStuckDuration = 0.0f;
    m_bDetourIssued = false;
   } else {
    m_fStuckDuration += m_fStuckCheckTimer;
   }
   m_vLastCheckPos = curPos;
   m_fLastTargetDist = curDist;
   m_fStuckCheckTimer = 0.0f;

   if (m_fStuckDuration >= detourAt && !m_bDetourIssued) {
    // Try stepping around the obstacle laterally (90 deg left/right alternating)
    D3DXVECTOR3 dir = toTarget;
    if (D3DXVec3LengthSq(&dir) > 1.0f) {
     D3DXVec3Normalize(&dir, &dir);
     D3DXVECTOR3 perp(-dir.z * (float)m_nDetourSide, 0.0f, dir.x * (float)m_nDetourSide);
     m_nDetourSide = -m_nDetourSide;
     m_vDetourPos = curPos + perp * 42.0f + dir * 14.0f;
     m_vDetourPos.y = curPos.y;
     m_bDetourPending = true;
     m_bDetourIssued = true;
    }
   } else if (m_fStuckDuration >= blockAt) {
    // Target is unreachable behind wall/pillar; temporarily blacklist and switch monster
    BlockTarget(m_sTargetID.dwID, blockMs);
    m_sTargetID.RESET();
    m_bValidTarget = FALSE;
    m_dwTrackedTargetID = EMTARGET_NULL;
    m_fStuckDuration = 0.0f;
    m_bDetourIssued = false;
    m_bDetourPending = false;
   }
  }
 }
}

void GLAutoPilotC::FrameMove(float elapsed) {
 if(!m_pChar||!m_bActive)return;
 GLLandManClient* land=GLGaeaClient::GetInstance().GetActiveMap();
 if(!land||m_sMap!=land->GetMapID()||m_pChar->IsDie()||!RemainingSeconds()){Configure(FALSE,m_config);Reset();return;}
 m_following=false;m_followTimer+=elapsed;m_supportTimer+=elapsed;
 if(m_config.followLeader){GLPARTY_CLIENT* leader=GLPartyClient::GetInstance().GetMaster();if(leader&&leader->VALID()&&!leader->ISONESELF()&&leader->m_sMapID==m_sMap){
  GLCOPY* copy=GLGaeaClient::GetInstance().GetCopyActor(STARGETID(CROW_PC,leader->m_dwGaeaID));D3DXVECTOR3 pos=copy?copy->GetPosition():leader->m_vPos;
  m_vPos=pos;D3DXVECTOR3 distance=pos-m_pChar->GetPosition();
  if(D3DXVec3LengthSq(&distance)>100.0f*100.0f){m_following=true;m_bValidTarget=FALSE;m_sSkillRun.ResetNativeID();if(m_followTimer>=1.0f){m_followTimer=0;m_pChar->LargeMapMoveTo(&pos);}return;}
 }}
 if(m_config.autoReskill&&m_supportTimer>=1.0f&&!m_pChar->IsACTION(GLAT_SKILL)&&!m_pChar->IsACTION(GLAT_ATTACK)){
  m_supportTimer=0;
  for(int i=0;i<GLAUTOBOT_SKILL_SLOTS;++i){SNATIVEID id=m_config.supportSkills[i];PGLSKILL skill=GLSkillMan::GetInstance().GetData(id);
   if(skill&&id==m_pChar->m_sSKILLQUICK[i]&&skill->m_sBASIC.emROLE!=SKILL::EMROLE_PASSIVE&&!EffectActive(m_pChar,id)&&m_pChar->CHECHSKILL(id,1,false,m_pChar->GetCurRHand(),m_pChar->GetCurLHand())==EMSKILL_OK&&m_pChar->AutoBotSupportSkill(id)){m_sSkillRun.ResetNativeID();return;}
  }
 }
 TickTargetTracking(elapsed, false);
 m_sSkillRun.ResetNativeID();
 DxSkinChar* skin = m_pChar->GetSkinChar();
 for(int i=0;i<GLAUTOBOT_SKILL_SLOTS;++i){
  SNATIVEID id=m_config.attackSkills[i];
  PGLSKILL sk = GLSkillMan::GetInstance().GetData(id);
  if(sk&&id==m_pChar->m_sSKILLQUICK[i]&&SkillFits(sk,false)&&
     (!skin || skin->GETANI(sk->m_sEXT_DATA.emANIMTYPE, sk->m_sEXT_DATA.emANISTYPE) != NULL)&&
     m_pChar->CHECHSKILL(id,1,m_pChar->IsDefenseSkill(),m_pChar->GetCurRHand(),m_pChar->GetCurLHand())==EMSKILL_OK){
   m_sSkillRun=id;break;
  }
 }
}
void GLAutoPilotC::MsgProcess(NET_MSG_GENERIC* message) {
 if(!message)return;
 switch(message->nType){
 case NET_MSG_GCTRL_AUTOBOT_MARKER:
 if(message->dwSize==sizeof(GLMSG::SNETPC_AUTOBOT_MARKER)){const auto* mark=reinterpret_cast<const GLMSG::SNETPC_AUTOBOT_MARKER*>(message);if(mark->version==1&&(mark->active==FALSE||mark->active==TRUE)&&m_pChar&&GLGaeaClient::GetInstance().GetActiveMap()&&mark->map==GLGaeaClient::GetInstance().GetActiveMap()->GetMapID().dwID)GLAutoBotMarker::Observe(mark->actor,mark->character,mark->map,mark->active!=FALSE);}break;
 case NET_MSG_GCTRL_AUTOBOT_STATE:
 if(message->dwSize==sizeof(GLMSG::SNETPC_AUTOBOT_STATE)){GLMSG::SNETPC_AUTOBOT_STATE* state=reinterpret_cast<GLMSG::SNETPC_AUTOBOT_STATE*>(message);bool starting=!m_bActive&&state->active;m_result=state->result;m_config=state->config;m_fRange=m_config.huntRadius;m_remaining=state->remainingSeconds;m_stateTick=GLAutoBotClock::Milliseconds();if(!state->active)Reset();else{m_bActive=TRUE;if(starting){GLLandManClient* land=GLGaeaClient::GetInstance().GetActiveMap();if(land)m_sMap=land->GetMapID();if(m_pChar)m_vPos=m_pChar->GetPosition();}}
 if(state->result!=GLAUTOBOT_OK){const char* errors[]={"",ID2GAMEEXTEXT("TH_BOT_ERR_INVALID"),ID2GAMEEXTEXT("TH_BOT_ERR_MAP"),ID2GAMEEXTEXT("TH_BOT_ERR_LIMIT"),ID2GAMEEXTEXT("TH_BOT_ERR_STORAGE"),ID2GAMEEXTEXT("TH_BOT_ERR_BUSY"),ID2GAMEEXTEXT("TH_BOT_ERR_DISABLED")};if(state->result<sizeof(errors)/sizeof(errors[0]))CInnerInterface::GetInstance().PrintMsgText(NS_UITEXTCOLOR::DISABLE,errors[state->result]);}
 }break;
 case NET_MSG_GCTRL_REQ_AUTO_PILOT_SET_FB:MsgAutoPilotSetFb(message);break;
 case NET_MSG_GCTRL_REQ_AUTO_PILOT_RESET_FB:MsgAutoPilotResetFb(message);break;
 }
}
void GLAutoPilotC::MsgAutoPilotSetFb(NET_MSG_GENERIC* message){if(message&&message->dwSize==sizeof(GLMSG::SNETPC_REQ_AUTO_PILOT_SET_FB))QueryState();}
void GLAutoPilotC::MsgAutoPilotResetFb(NET_MSG_GENERIC* message){if(message&&message->dwSize==sizeof(GLMSG::SNETPC_REQ_AUTO_PILOT_RESET_FB))Reset();}
