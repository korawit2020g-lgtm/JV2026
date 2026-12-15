#pragma once
#include <map>
#include <vector>
#include "../../Lib_Engine/G-Logic/GLDefine.h"

class GLLandMan;
struct SNpcTalk;
class GLQUEST;

// Server-side lazy-built lookup index mapping mobs/NPCs to spawn positions on normal
// maps, and mapping quest IDs to their originating NPC talk entries for authoritative
// condition validation (DoTEST).
class GLAutoQuestIndex
{
public:
    struct SpawnPoint
    {
        SNATIVEID mapID;
        D3DXVECTOR3 pos;
        SpawnPoint() : mapID(false), pos(0, 0, 0) {}
        SpawnPoint(SNATIVEID m, const D3DXVECTOR3& p) : mapID(m), pos(p) {}
    };

    struct QuestGiverInfo
    {
        SNATIVEID npcID;
        DWORD talkGlobID;
        DWORD startSlotIndex;
        SNpcTalk* pTalk;
        QuestGiverInfo() : npcID(false), talkGlobID(UINT_MAX), startSlotIndex(UINT_MAX), pTalk(NULL) {}
    };

    static GLAutoQuestIndex& GetInstance();

    void EnsureBuilt();
    void Reset();

    static bool IsNormalPlayableMap(GLLandMan* pLand);
    static bool IsQuestSupported(GLQUEST* pQuest);

    bool FindSpawnLocation(SNATIVEID crowID, SNATIVEID preferredMap, const D3DXVECTOR3& curPos,
        SNATIVEID& outMap, D3DXVECTOR3& outPos, size_t cycleIndex = 0);
    const std::vector<SpawnPoint>* GetSpawns(SNATIVEID crowID);
    const std::vector<QuestGiverInfo>* GetQuestGivers(DWORD questID);

private:
    GLAutoQuestIndex();
    bool m_built;
    std::map<DWORD, std::vector<SpawnPoint> > m_crowSpawns;
    std::map<DWORD, std::vector<QuestGiverInfo> > m_questGivers;
};
