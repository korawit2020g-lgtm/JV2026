#include "stdafx.h"
#include "./GLGaeaServer.h"
#include "./GLServerBots.h"
#include "./UserTypeDefine.h"
#include <cmath>
#include "../../Lib_Engine/NaviMesh/navigationmesh.h"

PGLCHAR GLGaeaServer::CreateServerBot(PCHARDATA2 data, SNATIVEID map, const D3DXVECTOR3& position)
{
    if (!data || !m_PCArray || !GetByMapID(map) ||
        !std::isfinite(position.x) || !std::isfinite(position.y) || !std::isfinite(position.z)) return NULL;
    DWORD slot = m_dwNetworkMaxClient;
    while (slot < m_dwMaxClient && m_PCArray[slot]) ++slot;
    if (slot == m_dwMaxClient) return NULL;
    if (m_nServerChannel<0 || m_nServerChannel>255 || m_dwFieldSvrID>255) return NULL;
    GLLandMan* land=GetByMapID(map);
    NavigationMesh* mesh=land->GetNavi();
    if (!mesh || mesh->TotalCells()<=0) return NULL;
    const DWORD cell=mesh->FindClosestCell(position);
    if (cell>=static_cast<DWORD>(mesh->TotalCells())) return NULL;
    const D3DXVECTOR3 point=mesh->SnapPointToCell(cell,position);
    const D3DXVECTOR3 adjustment=point-position;
    if (D3DXVec3LengthSq(&adjustment)>625.0f) return NULL;

    DWORD characterID = 0;
    for (unsigned attempt=0; attempt<GLServerBots::MAX_BOTS+1; ++attempt)
    {
        m_dwServerBotSequence = (m_dwServerBotSequence + 1) & 0x00000fffu;
        if (!m_dwServerBotSequence) ++m_dwServerBotSequence;
        characterID = GLServerBots::SYNTHETIC_CHARACTER_BASE |
            (static_cast<DWORD>(m_nServerChannel)<<20) | (m_dwFieldSvrID<<12) | m_dwServerBotSequence;
        if (!GetCharID(characterID)) break;
        characterID = 0;
    }
    if (!characterID) return NULL;
    data->m_dwCharID = characterID;
    data->SetUserID(characterID);
    data->m_dwUserLvl = NSUSER_TYPE::USER_TYPE_COMMON;
    data->m_dwGuild = CLUB_NULL;
    const DWORD clientID = GLServerBots::DETACHED_CLIENT_BASE | slot;
    PGLCHAR actor=CreatePC(data, clientID, slot, TRUE, &map, UINT_MAX, point,
        EMJOINTYPE_FIRST, 0, 0, 0, true);
    if (!actor) return NULL;
    GLMSG::SNETREQ_READY ready;
    if (FAILED(actor->ServerBotAction(reinterpret_cast<NET_MSG_GENERIC*>(&ready))) || !actor->IsValidBody())
    { ReserveDropOutPC(slot); return NULL; }
    return actor;
}

bool GLGaeaServer::DetachOfflinePC(PGLCHAR actor)
{
    // Agent/ClientManager reserve this exact identity using the existing
    // offline-vend lifecycle. Do not recycle either ID or fabricate a market.
    if (!actor || GetChar(actor->m_dwGaeaID) != actor ||
        GLServerBots::IsSyntheticCharacterID(actor->m_dwCharID)) return false;
    return true;
}
