#include "stdafx.h"
#include "./GLAutoQuestIndex.h"
#include "./GLChar.h"
#include "./GLGaeaServer.h"
#include "./GLLandMan.h"
#include "./GLMobSchedule.h"
#include "./GLCrowData.h"
#include "./GLQuest.h"
#include "./GLDungeonField.h"
#include "./GLLevelRequire.h"
#include "../NpcTalk/NpcTalk.h"
#include "../../Lib_Engine/DxOctree/DxLandGateMan.h"
#include <cmath>
#include <float.h>
#include <queue>
#include <set>

GLAutoQuestIndex::GLAutoQuestIndex()
    : m_built(false)
{
}

GLAutoQuestIndex& GLAutoQuestIndex::GetInstance()
{
    static GLAutoQuestIndex s_instance;
    return s_instance;
}

void GLAutoQuestIndex::Reset()
{
    m_built = false;
    m_crowSpawns.clear();
    m_questGivers.clear();
    m_gateGraph.clear();
}

bool GLAutoQuestIndex::IsNormalPlayableMap(GLLandMan* pLand)
{
    if (!pLand) return false;
    if (pLand->IsInstantMap()) return false;
    if (GLDungeonField::Get().Owns(pLand->GetMapID())) return false;
    if (pLand->m_bGuidBattleMap || pLand->m_bGuidBattleMapHall) return false;
    if (pLand->m_bClubDeathMatchMap || pLand->m_bClubDeathMatchMapHall) return false;
    if (pLand->m_bPVPTyrannyMap) return false;
    if (pLand->m_bPVPSchoolWarsMap) return false;
    if (pLand->m_bPVPCaptureTheFlagMap) return false;
    if (pLand->m_bPVPWoeMap) return false;
    if (pLand->m_bPVPClubDeathMatchBattleMap || pLand->m_bPVPClubDeathMatchLobbyMap) return false;
    if (pLand->m_bPVPPBGBattleMap || pLand->m_bPVPPBGLobbyMap) return false;
    return true;
}

bool GLAutoQuestIndex::IsQuestSupported(GLQUEST* pQuest)
{
    if (!pQuest) return false;
    if (pQuest->IsPARTY() || pQuest->IsPARTYQUEST()) return false;
    if (pQuest->m_dwBeginPartyMemNum > 1) return false;
    if (pQuest->m_vecProgStep.empty()) return false;

    for (size_t i = 0; i < pQuest->m_vecProgStep.size(); ++i)
    {
        const GLQUEST_STEP& step = pQuest->m_vecProgStep[i];
        if (step.IsNEED_NPCGUARD() || step.IsNEED_DEFENSEZONE())
            return false;
    }
    return true;
}

bool GLAutoQuestIndex::CanEnterMap(GLChar* pChar, SNATIVEID toMap, bool& outReqLocked)
{
    outReqLocked = false;
    if (!pChar || !toMap.IsValidNativeID()) return false;

    GLGaeaServer& server = GLGaeaServer::GetInstance();
    GLLandMan* pLand = server.GetByMapID(toMap);
    if (!IsNormalPlayableMap(pLand)) return false;

    const SMAPNODE* pNode = server.FindMapNode(toMap);
    if (!pNode) return false;

    if (pNode->bBattleZone || pNode->bCDMZone || pNode->bPVPTyrannyZone || pNode->bPVPWoeZone ||
        pNode->bPVPCaptureTheFlagZone || pNode->bPVPClubDeathMatchLobbyZone || pNode->bPVPClubDeathMatchBattleZone ||
        pNode->bPVPPBGLobbyZone || pNode->bPVPPBGBattleZone)
        return false;

    // Enforce real map entry requirements (level, completed entrance quest, required item, etc.)
    if (pNode->sLEVEL_REQUIRE.ISCOMPLETE(pChar) != EMREQUIRE_COMPLETE)
    {
        outReqLocked = true;
        return false;
    }
    if (pNode->bBlockParty && pChar->m_dwPartyID != PARTY_NULL)
    {
        outReqLocked = true;
        return false;
    }
    if (pNode->bUserVerifiedMapEntry && !pChar->m_bUserFlagVerified)
    {
        outReqLocked = true;
        return false;
    }
    return true;
}

