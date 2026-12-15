#include "stdafx.h"
#include "./GLAutoQuestS.h"
#include "./GLAutoQuestIndex.h"
#include "./GLAutoPilotS.h"
#include "./GLBotCombatDriver.h"
#include "./GLChar.h"
#include "./GLGaeaServer.h"
#include "./GLLandMan.h"
#include "./GLQuest.h"
#include "./GLQuestMan.h"
#include "./GLServerBots.h"
#include "./GLItemLMT.h"
#include "../NpcTalk/NpcTalk.h"
#include "../NpcTalk/NpcTalkCondition.h"
#include <algorithm>
#include <cmath>
#include <cstdarg>

namespace
{
    const char* const kAQIdle      = "\xBE\xC3\xE9\xCD\xC1\xE3\xAA\xE9\xA7\xD2\xB9\x20\x28\xE0\xC5\xD7\xCD\xA1\x20\x35\x2D\x31\x30\x20\xE0\xA4\xC7\xCA\xE1\xC5\xE9\xC7\xA1\xB4\xE0\xC3\xD4\xE8\xC1\x29";
    const char* const kAQAccepting = "\xA1\xD3\xC5\xD1\xA7\xC3\xD1\xBA\xE0\xA4\xC7\xCA\x3A\x20\x25\x73";
    const char* const kAQWarping   = "\xA1\xD3\xC5\xD1\xA7\xC7\xD2\xC3\xEC\xBB\xE4\xBB\xE1\xC1\xBE\xE0\xA4\xC7\xCA\x3A\x20\x25\x73";
    const char* const kAQHunting   = "\xA1\xD3\xC5\xD1\xA7\xB5\xD5\xC1\xCD\xB9\xE0\xA4\xC7\xCA\x20\x28\x25\x75\x2F\x25\x75\x29\x3A\x20\x25\x73";
    const char* const kAQCollect   = "\xA1\xD3\xC5\xD1\xA7\xCB\xD2\xA2\xCD\xA7\xE0\xA4\xC7\xCA\x3A\x20\x25\x73";
    const char* const kAQTalking   = "\xA1\xD3\xC5\xD1\xA7\xE0\xB4\xD4\xB9\xE4\xBB\xA4\xD8\xC2\x20\x4E\x50\x43\x3A\x20\x25\x73";
    const char* const kAQMoving    = "\xA1\xD3\xC5\xD1\xA7\xE0\xB4\xD4\xB9\xE4\xBB\xA8\xD8\xB4\xCB\xC1\xD2\xC2\xE0\xA4\xC7\xCA\x3A\x20\x25\x73";
    const char* const kAQComplete  = "\xCA\xE8\xA7\xE0\xA4\xC7\xCA\xCA\xD3\xE0\xC3\xE7\xA8\x3A\x20\x25\x73";
    const char* const kAQAllDone   = "\xB7\xD3\xCD\xCD\xE2\xB5\xE9\xE0\xA4\xC7\xCA\xA4\xC3\xBA\xB5\xD2\xC1\xA4\xD4\xC7\xE1\xC5\xE9\xC7\x20\x28\x25\x75\x20\xE0\xA4\xC7\xCA\x29";
    const char* const kAQStopped   = "\xCB\xC2\xD8\xB4\xCD\xCD\xE2\xB5\xE9\xE0\xA4\xC7\xCA\xE1\xC5\xE9\xC7";
    const char* const kAQErrEmpty  = "\xA1\xC3\xD8\xB3\xD2\xE0\xC5\xD7\xCD\xA1\xE0\xA4\xC7\xCA\xE0\xA2\xE9\xD2\xA4\xD4\xC7\xCD\xC2\xE8\xD2\xA7\xB9\xE9\xCD\xC2\x20\x31\x20\xE0\xA4\xC7\xCA";
    const char* const kAQErrMap    = "\xE1\xC1\xBE\xB9\xD5\xE9\xE4\xC1\xE8\xCD\xB9\xD8\xAD\xD2\xB5\xE3\xCB\xE9\xE3\xAA\xE9\xCD\xCD\xE2\xB5\xE9\xE0\xA4\xC7\xCA\x20\x28\xE3\xAA\xE9\xE4\xB4\xE9\xE0\xA9\xBE\xD2\xD0\xE1\xC1\xBE\xBB\xA1\xB5\xD4\x29";
    const char* const kAQErrInven  = "\xA1\xC3\xD0\xE0\xBB\xEB\xD2\xE0\xB5\xE7\xC1\x21\x20\xCB\xC2\xD8\xB4\xCD\xCD\xE2\xB5\xE9\xE0\xA4\xC7\xCA\xAA\xD1\xE8\xC7\xA4\xC3\xD2\xC7\x20\xA1\xC3\xD8\xB3\xD2\xE0\xA4\xC5\xD5\xC2\xC3\xEC\xAA\xE8\xCD\xA7\xE0\xA1\xE7\xBA\xA2\xCD\xA7";
    const char* const kAQErrDead   = "\xB5\xD1\xC7\xC5\xD0\xA4\xC3\xE0\xCA\xD5\xC2\xAA\xD5\xC7\xD4\xB5\x20\xCB\xC2\xD8\xB4\xCD\xCD\xE2\xB5\xE9\xE0\xA4\xC7\xCA\xE1\xC5\xE9\xC7";
    const char* const kAQErrShop   = "\xA1\xC3\xD8\xB3\xD2\xBB\xD4\xB4\xC3\xE9\xD2\xB9\xA4\xE9\xD2\xCA\xE8\xC7\xB9\xB5\xD1\xC7\xA1\xE8\xCD\xB9\xE3\xAA\xE9\xCD\xCD\xE2\xB5\xE9\xE0\xA4\xC7\xCA";
    const char* const kAQSkipped   = "\xA2\xE9\xD2\xC1\xE0\xA4\xC7\xCA\xB7\xD5\xE8\xE4\xC1\xE8\xC3\xCD\xA7\xC3\xD1\xBA\x2F\xE4\xC1\xE8\xBC\xE8\xD2\xB9\xE0\xA7\xD7\xE8\xCD\xB9\xE4\xA2\x3A\x20\x25\x73";

