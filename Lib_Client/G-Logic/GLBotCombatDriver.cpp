#include "stdafx.h"
#include "./GLBotCombatDriver.h"
#include "./GLGaeaServer.h"
#include "./GLAutoPilotMsg.h"
#include "./GLSkill.h"
#include "./GLServerBots.h"
#include "./stl_Func.h"
#include <cmath>
#include <map>

namespace
{
    struct DriverState
    {
        DWORD character;
        float accumulated;
        D3DXVECTOR3 lastGoal;
        DriverState() : character(0), accumulated(0), lastGoal(0,0,0) {}
    };
    std::map<DWORD,DriverState> g_states;
    float Distance2(const D3DXVECTOR3& a, const D3DXVECTOR3& b)
    { D3DXVECTOR3 d=a-b; return D3DXVec3LengthSq(&d); }
    bool Move(GLChar* actor, DriverState& state, const D3DXVECTOR3& target)
    {
        if (actor->IsAction(GLAT_MOVE) && Distance2(target,state.lastGoal)<16.0f) return true;
        GLMSG::SNETPC_GOTO request;
        request.vCurPos=actor->GetPosition(); request.vTarPos=target; request.dwActState=EM_ACT_RUN;
        const HRESULT result=actor->ServerBotAction(reinterpret_cast<NET_MSG_GENERIC*>(&request));
        if (SUCCEEDED(result)) state.lastGoal=target;
        return SUCCEEDED(result);
    }
    bool Ready(GLChar* actor, SNATIVEID id, bool support)
    {
        PGLSKILL skill=GLSkillMan::GetInstance().GetData(id);
        SCHARSKILL* learned=actor->GETLEARNED_SKILL(id);
        if (!skill || !learned || learned->wLevel>=SKILL::MAX_SKILL_LEVEL ||
            learned->wLevel>=skill->m_sBASIC.dwMAXLEVEL || skill->m_sBASIC.emROLE==SKILL::EMROLE_PASSIVE) return false;
        if (support)
        {
            if (skill->m_sBASIC.emIMPACT_SIDE!=SIDE_OUR || skill->m_sBASIC.emIMPACT_TAR!=TAR_SELF ||
                actor->ISHAVE_BUFF(id)) return false;
            const SNATIVEID linked=skill->m_sEXT_DATA.idMultiTargetSkill;
            if (linked.IsValidNativeID() && actor->ISHAVE_BUFF(linked)) return false;
        }
        else if (skill->m_sBASIC.emIMPACT_SIDE!=SIDE_ENEMY) return false;
        const EMSKILLCHECK check=actor->CHECHSKILL(id,1,false,actor->GetCurRHand(),actor->GetCurLHand());
        return check==EMSKILL_OK || check==EMSKILL_NOTSP;
    }
    bool Cast(GLChar* actor, SNATIVEID id, GLACTOR* target)
    {
        PGLSKILL skill=GLSkillMan::GetInstance().GetData(id);
        if (!skill || !target || target->GetCtrlID()>0xffffu) return false;
        GLMSG::SNETPC_REQ_SKILL request;
        request.skill_id=id;
        request.fAttVelo=actor->GETATTVELO(); request.fAttVeloItem=actor->GETATT_ITEM();
        skill->BuildHash();
        StringCchCopy(request.szHash,SKILL_HASH_SIZE,skill->m_szHash);
        request.vTARGET_POS_MAIN=target->GetPosition();
        request.ADDTARGET_MAIN(target->GetCrow(),target->GetCtrlID());
        // Linked skills have a separate validated target vector in this engine.
        PGLSKILL linked=GLSkillMan::GetInstance().GetData(skill->m_sEXT_DATA.idMultiTargetSkill);
        if (linked)
        {
            GLACTOR* sub=linked->m_sBASIC.emIMPACT_SIDE==SIDE_OUR?static_cast<GLACTOR*>(actor):target;
            request.vTARGET_POS_SUB=sub->GetPosition(); request.ADDTARGET_SUB(sub->GetCrow(),sub->GetCtrlID());
        }
        return SUCCEEDED(actor->ServerBotAction(reinterpret_cast<NET_MSG_GENERIC*>(&request)));
    }
    bool TargetAllowed(GLChar* actor, GLACTOR* target, const D3DXVECTOR3& anchor, float radius2, bool pvp)
    {
        if (!target || target==actor || !target->IsValidBody() || !target->GetNowHP() ||
            Distance2(target->GetPosition(),anchor)>radius2) return false;
        if (pvp && target->GetCrow()!=CROW_PC) return false;
        if (!pvp && target->GetCrow()!=CROW_MOB) return false;
        if (pvp && GLServerBots::GetInstance().IsDuelBot(actor->m_dwGaeaID))
            return GLServerBots::IsSyntheticCharacterID(target->GetCharID()) && actor->IS_PLAYHOSTILE(target->GetCharID());
        return actor->IsReActionable(target,true);
    }
}

