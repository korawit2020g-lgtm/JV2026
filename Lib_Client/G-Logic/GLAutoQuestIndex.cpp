#include "stdafx.h"
#include "./GLAutoQuestIndex.h"
#include "./GLGaeaServer.h"
#include "./GLLandMan.h"
#include "./GLMobSchedule.h"
#include "./GLCrowData.h"
#include "./GLQuest.h"
#include "./GLDungeonField.h"
#include "../NpcTalk/NpcTalk.h"
#include <cmath>
#include <float.h>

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
        // Complex guard/defense quests are excluded from automated execution
        if (step.IsNEED_NPCGUARD() || step.IsNEED_DEFENSEZONE())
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

    GLGaeaServer& server = GLGaeaServer::GetInstance();
    GLGaeaServer::VEC_LANDMAN lands = server.GetLandMan();

    // 1. Index all mob/NPC spawn points across all normal maps on this Field server
    for (size_t i = 0; i < lands.size(); ++i)
    {
        GLLandMan* pLand = lands[i];
        if (!IsNormalPlayableMap(pLand)) continue;

        GLMobScheduleMan* pSchMan = pLand->GetMobSchMan();
        if (!pSchMan) continue;

        CGLLIST<GLMobSchedule*>* pList = pSchMan->GetMobSchList();
        if (!pList) continue;

        const SNATIVEID mapID = pLand->GetMapID();
        SGLNODE<GLMobSchedule*>* pNode = pList->m_pHead;
        for (; pNode; pNode = pNode->pNext)
        {
            GLMobSchedule* pSch = pNode->Data;
            if (!pSch || !pSch->m_CrowID.IsValidNativeID()) continue;
            if (!pSch->m_pAffineParts) continue;

            D3DXVECTOR3 pos = pSch->m_pAffineParts->vTrans;
            if (!std::isfinite(pos.x) || !std::isfinite(pos.y) || !std::isfinite(pos.z)) continue;

            NavigationMesh* pNavi = pLand->GetNavi();
            if (pNavi && pNavi->TotalCells() > 0)
            {
                const DWORD cell = pNavi->FindClosestCell(pos);
                if (cell < static_cast<DWORD>(pNavi->TotalCells()))
                    pos = pNavi->SnapPointToCell(cell, pos);
            }

            std::vector<SpawnPoint>& vec = m_crowSpawns[pSch->m_CrowID.dwID];
            // Deduplicate very close spawns on the same map to keep rotation brisk
            bool tooClose = false;
            for (size_t k = 0; k < vec.size(); ++k)
            {
                if (vec[k].mapID == mapID)
                {
                    D3DXVECTOR3 d = vec[k].pos - pos;
                    if (D3DXVec3LengthSq(&d) < 400.0f) { tooClose = true; break; }
                }
            }
            if (!tooClose && vec.size() < 32)
            {
                vec.push_back(SpawnPoint(mapID, pos));
            }
        }
    }

    // 2. Index NPC quest-start talks from GLCrowDataMan (only NPCs that actually exist on a normal map)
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
        "[AQ-INDEX] Built index: %u crow types across %u lands, %u NPC-startable quests",
        static_cast<unsigned>(m_crowSpawns.size()),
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

bool GLAutoQuestIndex::FindSpawnLocation(SNATIVEID crowID, SNATIVEID preferredMap,
    const D3DXVECTOR3& curPos, SNATIVEID& outMap, D3DXVECTOR3& outPos, size_t cycleIndex)
{
    const std::vector<SpawnPoint>* spawns = GetSpawns(crowID);
    if (!spawns || spawns->empty()) return false;

    // Collect spawns on the preferred map first if available
    std::vector<size_t> sameMap;
    for (size_t i = 0; i < spawns->size(); ++i)
    {
        if ((*spawns)[i].mapID == preferredMap)
            sameMap.push_back(i);
    }

    if (!sameMap.empty())
    {
        if (cycleIndex == 0)
        {
            // Nearest spawn on current map
            float bestDist2 = FLT_MAX;
            size_t bestIdx = sameMap[0];
            for (size_t i = 0; i < sameMap.size(); ++i)
            {
                const SpawnPoint& sp = (*spawns)[sameMap[i]];
                D3DXVECTOR3 d = sp.pos - curPos;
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

    const SpawnPoint& sp = (*spawns)[cycleIndex % spawns->size()];
    outMap = sp.mapID;
    outPos = sp.pos;
    return true;
}
