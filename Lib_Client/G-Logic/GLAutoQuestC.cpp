#include "stdafx.h"
#include "./GLAutoQuestC.h"
#include "./GLCharacter.h"
#include "./GLQuest.h"
#include "./GLQuestMan.h"
#include "../DxGlobalStage.h"
#include "../../Lib_ClientUI/Interface/InnerInterface.h"
#include "../../Lib_ClientUI/Interface/UITextControl.h"
#include <algorithm>

namespace
{
    const char* const kAQClientIdle = "\xBE\xC3\xE9\xCD\xC1\xE3\xAA\xE9\xA7\xD2\xB9\x20\x28\xE0\xC5\xD7\xCD\xA1\x20\x35\x2D\x31\x30\x20\xE0\xA4\xC7\xCA\xE1\xC5\xE9\xC7\xA1\xB4\xE0\xC3\xD4\xE8\xC1\x29";
}

GLAutoQuestC::GLAutoQuestC(GLCharacter* pChar)
    : m_pChar(pChar)
    , m_active(false)
    , m_currentIndex(0)
    , m_errorCode(GLAQ_ERR_OK)
    , m_completedCount(0)
    , m_statusText(kAQClientIdle)
    , m_stateTick(0)
    , m_catalogTick(0)
{
}

GLAutoQuestC::~GLAutoQuestC()
{
}

void GLAutoQuestC::Reset()
{
    m_active = false;
    m_currentIndex = 0;
    m_errorCode = GLAQ_ERR_OK;
    m_completedCount = 0;
    m_statusText = kAQClientIdle;
    m_catalog.clear();
    m_catalogStaging.clear();
    m_queue.clear();
    ++m_stateTick;
    ++m_catalogTick;
}

void GLAutoQuestC::QueryCatalog()
{
    GLMSG::SNETPC_AUTOQUEST_REQ req;
    req.action = GLAQ_REQ_QUERY;
    NETSENDTOFIELD(&req);
}

void GLAutoQuestC::SendQueueToServer()
{
    GLMSG::SNETPC_AUTOQUEST_REQ req;
    req.action = GLAQ_REQ_SET_QUEUE;
    const size_t n = (std::min<size_t>)(m_queue.size(), GLAUTOQUEST_MAX_QUEUE);
    req.queueCount = static_cast<BYTE>(n);
    for (size_t i = 0; i < n; ++i) req.queueIds[i] = m_queue[i].questID;
    NETSENDTOFIELD(&req);
}

void GLAutoQuestC::AutoFill(int count)
{
    GLMSG::SNETPC_AUTOQUEST_REQ req;
    req.action = (count <= 5) ? GLAQ_REQ_AUTO_FILL_5 : GLAQ_REQ_AUTO_FILL_10;
    NETSENDTOFIELD(&req);
}

void GLAutoQuestC::Start()
{
    GLMSG::SNETPC_AUTOQUEST_REQ req;
    req.action = GLAQ_REQ_START;
    const size_t n = (std::min<size_t>)(m_queue.size(), GLAUTOQUEST_MAX_QUEUE);
    req.queueCount = static_cast<BYTE>(n);
    for (size_t i = 0; i < n; ++i) req.queueIds[i] = m_queue[i].questID;
    NETSENDTOFIELD(&req);
}

void GLAutoQuestC::Stop()
{
    GLMSG::SNETPC_AUTOQUEST_REQ req;
    req.action = GLAQ_REQ_STOP;
    NETSENDTOFIELD(&req);
}

bool GLAutoQuestC::IsInQueue(DWORD questID) const
{
    for (size_t i = 0; i < m_queue.size(); ++i)
        if (m_queue[i].questID == questID) return true;
    return false;
}

bool GLAutoQuestC::AddToQueue(DWORD questID)
{
    if (m_active || questID == UINT_MAX) return false;
    if (m_queue.size() >= GLAUTOQUEST_MAX_QUEUE) return false;
    if (IsInQueue(questID)) return false;
    m_queue.push_back(QueueSlot(questID, GLAQ_SLOT_PENDING));
    ++m_stateTick;
    SendQueueToServer();
    return true;
}

bool GLAutoQuestC::RemoveFromQueue(size_t index)
{
    if (m_active || index >= m_queue.size()) return false;
    m_queue.erase(m_queue.begin() + index);
    ++m_stateTick;
    SendQueueToServer();
    return true;
}

