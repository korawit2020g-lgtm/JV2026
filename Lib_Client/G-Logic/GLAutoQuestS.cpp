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
#include "../../Lib_Engine/DxOctree/DxLandGateMan.h"
#include <algorithm>
#include <cmath>
#include <cstdarg>

namespace
{
    const char* const kAQIdle       = "\xBE\xC3\xE9\xCD\xC1\xE3\xAA\xE9\xA7\xD2\xB9\x20\x28\xE0\xC5\xD7\xCD\xA1\x20\x35\x2D\x31\x30\x20\xE0\xA4\xC7\xCA\xE1\xC5\xE9\xC7\xA1\xB4\xE0\xC3\xD4\xE8\xC1\x29";
    const char* const kAQAccepting  = "\xA1\xD3\xC5\xD1\xA7\xC3\xD1\xBA\xE0\xA4\xC7\xCA\x3A\x20\x25\x73";
    const char* const kAQWalkAccept = "\xA1\xD3\xC5\xD1\xA7\xE0\xB4\xD4\xB9\xE4\xBB\xCB\xD2\x20\x4E\x50\x43\x20\xC3\xD1\xBA\xE0\xA4\xC7\xCA\x3A\x20\x25\x73";
    const char* const kAQWalkGate   = "\xA1\xD3\xC5\xD1\xA7\xE0\xB4\xD4\xB9\xE4\xBB\xE0\xA1\xB5\xE0\xBB\xC5\xD5\xE8\xC2\xB9\xE1\xC1\xBE\x20\x28\x25\x75\x2F\x25\x75\x29\x3A\x20\x25\x73";
    const char* const kAQEnterGate  = "\xA1\xD3\xC5\xD1\xA7\xBC\xE8\xD2\xB9\xE0\xA1\xB5\xE0\xBB\xC5\xD5\xE8\xC2\xB9\xE1\xC1\xBE\x3A\x20\x25\x73";
    const char* const kAQWalkMob    = "\xA1\xD3\xC5\xD1\xA7\xE0\xB4\xD4\xB9\xE4\xBB\xA8\xD8\xB4\xC1\xCD\xB9\xE0\xA4\xC7\xCA\x3A\x20\x25\x73";
    const char* const kAQGateLocked = "\xC2\xD1\xA7\xE4\xC1\xE8\xBC\xE8\xD2\xB9\xE0\xA7\xD7\xE8\xCD\xB9\xE4\xA2\xE0\xA2\xE9\xD2\xE1\xC1\xBE\x20\x28\xE0\xC5\xE0\xC7\xC5\x2F\xE0\xA4\xC7\xCA\xBC\xE8\xD2\xB9\xB7\xD2\xA7\x29\x3A\x20\x25\x73";
    const char* const kAQNoPath     = "\xE4\xC1\xE8\xBE\xBA\xE0\xCA\xE9\xB9\xB7\xD2\xA7\xE0\xA1\xB5\xE4\xBB\xC2\xD1\xA7\xE1\xC1\xBE\xE0\xA4\xC7\xCA\x3A\x20\x25\x73";
    const char* const kAQHunting    = "\xA1\xD3\xC5\xD1\xA7\xB5\xD5\xC1\xCD\xB9\xE0\xA4\xC7\xCA\x20\x28\x25\x75\x2F\x25\x75\x29\x3A\x20\x25\x73";
    const char* const kAQCollect    = "\xA1\xD3\xC5\xD1\xA7\xCB\xD2\xA2\xCD\xA7\xE0\xA4\xC7\xCA\x3A\x20\x25\x73";
    const char* const kAQTalking    = "\xA1\xD3\xC5\xD1\xA7\xE0\xB4\xD4\xB9\xE4\xBB\xA4\xD8\xC2\x20\x4E\x50\x43\x3A\x20\x25\x73";
    const char* const kAQMoving     = "\xA1\xD3\xC5\xD1\xA7\xE0\xB4\xD4\xB9\xE4\xBB\xA8\xD8\xB4\xCB\xC1\xD2\xC2\xE0\xA4\xC7\xCA\x3A\x20\x25\x73";
    const char* const kAQComplete   = "\xCA\xE8\xA7\xE0\xA4\xC7\xCA\xCA\xD3\xE0\xC3\xE7\xA8\x3A\x20\x25\x73";
    const char* const kAQAllDone    = "\xB7\xD3\xCD\xCD\xE2\xB5\xE9\xE0\xA4\xC7\xCA\xA4\xC3\xBA\xB5\xD2\xC1\xA4\xD4\xC7\xE1\xC5\xE9\xC7\x20\x28\x25\x75\x20\xE0\xA4\xC7\xCA\x29";
    const char* const kAQStopped    = "\xCB\xC2\xD8\xB4\xCD\xCD\xE2\xB5\xE9\xE0\xA4\xC7\xCA\xE1\xC5\xE9\xC7";
    const char* const kAQErrEmpty   = "\xA1\xC3\xD8\xB3\xD2\xE0\xC5\xD7\xCD\xA1\xE0\xA4\xC7\xCA\xE0\xA2\xE9\xD2\xA4\xD4\xC7\xCD\xC2\xE8\xD2\xA7\xB9\xE9\xCD\xC2\x20\x31\x20\xE0\xA4\xC7\xCA";
    const char* const kAQErrMap     = "\xE1\xC1\xBE\xB9\xD5\xE9\xE4\xC1\xE8\xCD\xB9\xD8\xAD\xD2\xB5\xE3\xCB\xE9\xE3\xAA\xE9\xCD\xCD\xE2\xB5\xE9\xE0\xA4\xC7\xCA\x20\x28\xE3\xAA\xE9\xE4\xB4\xE9\xE0\xA9\xBE\xD2\xD0\xE1\xC1\xBE\xBB\xA1\xB5\xD4\x29";
    const char* const kAQErrInven   = "\xA1\xC3\xD0\xE0\xBB\xEB\xD2\xE0\xB5\xE7\xC1\x21\x20\xCB\xC2\xD8\xB4\xCD\xCD\xE2\xB5\xE9\xE0\xA4\xC7\xCA\xAA\xD1\xE8\xC7\xA4\xC3\xD2\xC7\x20\xA1\xC3\xD8\xB3\xD2\xE0\xA4\xC5\xD5\xC2\xC3\xEC\xAA\xE8\xCD\xA7\xE0\xA1\xE7\xBA\xA2\xCD\xA7";
    const char* const kAQErrDead    = "\xB5\xD1\xC7\xC5\xD0\xA4\xC3\xE0\xCA\xD5\xC2\xAA\xD5\xC7\xD4\xB5\x20\xCB\xC2\xD8\xB4\xCD\xCD\xE2\xB5\xE9\xE0\xA4\xC7\xCA\xE1\xC5\xE9\xC7";
    const char* const kAQErrShop    = "\xA1\xC3\xD8\xB3\xD2\xBB\xD4\xB4\xC3\xE9\xD2\xB9\xA4\xE9\xD2\xCA\xE8\xC7\xB9\xB5\xD1\xC7\xA1\xE8\xCD\xB9\xE3\xAA\xE9\xCD\xCD\xE2\xB5\xE9\xE0\xA4\xC7\xCA";
    const char* const kAQSkipped    = "\xA2\xE9\xD2\xC1\xE0\xA4\xC7\xCA\xB7\xD5\xE8\xE4\xC1\xE8\xC3\xCD\xA7\xC3\xD1\xBA\x2F\xE4\xC1\xE8\xBC\xE8\xD2\xB9\xE0\xA7\xD7\xE8\xCD\xB9\xE4\xA2\x3A\x20\x25\x73";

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
    , m_navMode(GLAQ_NAV_NONE)
    , m_navMap(false)
    , m_navPos(0, 0, 0)
    , m_logicTimer(0.0f)
    , m_syncTimer(0.0f)
    , m_navPushCooldown(0.0f)
    , m_gateCooldown(0.0f)
    , m_noMobTimer(0.0f)
    , m_walkStuckTimer(0.0f)
    , m_walkDetourSide(1)
    , m_spawnCycle(0)
    , m_lastMapID(false)
    , m_anchorPos(0, 0, 0)
    , m_lastMoveGoal(0, 0, 0)
    , m_lastWalkPos(0, 0, 0)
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
    ClearNavDirective();
    m_logicTimer = 0.0f;
    m_syncTimer = 0.0f;
    m_navPushCooldown = 0.0f;
    m_gateCooldown = 0.0f;
    m_noMobTimer = 0.0f;
    m_walkStuckTimer = 0.0f;
    m_spawnCycle = 0;
    m_lastMapID = SNATIVEID(false);
    m_lastQuestID = UINT_MAX;
    m_lastStep = UINT_MAX;
}

