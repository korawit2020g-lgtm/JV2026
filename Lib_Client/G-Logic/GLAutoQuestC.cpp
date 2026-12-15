#include "stdafx.h"
#include "./GLAutoQuestC.h"
#include "./GLAutoPilotC.h"
#include "./GLCharacter.h"
#include "./GLGaeaClient.h"
#include "./GLLandManClient.h"
#include "./GLQuest.h"
#include "./GLQuestMan.h"
#include "./GLSkill.h"
#include "../DxGlobalStage.h"
#include "../../Lib_ClientUI/Interface/InnerInterface.h"
#include "../../Lib_ClientUI/Interface/UITextControl.h"
#include <algorithm>
#include <cmath>

namespace
{
    const char* const kAQClientIdle = "\xBE\xC3\xE9\xCD\xC1\xE3\xAA\xE9\xA7\xD2\xB9\x20\x28\xE0\xC5\xD7\xCD\xA1\x20\x35\x2D\x31\x30\x20\xE0\xA4\xC7\xCA\xE1\xC5\xE9\xC7\xA1\xB4\xE0\xC3\xD4\xE8\xC1\x29";

    float DistSq2D(const D3DXVECTOR3& a, const D3DXVECTOR3& b)
    {
        const float dx = a.x - b.x;
        const float dz = a.z - b.z;
        return dx * dx + dz * dz;
    }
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
    , m_navMode(GLAQ_NAV_NONE)
    , m_navMap(false)
    , m_navPos(0, 0, 0)
    , m_selectedSkill(false)
    , m_walkTimer(0.0f)
    , m_stuckTimer(0.0f)
    , m_detourSide(1)
    , m_lastSentWalkGoal(0, 0, 0)
    , m_lastCheckPos(0, 0, 0)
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
    m_navMode = GLAQ_NAV_NONE;
    m_navMap = SNATIVEID(false);
    m_navPos = D3DXVECTOR3(0, 0, 0);
    m_navMobIDs.clear();
    m_selectedSkill.ResetNativeID();
    m_walkTimer = 0.0f;
    m_stuckTimer = 0.0f;
    ++m_stateTick;
    ++m_catalogTick;
}

void GLAutoQuestC::OnMapChanged()
{
    // Preserve active flag and quest queue across gate map changes;
    // clear only local walk cache and wait for Server's RequestLandIn state push.
    m_navMode = GLAQ_NAV_NONE;
    m_navMap = SNATIVEID(false);
    m_navPos = D3DXVECTOR3(0, 0, 0);
    m_navMobIDs.clear();
    m_selectedSkill.ResetNativeID();
    m_walkTimer = 1.2f;
    m_stuckTimer = 0.0f;
    m_lastSentWalkGoal = D3DXVECTOR3(0, 0, 0);
    m_lastCheckPos = D3DXVECTOR3(0, 0, 0);
}

bool GLAutoQuestC::MatchesQuestMob(DWORD nativeID) const
{
    for (size_t i = 0; i < m_navMobIDs.size(); ++i)
        if (m_navMobIDs[i] == nativeID) return true;
    return false;
}

