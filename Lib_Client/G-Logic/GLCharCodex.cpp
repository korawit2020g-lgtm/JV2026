#include "stdafx.h"
#include "./GLChar.h"
#include "./GLGaeaServer.h"
#include "./GLItemMan.h"
#include "./GLCodex.h"


#ifdef _DEBUG
#define new DEBUG_NEW
#endif

/*Codex System, Jhoniex 2/14/2024 */
void GLChar::CodexComplete( SCODEX_CHAR_DATA& scodex_char_data )
{
	SCODEX_FILE_DATA* pcodex_file_data = GLCodex::GetInstance().GetCodex( scodex_char_data.dwCodexID );
	if ( !pcodex_file_data )	return;

	m_mapCodexDone.insert( std::make_pair( scodex_char_data.dwCodexID, scodex_char_data ) );

	GLMSG::SNETPC_CODEX_COMPLETE net_msg_client;
	net_msg_client.sData = scodex_char_data;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID, &net_msg_client );

	GLMSG::SNETPC_CODEX_COMPLETE_BRD net_msg_client_brd;
	net_msg_client_brd.dwGaeaID = m_dwGaeaID;
	SendMsgViewAround ( reinterpret_cast<NET_MSG_GENERIC*>(&net_msg_client_brd) );

	switch( pcodex_file_data->emNotify )
	{
	case EMCODEX_NOTIFY_NONE:
		{
			GLMSG::SNETPC_CODEX_NOTIFY_CLIENT net_msg_client;
			StringCchCopy( net_msg_client.szCharacterName, CHAR_SZNAME+1, m_szName );
			StringCchCopy( net_msg_client.szCodexTitle, CODEX_TITLE_MSG_SIZE+1, pcodex_file_data->strCodexTitle.c_str() );
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID, &net_msg_client );

		}break;

	case EMCODEX_NOTIFY_AROUND:
		{
			GLMSG::SNETPC_CODEX_NOTIFY_CLIENT net_msg_client;
			StringCchCopy( net_msg_client.szCharacterName, CHAR_SZNAME+1, m_szName );
			StringCchCopy( net_msg_client.szCodexTitle, CODEX_TITLE_MSG_SIZE+1, pcodex_file_data->strCodexTitle.c_str() );
			GLGaeaServer::GetInstance().SENDTOCLIENT_ONMAP( m_sMapID.dwID, &net_msg_client );
		}break;

	case EMCODEX_NOTIFY_ALLSERVER:
		{
			GLMSG::SNETPC_CODEX_NOTIFY_AGENT net_msg_brd;
			StringCchCopy( net_msg_brd.szCharacterName, CHAR_SZNAME+1, m_szName );
			StringCchCopy( net_msg_brd.szCodexTitle, CODEX_TITLE_MSG_SIZE+1, pcodex_file_data->strCodexTitle.c_str() );
			GLGaeaServer::GetInstance().SENDTOAGENT( &net_msg_brd );;
		}break;
	};
	
	CODEX_STATS(1,1);//send to client-serverside
}

bool GLChar::DoCodexRegisterItem( SNATIVEID sidItem, DWORD dwCodexID, WORD wTurnNum, WORD wGrade )
{
	if ( wTurnNum == 0 )	wTurnNum = 1;

	SCODEX_CHAR_DATA_MAP_ITER iter_codex_prog = m_mapCodexProg.find( dwCodexID );
	if ( iter_codex_prog == m_mapCodexProg.end() )
		return false;

	SCODEX_CHAR_DATA& scodex_char_data = (*iter_codex_prog).second;
	auto trySlot = [&](const SNATIVEID& slotId, DWORD& slotDone, WORD slotGrade, WORD slotQty) -> bool {
		if ( !slotId.IsValidNativeID() || slotId != sidItem ) return false;
		if ( slotDone == 1 ) return false;
		if ( slotGrade != wGrade ) return false;
		const WORD reqQty = (slotQty == 0) ? 1 : slotQty;
		if ( wTurnNum < reqQty ) return false;
		slotDone = 1;
		return true;
	};

	bool bRegistered = false;
	if ( trySlot(scodex_char_data.sidProgressItem1, scodex_char_data.dwProgressItemDone1, scodex_char_data.wItemGrade1, scodex_char_data.wQuantity1) )
		bRegistered = true;
	else if ( trySlot(scodex_char_data.sidProgressItem2, scodex_char_data.dwProgressItemDone2, scodex_char_data.wItemGrade2, scodex_char_data.wQuantity2) )
		bRegistered = true;
	else if ( trySlot(scodex_char_data.sidProgressItem3, scodex_char_data.dwProgressItemDone3, scodex_char_data.wItemGrade3, scodex_char_data.wQuantity3) )
		bRegistered = true;
	else if ( trySlot(scodex_char_data.sidProgressItem4, scodex_char_data.dwProgressItemDone4, scodex_char_data.wItemGrade4, scodex_char_data.wQuantity4) )
		bRegistered = true;
	else if ( trySlot(scodex_char_data.sidProgressItem5, scodex_char_data.dwProgressItemDone5, scodex_char_data.wItemGrade5, scodex_char_data.wQuantity5) )
		bRegistered = true;

	if ( !bRegistered )
		return false;

	// Recompute exact progress from valid slots
	DWORD dwMaxSlots = 0;
	DWORD dwDoneSlots = 0;
	if ( scodex_char_data.sidProgressItem1.IsValidNativeID() ) { dwMaxSlots++; if ( scodex_char_data.dwProgressItemDone1 == 1 ) dwDoneSlots++; }
	if ( scodex_char_data.sidProgressItem2.IsValidNativeID() ) { dwMaxSlots++; if ( scodex_char_data.dwProgressItemDone2 == 1 ) dwDoneSlots++; }
	if ( scodex_char_data.sidProgressItem3.IsValidNativeID() ) { dwMaxSlots++; if ( scodex_char_data.dwProgressItemDone3 == 1 ) dwDoneSlots++; }
	if ( scodex_char_data.sidProgressItem4.IsValidNativeID() ) { dwMaxSlots++; if ( scodex_char_data.dwProgressItemDone4 == 1 ) dwDoneSlots++; }
	if ( scodex_char_data.sidProgressItem5.IsValidNativeID() ) { dwMaxSlots++; if ( scodex_char_data.dwProgressItemDone5 == 1 ) dwDoneSlots++; }
	if ( dwMaxSlots == 0 ) dwMaxSlots = 1;
	scodex_char_data.dwProgressMax = dwMaxSlots;
	scodex_char_data.dwProgressNow = dwDoneSlots;

	if ( scodex_char_data.dwProgressNow >= scodex_char_data.dwProgressMax )
	{
		scodex_char_data.dwProgressNow = scodex_char_data.dwProgressMax;
		SCODEX_CHAR_DATA sCompleted = scodex_char_data;
		m_mapCodexProg.erase( iter_codex_prog );
		CodexComplete( sCompleted );
	}
	else
	{
		GLMSG::SNETPC_CODEX_UPDATE net_msg_client;
		net_msg_client.sData = scodex_char_data;
		GLGaeaServer::GetInstance().SENDTOCLIENT( m_dwClientID, &net_msg_client );
	}

	return true;
}