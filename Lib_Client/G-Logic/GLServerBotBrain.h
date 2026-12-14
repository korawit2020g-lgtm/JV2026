#pragma once

#include <cmath>
#include <cstdlib>
#include "./GLChar.h"
#include "./GLGaeaServer.h"
#include "./GLAutoPilotS.h"
#include "./GLServerBotConfig.h"

enum EBotBehavior
{
    BOT_BEHAVIOR_NONE = 0,
    BOT_BEHAVIOR_TOWN = 1,
    BOT_BEHAVIOR_LEVELING = 2,
    BOT_BEHAVIOR_PARTY = 3,
    BOT_BEHAVIOR_VENDOR = 4,
    BOT_BEHAVIOR_FOLLOW_GM = 5,
    BOT_BEHAVIOR_DUEL = 6,
    BOT_BEHAVIOR_WAR = 7,
    BOT_BEHAVIOR_GUILD = 8
};

struct SBotBrainState
{
    EBotBehavior behavior;
    SNATIVEID homeMap;
    D3DXVECTOR3 home;
    DWORD groupID;
    DWORD ownerGMGaeaID;
    WORD duelSide;
    float thinkTimer;
    float idleTimer;
    float deadTimer;
    bool wasDead;

    SBotBrainState()
        : behavior(BOT_BEHAVIOR_NONE), homeMap(NATIVEID_NULL()), home(0, 0, 0),
          groupID(0), ownerGMGaeaID(GAEAID_NULL), duelSide(0),
          thinkTimer(0.0f), idleTimer(2.0f), deadTimer(0.0f), wasDead(false) {}
};

namespace GLServerBotBrain
{
    inline const char* BehaviorName(EBotBehavior b)
    {
        switch (b)
        {
        case BOT_BEHAVIOR_TOWN:      return "town";
        case BOT_BEHAVIOR_LEVELING:  return "level";
        case BOT_BEHAVIOR_PARTY:     return "party";
        case BOT_BEHAVIOR_VENDOR:    return "vendor";
        case BOT_BEHAVIOR_FOLLOW_GM: return "follow";
        case BOT_BEHAVIOR_DUEL:      return "duel";
        case BOT_BEHAVIOR_WAR:       return "war";
        case BOT_BEHAVIOR_GUILD:     return "guild";
        default:                     return "custom";
        }
    }

    inline float RandUnit()
    {
        return static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
    }

    inline float RandRange(float lo, float hi)
    {
        if (hi <= lo) return lo;
        return lo + RandUnit() * (hi - lo);
    }

    inline D3DXVECTOR3 RandomOffsetPos(const D3DXVECTOR3& center, float minR, float maxR)
    {
        const float angle = RandRange(0.0f, 6.2831853f);
        const float r = RandRange(minR, maxR);
        return D3DXVECTOR3(center.x + cosf(angle) * r, center.y, center.z + sinf(angle) * r);
    }

    inline float DistSqXZ(const D3DXVECTOR3& a, const D3DXVECTOR3& b)
    {
        const float dx = a.x - b.x;
        const float dz = a.z - b.z;
        return dx * dx + dz * dz;
    }

    inline void MoveTo(GLChar* actor, const D3DXVECTOR3& target)
    {
        GLMSG::SNETPC_GOTO msg;
        msg.vCurPos = actor->GetPosition();
        msg.vTarPos = target;
        msg.dwActState = EM_ACT_RUN;
        actor->ServerBotAction(reinterpret_cast<NET_MSG_GENERIC*>(&msg));
    }

    inline void ApplyCombatMode(GLChar* actor, const SBotBrainState& brain)
    {
        if (!actor || !actor->m_pAutoPilot) return;
        const GLServerBotConfig& cfg = GLServerBotConfig::GetInstance();
        const bool combat = (brain.behavior == BOT_BEHAVIOR_LEVELING ||
                             brain.behavior == BOT_BEHAVIOR_PARTY ||
                             brain.behavior == BOT_BEHAVIOR_DUEL ||
                             brain.behavior == BOT_BEHAVIOR_WAR ||
                             brain.behavior == BOT_BEHAVIOR_GUILD);
        const bool pvp = (brain.behavior == BOT_BEHAVIOR_DUEL ||
                          brain.behavior == BOT_BEHAVIOR_WAR ||
                          brain.behavior == BOT_BEHAVIOR_GUILD);
        actor->m_pAutoPilot->SetServerControlled(combat, pvp, cfg.leashRadius);
        if (combat)
        {
            actor->m_pAutoPilot->m_vPos = brain.home;
            actor->m_pAutoPilot->m_config.followLeader = (brain.behavior == BOT_BEHAVIOR_PARTY) ? TRUE : FALSE;
        }
    }