void GLAutoQuestC::UpdateHuntSkill()
{
    m_selectedSkill.ResetNativeID();
    if (!m_pChar) return;
    DxSkinChar* skin = m_pChar->GetSkinChar();

    auto isEnemySkill = [&](SNATIVEID id) -> bool {
        if (!id.IsValidNativeID()) return false;
        PGLSKILL sk = GLSkillMan::GetInstance().GetData(id);
        if (!sk || sk->m_sBASIC.emROLE == SKILL::EMROLE_PASSIVE || sk->m_sBASIC.emIMPACT_SIDE != SIDE_ENEMY)
            return false;
        if (skin && skin->GETANI(sk->m_sEXT_DATA.emANIMTYPE, sk->m_sEXT_DATA.emANISTYPE) == NULL)
            return false;
        return true;
    };

    auto isUsable = [&](SNATIVEID id) -> bool {
        if (!isEnemySkill(id)) return false;
        const EMSKILLCHECK chk = m_pChar->CHECHSKILL(id, 1, m_pChar->IsDefenseSkill(), m_pChar->GetCurRHand(), m_pChar->GetCurLHand());
        return chk == EMSKILL_OK || chk == EMSKILL_NOTSP;
    };

    bool hasSlottedEnemySkill = false;

    // 1. Prefer skills configured in AutoPilot quickbar
    if (m_pChar->m_pAutoPilot)
    {
        for (int i = 0; i < GLAUTOBOT_SKILL_SLOTS; ++i)
        {
            const SNATIVEID id = m_pChar->m_pAutoPilot->m_config.attackSkills[i];
            if (id == m_pChar->m_sSKILLQUICK[i] && isEnemySkill(id))
            {
                hasSlottedEnemySkill = true;
                if (isUsable(id))
                {
                    m_selectedSkill = id;
                    return;
                }
            }
        }
    }

    // 2. Fallback: first usable enemy skill placed on player's F1-F4 skill quickbar
    for (int i = 0; i < GLAUTOBOT_SKILL_SLOTS; ++i)
    {
        const SNATIVEID id = m_pChar->m_sSKILLQUICK[i];
        if (isEnemySkill(id))
        {
            hasSlottedEnemySkill = true;
            if (isUsable(id))
            {
                m_selectedSkill = id;
                return;
            }
        }
    }

    // 3. If player has no enemy skills placed on F1-F4 at all, try any usable learned enemy skill
    if (!hasSlottedEnemySkill)
    {
        const auto& skills = m_pChar->GetCharData().m_ExpSkills;
        for (auto it = skills.begin(); it != skills.end(); ++it)
        {
            if (isUsable(it->second.sNativeID))
            {
                m_selectedSkill = it->second.sNativeID;
                return;
            }
        }
    }
}

