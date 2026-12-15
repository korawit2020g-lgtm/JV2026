#pragma once
#include <map>
#include <vector>
#include "../../Lib_Engine/G-Logic/GLDefine.h"

class GLLandMan;
class GLChar;
struct SNpcTalk;
class GLQUEST;

// Server-side lazy-built lookup index mapping:
// 1) Mob/NPC NativeIDs -> actual spawn locations across normal maps
// 2) Quest IDs -> originating NPC quest-start talks (for authoritative DoTEST validation)
// 3) Directed Map Gate Graph (DxLandGate GATE_OUT edges) -> BFS gate-by-gate pathfinding
//    enforcing real SLEVEL_REQUIRE (level, entrance quests, items, party/verify flags).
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

    struct GateEdge
    {
        SNATIVEID fromMap;
        DWORD gateID;
        DWORD toIndex;
        SNATIVEID toMap;
        DWORD toGateID;
        D3DXVECTOR3 gatePos;
        GateEdge()
            : fromMap(false), gateID(UINT_MAX), toIndex(0)
            , toMap(false), toGateID(UINT_MAX), gatePos(0, 0, 0) {}
    };

    static GLAutoQuestIndex& GetInstance();

    void EnsureBuilt();
    void Reset();

    static bool IsNormalPlayableMap(GLLandMan* pLand);
    static bool IsQuestSupported(GLQUEST* pQuest);
    static bool CanEnterMap(GLChar* pChar, SNATIVEID toMap, bool& outReqLocked);

    bool FindGatePath(GLChar* pChar, SNATIVEID startMap, SNATIVEID targetMap,
        std::vector<GateEdge>& outPath, bool& outLockedByRequirement);

    bool FindBestReachableSpawn(GLChar* pChar, SNATIVEID crowID,
        SNATIVEID& outMap, D3DXVECTOR3& outPos, size_t cycleIndex,
        bool& outLockedByRequirement);

    const std::vector<SpawnPoint>* GetSpawns(SNATIVEID crowID);
    const std::vector<QuestGiverInfo>* GetQuestGivers(DWORD questID);

private:
    GLAutoQuestIndex();
    bool RunBFS(GLChar* pChar, bool checkRequirements, SNATIVEID startMap, SNATIVEID targetMap,
        std::vector<GateEdge>& outPath, bool& outSawReqLock);

    bool m_built;
    std::map<DWORD, std::vector<SpawnPoint> > m_crowSpawns;
    std::map<DWORD, std::vector<QuestGiverInfo> > m_questGivers;
    std::map<DWORD, std::vector<GateEdge> > m_gateGraph;
};