    inline void Tick(GLChar* actor, SBotBrainState& brain, float elapsed)
    {
        if (!actor || !actor->m_pLandMan || brain.behavior == BOT_BEHAVIOR_NONE) return;
        const GLServerBotConfig& cfg = GLServerBotConfig::GetInstance();

        // 1. Handle death -> wait 3..5s -> revive at home full HP/MP/SP
        if (actor->IsSTATE(EM_ACT_DIE) || actor->IsDie())
        {
            if (!brain.wasDead)
            {
                brain.wasDead = true;
                brain.deadTimer = RandRange(cfg.reviveDelayMin, cfg.reviveDelayMax);
            }
            brain.deadTimer -= elapsed;
            if (brain.deadTimer <= 0.0f)
            {
                brain.wasDead = false;
                D3DXVECTOR3 spawnPos = brain.home;
                if (GLLandMan* homeLand = GLGaeaServer::GetInstance().GetByMapID(brain.homeMap))
                {
                    if (NavigationMesh* navi = homeLand->GetNavi())
                    {
                        D3DXVECTOR3 vColl(0, 0, 0);
                        DWORD dwCollID = 0;
                        BOOL bColl = FALSE;
                        navi->IsCollision(spawnPos + D3DXVECTOR3(0, 30.0f, 0), spawnPos - D3DXVECTOR3(0, 30.0f, 0), vColl, dwCollID, bColl);
                        if (bColl) spawnPos = vColl;
                    }
                }
                if (GLGaeaServer::GetInstance().RequestReBirth(actor->m_dwGaeaID, brain.homeMap, UINT_MAX, spawnPos))
                {
                    if (actor->m_pLandMan && (!actor->m_pQuadNode || !actor->m_pCellNode))
                        actor->m_pLandMan->RegistChar(actor);
                    actor->ReSetSTATE(EM_ACT_WAITING);
                    actor->SetSTATE(EM_GETVA_AFTER);
                    actor->ReSetSTATE(EM_ACT_DIE);
                    actor->m_fGenAge = 0.0f;
                    actor->INIT_RECOVER(100);
                    actor->ResetAction();
                    if (actor->m_pAutoPilot)
                    {
                        actor->m_pAutoPilot->m_sMap = actor->m_sMapID;
                        actor->m_pAutoPilot->m_vPos = spawnPos;
                    }
                    ApplyCombatMode(actor, brain);
                }
                brain.idleTimer = 1.5f;
            }
            return;
        }
        brain.wasDead = false;

        brain.thinkTimer += elapsed;
        if (brain.thinkTimer < 0.4f) return;
        const float dt = brain.thinkTimer;
        brain.thinkTimer = 0.0f;

        // 2. Behavior-specific logic
        if (brain.behavior == BOT_BEHAVIOR_TOWN)
        {
            brain.idleTimer -= dt;
            if (brain.idleTimer > 0.0f) return;

            if (actor->IsAction(GLAT_MOVE))
            {
                brain.idleTimer = 1.5f;
                return;
            }

            if ((rand() % 100) < 35)
            {
                GLMSG::SNETPC_REQ_GESTURE gesture;
                gesture.dwID = static_cast<DWORD>(rand() % 8);
                actor->ServerBotAction(reinterpret_cast<NET_MSG_GENERIC*>(&gesture));
                brain.idleTimer = RandRange(5.0f, 14.0f);
            }
            else
            {
                const D3DXVECTOR3 goal = RandomOffsetPos(brain.home, 5.0f, cfg.leashRadius * 0.85f);
                MoveTo(actor, goal);
                brain.idleTimer = RandRange(6.0f, 18.0f);
            }
            return;
        }

        if (brain.behavior == BOT_BEHAVIOR_FOLLOW_GM)
        {
            GLChar* gm = GLGaeaServer::GetInstance().GetChar(brain.ownerGMGaeaID);
            if (!gm || !gm->m_pLandMan || gm->IsDie()) return;

            if (gm->m_sMapID != actor->m_sMapID)
            {
                GLLandMan* destLand = GLGaeaServer::GetInstance().GetByMapID(gm->m_sMapID);
                if (destLand && !destLand->IsInstantMap())
                {
                    D3DXVECTOR3 nearGm = RandomOffsetPos(gm->GetPosition(), 4.0f, 12.0f);
                    if (NavigationMesh* navi = destLand->GetNavi())
                    {
                        D3DXVECTOR3 vColl(0, 0, 0);
                        DWORD dwCollID = 0;
                        BOOL bColl = FALSE;
                        navi->IsCollision(nearGm + D3DXVECTOR3(0, 30.0f, 0), nearGm - D3DXVECTOR3(0, 30.0f, 0), vColl, dwCollID, bColl);
                        if (bColl) nearGm = vColl;
                        else nearGm = gm->GetPosition();
                    }
                    if (GLGaeaServer::GetInstance().RequestReBirth(actor->m_dwGaeaID, gm->m_sMapID, UINT_MAX, nearGm))
                    {
                        if (actor->m_pLandMan && (!actor->m_pQuadNode || !actor->m_pCellNode))
                            actor->m_pLandMan->RegistChar(actor);
                        actor->ReSetSTATE(EM_ACT_WAITING);
                        actor->SetSTATE(EM_GETVA_AFTER);
                        brain.homeMap = gm->m_sMapID;
                        brain.home = nearGm;
                        if (actor->m_pAutoPilot)
                        {
                            actor->m_pAutoPilot->m_sMap = actor->m_sMapID;
                            actor->m_pAutoPilot->m_vPos = nearGm;
                        }
                    }
                }
                return;
            }

            const float d2 = DistSqXZ(actor->GetPosition(), gm->GetPosition());
            if (d2 > 144.0f) // > 12m
            {
                const D3DXVECTOR3 goal = RandomOffsetPos(gm->GetPosition(), 4.0f, 10.0f);
                MoveTo(actor, goal);
            }
            return;
        }

        if (brain.behavior == BOT_BEHAVIOR_LEVELING || brain.behavior == BOT_BEHAVIOR_PARTY)
        {
            const float maxLeash = cfg.leashRadius * 1.15f;
            if (DistSqXZ(actor->GetPosition(), brain.home) > maxLeash * maxLeash)
            {
                MoveTo(actor, brain.home);
                if (actor->m_pAutoPilot) actor->m_pAutoPilot->m_vPos = brain.home;
            }
            return;
        }
    }
}