void GLAutoQuestS::ClearNavDirective()
{
    m_navMode = GLAQ_NAV_NONE;
    m_navMap = SNATIVEID(false);
    m_navPos = D3DXVECTOR3(0, 0, 0);
    m_navMobIDs.clear();
}

void GLAutoQuestS::OnClientLandIn()
{
    if (!m_active || !m_pChar) return;
    m_lastMapID = m_pChar->m_sMapID;
    m_gateCooldown = 0.15f;
    m_logicTimer = 0.35f;
    m_syncTimer = 0.0f;
    m_navPushCooldown = 0.0f;
    m_walkStuckTimer = 0.0f;
    m_lastMoveGoal = m_pChar->GetPosition();
    m_lastWalkPos = m_pChar->GetPosition();
    ClearNavDirective();
    SendState();
}

void GLAutoQuestS::UpdateNavDirective(BYTE mode, SNATIVEID mapID, const D3DXVECTOR3& pos, const std::vector<DWORD>* mobIDs)
{
    std::vector<DWORD> nextMobs;
    if (mobIDs)
    {
        for (size_t i = 0; i < mobIDs->size() && i < GLAUTOQUEST_MAX_NAV_MOBS; ++i)
            nextMobs.push_back((*mobIDs)[i]);
    }
    const bool structuralChange = (m_navMode != mode) || (m_navMap != mapID) || (m_navMobIDs != nextMobs);
    const float posDeltaSq = DistSq2D(m_navPos, pos);
    const bool bigJump = (posDeltaSq > 10000.0f); // > 100 units (e.g. target died -> new nearest mob across map)
    const bool movedEnough = (mode == GLAQ_NAV_HUNT)
        ? (posDeltaSq > 1600.0f && m_navPushCooldown <= 0.0f) // > 40 units with 0.25s throttle
        : (posDeltaSq > 225.0f);

    if (structuralChange || bigJump || movedEnough)
    {
        m_navMode = mode;
        m_navMap = mapID;
        m_navPos = pos;
        m_navMobIDs.swap(nextMobs);
        SendState();
        m_syncTimer = 0.0f;
        m_navPushCooldown = 0.25f;
    }
    else
    {
        m_navMode = mode;
        m_navMap = mapID;
        m_navMobIDs.swap(nextMobs);
    }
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
    ClearNavDirective();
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

    if (m_pChar->m_cQuestPlay.FindProc(questID) != NULL)
    {
        outInProgress = true;
        outReqLevel = (pQuest->m_sSTARTOPT.wLEVEL != USHRT_MAX) ? pQuest->m_sSTARTOPT.wLEVEL : 0;
        return true;
    }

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

    const std::vector<GLAutoQuestIndex::QuestGiverInfo>* givers = GLAutoQuestIndex::GetInstance().GetQuestGivers(questID);
    if (givers && !givers->empty())
    {
        for (size_t i = 0; i < givers->size(); ++i)
        {
            SNpcTalk* pTalk = (*givers)[i].pTalk;
            if (!pTalk) continue;
            if (pTalk->DoTEST(m_pChar, (*givers)[i].startSlotIndex))
            {
                SNATIVEID npcMap(false);
                D3DXVECTOR3 npcPos(0, 0, 0);
                bool locked = false;
                if (!GLAutoQuestIndex::GetInstance().FindBestReachableSpawn(
                        m_pChar, (*givers)[i].npcID, npcMap, npcPos, 0, locked))
                    continue;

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
            msg.entries[count++] = entries[i];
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

    msg.navMode = m_active ? m_navMode : GLAQ_NAV_NONE;
    msg.navMap = m_navMap;
    msg.navPos = m_navPos;
    msg.navMobCount = static_cast<BYTE>((std::min<size_t>)(m_navMobIDs.size(), GLAUTOQUEST_MAX_NAV_MOBS));
    for (size_t i = 0; i < msg.navMobCount; ++i)
        msg.navMobIDs[i] = m_navMobIDs[i];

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
        m_queue.push_back(QueueItem(entries[i].questID));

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
        ClearNavDirective();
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
        ClearNavDirective();
        AutoFillQueue(5);
        SendCatalog();
        SendState();
        break;

    case GLAQ_REQ_AUTO_FILL_10:
        m_active = false;
        ClearNavDirective();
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

        if (!HasPendingQueue())
        {
            for (size_t i = 0; i < m_queue.size(); ++i) m_queue[i].status = GLAQ_SLOT_PENDING;
            m_currentIndex = 0;
            m_completedCount = 0;
        }

        m_active = true;
        m_errorCode = GLAQ_ERR_OK;
        ClearNavDirective();
        m_logicTimer = 0.35f;
        m_syncTimer = 0.0f;
        m_navPushCooldown = 0.0f;
        m_gateCooldown = 0.0f;
        m_noMobTimer = 0.0f;
        m_walkStuckTimer = 0.0f;
        m_spawnCycle = 0;
        m_lastMapID = m_pChar->m_sMapID;
        m_anchorPos = m_pChar->GetPosition();
        m_lastWalkPos = m_pChar->GetPosition();
        m_lastQuestID = UINT_MAX;
        m_lastStep = UINT_MAX;

        CDebugSet::ToFileWithTime("_autoquest.txt", "[AQ-START] char=%s(%u) queue=%u map=(%u,%u)",
            m_pChar->m_szName, m_pChar->m_dwCharID, static_cast<unsigned>(m_queue.size()),
            m_pChar->m_sMapID.wMainID, m_pChar->m_sMapID.wSubID);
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

    CDebugSet::ToFileWithTime("_autoquest.txt", "[AQ-ACCEPT] char=%s(%u) quest=%u '%s' at map=(%u,%u)",
        m_pChar->m_szName, m_pChar->m_dwCharID, questID, pQuest->GetTITLE(),
        m_pChar->m_sMapID.wMainID, m_pChar->m_sMapID.wSubID);
    outError = GLAQ_ERR_OK;
    return true;
}

bool GLAutoQuestS::WalkToward(const D3DXVECTOR3& targetPos, float fElapsedTime)
{
    if (!m_pChar || !m_pChar->m_pLandMan) return false;

    // Online player: push walk directive to Client so Client visually runs via LargeMapMoveTo!
    if (!IsDetachedClient(m_pChar))
    {
        UpdateNavDirective(GLAQ_NAV_WALK, m_pChar->m_sMapID, targetPos, NULL);
        return true;
    }

    // Offline-detached player: drive walking directly on Field Server
    const D3DXVECTOR3 curPos = m_pChar->GetPosition();
    m_walkStuckTimer += fElapsedTime;
    if (m_walkStuckTimer >= 1.5f)
    {
        if (DistSq2D(curPos, m_lastWalkPos) < 25.0f && DistSq2D(curPos, targetPos) > 1600.0f)
        {
            D3DXVECTOR3 dir = targetPos - curPos;
            dir.y = 0.0f;
            if (D3DXVec3LengthSq(&dir) > 1.0f)
            {
                D3DXVec3Normalize(&dir, &dir);
                D3DXVECTOR3 perp(-dir.z * static_cast<float>(m_walkDetourSide), 0.0f, dir.x * static_cast<float>(m_walkDetourSide));
                m_walkDetourSide = -m_walkDetourSide;
                D3DXVECTOR3 detour = curPos + perp * 45.0f + dir * 15.0f;
                detour.y = curPos.y;
                GLMSG::SNETPC_GOTO req;
                req.vCurPos = curPos;
                req.vTarPos = detour;
                req.dwActState = EM_ACT_RUN;
                m_pChar->ServerBotAction(reinterpret_cast<NET_MSG_GENERIC*>(&req));
                m_lastMoveGoal = detour;
            }
        }
        m_lastWalkPos = curPos;
        m_walkStuckTimer = 0.0f;
    }

    if (m_pChar->IsAction(GLAT_MOVE) && DistSq2D(targetPos, m_lastMoveGoal) < 36.0f)
        return true;

    GLMSG::SNETPC_GOTO req;
    req.vCurPos = curPos;
    req.vTarPos = targetPos;
    req.dwActState = EM_ACT_RUN;
    if (SUCCEEDED(m_pChar->ServerBotAction(reinterpret_cast<NET_MSG_GENERIC*>(&req))))
    {
        m_lastMoveGoal = targetPos;
        return true;
    }
    return false;
}

bool GLAutoQuestS::StepThroughGate(const GLAutoQuestIndex::GateEdge& edge, const char* questTitle)
{
    if (!m_pChar || !m_pChar->m_pLandMan || m_gateCooldown > 0.0f) return false;

    bool locked = false;
    if (!GLAutoQuestIndex::CanEnterMap(m_pChar, edge.toMap, locked))
        return false;

    SetStatus(kAQEnterGate, questTitle ? questTitle : "");
    ClearNavDirective();

    GLGaeaServer& server = GLGaeaServer::GetInstance();
    if (!IsDetachedClient(m_pChar))
    {
        DxLandGateMan& gateMan = m_pChar->m_pLandMan->GetLandGateMan();
        PDXLANDGATE pGate = gateMan.FindLandGate(edge.gateID);
        if (!pGate) return false;

        PDXLANDGATE detected = gateMan.DetectGate(m_pChar->GetPosition());
        if (detected != pGate)
        {
            WalkToward((pGate->GetMin() + pGate->GetMax()) * 0.5f, 0.0f);
            return false;
        }

        GLMSG::SNETREQ_GATEOUT_REQ gateReq;
        gateReq.dwGateID = edge.gateID;
        gateReq.dwToIndex = edge.toIndex;
        if (!server.RequestGateOutReq(m_pChar->m_dwClientID, m_pChar->m_dwGaeaID, &gateReq))
            return false;

        m_gateCooldown = 3.0f;
        GLBotCombatDriver::Forget(m_pChar->m_dwGaeaID);
        SendState();
        CDebugSet::ToFileWithTime("_autoquest.txt",
            "[AQ-GATE-ONLINE] char=%s(%u) gate=%u idx=%u from=(%u,%u) to=(%u,%u)",
            m_pChar->m_szName, m_pChar->m_dwCharID, edge.gateID, edge.toIndex,
            edge.fromMap.wMainID, edge.fromMap.wSubID, edge.toMap.wMainID, edge.toMap.wSubID);
        return true;
    }
    else
    {
        if (!server.RequestInvenRecallThisSvr(m_pChar, edge.toMap, edge.toGateID, D3DXVECTOR3(0, 0, 0)))
            return false;

        for (int i = 0; i < EMBLOW_MULTI; ++i) m_pChar->DISABLEBLOW(i);
        for (int i = 0; i < SKILLFACT_SIZE; ++i) m_pChar->DISABLESKEFF(i);
        m_pChar->DISABLEALLLANDEFF();
        m_pChar->m_sPETSKILLFACT_A.RESET();
        m_pChar->m_sPETSKILLFACT_B.RESET();
        m_pChar->ResetAction();
        GLBotCombatDriver::Forget(m_pChar->m_dwGaeaID);

        if (m_pChar->m_pAutoPilot && m_pChar->m_pAutoPilot->m_bActive)
        {
            m_pChar->m_pAutoPilot->m_sMap = m_pChar->m_sMapID;
            m_pChar->m_pAutoPilot->m_vPos = m_pChar->m_vPos;
        }

        m_gateCooldown = 1.5f;
        m_lastMapID = m_pChar->m_sMapID;
        m_lastMoveGoal = m_pChar->m_vPos;
        m_lastWalkPos = m_pChar->m_vPos;
        CDebugSet::ToFileWithTime("_autoquest.txt",
            "[AQ-GATE-OFFLINE] char=%s(%u) gate=%u->%u from=(%u,%u) to=(%u,%u)",
            m_pChar->m_szName, m_pChar->m_dwCharID, edge.gateID, edge.toGateID,
            edge.fromMap.wMainID, edge.fromMap.wSubID, edge.toMap.wMainID, edge.toMap.wSubID);
        return true;
    }
}

GLAutoQuestS::NavResult GLAutoQuestS::NavigateToMapAndPos(SNATIVEID targetMap, const D3DXVECTOR3& targetPos,
    float arriveRadius, const char* questTitle, const char* onMapStatusFmt, float fElapsedTime)
{
    if (!m_pChar || !m_pChar->m_pLandMan) return NAV_NO_PATH;

    if (m_pChar->m_sMapID != targetMap)
    {
        std::vector<GLAutoQuestIndex::GateEdge> path;
        bool locked = false;
        if (!GLAutoQuestIndex::GetInstance().FindGatePath(m_pChar, m_pChar->m_sMapID, targetMap, path, locked))
            return locked ? NAV_GATE_LOCKED : NAV_NO_PATH;
        if (path.empty()) return NAV_NO_PATH;

        const GLAutoQuestIndex::GateEdge& nextGate = path[0];
        const D3DXVECTOR3 curPos = m_pChar->GetPosition();

        DxLandGateMan& gateMan = m_pChar->m_pLandMan->GetLandGateMan();
        PDXLANDGATE pGate = gateMan.FindLandGate(nextGate.gateID);
        const bool insideGate = (pGate && (gateMan.DetectGate(curPos) == pGate || pGate->IsDetectDivision(curPos)));

        if (insideGate || (IsDetachedClient(m_pChar) && DistSq2D(curPos, nextGate.gatePos) <= 2500.0f))
        {
            StepThroughGate(nextGate, questTitle);
            return NAV_WALKING;
        }

        SetStatus(kAQWalkGate, 1u, static_cast<unsigned>(path.size()), questTitle ? questTitle : "");
        const D3DXVECTOR3 walkGoal = pGate ? ((pGate->GetMin() + pGate->GetMax()) * 0.5f) : nextGate.gatePos;
        WalkToward(walkGoal, fElapsedTime);
        return NAV_WALKING;
    }

    const D3DXVECTOR3 curPos = m_pChar->GetPosition();
    if (DistSq2D(curPos, targetPos) <= arriveRadius * arriveRadius)
    {
        ClearNavDirective();
        return NAV_ARRIVED;
    }

    if (onMapStatusFmt)
        SetStatus(onMapStatusFmt, questTitle ? questTitle : "");
    WalkToward(targetPos, fElapsedTime);
    return NAV_WALKING;
}

bool GLAutoQuestS::FindNearestLiveTargetMob(const std::vector<DWORD>& mobIDs, D3DXVECTOR3& outPos, DWORD& outGlobID) const
{
    outGlobID = UINT_MAX;
    if (!m_pChar || !m_pChar->m_pLandMan || mobIDs.empty()) return false;

    const D3DXVECTOR3 curPos = m_pChar->GetPosition();
    float bestDist2 = FLT_MAX;
    bool found = false;

    auto scanList = [&](GLCROWLIST* pList)
    {
        if (!pList) return;
        for (GLCROWNODE* pNode = pList->m_pHead; pNode != NULL; pNode = pNode->pNext)
        {
            PGLCROW pCrow = pNode->Data;
            if (!pCrow) continue;
            if (pCrow->GetCrow() != CROW_MOB) continue;
            if (!pCrow->IsValidBody() || pCrow->IsDie() || pCrow->GetNowHP() == 0) continue;
            if (pCrow->IsAction(GLAT_DIE) || pCrow->IsAction(GLAT_FALLING)) continue;

            const DWORD nid = pCrow->m_sNativeID.dwID;
            bool match = false;
            for (size_t i = 0; i < mobIDs.size(); ++i)
            {
                if (mobIDs[i] == nid) { match = true; break; }
            }
            if (!match) continue;

            const D3DXVECTOR3 pos = pCrow->GetPosition();
            if (!std::isfinite(pos.x) || !std::isfinite(pos.y) || !std::isfinite(pos.z)) continue;

            const float d2 = DistSq2D(curPos, pos);
            if (d2 < bestDist2)
            {
                bestDist2 = d2;
                outPos = pos;
                outGlobID = pCrow->GetCtrlID();
                found = true;
            }
        }
    };

    // Scan ALL live monsters and bosses across the ENTIRE current map (zero range limit)
    scanList(m_pChar->m_pLandMan->GetGlobCrowList());
    scanList(m_pChar->m_pLandMan->GetGlobBossCrowList());
    return found;
}

bool GLAutoQuestS::HuntTargetMobs(const std::vector<DWORD>& mobIDs, float fElapsedTime,
    const char* questTitle, DWORD killCur, DWORD killNeed, bool isItemCollect, bool& outLockedByReq)
{
    outLockedByReq = false;
    if (mobIDs.empty() || !m_pChar || !m_pChar->m_pLandMan) return false;

    const SNATIVEID curMap = m_pChar->m_sMapID;
    const D3DXVECTOR3 curPos = m_pChar->GetPosition();

    // 1. Scan ENTIRE current map for the nearest LIVE matching monster/boss first!
    //    This handles both normal mobs and dynamically spawned bosses at any distance on the map.
    D3DXVECTOR3 livePos(0, 0, 0);
    DWORD liveGlobID = UINT_MAX;
    if (FindNearestLiveTargetMob(mobIDs, livePos, liveGlobID))
    {
        m_noMobTimer = 0.0f;
        if (isItemCollect)
            SetStatus(kAQCollect, questTitle ? questTitle : "");
        else
            SetStatus(kAQHunting, killCur, killNeed, questTitle ? questTitle : "");

        // Online player: push exact nearest live mob/boss coordinates to Client immediately!
        if (!IsDetachedClient(m_pChar))
        {
            UpdateNavDirective(GLAQ_NAV_HUNT, curMap, livePos, &mobIDs);
            return true;
        }

        // Offline-detached player: engage directly with full-map filtered combat driver
        GLAutoPilotConfig cfg;
        if (m_pChar->m_pAutoPilot) cfg = m_pChar->m_pAutoPilot->m_config;
        cfg.huntRadius = 9999.0f;

        m_anchorPos = curPos;
        const bool engaged = GLBotCombatDriver::TickWithTargetFilter(m_pChar, cfg, m_anchorPos, fElapsedTime, mobIDs);
        if (!engaged && DistSq2D(curPos, livePos) > 900.0f)
        {
            WalkToward(livePos, fElapsedTime);
        }
        return true;
    }

    // 2. No live matching mob/boss on current map right now: locate static spawn (this map or another map)
    SNATIVEID spawnMap(false);
    D3DXVECTOR3 spawnPos(0, 0, 0);
    bool foundAnySpawn = false;
    bool hasSpawnOnCurMap = false;
    bool anyLocked = false;

    for (size_t i = 0; i < mobIDs.size(); ++i)
    {
        SNATIVEID m(false);
        D3DXVECTOR3 p(0, 0, 0);
        bool locked = false;
        if (GLAutoQuestIndex::GetInstance().FindBestReachableSpawn(m_pChar, SNATIVEID(mobIDs[i]), m, p, m_spawnCycle, locked))
        {
            if (!foundAnySpawn) { spawnMap = m; spawnPos = p; foundAnySpawn = true; }
            if (m == curMap) { spawnMap = m; spawnPos = p; hasSpawnOnCurMap = true; break; }
        }
        else if (locked)
        {
            anyLocked = true;
        }
    }

    if (!foundAnySpawn)
    {
        outLockedByReq = anyLocked;
        return false;
    }

    if (!hasSpawnOnCurMap)
    {
        NavResult nav = NavigateToMapAndPos(spawnMap, spawnPos, 60.0f, questTitle, kAQWalkMob, fElapsedTime);
        if (nav == NAV_GATE_LOCKED) { outLockedByReq = true; return false; }
        if (nav == NAV_NO_PATH) return false;
        return true;
    }

    if (isItemCollect)
        SetStatus(kAQCollect, questTitle ? questTitle : "");
    else
        SetStatus(kAQHunting, killCur, killNeed, questTitle ? questTitle : "");

    // All matching mobs on curMap are currently dead/respawning: patrol spawn spots briskly (2.0s)
    // while Step 1 above continuously watches the entire map for the very first respawn.
    if (!IsDetachedClient(m_pChar))
    {
        UpdateNavDirective(GLAQ_NAV_HUNT, curMap, spawnPos, &mobIDs);
        if (DistSq2D(curPos, spawnPos) <= 2500.0f && !m_pChar->IsAction(GLAT_ATTACK) && !m_pChar->IsAction(GLAT_SKILL))
        {
            m_noMobTimer += fElapsedTime;
            if (m_noMobTimer >= 2.0f)
            {
                m_noMobTimer = 0.0f;
                m_spawnCycle++;
            }
        }
        else
        {
            m_noMobTimer = 0.0f;
        }
        return true;
    }

    SetStatus(kAQWalkMob, questTitle ? questTitle : "");
    if (DistSq2D(curPos, spawnPos) > 1600.0f)
    {
        WalkToward(spawnPos, fElapsedTime);
        m_noMobTimer = 0.0f;
    }
    else
    {
        m_noMobTimer += fElapsedTime;
        if (m_noMobTimer >= 2.0f)
        {
            m_noMobTimer = 0.0f;
            m_spawnCycle++;
        }
    }
    return true;
}

void GLAutoQuestS::AdvanceSlotStatus(BYTE newStatus)
{
    if (m_currentIndex < m_queue.size())
        m_queue[m_currentIndex].status = newStatus;

    ClearNavDirective();
    m_spawnCycle = 0;
    m_noMobTimer = 0.0f;
    m_walkStuckTimer = 0.0f;
    m_lastQuestID = UINT_MAX;
    m_lastStep = UINT_MAX;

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

    if (m_pChar->m_sMapID != m_lastMapID)
    {
        m_lastMapID = m_pChar->m_sMapID;
        m_gateCooldown = (std::min)(m_gateCooldown, 1.0f);
        m_lastMoveGoal = m_pChar->GetPosition();
        m_lastWalkPos = m_pChar->GetPosition();
        m_walkStuckTimer = 0.0f;
        ClearNavDirective();
        if (m_pChar->m_pAutoPilot && m_pChar->m_pAutoPilot->m_bActive)
        {
            m_pChar->m_pAutoPilot->m_sMap = m_pChar->m_sMapID;
            m_pChar->m_pAutoPilot->m_vPos = m_pChar->GetPosition();
        }
    }

    if (m_gateCooldown > 0.0f)
    {
        m_gateCooldown = (std::max)(0.0f, m_gateCooldown - fElapsedTime);
        return;
    }

    // While an online client is still on the map loading screen, wait until RequestLandIn
    if (!IsDetachedClient(m_pChar) && m_pChar->IsSTATE(EM_ACT_WAITING))
        return;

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

    if (m_navPushCooldown > 0.0f)
        m_navPushCooldown = (std::max)(0.0f, m_navPushCooldown - fElapsedTime);

    m_syncTimer += fElapsedTime;
    if (m_syncTimer >= 0.75f)
    {
        m_syncTimer = 0.0f;
        SendState();
    }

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
        ClearNavDirective();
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

    // Phase 1: Walk physically to the Quest Giver NPC (through real gates) before accepting!
    if (!pProg)
    {
        const std::vector<GLAutoQuestIndex::QuestGiverInfo>* givers = GLAutoQuestIndex::GetInstance().GetQuestGivers(qid);
        if (givers && !givers->empty())
        {
            SNATIVEID npcMap(false);
            D3DXVECTOR3 npcPos(0, 0, 0);
            bool foundGiver = false;
            bool anyLocked = false;

            for (size_t g = 0; g < givers->size(); ++g)
            {
                if (!(*givers)[g].pTalk || !(*givers)[g].pTalk->DoTEST(m_pChar, (*givers)[g].startSlotIndex))
                    continue;
                bool locked = false;
                if (GLAutoQuestIndex::GetInstance().FindBestReachableSpawn(
                        m_pChar, (*givers)[g].npcID, npcMap, npcPos, 0, locked))
                {
                    foundGiver = true;
                    break;
                }
                if (locked) anyLocked = true;
            }

            if (!foundGiver)
            {
                SetStatus(anyLocked ? kAQGateLocked : kAQSkipped, qTitle);
                AdvanceSlotStatus(GLAQ_SLOT_SKIPPED);
                return;
            }

            NavResult nav = NavigateToMapAndPos(npcMap, npcPos, 55.0f, qTitle, kAQWalkAccept, fElapsedTime);
            if (nav == NAV_WALKING) return;
            if (nav == NAV_GATE_LOCKED)
            {
                SetStatus(kAQGateLocked, qTitle);
                AdvanceSlotStatus(GLAQ_SLOT_SKIPPED);
                return;
            }
            if (nav == NAV_NO_PATH)
            {
                SetStatus(kAQNoPath, qTitle);
                AdvanceSlotStatus(GLAQ_SLOT_SKIPPED);
                return;
            }
        }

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

    if (m_lastQuestID != qid || m_lastStep != pProg->m_dwSTEP)
    {
        m_lastQuestID = qid;
        m_lastStep = pProg->m_dwSTEP;
        m_spawnCycle = 0;
        m_noMobTimer = 0.0f;
        m_walkStuckTimer = 0.0f;
        ClearNavDirective();
        SendState();
    }

    // Phase 2: Complete quest once all steps are finished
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

    if (pProg->m_sSTEP_PROG.IsCOMPLETE())
    {
        m_pChar->DoQuestProgress(pProg);
        return;
    }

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

    if (pStep->IsNEED_MOBKILL() && !pProg->m_sSTEP_PROG.m_bMOBKILL_ALL)
    {
        std::vector<DWORD> mobs;
        mobs.push_back(pStep->m_dwNID_MOBKILL);
        bool locked = false;
        if (!HuntTargetMobs(mobs, fElapsedTime, qTitle, pProg->m_sSTEP_PROG.m_dwNUM_MOBKILL, pStep->m_dwNUM_MOBKILL, false, locked))
        {
            SetStatus(locked ? kAQGateLocked : kAQNoPath, qTitle);
            AdvanceSlotStatus(GLAQ_SLOT_SKIPPED);
        }
        return;
    }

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
        bool locked = false;
        if (!HuntTargetMobs(mobs, fElapsedTime, qTitle, 0, 0, true, locked))
        {
            SetStatus(locked ? kAQGateLocked : kAQNoPath, qTitle);
            AdvanceSlotStatus(GLAQ_SLOT_SKIPPED);
        }
        return;
    }

    m_logicTimer += fElapsedTime;
    if (m_logicTimer < 0.35f) return;
    m_logicTimer = 0.0f;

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
        const float reachRad = (std::max)(static_cast<float>(pStep->m_wRADIUS_REACH), 35.0f);

        NavResult nav = NavigateToMapAndPos(pStep->m_sMAPID_REACH, targetPos, reachRad, qTitle, kAQMoving, 0.35f);
        if (nav == NAV_ARRIVED)
            m_pChar->DoQuestReachZone();
        else if (nav == NAV_GATE_LOCKED)
        {
            SetStatus(kAQGateLocked, qTitle);
            AdvanceSlotStatus(GLAQ_SLOT_SKIPPED);
        }
        else if (nav == NAV_NO_PATH)
        {
            SetStatus(kAQNoPath, qTitle);
            AdvanceSlotStatus(GLAQ_SLOT_SKIPPED);
        }
        return;
    }

    if (pStep->IsNEED_NPCTALK() && !pProg->m_sSTEP_PROG.m_bTALK)
    {
        SNATIVEID npcMap(false);
        D3DXVECTOR3 npcPos(0, 0, 0);
        bool locked = false;
        if (!GLAutoQuestIndex::GetInstance().FindBestReachableSpawn(
                m_pChar, SNATIVEID(pStep->m_dwNID_NPCTALK), npcMap, npcPos, 0, locked))
        {
            SetStatus(locked ? kAQGateLocked : kAQNoPath, qTitle);
            AdvanceSlotStatus(GLAQ_SLOT_SKIPPED);
            return;
        }

        NavResult nav = NavigateToMapAndPos(npcMap, npcPos, 50.0f, qTitle, kAQTalking, 0.35f);
        if (nav == NAV_WALKING) return;
        if (nav == NAV_GATE_LOCKED)
        {
            SetStatus(kAQGateLocked, qTitle);
            AdvanceSlotStatus(GLAQ_SLOT_SKIPPED);
            return;
        }
        if (nav == NAV_NO_PATH)
        {
            SetStatus(kAQNoPath, qTitle);
            AdvanceSlotStatus(GLAQ_SLOT_SKIPPED);
            return;
        }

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
