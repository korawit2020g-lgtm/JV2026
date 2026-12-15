#include "stdafx.h"
#include "./GLBotCombatDriver.h"
#include "./GLGaeaServer.h"
#include "./GLAutoPilotMsg.h"
#include "./GLAutoPilotClock.h"
#include "./GLSkill.h"
#include "./GLServerBots.h"
#include "./stl_Func.h"
#include <algorithm>
#include <cmath>
#include <map>

namespace
{
    struct DriverState
    {
        DWORD character;
        float accumulated;
        D3DXVECTOR3 lastGoal;
        D3DXVECTOR3 lastPos;
        DWORD trackedTarget;
        int stuckTicks;
        int detourSide;
        std::map<DWORD, ULONGLONG> blockedUntil;
        DriverState() : character(0), accumulated(0), lastGoal(0,0,0), lastPos(0,0,0), trackedTarget(0), stuckTicks(0), detourSide(1) {}
    };
    std::map<DWORD,DriverState> g_states;
    float Distance2(const D3DXVECTOR3& a, const D3DXVECTOR3& b)
    { D3DXVECTOR3 d=a-b; return D3DXVec3LengthSq(&d); }
    bool IsBlocked(DriverState& state, DWORD ctrlId, ULONGLONG now)
    {
        auto it = state.blockedUntil.find(ctrlId);
        if (it == state.blockedUntil.end()) return false;
        if (now >= it->second) { state.blockedUntil.erase(it); return false; }
        return true;
    }
    bool Move(GLChar* actor, DriverState& state, const D3DXVECTOR3& target, bool force = false)
    {
        if (!force && actor->IsAction(GLAT_MOVE) && Distance2(target,state.lastGoal)<16.0f) return true;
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

    bool MatchesMobFilter(GLCrow* crow, const std::vector<DWORD>* allowedMobIDs)
    {
        if (!allowedMobIDs || allowedMobIDs->empty()) return true;
        if (!crow) return false;
        const DWORD nid = crow->m_sNativeID.dwID;
        for (size_t i = 0; i < allowedMobIDs->size(); ++i)
            if ((*allowedMobIDs)[i] == nid) return true;
        return false;
    }

    bool TickInternal(GLChar* actor, const GLAutoPilotConfig& config,
        D3DXVECTOR3& anchor, bool pvp, float elapsed,
        const std::vector<DWORD>* allowedMobIDs, bool* outFoundTarget)
    {
        if (outFoundTarget) *outFoundTarget = false;
        const bool filtered = (allowedMobIDs && !allowedMobIDs->empty());
        const float effectiveRadius = filtered ? 100000.0f : config.huntRadius;
        if (!actor || !actor->m_pLandMan || !actor->IsValidBody() || actor->IsDie() ||
            actor->m_sPMarket.IsOpen() || !std::isfinite(elapsed) || elapsed<=0 ||
            (!filtered && (!std::isfinite(effectiveRadius) || effectiveRadius<=0 || effectiveRadius>10000.0f))) return false;
        DriverState& state=g_states[actor->m_dwGaeaID];
        if (state.character!=actor->m_dwCharID)
        { state=DriverState(); state.character=actor->m_dwCharID; state.lastGoal=actor->GetPosition(); }
        state.accumulated+=elapsed;
        const float tickInterval = filtered ? 0.15f : 0.35f;
        if (state.accumulated<tickInterval)
        {
            if (outFoundTarget && state.trackedTarget != 0) *outFoundTarget = true;
            return true;
        }
        state.accumulated=0;
        if (actor->IsAction(GLAT_SKILL) || actor->IsAction(GLAT_FALLING))
        {
            if (outFoundTarget) *outFoundTarget = true;
            return true;
        }
        if (!std::isfinite(anchor.x) || !std::isfinite(anchor.y) || !std::isfinite(anchor.z)) anchor=actor->GetPosition();
        if (!filtered && config.followLeader && actor->m_dwPartyID!=PARTY_NULL)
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
            if (Ready(actor,config.supportSkills[i],true) && Cast(actor,config.supportSkills[i],actor))
            { if (outFoundTarget) *outFoundTarget = true; return true; }

        const ULONGLONG nowMs = GLAutoBotClock::Milliseconds();
        const float radius2=effectiveRadius*effectiveRadius;
        GLACTOR* target=NULL;
        float best=filtered ? FLT_MAX : radius2;
        if (pvp && !filtered)
        {
            ARRAY_CHAR* candidates=actor->m_pLandMan->DetectPC(actor->GetPosition(),static_cast<int>(effectiveRadius),128);
            if (candidates) for (ARRAY_CHAR::const_iterator i=candidates->begin();i!=candidates->end();++i)
                if (TargetAllowed(actor,i->pChar,anchor,radius2,true) && !IsBlocked(state,i->pChar->GetCtrlID(),nowMs))
                { const float d=Distance2(actor->GetPosition(),i->pChar->GetPosition()); if (d<best) {best=d;target=i->pChar;} }
        }
        if (filtered)
        {
            // Full-map scan across ALL live mobs & bosses on the map (no radius cap, no 192-mob cap!)
            GLACTOR* fallbackBlocked = NULL;
            float bestBlocked = FLT_MAX;
            auto scanFullMap = [&](GLCROWLIST* pList)
            {
                if (!pList) return;
                for (GLCROWNODE* pNode = pList->m_pHead; pNode != NULL; pNode = pNode->pNext)
                {
                    PGLCROW pCrow = pNode->Data;
                    if (!pCrow || pCrow->GetCrow() != CROW_MOB) continue;
                    if (!pCrow->IsValidBody() || pCrow->IsDie() || pCrow->GetNowHP() == 0) continue;
                    if (pCrow->IsAction(GLAT_DIE) || pCrow->IsAction(GLAT_FALLING)) continue;
                    if (!MatchesMobFilter(pCrow, allowedMobIDs)) continue;
                    if (!actor->IsReActionable(pCrow, true)) continue;

                    const float d = Distance2(actor->GetPosition(), pCrow->GetPosition());
                    if (!IsBlocked(state, pCrow->GetCtrlID(), nowMs))
                    {
                        if (d < best) { best = d; target = pCrow; }
                    }
                    else if (d < bestBlocked)
                    {
                        bestBlocked = d;
                        fallbackBlocked = pCrow;
                    }
                }
            };
            scanFullMap(actor->m_pLandMan->GetGlobCrowList());
            scanFullMap(actor->m_pLandMan->GetGlobBossCrowList());
            if (!target && fallbackBlocked)
            {
                target = fallbackBlocked;
                best = bestBlocked;
            }
        }
        else if (!pvp || (!target && !GLServerBots::GetInstance().IsDuelBot(actor->m_dwGaeaID)))
        {
            ARRAY_CROW* candidates=actor->m_pLandMan->DetectCROW(actor->GetPosition(),static_cast<int>(effectiveRadius),192);
            if (candidates) for (ARRAY_CROW::const_iterator i=candidates->begin();i!=candidates->end();++i)
                if (TargetAllowed(actor,i->pCrow,anchor,radius2,false) &&
                    !IsBlocked(state,i->pCrow->GetCtrlID(),nowMs))
                { const float d=Distance2(actor->GetPosition(),i->pCrow->GetPosition()); if (d<best) {best=d;target=i->pCrow;} }
        }
        if (!target)
        {
            state.trackedTarget=0; state.stuckTicks=0;
            if (!filtered && Distance2(actor->GetPosition(),anchor)>25.0f) return Move(actor,state,anchor);
            return !filtered;
        }
        if (outFoundTarget) *outFoundTarget = true;

        SNATIVEID chosen=NATIVEID_NULL();
        for (unsigned i=0;i<GLAUTOBOT_SKILL_SLOTS;++i)
            if (Ready(actor,config.attackSkills[i],false)) { chosen=config.attackSkills[i]; break; }
        if (!chosen.IsValidNativeID() && (filtered || GLServerBots::IsSyntheticCharacterID(actor->m_dwCharID)))
            for (SCHARDATA2::SKILL_MAP_CITER i=actor->m_ExpSkills.begin();i!=actor->m_ExpSkills.end();++i)
                if (Ready(actor,i->second.sNativeID,false)) { chosen=i->second.sNativeID; break; }

        float range=static_cast<float>(actor->GETATTACKRANGE()+actor->GetBodyRadius()+target->GetBodyRadius()+2);
        if (chosen.IsValidNativeID())
        {
            PGLSKILL skill=GLSkillMan::GetInstance().GetData(chosen);
            SCHARSKILL* learned=actor->GETLEARNED_SKILL(chosen);
            WORD skillRange = actor->GETSKILLRANGE_TAR(*skill);
            if (skill->m_sBASIC.emIMPACT_TAR == TAR_SELF)
            {
                skillRange = actor->GETSKILLRANGE_APPLY(*skill, learned ? learned->wLevel : 0);
                if (skillRange == 0) skillRange = actor->GETATTACKRANGE();
            }
            range=static_cast<float>(skillRange+actor->GetBodyRadius()+target->GetBodyRadius());
            if (range > 12.0f) range -= 4.0f;
        }
        if (best>range*range)
        {
            const D3DXVECTOR3 curPos = actor->GetPosition();
            if (state.trackedTarget != target->GetCtrlID())
            {
                state.trackedTarget = target->GetCtrlID();
                state.lastPos = curPos;
                state.stuckTicks = 0;
            }
            else if (Distance2(curPos, state.lastPos) < 16.0f)
            {
                state.stuckTicks++;
                const int detourThreshold = filtered ? 2 : 3;
                const int blockThreshold = filtered ? 5 : 6;
                if (state.stuckTicks == detourThreshold)
                {
                    D3DXVECTOR3 dir = target->GetPosition() - curPos;
                    dir.y = 0.0f;
                    if (D3DXVec3LengthSq(&dir) > 1.0f)
                    {
                        D3DXVec3Normalize(&dir, &dir);
                        D3DXVECTOR3 perp(-dir.z * (float)state.detourSide, 0.0f, dir.x * (float)state.detourSide);
                        state.detourSide = -state.detourSide;
                        D3DXVECTOR3 detour = curPos + perp * 38.0f + dir * 12.0f;
                        detour.y = curPos.y;
                        return Move(actor, state, detour, true);
                    }
                }
                else if (state.stuckTicks >= blockThreshold)
                {
                    state.blockedUntil[target->GetCtrlID()] = nowMs + (filtered ? 4000 : 6000);
                    state.trackedTarget = 0;
                    state.stuckTicks = 0;
                    return true;
                }
            }
            else
            {
                state.lastPos = curPos;
                state.stuckTicks = 0;
            }
            return Move(actor,state,target->GetPosition());
        }
        state.stuckTicks = 0; state.lastPos = actor->GetPosition();
        if (chosen.IsValidNativeID() && Cast(actor,chosen,target)) return true;
        if (actor->IsAction(GLAT_ATTACK) && actor->GetTargetID().emCrow==target->GetCrow() &&
            actor->GetTargetID().dwID==target->GetCtrlID()) return true;
        GLMSG::SNETPC_ATTACK attack; attack.emTarCrow=target->GetCrow(); attack.dwTarID=target->GetCtrlID();
        return SUCCEEDED(actor->ServerBotAction(reinterpret_cast<NET_MSG_GENERIC*>(&attack)));
    }
}

void GLBotCombatDriver::Forget(DWORD gaea) { g_states.erase(gaea); }

bool GLBotCombatDriver::Tick(GLChar* actor, const GLAutoPilotConfig& config,
    D3DXVECTOR3& anchor, bool pvp, float elapsed)
{
    return TickInternal(actor, config, anchor, pvp, elapsed, NULL, NULL);
}

bool GLBotCombatDriver::TickWithTargetFilter(GLChar* actor, const GLAutoPilotConfig& config,
    D3DXVECTOR3& anchor, float elapsed, const std::vector<DWORD>& allowedMobIDs)
{
    bool found = false;
    TickInternal(actor, config, anchor, false, elapsed, &allowedMobIDs, &found);
    return found;
}