    bool IsDetachedClient(GLChar* actor)
    {
        if (!actor) return true;
        return GLServerBots::IsSyntheticCharacterID(actor->m_dwCharID) ||
               GLServerBots::GetInstance().IsOffline(actor->m_dwGaeaID);
    }

    float DistSq2D(const D3DXVECTOR3& a, const D3DXVECTOR3& b)
    {
        const float dx = a.x - b.x;
        const float dz = a.z - b.z;
        return dx * dx + dz * dz;
    }

    struct CatalogSorter
    {
        bool operator()(const GLAutoQuestCatalogEntry& a, const GLAutoQuestCatalogEntry& b) const
        {
            const bool aProg = (a.flags & GLAQ_CAT_IN_PROGRESS) != 0;
            const bool bProg = (b.flags & GLAQ_CAT_IN_PROGRESS) != 0;
            if (aProg != bProg) return aProg;
            if (a.reqLevel != b.reqLevel) return a.reqLevel < b.reqLevel;
            return a.questID < b.questID;
        }
    };
}

GLAutoQuestS::GLAutoQuestS(GLChar* pChar)
    : m_pChar(pChar)
    , m_active(false)
    , m_currentIndex(0)
    , m_errorCode(GLAQ_ERR_OK)
    , m_completedCount(0)
    , m_statusText(kAQIdle)
    , m_logicTimer(0.0f)
    , m_syncTimer(0.0f)
    , m_warpCooldown(0.0f)
    , m_noMobTimer(0.0f)
    , m_spawnCycle(0)
    , m_anchorPos(0, 0, 0)
    , m_lastMoveGoal(0, 0, 0)
    , m_lastQuestID(UINT_MAX)
    , m_lastStep(UINT_MAX)
{
}

GLAutoQuestS::~GLAutoQuestS()
{
}

void GLAutoQuestS::Reset()
{
    m_active = false;
    m_currentIndex = 0;
    m_errorCode = GLAQ_ERR_OK;
    m_completedCount = 0;
    m_queue.clear();
    m_statusText = kAQIdle;
    m_logicTimer = 0.0f;
    m_syncTimer = 0.0f;
    m_warpCooldown = 0.0f;
    m_noMobTimer = 0.0f;
    m_spawnCycle = 0;
    m_lastQuestID = UINT_MAX;
    m_lastStep = UINT_MAX;
}

bool GLAutoQuestS::HasPendingQueue() const
{
    for (size_t i = 0; i < m_queue.size(); ++i)
    {
        if (m_queue[i].status == GLAQ_SLOT_PENDING || m_queue[i].status == GLAQ_SLOT_RUNNING)
            return true;
    }
    return false;
}

void GLAutoQuestS::SetStatus(const char* fmt, ...)
{
    if (!fmt) return;
    char buf[GLAUTOQUEST_STATUS_BYTES] = {};
    va_list args;
    va_start(args, fmt);
    vsnprintf_s(buf, sizeof(buf), _TRUNCATE, fmt, args);
    va_end(args);
    m_statusText = buf;
}

void GLAutoQuestS::Stop(BYTE errorCode, const char* customStatus)
{
    m_active = false;
    m_errorCode = errorCode;
    if (customStatus && customStatus[0])
        m_statusText = customStatus;
    else if (errorCode == GLAQ_ERR_OK)
        m_statusText = kAQStopped;
    SendState();
}

