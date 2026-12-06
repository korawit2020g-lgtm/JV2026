#include "stdafx.h"
#include "./GLGaeaServer.h"
#include "./GLServerBots.h"

HRESULT GLChar::ServerBotAction(NET_MSG_GENERIC* message)
{
    if (!message || GLGaeaServer::GetInstance().GetChar(m_dwGaeaID)!=this ||
        (!GLServerBots::IsSyntheticCharacterID(m_dwCharID) &&
         !GLServerBots::GetInstance().IsOffline(m_dwGaeaID))) return E_ACCESSDENIED;
    switch (message->nType)
    {
    case NET_MSG_GCTRL_REQ_READY:
        if (!GLServerBots::IsSyntheticCharacterID(m_dwCharID) ||
            message->dwSize!=sizeof(GLMSG::SNETREQ_READY)) return E_INVALIDARG;
        return MsgReady(message);
    case NET_MSG_GCTRL_GOTO:
        if (message->dwSize!=sizeof(GLMSG::SNETPC_GOTO)) return E_INVALIDARG;
        return MsgGoto(message);
    case NET_MSG_GCTRL_ATTACK:
        if (message->dwSize!=sizeof(GLMSG::SNETPC_ATTACK)) return E_INVALIDARG;
        return MsgAttack(message);
    case NET_MSG_GCTRL_REQ_SKILL:
        if (message->dwSize!=sizeof(GLMSG::SNETPC_REQ_SKILL)) return E_INVALIDARG;
        return MsgReqSkill(message);
    case NET_MSG_GCTRL_REQ_GESTURE:
        if (!GLServerBots::IsSyntheticCharacterID(m_dwCharID) ||
            message->dwSize!=sizeof(GLMSG::SNETPC_REQ_GESTURE)) return E_INVALIDARG;
        return MsgReqGesture(message);
    case NET_MSG_GCTRL_PMARKET_TITLE:
        if (!GLServerBots::IsSyntheticCharacterID(m_dwCharID) ||
            message->dwSize!=sizeof(GLMSG::SNETPC_PMARKET_TITLE)) return E_INVALIDARG;
        return MsgPMarketTitle(message);
    case NET_MSG_GCTRL_PMARKET_REGITEM:
        if (!GLServerBots::IsSyntheticCharacterID(m_dwCharID) ||
            message->dwSize!=sizeof(GLMSG::SNETPC_PMARKET_REGITEM)) return E_INVALIDARG;
        return MsgPMarketReqItem(message);
    case NET_MSG_GCTRL_PMARKET_OPEN:
        if (!GLServerBots::IsSyntheticCharacterID(m_dwCharID) ||
            message->dwSize!=sizeof(GLMSG::SNETPC_PMARKET_OPEN)) return E_INVALIDARG;
        return MsgPMarketOpen(message);
    default:
        return E_INVALIDARG;
    }
}
