#pragma once
#include <string>
#include <vector>
#include "./GLAutoQuestMsg.h"

class GLCharacter;
struct NET_MSG_GENERIC;

class GLAutoQuestC
{
public:
    struct QueueSlot
    {
        DWORD questID;
        BYTE status;
        QueueSlot(DWORD id = UINT_MAX, BYTE st = GLAQ_SLOT_PENDING) : questID(id), status(st) {}
    };

    explicit GLAutoQuestC(GLCharacter* pChar);
    ~GLAutoQuestC();

    void Reset();
    void MsgProcess(NET_MSG_GENERIC* nmg);

    void QueryCatalog();
    void SendQueueToServer();
    void AutoFill(int count);
    void Start();
    void Stop();

    bool AddToQueue(DWORD questID);
    bool RemoveFromQueue(size_t index);
    bool MoveQueueItem(size_t index, int delta);
    void ClearQueue();
    bool IsInQueue(DWORD questID) const;

    bool IsActive() const { return m_active; }
    BYTE CurrentIndex() const { return m_currentIndex; }
    BYTE LastError() const { return m_errorCode; }
    DWORD CompletedCount() const { return m_completedCount; }
    const std::string& StatusText() const { return m_statusText; }
    const std::vector<GLAutoQuestCatalogEntry>& Catalog() const { return m_catalog; }
    const std::vector<QueueSlot>& Queue() const { return m_queue; }
    ULONGLONG StateTick() const { return m_stateTick; }
    ULONGLONG CatalogTick() const { return m_catalogTick; }

    std::string GetQuestTitle(DWORD questID) const;

private:
    GLCharacter* m_pChar;
    bool m_active;
    BYTE m_currentIndex;
    BYTE m_errorCode;
    DWORD m_completedCount;
    std::string m_statusText;
    std::vector<GLAutoQuestCatalogEntry> m_catalog;
    std::vector<GLAutoQuestCatalogEntry> m_catalogStaging;
    std::vector<QueueSlot> m_queue;
    ULONGLONG m_stateTick;
    ULONGLONG m_catalogTick;
};