bool GLAutoQuestS::IsQuestAcceptableNow(DWORD questID, WORD& outReqLevel, bool& outInProgress) const
{
    outReqLevel = 0;
    outInProgress = false;
    if (!m_pChar) return false;

    GLQUEST* pQuest = GLQuestMan::GetInstance().Find(questID);
    if (!pQuest || !GLAutoQuestIndex::IsQuestSupported(pQuest)) return false;

    // Already in progress? Always eligible to queue!
    if (m_pChar->m_cQuestPlay.FindProc(questID) != NULL)
    {
        outInProgress = true;
        outReqLevel = pQuest->m_sSTARTOPT.wLEVEL;
        return true;
    }

    // Check completed / failed history
    GLQUESTPROG* pEnd = m_pChar->m_cQuestPlay.FindEnd(questID);
    if (pEnd)
    {
        if (pEnd->m_bCOMPLETE)
        {
            if (!pQuest->IsREPEAT()) return false;
            if (pQuest->IsDaily())
            {
                CTime cNow = CTime::GetCurrentTime();
                CTime cEnd(pEnd->m_tEndTime);
                if (cNow.GetDay() == cEnd.GetDay() &&
                    cNow.GetMonth() == cEnd.GetMonth() &&
                    cNow.GetYear() == cEnd.GetYear())
                    return false;
            }
        }
        else
        {
            if (!pQuest->IsAGAIN()) return false;
        }
    }

    // Must be startable via an NPC talk whose DoTEST passes for this character
    const std::vector<GLAutoQuestIndex::QuestGiverInfo>* givers = GLAutoQuestIndex::GetInstance().GetQuestGivers(questID);
    if (givers && !givers->empty())
    {
        for (size_t i = 0; i < givers->size(); ++i)
        {
            SNpcTalk* pTalk = (*givers)[i].pTalk;
            if (!pTalk) continue;
            if (pTalk->DoTEST(m_pChar, (*givers)[i].startSlotIndex))
            {
                SNpcTalkCondition* pCond = pTalk->GetCondition();
                if (pCond && pCond->m_wLevel > 0 && pCond->m_wLevel != USHRT_MAX)
                    outReqLevel = pCond->m_wLevel;
                else if (pQuest->m_sSTARTOPT.wLEVEL != USHRT_MAX)
                    outReqLevel = pQuest->m_sSTARTOPT.wLEVEL;
                return true;
            }
        }
        return false;
    }

    // Also allow auto-start quests (level-triggered) whose start opt matches character
    if (pQuest->m_sSTARTOPT.wLEVEL != USHRT_MAX)
    {
        if ((pQuest->m_sSTARTOPT.dwCLASS & m_pChar->m_emClass) == 0) return false;
        if (pQuest->m_sSTARTOPT.wSCHOOL != MAX_SCHOOL && pQuest->m_sSTARTOPT.wSCHOOL != m_pChar->m_wSchool) return false;
        if (m_pChar->m_wLevel < pQuest->m_sSTARTOPT.wLEVEL) return false;
        outReqLevel = pQuest->m_sSTARTOPT.wLEVEL;
        return true;
    }

    return false;
}

void GLAutoQuestS::BuildCatalogEntries(std::vector<GLAutoQuestCatalogEntry>& out) const
{
    out.clear();
    if (!m_pChar) return;
    GLAutoQuestIndex::GetInstance().EnsureBuilt();

    GLQuestMan::MAPQUEST& qmap = GLQuestMan::GetInstance().GetMap();
    for (GLQuestMan::MAPQUEST_ITER it = qmap.begin(); it != qmap.end(); ++it)
    {
        const DWORD qid = it->first;
        GLQUEST* pQuest = it->second.pQUEST;
        if (!pQuest) continue;

        WORD reqLv = 0;
        bool inProg = false;
        if (!IsQuestAcceptableNow(qid, reqLv, inProg)) continue;

        GLAutoQuestCatalogEntry entry;
        entry.questID = qid;
        entry.reqLevel = reqLv;
        entry.stepCount = static_cast<BYTE>((std::min<size_t>)(pQuest->m_vecProgStep.size(), 255));
        entry.flags = inProg ? GLAQ_CAT_IN_PROGRESS : GLAQ_CAT_ACCEPTABLE;
        if (pQuest->IsREPEAT()) entry.flags |= GLAQ_CAT_REPEATABLE;
        if (pQuest->IsDaily()) entry.flags |= GLAQ_CAT_DAILY;
        StringCchCopyA(entry.title, GLAUTOQUEST_TITLE_BYTES, pQuest->GetTITLE());
        out.push_back(entry);
    }

    std::sort(out.begin(), out.end(), CatalogSorter());
    if (out.size() > 120) out.resize(120);
}

void GLAutoQuestS::SendCatalog()
{
    if (!m_pChar || IsDetachedClient(m_pChar)) return;

    std::vector<GLAutoQuestCatalogEntry> entries;
    BuildCatalogEntries(entries);

    const WORD totalCount = static_cast<WORD>(entries.size());
    const WORD totalPages = totalCount == 0 ? 1 : static_cast<WORD>((totalCount + GLAUTOQUEST_CATALOG_BATCH - 1) / GLAUTOQUEST_CATALOG_BATCH);

    for (WORD page = 0; page < totalPages; ++page)
    {
        GLMSG::SNETPC_AUTOQUEST_CATALOG msg;
        msg.pageIndex = page;
        msg.totalPages = totalPages;
        msg.totalCount = totalCount;

        const size_t start = static_cast<size_t>(page) * GLAUTOQUEST_CATALOG_BATCH;
        const size_t end = (std::min)(entries.size(), start + GLAUTOQUEST_CATALOG_BATCH);
        WORD count = 0;
        for (size_t i = start; i < end; ++i)
        {
            msg.entries[count++] = entries[i];
        }
        msg.entryCount = count;
        GLGaeaServer::GetInstance().SENDTOCLIENT(m_pChar->m_dwClientID, &msg);
    }
}

void GLAutoQuestS::SendState()
{
    if (!m_pChar || IsDetachedClient(m_pChar)) return;

    GLMSG::SNETPC_AUTOQUEST_STATE msg;
    msg.active = m_active ? TRUE : FALSE;
    msg.queueCount = static_cast<BYTE>((std::min<size_t>)(m_queue.size(), GLAUTOQUEST_MAX_QUEUE));
    msg.currentIndex = m_currentIndex;
    msg.errorCode = m_errorCode;
    msg.completedCount = m_completedCount;
    msg.currentQuestID = (m_currentIndex < m_queue.size()) ? m_queue[m_currentIndex].questID : UINT_MAX;

    for (size_t i = 0; i < msg.queueCount; ++i)
    {
        msg.queueIds[i] = m_queue[i].questID;
        msg.queueStatus[i] = m_queue[i].status;
    }
    StringCchCopyA(msg.statusText, GLAUTOQUEST_STATUS_BYTES, m_statusText.c_str());
    GLGaeaServer::GetInstance().SENDTOCLIENT(m_pChar->m_dwClientID, &msg);
}