void GLAutoQuestIndex::EnsureBuilt()
{
    if (m_built) return;
    m_built = true;
    m_crowSpawns.clear();
    m_questGivers.clear();
    m_gateGraph.clear();

    GLGaeaServer& server = GLGaeaServer::GetInstance();
    GLGaeaServer::VEC_LANDMAN lands = server.GetLandMan();
    size_t gateEdgesTotal = 0;

    // 1. Index mob/NPC spawn points AND directed map gate graph across all normal maps
    for (size_t i = 0; i < lands.size(); ++i)
    {
        GLLandMan* pLand = lands[i];
        if (!IsNormalPlayableMap(pLand)) continue;

        const SNATIVEID mapID = pLand->GetMapID();
        NavigationMesh* pNavi = pLand->GetNavi();

        // 1a. Mob & NPC spawns
        GLMobScheduleMan* pSchMan = pLand->GetMobSchMan();
        if (pSchMan && pSchMan->GetMobSchList())
        {
            SGLNODE<GLMobSchedule*>* pNode = pSchMan->GetMobSchList()->m_pHead;
            for (; pNode; pNode = pNode->pNext)
            {
                GLMobSchedule* pSch = pNode->Data;
                if (!pSch || !pSch->m_CrowID.IsValidNativeID() || !pSch->m_pAffineParts) continue;

                D3DXVECTOR3 pos = pSch->m_pAffineParts->vTrans;
                if (!std::isfinite(pos.x) || !std::isfinite(pos.y) || !std::isfinite(pos.z)) continue;

                if (pNavi && pNavi->TotalCells() > 0)
                {
                    const DWORD cell = pNavi->FindClosestCell(pos);
                    if (cell < static_cast<DWORD>(pNavi->TotalCells()))
                        pos = pNavi->SnapPointToCell(cell, pos);
                }

                std::vector<SpawnPoint>& vec = m_crowSpawns[pSch->m_CrowID.dwID];
                bool tooClose = false;
                for (size_t k = 0; k < vec.size(); ++k)
                {
                    if (vec[k].mapID == mapID)
                    {
                        D3DXVECTOR3 d = vec[k].pos - pos;
                        if (D3DXVec3LengthSq(&d) < 400.0f) { tooClose = true; break; }
                    }
                }
                if (!tooClose && vec.size() < 48)
                {
                    vec.push_back(SpawnPoint(mapID, pos));
                }
            }
        }

        // 1b. Outgoing map gates (supports single & multi-gate portals)
        DxLandGateMan& gateMan = pLand->GetLandGateMan();
        for (PDXLANDGATE pGate = gateMan.GetListLandGate(); pGate != NULL; pGate = pGate->m_pNext)
        {
            if ((pGate->GetFlags() & DxLandGate::GATE_OUT) == 0) continue;

            D3DXVECTOR3 gateCenter = (pGate->GetMin() + pGate->GetMax()) * 0.5f;
            if (pNavi && pNavi->TotalCells() > 0)
            {
                const DWORD cell = pNavi->FindClosestCell(gateCenter);
                if (cell < static_cast<DWORD>(pNavi->TotalCells()))
                    gateCenter = pNavi->SnapPointToCell(cell, gateCenter);
            }

            const DWORD maxIdx = pGate->GetToMapNum() > 0 ? pGate->GetToMapNum() : 1;
            const DWORD clampedMax = maxIdx > DxLandGate::MAX_GATE_OUT ? DxLandGate::MAX_GATE_OUT : maxIdx;
            for (DWORD toIdx = 0; toIdx < clampedMax; ++toIdx)
            {
                const SNATIVEID toMap = pGate->GetToMapID(toIdx);
                if (!toMap.IsValidNativeID() || toMap == mapID) continue;
                GLLandMan* pDestLand = server.GetByMapID(toMap);
                if (!IsNormalPlayableMap(pDestLand)) continue;

                GateEdge edge;
                edge.fromMap = mapID;
                edge.gateID = pGate->GetGateID();
                edge.toIndex = toIdx;
                edge.toMap = toMap;
                edge.toGateID = pGate->GetToGateID(toIdx);
                edge.gatePos = gateCenter;
                m_gateGraph[mapID.dwID].push_back(edge);
                ++gateEdgesTotal;
            }
        }
    }

    // 2. Index NPC quest-start talks from GLCrowDataMan (only NPCs that physically spawn on normal maps)
    for (std::map<DWORD, std::vector<SpawnPoint> >::const_iterator it = m_crowSpawns.begin();
         it != m_crowSpawns.end(); ++it)
    {
        SNATIVEID crowID(it->first);
        PCROWDATA pCrow = GLCrowDataMan::GetInstance().GetCrowData(crowID);
        if (!pCrow || pCrow->m_sBasic.m_emCrow != CROW_NPC) continue;

        for (DWORD tid = 0; tid < 4096; ++tid)
        {
            SNpcTalk* pTalk = pCrow->m_sNpcTalkDlg.GetTalk(tid);
            if (!pTalk) break;
            if (pTalk->m_nACTION != SNpcTalk::EM_QUEST_START) continue;

            for (int slot = 0; slot < MAX_QUEST_START; ++slot)
            {
                const DWORD qid = pTalk->m_dwQuestStartID[slot];
                if (qid == UINT_MAX) continue;

                QuestGiverInfo info;
                info.npcID = crowID;
                info.talkGlobID = tid;
                info.startSlotIndex = static_cast<DWORD>(slot);
                info.pTalk = pTalk;
                m_questGivers[qid].push_back(info);
            }
        }
    }

    CDebugSet::ToFileWithTime("_autoquest.txt",
        "[AQ-INDEX] Built: %u crow types, %u gate edges across %u lands, %u NPC-startable quests",
        static_cast<unsigned>(m_crowSpawns.size()),
        static_cast<unsigned>(gateEdgesTotal),
        static_cast<unsigned>(lands.size()),
        static_cast<unsigned>(m_questGivers.size()));
}

