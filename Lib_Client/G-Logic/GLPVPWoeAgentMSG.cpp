#include "stdafx.h"
#include "./GLPVPWoeAgent.h"
#include "./GLAgentServer.h"


#ifdef _DEBUG
#define new DEBUG_NEW
#endif

HRESULT GLPVPWoeAgent::MsgProcess ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	if ( !nmg ){
		return E_FAIL;
	}

	switch( nmg->nType )
	{
	case NET_MSG_GCTRL_WOE_F2A_BATTLEINFO_PC:
		{
			GLMSG::SNET_WOE_F2A_BATTLEINFO_PC* pnetmsg = ( GLMSG::SNET_WOE_F2A_BATTLEINFO_PC* ) nmg;
			RequestInfoPC( pnetmsg->dwCharID, pnetmsg->bWoeMap );
		}break;

	case NET_MSG_GCTRL_WOE_F2A_RANKINFO_PC:
		{
			GLMSG::SNETPC_WOE_A2C_RANKINFO_PC netmsgclient;

			//GLAgentServer::GetInstance().SENDTOALLCLIENT( &netmsgclient );

		}break;

	case NET_MSG_GCTRL_WOE_C2A_REGISTER_REQ:
		{
			GLMSG::SNETPC_WOE_C2A_REGISTER_REQ* pnetmsg = ( GLMSG::SNETPC_WOE_C2A_REGISTER_REQ* ) nmg;
			RequestPlayerRegister( pnetmsg->dwCharID, pnetmsg->wLevel, pnetmsg->bRegister );
		}break;

	case NET_MSG_GCTRL_WOE_C2A_REJOIN_REQ:
		{
			GLMSG::SNETPC_WOE_C2A_REJOIN_REQ* pnetmsg = ( GLMSG::SNETPC_WOE_C2A_REJOIN_REQ* ) nmg;
			PlayerRejoinBattle( pnetmsg->dwCharID );
		}break;

	case NET_MSG_GCTRL_WOE_C2A_MAPEXIT_REQ:
		{
			GLMSG::SNETPC_WOE_C2A_MAPEXIT_REQ* pnetmsg = ( GLMSG::SNETPC_WOE_C2A_MAPEXIT_REQ* ) nmg;
			MapExit( pnetmsg->dwCharID );
		}break;

	case NET_MSG_GCTRL_WOE_F2A_TOWER_CAPTURE:
		{	
			GLMSG::SNETPC_WOE_F2A_TOWER_CAPTURE* pnetmsg = ( GLMSG::SNETPC_WOE_F2A_TOWER_CAPTURE* ) nmg;
			EmperiumCapture(pnetmsg->sidMob, pnetmsg->wClubID);
		}break;

	case NET_MSG_GCTRL_WOE_C2A_TOWER_INFO_REQ:
		{
			GLMSG::SNETPC_WOE_C2A_TOWER_OWNER_INFO_REQ* pnetmsg = ( GLMSG::SNETPC_WOE_C2A_TOWER_OWNER_INFO_REQ* ) nmg;
			RequestEmperiumInfo( pnetmsg->dwCharID );
		}break;

	case NET_MSG_GCTRL_WOE_F2A_CLUB_RANK_FINAL:
		{
			GLMSG::SNETPC_WOE_F2A_CLUB_RANK_FINAL* pnetmsg = ( GLMSG::SNETPC_WOE_F2A_CLUB_RANK_FINAL* ) nmg;
			std::vector<SEVENT_CLUB_FINAL_ENTRY> vecTop;
			const WORD wNum = (pnetmsg->wClubNum < EVENT_CLUB_RANK_MAX) ? pnetmsg->wClubNum : (WORD)EVENT_CLUB_RANK_MAX;
			vecTop.reserve( wNum );
			for ( WORD i = 0; i < wNum; ++i )
				vecTop.push_back( pnetmsg->sClubData[i] );

			std::vector<SEVENT_CLUB_FINAL_ENTRY> vecSummary;
			GLEventClubPointSystem::GetInstance().FinalizeSession( EM_EVENT_CLUB_WOE, vecTop, vecSummary );

			GLMSG::SNETPC_WOE_A2C_CLUB_SCORE_SUMMARY netSummary;
			netSummary.dwWinnerClubID = m_dwEmperiumGuild;
			netSummary.dwWinnerMarkVer = m_dwEmperiumMarkVer;
			if ( m_dwEmperiumGuild != CLUB_NULL )
			{
				GLCLUB* pWinnerClub = GLAgentServer::GetInstance().GetClubMan().GetClub( m_dwEmperiumGuild );
				if ( pWinnerClub )
				{
					netSummary.dwWinnerMarkVer = pWinnerClub->m_dwMarkVER;
					StringCchCopyA( netSummary.szWinnerClubName, CHAR_SZNAME, pWinnerClub->m_szName );
					StringCchCopyA( netSummary.szWinnerLeaderName, CHAR_SZNAME, pWinnerClub->m_szMasterName );
				}
			}

			const size_t nSend = (vecSummary.size() < EVENT_CLUB_RANK_MAX) ? vecSummary.size() : (size_t)EVENT_CLUB_RANK_MAX;
			netSummary.wClubNum = (WORD)nSend;
			for ( size_t i = 0; i < nSend; ++i )
				netSummary.sClubData[i] = vecSummary[i];

			GLAgentServer::GetInstance().SENDTOALLCLIENT( &netSummary );
		}break;
	};

	return S_OK;
}