void GLAutoQuestS::AutoFillQueue(int maxCount)
{
    if (maxCount < 1) maxCount = 5;
    if (maxCount > GLAUTOQUEST_MAX_QUEUE) maxCount = GLAUTOQUEST_MAX_QUEUE;

    std::vector<GLAutoQuestCatalogEntry> entries;
    BuildCatalogEntries(entries);

    m_queue.clear();
    m_currentIndex = 0;
    m_completedCount = 0;
    m_errorCode = GLAQ_ERR_OK;

    for (size_t i = 0; i < entries.size() && static_cast<int>(m_queue.size()) < maxCount; ++i)
    {
        m_queue.push_back(QueueItem(entries[i].questID));
    }

    if (m_queue.empty())
    {
        m_errorCode = GLAQ_ERR_EMPTY_QUEUE;
        m_statusText = kAQErrEmpty;
    }
    else
    {
        m_statusText = kAQIdle;
    }
}

void GLAutoQuestS::MsgProcess(NET_MSG_GENERIC* nmg)
{
    if (!nmg || !m_pChar || nmg->nType != NET_MSG_GCTRL_AUTOQUEST_REQ) return;
    if (nmg->dwSize != sizeof(GLMSG::SNETPC_AUTOQUEST_REQ)) return;
    if (GLServerBots::IsSyntheticCharacterID(m_pChar->m_dwCharID)) return;

    const GLMSG::SNETPC_AUTOQUEST_REQ* req = reinterpret_cast<const GLMSG::SNETPC_AUTOQUEST_REQ*>(nmg);
    if (req->version != GLAUTOQUEST_WIRE_VERSION) return;

    switch (req->action)
    {
    case GLAQ_REQ_QUERY:
        SendCatalog();
        SendState();
        break;

    case GLAQ_REQ_SET_QUEUE:
    {
        m_active = false;
        m_queue.clear();
        m_currentIndex = 0;
        m_errorCode = GLAQ_ERR_OK;
        const BYTE count = (std::min<BYTE>)(req->queueCount, GLAUTOQUEST_MAX_QUEUE);
        for (BYTE i = 0; i < count; ++i)
        {
            const DWORD qid = req->queueIds[i];
            if (qid == UINT_MAX) continue;
            bool dup = false;
            for (size_t k = 0; k < m_queue.size(); ++k)
                if (m_queue[k].questID == qid) { dup = true; break; }
            if (dup) continue;

            WORD reqLv = 0;
            bool inProg = false;
            if (IsQuestAcceptableNow(qid, reqLv, inProg))
                m_queue.push_back(QueueItem(qid));
        }
        m_statusText = m_queue.empty() ? kAQErrEmpty : kAQIdle;
        SendState();
    }
    break;

    case GLAQ_REQ_AUTO_FILL_5:
        m_active = false;
        AutoFillQueue(5);
        SendCatalog();
        SendState();
        break;

    case GLAQ_REQ_AUTO_FILL_10:
        m_active = false;
        AutoFillQueue(10);
        SendCatalog();
        SendState();
        break;

    case GLAQ_REQ_START:
    {
        if (req->queueCount > 0)
        {
            m_queue.clear();
            m_currentIndex = 0;
            const BYTE count = (std::min<BYTE>)(req->queueCount, GLAUTOQUEST_MAX_QUEUE);
            for (BYTE i = 0; i < count; ++i)
            {
                const DWORD qid = req->queueIds[i];
                if (qid == UINT_MAX) continue;
                bool dup = false;
                for (size_t k = 0; k < m_queue.size(); ++k)
                    if (m_queue[k].questID == qid) { dup = true; break; }
                if (dup) continue;
                WORD reqLv = 0; bool inProg = false;
                if (IsQuestAcceptableNow(qid, reqLv, inProg))
                    m_queue.push_back(QueueItem(qid));
            }
        }
        if (m_queue.empty())
        {
            Stop(GLAQ_ERR_EMPTY_QUEUE, kAQErrEmpty);
            return;
        }
        if (m_pChar->IsSTATE(EM_ACT_DIE) || !m_pChar->IsValidBody())
        {
            Stop(GLAQ_ERR_DEAD, kAQErrDead);
            return;
        }
        if (m_pChar->m_sPMarket.IsOpen())
        {
            Stop(GLAQ_ERR_PMARKET, kAQErrShop);
            return;
        }
        if (!GLAutoQuestIndex::IsNormalPlayableMap(m_pChar->m_pLandMan))
        {
            Stop(GLAQ_ERR_NOT_ALLOWED_MAP, kAQErrMap);
            return;
        }

        // Reset any finished queue so clicking Start again replays pending slots cleanly
        if (!HasPendingQueue())
        {
            for (size_t i = 0; i < m_queue.size(); ++i) m_queue[i].status = GLAQ_SLOT_PENDING;
            m_currentIndex = 0;
            m_completedCount = 0;
        }

        m_active = true;
        m_errorCode = GLAQ_ERR_OK;
        m_logicTimer = 0.35f;
        m_syncTimer = 0.0f;
        m_noMobTimer = 0.0f;
        m_spawnCycle = 0;
        m_anchorPos = m_pChar->GetPosition();
        m_lastQuestID = UINT_MAX;
        m_lastStep = UINT_MAX;

        CDebugSet::ToFileWithTime("_autoquest.txt", "[AQ-START] char=%s(%u) queue=%u",
            m_pChar->m_szName, m_pChar->m_dwCharID, static_cast<unsigned>(m_queue.size()));
        SendState();
    }
    break;

    case GLAQ_REQ_STOP:
        Stop(GLAQ_ERR_OK, kAQStopped);
        break;
    }
}