void GLBotCombatDriver::Forget(DWORD gaea) { g_states.erase(gaea); }
bool GLBotCombatDriver::Tick(GLChar* actor, const GLAutoPilotConfig& config,
    D3DXVECTOR3& anchor, bool pvp, float elapsed)
{
    if (!actor || !actor->m_pLandMan || !actor->IsValidBody() || actor->IsDie() ||
        actor->m_sPMarket.IsOpen() || !std::isfinite(elapsed) || elapsed<=0 ||
        !std::isfinite(config.huntRadius) || config.huntRadius<=0 || config.huntRadius>10000.0f) return false;
    DriverState& state=g_states[actor->m_dwGaeaID];
    if (state.character!=actor->m_dwCharID)
    { state=DriverState(); state.character=actor->m_dwCharID; state.lastGoal=actor->GetPosition(); }
    state.accumulated+=elapsed;
    if (state.accumulated<0.35f) return true;
    state.accumulated=0;
    if (actor->IsAction(GLAT_SKILL) || actor->IsAction(GLAT_FALLING)) return true;
    if (!std::isfinite(anchor.x) || !std::isfinite(anchor.y) || !std::isfinite(anchor.z)) anchor=actor->GetPosition();
    if (config.followLeader && actor->m_dwPartyID!=PARTY_NULL)
    {
        GLPARTY_FIELD* party=GLGaeaServer::GetInstance().GetParty(actor->m_dwPartyID);
        GLChar* leader=party?GLGaeaServer::GetInstance().GetChar(party->m_dwMASTER):NULL;
        if (leader && leader!=actor && leader->m_sMapID==actor->m_sMapID && !leader->IsDie())
        {
            anchor=leader->GetPosition();
            if (Distance2(actor->GetPosition(),anchor)>625.0f) return Move(actor,state,anchor);
        }
    }
    if (config.autoReskill) for (unsigned i=0;i<GLAUTOBOT_SKILL_SLOTS;++i)
        if (Ready(actor,config.supportSkills[i],true) && Cast(actor,config.supportSkills[i],actor)) return true;

    const float radius2=config.huntRadius*config.huntRadius;
    GLACTOR* target=NULL;
    float best=radius2;
    if (pvp)
    {
        ARRAY_CHAR* candidates=actor->m_pLandMan->DetectPC(actor->GetPosition(),static_cast<int>(config.huntRadius),128);
        if (candidates) for (ARRAY_CHAR::const_iterator i=candidates->begin();i!=candidates->end();++i)
            if (TargetAllowed(actor,i->pChar,anchor,radius2,true))
            { const float d=Distance2(actor->GetPosition(),i->pChar->GetPosition()); if (d<best) {best=d;target=i->pChar;} }
    }
    if (!pvp || (!target && !GLServerBots::GetInstance().IsDuelBot(actor->m_dwGaeaID)))
    {
        ARRAY_CROW* candidates=actor->m_pLandMan->DetectCROW(actor->GetPosition(),static_cast<int>(config.huntRadius),128);
        if (candidates) for (ARRAY_CROW::const_iterator i=candidates->begin();i!=candidates->end();++i)
            if (TargetAllowed(actor,i->pCrow,anchor,radius2,false))
            { const float d=Distance2(actor->GetPosition(),i->pCrow->GetPosition()); if (d<best) {best=d;target=i->pCrow;} }
    }
    if (!target)
    {
        if (Distance2(actor->GetPosition(),anchor)>25.0f) return Move(actor,state,anchor);
        return true;
    }
    SNATIVEID chosen=NATIVEID_NULL();
    for (unsigned i=0;i<GLAUTOBOT_SKILL_SLOTS;++i)
        if (Ready(actor,config.attackSkills[i],false)) { chosen=config.attackSkills[i]; break; }
    if (!chosen.IsValidNativeID() && GLServerBots::IsSyntheticCharacterID(actor->m_dwCharID))
        for (SCHARDATA2::SKILL_MAP_CITER i=actor->m_ExpSkills.begin();i!=actor->m_ExpSkills.end();++i)
            if (Ready(actor,i->second.sNativeID,false)) { chosen=i->second.sNativeID; break; }

    float range=static_cast<float>(actor->GETATTACKRANGE()+actor->GetBodyRadius()+target->GetBodyRadius()+2);
    if (chosen.IsValidNativeID())
    {
        PGLSKILL skill=GLSkillMan::GetInstance().GetData(chosen);
        range=static_cast<float>(actor->GETSKILLRANGE_TAR(*skill)+actor->GetBodyRadius()+target->GetBodyRadius());
    }
    if (best>range*range) return Move(actor,state,target->GetPosition());
    if (chosen.IsValidNativeID() && Cast(actor,chosen,target)) return true;
    if (actor->IsAction(GLAT_ATTACK) && actor->GetTargetID().emCrow==target->GetCrow() &&
        actor->GetTargetID().dwID==target->GetCtrlID()) return true;
    GLMSG::SNETPC_ATTACK attack; attack.emTarCrow=target->GetCrow(); attack.dwTarID=target->GetCtrlID();
    return SUCCEEDED(actor->ServerBotAction(reinterpret_cast<NET_MSG_GENERIC*>(&attack)));
}