const std::vector<GLAutoQuestIndex::SpawnPoint>* GLAutoQuestIndex::GetSpawns(SNATIVEID crowID)
{
    EnsureBuilt();
    std::map<DWORD, std::vector<SpawnPoint> >::const_iterator it = m_crowSpawns.find(crowID.dwID);
    if (it == m_crowSpawns.end() || it->second.empty()) return NULL;
    return &it->second;
}

const std::vector<GLAutoQuestIndex::QuestGiverInfo>* GLAutoQuestIndex::GetQuestGivers(DWORD questID)
{
    EnsureBuilt();
    std::map<DWORD, std::vector<QuestGiverInfo> >::const_iterator it = m_questGivers.find(questID);
    if (it == m_questGivers.end() || it->second.empty()) return NULL;
    return &it->second;
}

bool GLAutoQuestIndex::RunBFS(GLChar* pChar, bool checkRequirements, SNATIVEID startMap, SNATIVEID targetMap,
    std::vector<GateEdge>& outPath, bool& outSawReqLock)
{
    outPath.clear();
    outSawReqLock = false;
    if (startMap == targetMap) return true;

    std::queue<DWORD> q;
    std::set<DWORD> visited;
    std::map<DWORD, GateEdge> parentEdge;

    q.push(startMap.dwID);
    visited.insert(startMap.dwID);

    bool found = false;
    while (!q.empty())
    {
        const DWORD cur = q.front();
        q.pop();

        std::map<DWORD, std::vector<GateEdge> >::const_iterator git = m_gateGraph.find(cur);
        if (git == m_gateGraph.end()) continue;

        const std::vector<GateEdge>& edges = git->second;
        for (size_t i = 0; i < edges.size(); ++i)
        {
            const GateEdge& e = edges[i];
            if (visited.count(e.toMap.dwID)) continue;

            if (checkRequirements)
            {
                bool locked = false;
                if (!CanEnterMap(pChar, e.toMap, locked))
                {
                    if (locked) outSawReqLock = true;
                    continue;
                }
            }

            visited.insert(e.toMap.dwID);
            parentEdge[e.toMap.dwID] = e;
            if (e.toMap == targetMap)
            {
                found = true;
                break;
            }
            q.push(e.toMap.dwID);
        }
        if (found) break;
    }

    if (!found) return false;

    std::vector<GateEdge> rev;
    DWORD cur = targetMap.dwID;
    int guard = 0;
    while (cur != startMap.dwID && guard++ < 64)
    {
        std::map<DWORD, GateEdge>::const_iterator it = parentEdge.find(cur);
        if (it == parentEdge.end()) return false;
        rev.push_back(it->second);
        cur = it->second.fromMap.dwID;
    }
    for (int i = static_cast<int>(rev.size()) - 1; i >= 0; --i)
        outPath.push_back(rev[static_cast<size_t>(i)]);
    return !outPath.empty();
}