void GLAutoQuestC::FrameMove(float fElapsedTime)
{
    if (!m_active || !m_pChar || m_pChar->IsDie()) return;
    GLLandManClient* land = GLGaeaClient::GetInstance().GetActiveMap();
    if (!land || land->GetMapID() != m_navMap) return;

    if (m_navMode == GLAQ_NAV_HUNT)
    {
        UpdateHuntSkill();
        if (m_pChar->m_pAutoPilot)
        {
            // CRITICAL: Run stuck detection, obstacle detour, and blocked-target pruning even when
            // regular AutoPilot is OFF (otherwise character can freeze forever behind a pillar/corner!)
            m_pChar->m_pAutoPilot->TickTargetTracking(fElapsedTime, true);

            // When no local matching mob is currently locked in client view, continuously sprint toward
            // the Server's full-map nearest live mob/boss coordinate (m_navPos) with fast path refresh & detour!
            if (!m_pChar->m_pAutoPilot->m_bValidTarget &&
                !m_pChar->IsACTION(GLAT_SKILL) && !m_pChar->IsACTION(GLAT_ATTACK))
            {
                const D3DXVECTOR3 curPos = m_pChar->GetPosition();
                if (DistSq2D(curPos, m_navPos) > 625.0f) // > 25 units
                {
                    m_walkTimer += fElapsedTime;
                    m_stuckTimer += fElapsedTime;

                    const bool goalChanged = DistSq2D(m_lastSentWalkGoal, m_navPos) > 1600.0f; // > 40 units
                    const bool stopped = !m_pChar->IsACTION(GLAT_MOVE);

                    if (m_stuckTimer >= 1.1f)
                    {
                        if (DistSq2D(curPos, m_lastCheckPos) < 25.0f)
                        {
                            D3DXVECTOR3 dir = m_navPos - curPos;
                            dir.y = 0.0f;
                            if (D3DXVec3LengthSq(&dir) > 1.0f)
                            {
                                D3DXVec3Normalize(&dir, &dir);
                                D3DXVECTOR3 perp(-dir.z * static_cast<float>(m_detourSide), 0.0f, dir.x * static_cast<float>(m_detourSide));
                                m_detourSide = -m_detourSide;
                                D3DXVECTOR3 detour = curPos + perp * 45.0f + dir * 15.0f;
                                detour.y = curPos.y;
                                m_pChar->LargeMapMoveTo(&detour);
                                m_walkTimer = 0.0f;
                            }
                        }
                        m_lastCheckPos = curPos;
                        m_stuckTimer = 0.0f;
                    }

                    if (goalChanged || stopped || m_walkTimer >= 0.65f)
                    {
                        D3DXVECTOR3 target = m_navPos;
                        m_pChar->LargeMapMoveTo(&target);
                        m_lastSentWalkGoal = m_navPos;
                        m_walkTimer = 0.0f;
                    }
                }
                else
                {
                    m_stuckTimer = 0.0f;
                }
            }
            else
            {
                m_walkTimer = 0.0f;
                m_stuckTimer = 0.0f;
                m_lastCheckPos = m_pChar->GetPosition();
            }
        }
        return;
    }

    if (m_navMode == GLAQ_NAV_WALK)
    {
        const D3DXVECTOR3 curPos = m_pChar->GetPosition();
        if (DistSq2D(curPos, m_navPos) <= 625.0f) // within 25 units
        {
            m_stuckTimer = 0.0f;
            return;
        }

        m_walkTimer += fElapsedTime;
        m_stuckTimer += fElapsedTime;

        const bool goalChanged = DistSq2D(m_lastSentWalkGoal, m_navPos) > 100.0f;
        const bool stopped = !m_pChar->IsACTION(GLAT_MOVE);

        if (m_stuckTimer >= 1.8f)
        {
            if (DistSq2D(curPos, m_lastCheckPos) < 25.0f)
            {
                D3DXVECTOR3 dir = m_navPos - curPos;
                dir.y = 0.0f;
                if (D3DXVec3LengthSq(&dir) > 1.0f)
                {
                    D3DXVec3Normalize(&dir, &dir);
                    D3DXVECTOR3 perp(-dir.z * static_cast<float>(m_detourSide), 0.0f, dir.x * static_cast<float>(m_detourSide));
                    m_detourSide = -m_detourSide;
                    D3DXVECTOR3 detour = curPos + perp * 40.0f + dir * 12.0f;
                    detour.y = curPos.y;
                    m_pChar->LargeMapMoveTo(&detour);
                    m_walkTimer = 0.0f;
                }
            }
            m_lastCheckPos = curPos;
            m_stuckTimer = 0.0f;
        }

        if (goalChanged || stopped || m_walkTimer >= 1.2f)
        {
            D3DXVECTOR3 target = m_navPos;
            m_pChar->LargeMapMoveTo(&target);
            m_lastSentWalkGoal = m_navPos;
            m_walkTimer = 0.0f;
        }
    }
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

        m_navMode = m_active ? msg->navMode : GLAQ_NAV_NONE;
        m_navMap = msg->navMap;
        m_navPos = msg->navPos;
        m_navMobIDs.clear();
        const BYTE mCnt = (std::min<BYTE>)(msg->navMobCount, GLAUTOQUEST_MAX_NAV_MOBS);
        for (BYTE i = 0; i < mCnt; ++i)
        {
            if (msg->navMobIDs[i] != UINT_MAX)
                m_navMobIDs.push_back(msg->navMobIDs[i]);
        }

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

        if (safeStatus[0] &&
            ((wasActive && !m_active) || (m_errorCode != GLAQ_ERR_OK && m_errorCode != prevErr)))
        {
            const D3DCOLOR col = (m_errorCode == GLAQ_ERR_ALL_DONE || m_errorCode == GLAQ_ERR_OK)
                ? NS_UITEXTCOLOR::PALEGREEN : NS_UITEXTCOLOR::ORANGE;
            CInnerInterface::GetInstance().PrintMsgText(col, "[AutoQuest] %s", safeStatus);
        }
    }
}
