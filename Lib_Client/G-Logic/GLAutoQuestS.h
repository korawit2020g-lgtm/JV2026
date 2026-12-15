#pragma once
#include <string>
#include <vector>
#include "./GLAutoQuestMsg.h"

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

    bool IsQuestAcceptableNow(DWORD questID, WORD& outReqLevel, bool& outInProgress) const;
    bool AcceptQuestAuthoritative(DWORD questID, BYTE& outError);
    bool SafeWarpTo(SNATIVEID targetMap, const D3DXVECTOR3& targetPos);
    bool WalkToward(const D3DXVECTOR3& targetPos);
    bool HuntTargetMobs(const std::vector<DWORD>& mobIDs, float fElapsedTime, const char* questTitle, DWORD killCur, DWORD killNeed, bool isItemCollect);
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

    float m_logicTimer;
    float m_syncTimer;
    float m_warpCooldown;
    float m_noMobTimer;
    size_t m_spawnCycle;
    D3DXVECTOR3 m_anchorPos;
    D3DXVECTOR3 m_lastMoveGoal;
    DWORD m_lastQuestID;
    DWORD m_lastStep;
};