bool GLAutoQuestS::AcceptQuestAuthoritative(DWORD questID, BYTE& outError)
{
    outError = GLAQ_ERR_UNSUPPORTED;
    if (!m_pChar) return false;
    GLQUEST* pQuest = GLQuestMan::GetInstance().Find(questID);
    if (!pQuest || !GLAutoQuestIndex::IsQuestSupported(pQuest)) return false;

    if (m_pChar->m_cQuestPlay.FindProc(questID)) return true;

    WORD reqLv = 0;
    bool inProg = false;
    if (!IsQuestAcceptableNow(questID, reqLv, inProg)) return false;

    if (m_pChar->m_lnMoney < pQuest->m_dwBeginMoney)
    {
        outError = GLAQ_ERR_NEED_MONEY;
        return false;
    }
    if (!m_pChar->CheckQuestProgressEvent(0, pQuest)) return false;

    GLQUESTPROG* pQuestEnd = m_pChar->m_cQuestPlay.FindEnd(questID);

    // Deduct start money cleanly if required
    if (pQuest->m_dwBeginMoney > 0)
    {
        m_pChar->CheckMoneyUpdate(m_pChar->m_lnMoney, pQuest->m_dwBeginMoney, FALSE, "AutoQuest Start Pay.");
        m_pChar->m_bMoneyUpdate = TRUE;
        m_pChar->m_lnMoney -= pQuest->m_dwBeginMoney;

        GLITEMLMT::GetInstance().ReqMoneyExc(ID_CHAR, m_pChar->m_dwCharID, ID_CHAR, 0, -LONGLONG(pQuest->m_dwBeginMoney), EMITEM_ROUTE_DELETE);
        GLITEMLMT::GetInstance().ReqMoneyExc(ID_CHAR, m_pChar->m_dwCharID, ID_CHAR, 0, m_pChar->m_lnMoney, EMITEM_ROUTE_CHAR);

        if (!IsDetachedClient(m_pChar))
        {
            GLMSG::SNETPC_UPDATE_MONEY moneyMsg;
            moneyMsg.lnMoney = m_pChar->m_lnMoney;
            GLGaeaServer::GetInstance().SENDTOCLIENT(m_pChar->m_dwClientID, &moneyMsg);
        }
    }

    GLQUESTPROG newProg;
    newProg.START(pQuest, pQuestEnd);
    m_pChar->m_cQuestPlay.InsertProc(newProg);

    if (!IsDetachedClient(m_pChar))
    {
        CByteStream sByteStream;
        newProg.SET_BYBUFFER(sByteStream);
        LPBYTE pBuff = NULL;
        DWORD dwSize = 0;
        sByteStream.GetBuffer(pBuff, dwSize);

        GLMSG::SNET_QUEST_PROG_STREAM msgNew;
        msgNew.SETSTREAM(pBuff, dwSize);
        GLGaeaServer::GetInstance().SENDTOCLIENT(m_pChar->m_dwClientID, &msgNew);
    }

    if (pQuestEnd)
    {
        m_pChar->m_cQuestPlay.DeleteEnd(questID);
        if (!IsDetachedClient(m_pChar))
        {
            GLMSG::SNET_QUEST_END_DEL msgDel;
            msgDel.dwQUESTID = questID;
            GLGaeaServer::GetInstance().SENDTOCLIENT(m_pChar->m_dwClientID, &msgDel);
        }
    }

    CDebugSet::ToFileWithTime("_autoquest.txt", "[AQ-ACCEPT] char=%s(%u) quest=%u '%s'",
        m_pChar->m_szName, m_pChar->m_dwCharID, questID, pQuest->GetTITLE());
    outError = GLAQ_ERR_OK;
    return true;
}

bool GLAutoQuestS::SafeWarpTo(SNATIVEID targetMap, const D3DXVECTOR3& targetPos)
{
    if (!m_pChar || m_warpCooldown > 0.0f) return false;
    GLGaeaServer& server = GLGaeaServer::GetInstance();
    GLLandMan* targetLand = server.GetByMapID(targetMap);
    if (!GLAutoQuestIndex::IsNormalPlayableMap(targetLand)) return false;

    D3DXVECTOR3 snappedPos = targetPos;
    NavigationMesh* pNavi = targetLand->GetNavi();
    if (pNavi && pNavi->TotalCells() > 0)
    {
        const DWORD cell = pNavi->FindClosestCell(snappedPos);
        if (cell < static_cast<DWORD>(pNavi->TotalCells()))
            snappedPos = pNavi->SnapPointToCell(cell, snappedPos);
    }

    const SNATIVEID curMap = m_pChar->m_sMapID;
    if (!server.RequestInvenRecallThisSvr(m_pChar, targetMap, UINT_MAX, snappedPos))
        return false;

    if (curMap != targetMap)
    {
        for (int i = 0; i < EMBLOW_MULTI; ++i) m_pChar->DISABLEBLOW(i);
        for (int i = 0; i < SKILLFACT_SIZE; ++i) m_pChar->DISABLESKEFF(i);
        m_pChar->DISABLEALLLANDEFF();
        m_pChar->m_sPETSKILLFACT_A.RESET();
        m_pChar->m_sPETSKILLFACT_B.RESET();
    }

    m_pChar->ResetAction();
    GLBotCombatDriver::Forget(m_pChar->m_dwGaeaID);

    // Keep AutoPilot map/anchor synchronized so offline AutoBot doesn't stop on quest warp
    if (m_pChar->m_pAutoPilot && m_pChar->m_pAutoPilot->m_bActive)
    {
        m_pChar->m_pAutoPilot->m_sMap = targetMap;
        m_pChar->m_pAutoPilot->m_vPos = snappedPos;
    }

    if (!IsDetachedClient(m_pChar))
    {
        GLMSG::SNETPC_REQ_RECALL_FB msgFB;
        msgFB.emFB = EMREQ_RECALL_FB_OK;
        msgFB.sMAPID = targetMap;
        msgFB.vPOS = m_pChar->m_vPos;
        server.SENDTOAGENT(m_pChar->m_dwClientID, &msgFB);
    }

    m_anchorPos = m_pChar->m_vPos;
    m_lastMoveGoal = m_pChar->m_vPos;
    m_warpCooldown = 2.5f;
    m_noMobTimer = 0.0f;
    CDebugSet::ToFileWithTime("_autoquest.txt", "[AQ-WARP] char=%s(%u) to map=(%u,%u) pos=(%.1f,%.1f,%.1f) offline=%d",
        m_pChar->m_szName, m_pChar->m_dwCharID, targetMap.wMainID, targetMap.wSubID,
        m_pChar->m_vPos.x, m_pChar->m_vPos.y, m_pChar->m_vPos.z, IsDetachedClient(m_pChar) ? 1 : 0);
    return true;
}