bool GLAutoQuestIndex::FindGatePath(GLChar* pChar, SNATIVEID startMap, SNATIVEID targetMap,
    std::vector<GateEdge>& outPath, bool& outLockedByRequirement)
{
    EnsureBuilt();
    outPath.clear();
    outLockedByRequirement = false;
    if (!pChar || !startMap.IsValidNativeID() || !targetMap.IsValidNativeID()) return false;
    if (startMap == targetMap) return true;

    bool sawReqLock = false;
    if (RunBFS(pChar, true, startMap, targetMap, outPath, sawReqLock))
        return true;

    // Check if a gate path WOULD exist if level/quest entry requirements were met
    if (sawReqLock)
    {
        std::vector<GateEdge> dummy;
        bool dummyLock = false;
        if (RunBFS(pChar, false, startMap, targetMap, dummy, dummyLock))
            outLockedByRequirement = true;
    }
    return false;
}

bool GLAutoQuestIndex::FindBestReachableSpawn(GLChar* pChar, SNATIVEID crowID,
    SNATIVEID& outMap, D3DXVECTOR3& outPos, size_t cycleIndex, bool& outLockedByRequirement)
{
    outLockedByRequirement = false;
    if (!pChar) return false;
    const std::vector<SpawnPoint>* spawns = GetSpawns(crowID);
    if (!spawns || spawns->empty()) return false;

    const SNATIVEID curMap = pChar->m_sMapID;
    const D3DXVECTOR3 curPos = pChar->GetPosition();

    // 1. Prefer spawns on the current map (0 gate hops)
    std::vector<size_t> sameMap;
    for (size_t i = 0; i < spawns->size(); ++i)
    {
        if ((*spawns)[i].mapID == curMap)
            sameMap.push_back(i);
    }
    if (!sameMap.empty())
    {
        if (cycleIndex == 0)
        {
            float bestDist2 = FLT_MAX;
            size_t bestIdx = sameMap[0];
            for (size_t i = 0; i < sameMap.size(); ++i)
            {
                D3DXVECTOR3 d = (*spawns)[sameMap[i]].pos - curPos;
                const float d2 = D3DXVec3LengthSq(&d);
                if (d2 < bestDist2) { bestDist2 = d2; bestIdx = sameMap[i]; }
            }
            outMap = (*spawns)[bestIdx].mapID;
            outPos = (*spawns)[bestIdx].pos;
            return true;
        }
        const SpawnPoint& sp = (*spawns)[sameMap[cycleIndex % sameMap.size()]];
        outMap = sp.mapID;
        outPos = sp.pos;
        return true;
    }

    // 2. Otherwise pick the reachable map with the fewest real gate hops
    std::set<DWORD> checkedMaps;
    SNATIVEID bestMap(false);
    size_t bestHops = 9999;
    bool anyLocked = false;

    for (size_t i = 0; i < spawns->size(); ++i)
    {
        const SNATIVEID candMap = (*spawns)[i].mapID;
        if (checkedMaps.count(candMap.dwID)) continue;
        checkedMaps.insert(candMap.dwID);

        std::vector<GateEdge> path;
        bool locked = false;
        if (FindGatePath(pChar, curMap, candMap, path, locked))
        {
            if (path.size() < bestHops)
            {
                bestHops = path.size();
                bestMap = candMap;
            }
        }
        else if (locked)
        {
            anyLocked = true;
        }
    }

    if (!bestMap.IsValidNativeID())
    {
        outLockedByRequirement = anyLocked;
        return false;
    }

    std::vector<size_t> destSpawns;
    for (size_t i = 0; i < spawns->size(); ++i)
        if ((*spawns)[i].mapID == bestMap) destSpawns.push_back(i);

    const SpawnPoint& chosen = (*spawns)[destSpawns[cycleIndex % destSpawns.size()]];
    outMap = chosen.mapID;
    outPos = chosen.pos;
    return true;
}