bool GLAutoQuestC::MoveQueueItem(size_t index, int delta)
{
    if (m_active || index >= m_queue.size()) return false;
    const int next = static_cast<int>(index) + delta;
    if (next < 0 || next >= static_cast<int>(m_queue.size())) return false;
    std::swap(m_queue[index], m_queue[static_cast<size_t>(next)]);
    ++m_stateTick;
    SendQueueToServer();
    return true;
}

void GLAutoQuestC::ClearQueue()
{
    if (m_active) return;
    m_queue.clear();
    ++m_stateTick;
    SendQueueToServer();
}

std::string GLAutoQuestC::GetQuestTitle(DWORD questID) const
{
    for (size_t i = 0; i < m_catalog.size(); ++i)
    {
        if (m_catalog[i].questID == questID && m_catalog[i].title[0])
            return std::string(m_catalog[i].title);
    }
    GLQUEST* pQuest = GLQuestMan::GetInstance().Find(questID);
    if (pQuest && pQuest->GetTITLE()[0])
        return std::string(pQuest->GetTITLE());
    char buf[32] = {};
    sprintf_s(buf, "Quest #%u", questID);
    return std::string(buf);
}

void GLAutoQuestC::MsgProcess(NET_MSG_GENERIC* nmg)
{
    if (!nmg) return;

    if (nmg->nType == NET_MSG_GCTRL_AUTOQUEST_CATALOG &&
        nmg->dwSize == sizeof(GLMSG::SNETPC_AUTOQUEST_CATALOG))
    {
        const GLMSG::SNETPC_AUTOQUEST_CATALOG* msg =
            reinterpret_cast<const GLMSG::SNETPC_AUTOQUEST_CATALOG*>(nmg);
        if (msg->version != GLAUTOQUEST_WIRE_VERSION) return;

        if (msg->pageIndex == 0) m_catalogStaging.clear();
        const WORD n = (std::min<WORD>)(msg->entryCount, GLAUTOQUEST_CATALOG_BATCH);
        for (WORD i = 0; i < n; ++i)
            m_catalogStaging.push_back(msg->entries[i]);

        if (msg->pageIndex + 1 >= msg->totalPages)
        {
            m_catalog.swap(m_catalogStaging);
            m_catalogStaging.clear();
            ++m_catalogTick;
        }
        return;
    }

    if (nmg->nType == NET_MSG_GCTRL_AUTOQUEST_STATE &&
        nmg->dwSize == sizeof(GLMSG::SNETPC_AUTOQUEST_STATE))
    {
        const GLMSG::SNETPC_AUTOQUEST_STATE* msg =
            reinterpret_cast<const GLMSG::SNETPC_AUTOQUEST_STATE*>(nmg);
        if (msg->version != GLAUTOQUEST_WIRE_VERSION) return;

        const bool wasActive = m_active;
        const BYTE prevErr = m_errorCode;

        m_active = (msg->active != FALSE);
        m_currentIndex = msg->currentIndex;
        m_errorCode = msg->errorCode;
        m_completedCount = msg->completedCount;

        m_queue.clear();
        const BYTE n = (std::min<BYTE>)(msg->queueCount, GLAUTOQUEST_MAX_QUEUE);
        for (BYTE i = 0; i < n; ++i)
        {
            if (msg->queueIds[i] != UINT_MAX)
                m_queue.push_back(QueueSlot(msg->queueIds[i], msg->queueStatus[i]));
        }

        char safeStatus[GLAUTOQUEST_STATUS_BYTES] = {};
        StringCchCopyA(safeStatus, GLAUTOQUEST_STATUS_BYTES, msg->statusText);
        m_statusText = safeStatus[0] ? safeStatus : kAQClientIdle;
        ++m_stateTick;

        // Print notable notifications to chat box
        if (safeStatus[0] &&
            ((wasActive && !m_active) || (m_errorCode != GLAQ_ERR_OK && m_errorCode != prevErr)))
        {
            const D3DCOLOR col = (m_errorCode == GLAQ_ERR_ALL_DONE || m_errorCode == GLAQ_ERR_OK)
                ? NS_UITEXTCOLOR::PALEGREEN : NS_UITEXTCOLOR::ORANGE;
            CInnerInterface::GetInstance().PrintMsgText(col, "[AutoQuest] %s", safeStatus);
        }
    }
}