bool GLAutoQuestS::WalkToward(const D3DXVECTOR3& targetPos)
{
    if (!m_pChar || !m_pChar->m_pLandMan) return false;
    if (m_pChar->IsAction(GLAT_MOVE) && DistSq2D(targetPos, m_lastMoveGoal) < 25.0f) return true;
    GLMSG::SNETPC_GOTO req;
    req.vCurPos = m_pChar->GetPosition();
    req.vTarPos = targetPos;
    req.dwActState = EM_ACT_RUN;
    if (SUCCEEDED(m_pChar->ServerBotAction(reinterpret_cast<NET_MSG_GENERIC*>(&req))))
    {
        m_lastMoveGoal = targetPos;
        return true;
    }
    return false;
}

bool GLAutoQuestS::HuntTargetMobs(const std::vector<DWORD>& mobIDs, float fElapsedTime,
    const char* questTitle, DWORD killCur, DWORD killNeed, bool isItemCollect)
{
    if (mobIDs.empty() || !m_pChar || !m_pChar->m_pLandMan) return false;

    const SNATIVEID curMap = m_pChar->m_sMapID;
    const D3DXVECTOR3 curPos = m_pChar->GetPosition();

    // Check if any target mob spawns on the current map; if not, warp to the first mob's map
    SNATIVEID spawnMap(false);
    D3DXVECTOR3 spawnPos(0, 0, 0);
    bool foundAnySpawn = false;
    bool hasSpawnOnCurMap = false;

    for (size_t i = 0; i < mobIDs.size(); ++i)
    {
        SNATIVEID m(false);
        D3DXVECTOR3 p(0, 0, 0);
        if (GLAutoQuestIndex::GetInstance().FindSpawnLocation(SNATIVEID(mobIDs[i]), curMap, curPos, m, p, m_spawnCycle))
        {
            if (!foundAnySpawn) { spawnMap = m; spawnPos = p; foundAnySpawn = true; }
            if (m == curMap) { spawnMap = m; spawnPos = p; hasSpawnOnCurMap = true; break; }
        }
    }

    if (!foundAnySpawn) return false;

    if (!hasSpawnOnCurMap)
    {
        SetStatus(kAQWarping, questTitle ? questTitle : "");
        SafeWarpTo(spawnMap, spawnPos);
        return true;
    }

    if (isItemCollect)
        SetStatus(kAQCollect, questTitle ? questTitle : "");
    else
        SetStatus(kAQHunting, killCur, killNeed, questTitle ? questTitle : "");

    GLAutoPilotConfig cfg;
    if (m_pChar->m_pAutoPilot) cfg = m_pChar->m_pAutoPilot->m_config;
    if (cfg.huntRadius < 500.0f) cfg.huntRadius = 650.0f;

    m_anchorPos = curPos;
    const bool engaged = GLBotCombatDriver::TickWithTargetFilter(m_pChar, cfg, m_anchorPos, fElapsedTime, mobIDs);
    if (engaged)
    {
        m_noMobTimer = 0.0f;
        return true;
    }

    // No target mob in immediate scan range -> walk toward spawn point & cycle spawns every 5s
    m_noMobTimer += fElapsedTime;
    if (DistSq2D(curPos, spawnPos) > 900.0f)
    {
        WalkToward(spawnPos);
    }
    if (m_noMobTimer >= 5.0f)
    {
        m_noMobTimer = 0.0f;
        m_spawnCycle++;
    }
    return true;
}

void GLAutoQuestS::AdvanceSlotStatus(BYTE newStatus)
{
    if (m_currentIndex < m_queue.size())
    {
        m_queue[m_currentIndex].status = newStatus;
    }
    m_spawnCycle = 0;
    m_noMobTimer = 0.0f;
    m_lastQuestID = UINT_MAX;
    m_lastStep = UINT_MAX;

    // Move to next pending slot
    while (m_currentIndex < m_queue.size() &&
           m_queue[m_currentIndex].status != GLAQ_SLOT_PENDING &&
           m_queue[m_currentIndex].status != GLAQ_SLOT_RUNNING)
    {
        ++m_currentIndex;
    }
    SendState();
}

