#pragma once
#include <string>
#include <vector>
#include "./GLAutoQuestMsg.h"
#include "./GLAutoQuestIndex.h"

class GLChar;
class GLQUEST;
class GLQUESTPROG;
struct NET_MSG_GENERIC;

class GLAutoQuestS
{
public:
    explicit GLAutoQuestS(GLChar* pChar);
    ~GLAutoQuestS();

    void Reset();
    void OnClientLandIn();
    void Stop(BYTE errorCode = GLAQ_ERR_OK, const char* customStatus = NULL);
    void FrameMove(float fElapsedTime);
    void MsgProcess(NET_MSG_GENERIC* nmg);

    bool IsActive() const { return m_active; }
    bool HasPendingQueue() const;
    size_t QueueCount() const { return m_queue.size(); }

    void SendCatalog();
    void SendState();

private:
    struct QueueItem
    {
        DWORD questID;
        BYTE status;
        QueueItem(DWORD id = UINT_MAX) : questID(id), status(GLAQ_SLOT_PENDING) {}
    };

    enum NavResult
    {
        NAV_ARRIVED = 0,
        NAV_WALKING = 1,
        NAV_GATE_LOCKED = 2,
        NAV_NO_PATH = 3,
    };

    bool IsQuestAcceptableNow(DWORD questID, WORD& outReqLevel, bool& outInProgress) const;
    bool AcceptQuestAuthoritative(DWORD questID, BYTE& outError);
    NavResult NavigateToMapAndPos(SNATIVEID targetMap, const D3DXVECTOR3& targetPos,
        float arriveRadius, const char* questTitle, const char* onMapStatusFmt, float fElapsedTime);
    bool StepThroughGate(const GLAutoQuestIndex::GateEdge& edge, const char* questTitle);
    bool WalkToward(const D3DXVECTOR3& targetPos, float fElapsedTime);
    bool FindNearestLiveTargetMob(const std::vector<DWORD>& mobIDs, D3DXVECTOR3& outPos, DWORD& outGlobID) const;
    bool HuntTargetMobs(const std::vector<DWORD>& mobIDs, float fElapsedTime, const char* questTitle,
        DWORD killCur, DWORD killNeed, bool isItemCollect, bool& outLockedByReq);
    void UpdateNavDirective(BYTE mode, SNATIVEID mapID, const D3DXVECTOR3& pos, const std::vector<DWORD>* mobIDs);
    void ClearNavDirective();
    void BuildCatalogEntries(std::vector<GLAutoQuestCatalogEntry>& out) const;
    void AutoFillQueue(int maxCount);
    void SetStatus(const char* fmt, ...);
    void AdvanceSlotStatus(BYTE newStatus);

private:
    GLChar* m_pChar;
    bool m_active;
    BYTE m_currentIndex;
    BYTE m_errorCode;
    DWORD m_completedCount;
    std::vector<QueueItem> m_queue;
    std::string m_statusText;

    BYTE m_navMode;
    SNATIVEID m_navMap;
    D3DXVECTOR3 m_navPos;
    std::vector<DWORD> m_navMobIDs;

    float m_logicTimer;
    float m_syncTimer;
    float m_navPushCooldown;
    float m_gateCooldown;
    float m_noMobTimer;
    float m_walkStuckTimer;
    int m_walkDetourSide;
    size_t m_spawnCycle;
    SNATIVEID m_lastMapID;
    D3DXVECTOR3 m_anchorPos;
    D3DXVECTOR3 m_lastMoveGoal;
    D3DXVECTOR3 m_lastWalkPos;
    DWORD m_lastQuestID;
    DWORD m_lastStep;
};
