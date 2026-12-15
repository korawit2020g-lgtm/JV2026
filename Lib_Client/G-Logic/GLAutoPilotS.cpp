#include "stdafx.h"
#include "../../Lib_Engine/Core/NSRParam.h"
#include "../../Lib_Engine/Core/NSRPath.h"
#include "./GLChar.h"
#include "./GLGaeaServer.h"
#include "./GLAutoPilotS.h"
#include "./GLAutoQuestS.h"
#include "./GLAutoPilotSafety.h"
#include "./GLBotCombatDriver.h"
#include "./GLItemMan.h"
#include "./GLSkill.h"
#include "./GLPetField.h"
#include <float.h>
namespace {
SINVENITEM* ExactItem(GLChar* actor,WORD x,WORD y,SNATIVEID id,LONGLONG instance) {
 if(x==0xffff||y==0xffff||!id.IsValidNativeID())return NULL;
 SINVENITEM* item=actor->m_cInventory.FindPosItem(x,y);
 return item&&item->wPosX==x&&item->wPosY==y&&item->sItemCustom.sNativeID==id&&item->sItemCustom.lnGenNum==instance?item:NULL;
}
bool SkillGroupActive(GLChar* actor,SNATIVEID skill) {
 PGLSKILL data=GLSkillMan::GetInstance().GetData(skill);SNATIVEID sub=data?data->m_sEXT_DATA.idMultiTargetSkill:NATIVEID_NULL();
 for(int i=0;i<SKILLFACT_SIZE;++i)if(actor->m_sSKILLFACT[i].sNATIVEID.IsValidNativeID()&&actor->m_sSKILLFACT[i].fAGE>0&&(actor->m_sSKILLFACT[i].sNATIVEID==skill||(sub.IsValidNativeID()&&actor->m_sSKILLFACT[i].sNATIVEID==sub)))return true;
 for(int i=0;i<FITEMFACT_SIZE;++i)if(actor->m_sFITEMFACT[i].sNATIVEID.IsValidNativeID()&&actor->m_sFITEMFACT[i].fAGE>0&&(actor->m_sFITEMFACT[i].sNATIVEID==skill||(sub.IsValidNativeID()&&actor->m_sFITEMFACT[i].sNATIVEID==sub)))return true;
 return false;
}
int CollectBuffCardSkills(const SITEM* data,SNATIVEID outSkills[MAX_NPC_SELFBUFF]) {
 if(!data)return 0;
 if(data->sBasicOp.emItemType==ITEM_FOOD) {
  if(data->sSkillBookOp.sSkill_ID.IsValidNativeID()&&GLSkillMan::GetInstance().GetData(data->sSkillBookOp.sSkill_ID)) { outSkills[0]=data->sSkillBookOp.sSkill_ID; return 1; }
  return 0;
 }
 if(data->sBasicOp.emItemType!=ITEM_BUFF_CARD)return 0;
 if(data->sSkillBookOp.sSkill_ID.IsValidNativeID()) {
  if(GLSkillMan::GetInstance().GetData(data->sSkillBookOp.sSkill_ID)) { outSkills[0]=data->sSkillBookOp.sSkill_ID; return 1; }
  return 0;
 }
 int n=0;
 const WORD mode=data->sDrugOp.wCureVolume;
 if(mode==1) {
  if(GLCONST_CHAR::m_sSelfBuffBAOnly.sidSkill.IsValidNativeID()&&GLSkillMan::GetInstance().GetData(GLCONST_CHAR::m_sSelfBuffBAOnly.sidSkill))
   outSkills[n++]=GLCONST_CHAR::m_sSelfBuffBAOnly.sidSkill;
 } else if(mode==2) {
  for(int i=0;i<MAX_NPC_SELFBUFF-1;++i) {
   const SNATIVEID id=GLCONST_CHAR::m_sSelfBuffFullNoBA[i].sidSkill;
   if(id.IsValidNativeID()&&GLSkillMan::GetInstance().GetData(id)) outSkills[n++]=id;
  }
 } else {
  for(int i=0;i<MAX_NPC_SELFBUFF;++i) {
   const SNATIVEID id=GLCONST_CHAR::m_sSelfBuffFull[i].sidSkill;
   if(id.IsValidNativeID()&&GLSkillMan::GetInstance().GetData(id)) outSkills[n++]=id;
  }
 }
 return n;
}
}
GLAutoPilotS::GLAutoPilotS(GLChar* actor):GLAutoPilot(),m_pChar(actor),m_serverControlled(false),m_offlineHunt(false),m_pvp(false),m_lastTick(0),m_notifyMilliseconds(0),m_itemMilliseconds(0){}
GLAutoPilotS::~GLAutoPilotS(){m_quota.Close();}
void GLAutoPilotS::Reset(){
 const bool notify=m_bActive&&!m_serverControlled&&m_pChar&&m_pChar->m_pLandMan;
 m_quota.Close();m_offlineHunt=false;m_lastTick=0;m_notifyMilliseconds=0;m_itemMilliseconds=0;GLAutoPilot::Reset();
 if(notify){GLMSG::SNETPC_AUTOBOT_MARKER mark;mark.actor=m_pChar->m_dwGaeaID;mark.character=m_pChar->GetCharID();mark.map=m_pChar->m_sMapID.dwID;mark.active=FALSE;m_pChar->SendMsgViewAround(&mark.nmg);}
}
bool GLAutoPilotS::CanContinueOfflineHunt()const{
 const bool questRunning = m_pChar && m_pChar->m_pAutoQuest && m_pChar->m_pAutoQuest->IsActive();
 return (m_bActive || questRunning)&&!m_serverControlled&&m_quota.IsOpen()&&m_quota.RemainingSeconds()>0&&m_pChar&&m_pChar->m_pLandMan&&!m_pChar->IsSTATE(EM_ACT_DIE);
}
bool GLAutoPilotS::EnsureQuotaForOfflineAutoQuest() {
 if (!m_pChar || m_serverControlled || !m_pChar->m_pLandMan || m_pChar->IsSTATE(EM_ACT_DIE)) return false;
 if (!m_pChar->m_pAutoQuest || !m_pChar->m_pAutoQuest->IsActive()) return false;
 if (!m_quota.IsOpen()) {
  GLAutoBotQuota::Result result = GLAutoBotQuota::OpenForServerMode(m_quota, RPATH::getAppPath(), m_pChar->GetUserID(), GLGaeaServer::GetInstance().IsEmulatorMode());
  if (result != GLAutoBotQuota::Ready) { m_quota.Close(); return false; }
 }
 if (m_quota.RemainingSeconds() == 0) { m_quota.Close(); return false; }
 m_sMap = m_pChar->m_pLandMan->GetMapID();
 m_vPos = m_pChar->GetPosition();
 if (!m_bActive) m_lastTick = GLAutoBotClock::Milliseconds();
 m_bActive = TRUE;
 return true;
}
bool GLAutoPilotS::AddBonusTimeSeconds(DWORD seconds, DWORD& outRemainingSeconds) {
 outRemainingSeconds = 0;
 if (!m_pChar || m_serverControlled || !seconds) return false;
 const bool wasOpen = m_quota.IsOpen();
 if (!wasOpen) {
  GLAutoBotQuota::Result openRes = GLAutoBotQuota::OpenForServerMode(m_quota, RPATH::getAppPath(), m_pChar->GetUserID(), GLGaeaServer::GetInstance().IsEmulatorMode());
  if (openRes != GLAutoBotQuota::Ready && openRes != GLAutoBotQuota::Exhausted) { m_quota.Close(); return false; }
 }
 GLAutoBotQuota::Result addRes = m_quota.AddBonusSeconds(seconds);
 outRemainingSeconds = m_quota.RemainingSeconds();
 SendState(addRes == GLAutoBotQuota::Ready ? GLAUTOBOT_OK : GLAUTOBOT_STORAGE);
 if (!wasOpen && !m_bActive) m_quota.Close();
 return addRes == GLAutoBotQuota::Ready;
}
void GLAutoPilotS::SetOfflineHunt(bool value){m_offlineHunt=value&&CanContinueOfflineHunt();m_lastTick=GLAutoBotClock::Milliseconds();}
void GLAutoPilotS::StopForOfflineAFK(){if(m_pChar&&m_pChar->m_pAutoQuest)m_pChar->m_pAutoQuest->Stop();Reset();}
void GLAutoPilotS::SetServerControlled(bool enabled,bool pvp,float radius) {
 Reset();m_serverControlled=enabled;m_pvp=pvp;if(!enabled||!m_pChar||!m_pChar->m_pLandMan)return;
 m_config.huntRadius=GLAutoPilotFinite(radius)&&radius>0?radius:100.0f;m_fRange=m_config.huntRadius;
 m_sMap=m_pChar->m_pLandMan->GetMapID();m_vPos=m_pChar->GetPosition();m_bActive=TRUE;m_lastTick=GLAutoBotClock::Milliseconds();
}
bool GLAutoPilotS::ValidateConfig(const GLAutoPilotConfig& config)const {
 if(!m_pChar||config.version!=GLAUTOBOT_CONFIG_VERSION||!GLAutoPilotFinite(config.huntRadius)||config.huntRadius<=0||config.huntRadius>RPARAM::fAutoPilotRangeMax||(config.followLeader!=FALSE&&config.followLeader!=TRUE)||(config.autoReskill!=FALSE&&config.autoReskill!=TRUE))return false;
 for(int i=0;i<GLAUTOBOT_SKILL_SLOTS;++i) {
  if(config.attackSkills[i].IsValidNativeID()){PGLSKILL skill=GLSkillMan::GetInstance().GetData(config.attackSkills[i]);if(!skill||config.attackSkills[i]!=m_pChar->m_sSKILLQUICK[i]||!m_pChar->ISLEARNED_SKILL(config.attackSkills[i])||(skill->m_sBASIC.emROLE==SKILL::EMROLE_PASSIVE||skill->m_sBASIC.emIMPACT_SIDE!=SIDE_ENEMY))return false;}
  if(config.supportSkills[i].IsValidNativeID()){PGLSKILL skill=GLSkillMan::GetInstance().GetData(config.supportSkills[i]);if(!skill||config.supportSkills[i]!=m_pChar->m_sSKILLQUICK[i]||!m_pChar->ISLEARNED_SKILL(config.supportSkills[i])||(skill->m_sBASIC.emROLE!=SKILL::EMROLE_PASSIVE&&(skill->m_sBASIC.emIMPACT_SIDE!=SIDE_OUR||skill->m_sBASIC.emIMPACT_TAR!=TAR_SELF)))return false;}
 }
 if(config.petFoodX!=0xffff||config.petFoodY!=0xffff){SINVENITEM* item=ExactItem(m_pChar,config.petFoodX,config.petFoodY,config.petFoodID,config.petFoodInstance);SITEM* data=item?GLItemMan::GetInstance().GetItem(item->sItemCustom.sNativeID):NULL;if(!data||data->sBasicOp.emItemType!=ITEM_PET_FOOD||data->sDrugOp.emDrug!=ITEM_DRUG_HP||!data->sDrugOp.wCureVolume)return false;}
 if(config.buffCardX!=0xffff||config.buffCardY!=0xffff){SINVENITEM* item=ExactItem(m_pChar,config.buffCardX,config.buffCardY,config.buffCardID,config.buffCardInstance);SITEM* data=item?GLItemMan::GetInstance().GetItem(item->sItemCustom.sNativeID):NULL;SNATIVEID skills[MAX_NPC_SELFBUFF];if(!data||CollectBuffCardSkills(data,skills)<=0)return false;}
 return true;
}
void GLAutoPilotS::SendState(DWORD result) {
 if(!m_pChar||m_serverControlled)return;GLMSG::SNETPC_AUTOBOT_STATE state;state.result=result;state.active=m_bActive;state.config=m_config;state.remainingSeconds=m_quota.RemainingSeconds();state.bangkokDay=m_quota.Day();GLGaeaServer::GetInstance().SENDTOCLIENT(m_pChar->m_dwClientID,&state);
 if(m_bActive&&m_pChar->m_pLandMan){GLMSG::SNETPC_AUTOBOT_MARKER mark;mark.actor=m_pChar->m_dwGaeaID;mark.character=m_pChar->GetCharID();mark.map=m_pChar->m_sMapID.dwID;mark.active=TRUE;m_pChar->SendMsgViewAround(&mark.nmg);}
}
void GLAutoPilotS::MsgAutoBotConfig(NET_MSG_GENERIC* message) {
 if(!message||message->dwSize!=sizeof(GLMSG::SNETPC_AUTOBOT_CONFIG)||!m_pChar||m_serverControlled)return;
 GLMSG::SNETPC_AUTOBOT_CONFIG* request=reinterpret_cast<GLMSG::SNETPC_AUTOBOT_CONFIG*>(message);
 if(request->active==-1){DWORD error=GLAUTOBOT_OK;if(!m_bActive){GLAutoBotQuota::Result result=GLAutoBotQuota::OpenForServerMode(m_quota,RPATH::getAppPath(),m_pChar->GetUserID(),GLGaeaServer::GetInstance().IsEmulatorMode());if(result!=GLAutoBotQuota::Ready&&result!=GLAutoBotQuota::Exhausted)error=result==GLAutoBotQuota::Busy?GLAUTOBOT_ACCOUNT_BUSY:GLAUTOBOT_STORAGE;m_quota.Close();}SendState(error);return;}
 if(request->active!=FALSE&&request->active!=TRUE){SendState(GLAUTOBOT_INVALID);return;}
 if(!request->active){Reset();if(ValidateConfig(request->config))m_config=request->config;SendState();return;}
 if(!RPARAM::bUseAutoPilot){SendState(GLAUTOBOT_DISABLED);return;}
 if(!m_pChar->m_pLandMan||!m_pChar->m_pLandMan->isUseAutoPilot()||m_pChar->m_pLandMan->IsPeaceZone()||m_pChar->IsSTATE(EM_ACT_DIE)){SendState(GLAUTOBOT_NOT_MAP);return;}
 if(!ValidateConfig(request->config)){SendState(GLAUTOBOT_INVALID);return;}
 if(!m_quota.IsOpen()){GLAutoBotQuota::Result result=GLAutoBotQuota::OpenForServerMode(m_quota,RPATH::getAppPath(),m_pChar->GetUserID(),GLGaeaServer::GetInstance().IsEmulatorMode());if(result!=GLAutoBotQuota::Ready){m_quota.Close();SendState(result==GLAutoBotQuota::Exhausted?GLAUTOBOT_QUOTA:result==GLAutoBotQuota::Busy?GLAUTOBOT_ACCOUNT_BUSY:GLAUTOBOT_STORAGE);return;}}
 m_config=request->config;m_fRange=m_config.huntRadius;m_sMap=m_pChar->m_pLandMan->GetMapID();m_vPos=m_pChar->GetPosition();if(!m_bActive)m_lastTick=GLAutoBotClock::Milliseconds();m_bActive=TRUE;SendState();
}
void GLAutoPilotS::MsgProcess(NET_MSG_GENERIC* message) {
 if(!message)return;switch(message->nType){case NET_MSG_GCTRL_AUTOBOT_CONFIG:MsgAutoBotConfig(message);break;case NET_MSG_GCTRL_REQ_AUTO_PILOT_SET:MsgAutoPilotSet(message);break;case NET_MSG_GCTRL_REQ_AUTO_PILOT_RESET:MsgAutoPilotReset(message);break;}
}
void GLAutoPilotS::MsgAutoPilotSet(NET_MSG_GENERIC* message) {
 if(!message||message->dwSize!=sizeof(GLMSG::SNETPC_REQ_AUTO_PILOT_SET))return;
 GLMSG::SNETPC_REQ_AUTO_PILOT_SET* legacy=reinterpret_cast<GLMSG::SNETPC_REQ_AUTO_PILOT_SET*>(message);GLMSG::SNETPC_AUTOBOT_CONFIG request;request.active=legacy->bActive;request.config=m_config;request.config.huntRadius=legacy->fRange;MsgAutoBotConfig(&request.nmg);
}
void GLAutoPilotS::MsgAutoPilotReset(NET_MSG_GENERIC* message) {
 if(!message||message->dwSize!=sizeof(GLMSG::SNETPC_REQ_AUTO_PILOT_RESET)||m_serverControlled)return;Reset();GLMSG::SNETPC_REQ_AUTO_PILOT_RESET_FB response;response.bActive=FALSE;if(m_pChar)GLGaeaServer::GetInstance().SENDTOCLIENT(m_pChar->m_dwClientID,&response);SendState();
}
void GLAutoPilotS::UpdateItems() {
 SINVENITEM* food=ExactItem(m_pChar,m_config.petFoodX,m_config.petFoodY,m_config.petFoodID,m_config.petFoodInstance);GLPetField* pet=GLGaeaServer::GetInstance().GetPET(m_pChar->m_dwPetGUID);
 int maxFull=pet&&pet->m_emTYPE>=0&&pet->m_emTYPE<PET_TYPE_SIZE&&GLCONST_PET::pGLPET[pet->m_emTYPE]?GLCONST_PET::pGLPET[pet->m_emTYPE]->m_nFull:0;
 if(food&&pet&&pet->m_pOwner==m_pChar&&maxFull>0&&static_cast<LONGLONG>(pet->m_nFull)*100<=static_cast<LONGLONG>(maxFull)*5) {
  SITEM* item=GLItemMan::GetInstance().GetItem(food->sItemCustom.sNativeID);
  if(item&&item->sBasicOp.emItemType==ITEM_PET_FOOD&&item->sDrugOp.emDrug==ITEM_DRUG_HP&&item->sDrugOp.wCureVolume&&!m_pChar->CheckCoolTime(food->sItemCustom.sNativeID)&&m_pChar->DoDrugInvenItem(food->wPosX,food->wPosY)) {
   pet->IncreaseFull(item->sDrugOp.wCureVolume,item->sDrugOp.bRatio);if(pet->IsValid())pet->m_fTIMER=0;
   GLMSG::SNETPET_REQ_GIVEFOOD_FB response;response.emFB=EMPET_REQ_GIVEFOOD_FB_OK;response.dwPetID=pet->m_dwPetID;response.sNativeID=m_config.petFoodID;response.nFull=pet->m_nFull;GLGaeaServer::GetInstance().SENDTOCLIENT(m_pChar->m_dwClientID,&response);
  }
 }
 SINVENITEM* card=ExactItem(m_pChar,m_config.buffCardX,m_config.buffCardY,m_config.buffCardID,m_config.buffCardInstance);SITEM* item=card?GLItemMan::GetInstance().GetItem(card->sItemCustom.sNativeID):NULL;
 if(item&&!m_pChar->CheckCoolTime(card->sItemCustom.sNativeID)&&!(item->sBasicOp.emItemType==ITEM_BUFF_CARD&&m_pChar->m_bVehicle)){SNATIVEID skills[MAX_NPC_SELFBUFF];const int skillCount=CollectBuffCardSkills(item,skills);bool anyMissing=false;for(int i=0;i<skillCount;++i){if(!SkillGroupActive(m_pChar,skills[i])){anyMissing=true;break;}}if(skillCount>0&&anyMissing){GLMSG::SNET_INVEN_CONSUME_FOOD request;request.wPosX=card->wPosX;request.wPosY=card->wPosY;m_pChar->MsgReqConsumeFood(&request.nmg);}}
}
void GLAutoPilotS::FrameMove(float elapsed) {
 if(!m_bActive||!m_pChar)return;
 // A user may edit the F1-F4 quick tray after starting. Stop using any
 // selection whose originating slot no longer contains the chosen skill.
 if(!m_serverControlled) {
  bool changed=false;
  for(int i=0;i<GLAUTOBOT_SKILL_SLOTS;++i) {
   if(m_config.attackSkills[i].IsValidNativeID() && m_config.attackSkills[i]!=m_pChar->m_sSKILLQUICK[i]) { m_config.attackSkills[i].ResetNativeID(); changed=true; }
   if(m_config.supportSkills[i].IsValidNativeID() && m_config.supportSkills[i]!=m_pChar->m_sSKILLQUICK[i]) { m_config.supportSkills[i].ResetNativeID(); changed=true; }
  }
  if(changed) SendState();
 }
 const bool questRunning = (!m_serverControlled && m_pChar->m_pAutoQuest && m_pChar->m_pAutoQuest->IsActive());
 if (questRunning && m_pChar->m_pLandMan) { m_sMap = m_pChar->m_pLandMan->GetMapID(); }
 if(!m_pChar->m_pLandMan||m_pChar->IsSTATE(EM_ACT_DIE)||(!questRunning && m_sMap!=m_pChar->m_pLandMan->GetMapID())||(!m_serverControlled&&!questRunning&&!m_pChar->m_pLandMan->isUseAutoPilot())){Reset();SendState(GLAUTOBOT_NOT_MAP);return;}
 ULONGLONG now=GLAutoBotClock::Milliseconds();DWORD milliseconds=static_cast<DWORD>((std::min)(now-m_lastTick,ULONGLONG(5000)));m_lastTick=now;
 if(!m_serverControlled) {
  GLAutoBotQuota::Result result=m_quota.Spend(milliseconds);if(result!=GLAutoBotQuota::Ready){if(m_offlineHunt&&m_pChar->m_pAutoQuest)m_pChar->m_pAutoQuest->Stop();Reset();SendState(result==GLAutoBotQuota::Exhausted?GLAUTOBOT_QUOTA:GLAUTOBOT_STORAGE);return;}
  m_itemMilliseconds+=milliseconds;if(m_itemMilliseconds>=1000){m_itemMilliseconds=0;UpdateItems();}
  m_notifyMilliseconds+=milliseconds;if(m_notifyMilliseconds>=5000){m_notifyMilliseconds=0;SendState();}
 }
 if((m_serverControlled||m_offlineHunt) && !questRunning)GLBotCombatDriver::Tick(m_pChar,m_config,m_vPos,m_pvp,milliseconds/1000.0f);
}