void GLAutoQuestS::FrameMove(float fElapsedTime)
{
    if (!m_active || !m_pChar) return;
    if (!std::isfinite(fElapsedTime) || fElapsedTime <= 0.0f) return;

    if (m_warpCooldown > 0.0f)
    {
        m_warpCooldown = (std::max)(0.0f, m_warpCooldown - fElapsedTime);
        return;
    }

    // Safety guards every tick
    if (m_pChar->IsSTATE(EM_ACT_DIE) || !m_pChar->IsValidBody())
    {
        Stop(GLAQ_ERR_DEAD, kAQErrDead);
        return;
    }
    if (m_pChar->m_sPMarket.IsOpen())
    {
        Stop(GLAQ_ERR_PMARKET, kAQErrShop);
        return;
    }
    if (!GLAutoQuestIndex::IsNormalPlayableMap(m_pChar->m_pLandMan))
    {
        Stop(GLAQ_ERR_NOT_ALLOWED_MAP, kAQErrMap);
        return;
    }

    // Periodic UI state sync
    m_syncTimer += fElapsedTime;
    if (m_syncTimer >= 1.2f)
    {
        m_syncTimer = 0.0f;
        SendState();
    }

    // Locate current pending/running queue item
    while (m_currentIndex < m_queue.size() &&
           m_queue[m_currentIndex].status != GLAQ_SLOT_PENDING &&
           m_queue[m_currentIndex].status != GLAQ_SLOT_RUNNING)
    {
        ++m_currentIndex;
    }

    if (m_currentIndex >= m_queue.size())
    {
        SetStatus(kAQAllDone, m_completedCount);
        m_active = false;
        m_errorCode = GLAQ_ERR_ALL_DONE;
        CDebugSet::ToFileWithTime("_autoquest.txt", "[AQ-DONE] char=%s(%u) completed=%u",
            m_pChar->m_szName, m_pChar->m_dwCharID, m_completedCount);
        SendCatalog();
        SendState();
        return;
    }

    QueueItem& slot = m_queue[m_currentIndex];
    slot.status = GLAQ_SLOT_RUNNING;
    const DWORD qid = slot.questID;

    GLQUEST* pQuest = GLQuestMan::GetInstance().Find(qid);
    if (!pQuest || !GLAutoQuestIndex::IsQuestSupported(pQuest))
    {
        SetStatus(kAQSkipped, pQuest ? pQuest->GetTITLE() : "?");
        AdvanceSlotStatus(GLAQ_SLOT_SKIPPED);
        return;
    }

    const char* qTitle = pQuest->GetTITLE();
    GLQUESTPROG* pProg = m_pChar->m_cQuestPlay.FindProc(qid);
    if (!pProg)
    {
        SetStatus(kAQAccepting, qTitle);
        BYTE err = GLAQ_ERR_OK;
        if (!AcceptQuestAuthoritative(qid, err))
        {
            SetStatus(kAQSkipped, qTitle);
            AdvanceSlotStatus(GLAQ_SLOT_SKIPPED);
            return;
        }
        pProg = m_pChar->m_cQuestPlay.FindProc(qid);
        if (!pProg)
        {
            AdvanceSlotStatus(GLAQ_SLOT_FAILED);
            return;
        }
        SendState();
    }

    // Reset cycle counters when quest or step changes
    if (m_lastQuestID != qid || m_lastStep != pProg->m_dwSTEP)
    {
        m_lastQuestID = qid;
        m_lastStep = pProg->m_dwSTEP;
        m_spawnCycle = 0;
        m_noMobTimer = 0.0f;
        SendState();
    }

    // 1. Ready to turn in / complete quest?
    if (pProg->CheckCOMPLETE())
    {
        if (!m_pChar->CheckQuestItemReward(pQuest))
        {
            Stop(GLAQ_ERR_INVENTORY_FULL, kAQErrInven);
            return;
        }
        const bool ok = m_pChar->DoQuestProgress(pProg);
        if (ok)
        {
            if (!IsDetachedClient(m_pChar))
            {
                GLMSG::SNETPC_QUEST_COMPLETE_FB msgFB;
                msgFB.dwQID = qid;
                msgFB.emFB = EMQUEST_COMPLETE_FB_OK;
                GLGaeaServer::GetInstance().SENDTOCLIENT(m_pChar->m_dwClientID, &msgFB);
            }
            ++m_completedCount;
            SetStatus(kAQComplete, qTitle);
            CDebugSet::ToFileWithTime("_autoquest.txt", "[AQ-COMPLETE] char=%s(%u) quest=%u '%s'",
                m_pChar->m_szName, m_pChar->m_dwCharID, qid, qTitle);
            AdvanceSlotStatus(GLAQ_SLOT_DONE);
        }
        else
        {
            AdvanceSlotStatus(GLAQ_SLOT_FAILED);
        }
        return;
    }

    GLQUEST_STEP* pStep = pQuest->GetSTEP(pProg->m_dwSTEP);
    if (!pStep || pStep->IsNEED_NPCGUARD() || pStep->IsNEED_DEFENSEZONE())
    {
        SetStatus(kAQSkipped, qTitle);
        AdvanceSlotStatus(GLAQ_SLOT_SKIPPED);
        return;
    }

    // 2. If step conditions are all met, advance to next step
    if (pProg->m_sSTEP_PROG.IsCOMPLETE())
    {
        m_pChar->DoQuestProgress(pProg);
        return;
    }

    // 3. Level step check
    if (pStep->IsNEED_LEVEL() && !pProg->m_sSTEP_PROG.m_bLevel)
    {
        if (m_pChar->m_wLevel >= pStep->m_wLevel)
        {
            m_pChar->DoQuestLevel();
            return;
        }
        SetStatus(kAQSkipped, qTitle);
        AdvanceSlotStatus(GLAQ_SLOT_SKIPPED);
        return;
    }

    // 4. Mob Kill objective
    if (pStep->IsNEED_MOBKILL() && !pProg->m_sSTEP_PROG.m_bMOBKILL_ALL)
    {
        std::vector<DWORD> mobs;
        mobs.push_back(pStep->m_dwNID_MOBKILL);
        if (!HuntTargetMobs(mobs, fElapsedTime, qTitle, pProg->m_sSTEP_PROG.m_dwNUM_MOBKILL, pStep->m_dwNUM_MOBKILL, false))
        {
            SetStatus(kAQSkipped, qTitle);
            AdvanceSlotStatus(GLAQ_SLOT_SKIPPED);
        }
        return;
    }

    // 5. Mob-generated Quest Item collection objective
    if (pStep->IsNEED_QITEM() && !pProg->m_sSTEP_PROG.m_bQITEM)
    {
        std::vector<DWORD> mobs;
        for (size_t i = 0; i < pStep->m_vecMOBGEN_QITEM.size(); ++i)
        {
            const SGENQUESTITEM& gen = pStep->m_vecMOBGEN_QITEM[i];
            const DWORD have = pProg->m_sINVENTORY.CountTurnItem(gen.sNID);
            if (have >= gen.wNUM) continue;
            for (size_t m = 0; m < gen.vecGEN_MOB.size(); ++m)
            {
                const DWORD mobID = gen.vecGEN_MOB[m];
                if (std::find(mobs.begin(), mobs.end(), mobID) == mobs.end())
                    mobs.push_back(mobID);
            }
        }
        if (mobs.empty())
        {
            pProg->m_sSTEP_PROG.m_bQITEM = true;
            m_pChar->DoQuestProgress(pProg);
            return;
        }
        if (!HuntTargetMobs(mobs, fElapsedTime, qTitle, 0, 0, true))
        {
            SetStatus(kAQSkipped, qTitle);
            AdvanceSlotStatus(GLAQ_SLOT_SKIPPED);
        }
        return;
    }

    // Throttle non-combat movement / NPC interactions to 0.35s
    m_logicTimer += fElapsedTime;
    if (m_logicTimer < 0.35f) return;
    m_logicTimer = 0.0f;

    // 6. Reach Zone objective
    if (pStep->IsNEED_REACHZONE() && !pProg->m_sSTEP_PROG.m_bREACH_ZONE)
    {
        GLLandMan* targetLand = GLGaeaServer::GetInstance().GetByMapID(pStep->m_sMAPID_REACH);
        if (!GLAutoQuestIndex::IsNormalPlayableMap(targetLand))
        {
            SetStatus(kAQSkipped, qTitle);
            AdvanceSlotStatus(GLAQ_SLOT_SKIPPED);
            return;
        }

        D3DXVECTOR3 targetPos(0, 0, 0);
        targetLand->GetMapAxisInfo().MapPos2MiniPos(pStep->m_wPOSX_REACH, pStep->m_wPOSY_REACH, targetPos.x, targetPos.z);

        if (m_pChar->m_sMapID != pStep->m_sMAPID_REACH)
        {
            SetStatus(kAQWarping, qTitle);
            SafeWarpTo(pStep->m_sMAPID_REACH, targetPos);
            return;
        }

        SetStatus(kAQMoving, qTitle);
        const float reachRad = (std::max)(static_cast<float>(pStep->m_wRADIUS_REACH), 35.0f);
        if (DistSq2D(m_pChar->GetPosition(), targetPos) <= reachRad * reachRad)
        {
            m_pChar->DoQuestReachZone();
        }
        else
        {
            WalkToward(targetPos);
        }
        return;
    }

    // 7. NPC Talk objective
    if (pStep->IsNEED_NPCTALK() && !pProg->m_sSTEP_PROG.m_bTALK)
    {
        SNATIVEID npcMap(false);
        D3DXVECTOR3 npcPos(0, 0, 0);
        if (!GLAutoQuestIndex::GetInstance().FindSpawnLocation(
                SNATIVEID(pStep->m_dwNID_NPCTALK), m_pChar->m_sMapID, m_pChar->GetPosition(), npcMap, npcPos, 0))
        {
            SetStatus(kAQSkipped, qTitle);
            AdvanceSlotStatus(GLAQ_SLOT_SKIPPED);
            return;
        }

        if (m_pChar->m_sMapID != npcMap)
        {
            SetStatus(kAQWarping, qTitle);
            SafeWarpTo(npcMap, npcPos);
            return;
        }

        SetStatus(kAQTalking, qTitle);
        if (DistSq2D(m_pChar->GetPosition(), npcPos) > 2500.0f) // > 50 units
        {
            WalkToward(npcPos);
            return;
        }

        // Arrived at NPC -> complete NPC talk step authoritatively
        pProg->m_sSTEP_PROG.m_bTALK = true;
        if (!IsDetachedClient(m_pChar))
        {
            GLMSG::SNET_QUEST_STEP_NPC_TALK_FB talkFB;
            talkFB.dwQID = qid;
            talkFB.dwQSTEP = pProg->m_dwSTEP;
            GLGaeaServer::GetInstance().SENDTOCLIENT(m_pChar->m_dwClientID, &talkFB);
        }
        m_pChar->DoQuestProgress(pProg);
        return;
    }
}
