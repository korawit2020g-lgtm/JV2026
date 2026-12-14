#include "StdAfx.h"

#include "./G-Logic/UserTypeDefine.h"

#include "../Lib_Engine/Common/StringUtils.h"

#include "../Lib_Engine/G-Logic/GLPeriod.h"
#include "./DxGlobalStage.h"
#include "./G-Logic/GLGaeaClient.h"
#include "./G-Logic/GLServerBotMsg.h"
#include "./G-Logic/GLGameItemShopClient.h"
#include "./G-Logic/GLGameItemShopMsg.h"
#include "./G-Logic/GLFriendClient.h"

#include "../Lib_ClientUI/Interface/InnerInterface.h"
#include "../Lib_ClientUI/Interface/GMConsoleCatalog.h"
#include "./G-Logic/GMItemValidate.h"
#include "../Lib_ClientUI/Interface/UITextControl.h"
#include "../Lib_ClientUI/Interface/GameTextControl.h"

#include "./G-Logic/Emoticon.h"
#include "./dxincommand.h"

#include "./G-Logic/GLLandManClient.h"

/*item link, Juver, 2017/07/31 */
#include "./G-Logic/GLItemLink.h"

#include "../Lib_Engine/Core/NSRParam.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

//extern BOOL g_bFRAME_LIMIT;


namespace dxincommand
{
#if defined(NDEBUG)
	bool bDISP_FPS = false;
	bool bDISP_CONSOLE = false;
#else
	bool bDISP_FPS = true;
	bool bDISP_CONSOLE = true;
#endif

	CString BOOL2STR ( bool bOn )
	{
		return bOn ? "ON" : "OFF";
	}

	/*item link, Juver, 2017/07/31 */
	bool command ( const char* szcommand, SITEMLINK* pItemLink ) 
	{
		if ( szcommand==NULL || szcommand[0]==NULL )	return false;
		if ( szcommand[0]!='/' && szcommand[0]!='&' )	return false;

		STRUTIL::StateSaver saver;

		STRUTIL::RegisterSeparator ( "\t" );
		STRUTIL::RegisterSeparator ( " " );
		STRUTIL::RegisterSeparator ( "," );
		STRUTIL::RegisterMatchingDelimiters( '"', '"' );

		CString strLINE(szcommand);
	
		CStringArray strArray ;
		STRUTIL::StringSeparate ( strLINE, strArray );
		if ( strArray.GetSize()==0 )					return true;

		CString strCOMMAND = strArray.GetAt(0);
		if (strCOMMAND.CompareNoCase("/gmc") == 0)
		{
			if (GMConsole::HasPermission())
				CInnerInterface::GetInstance().ToggleLiveAIConsole();
			else
				CInnerInterface::GetInstance().PrintConsoleText(ID2GAMEEXTEXT("TH_GMC_REQUIRE30"));
			return true;
		}
		if (strCOMMAND.CompareNoCase("/ai") == 0)
		{
			if (GMConsole::HasPermission())
				CInnerInterface::GetInstance().ToggleAIControl();
			else
				CInnerInterface::GetInstance().PrintConsoleText(ID2GAMEEXTEXT("TH_GMC_REQUIRE30"));
			return true;
		}
		if (strCOMMAND.CompareNoCase("/shop") == 0)
		{
			if (strArray.GetSize() < 2 || strArray.GetAt(1).CompareNoCase("help") == 0)
			{
				CInnerInterface::GetInstance().PrintConsoleText("ItemShop GM Commands:");
				CInnerInterface::GetInstance().PrintConsoleText("  /shop open | /shop reload");
				CInnerInterface::GetInstance().PrintConsoleText("  /shop add <mid> <sid> <price> <stock> <cat 0..5> <type 1=Topup|2=Online>");
				CInnerInterface::GetInstance().PrintConsoleText("  /shop edit <idx> <price> <stock>");
				CInnerInterface::GetInstance().PrintConsoleText("  /shop del <idx>");
				return true;
			}
			CString sub = strArray.GetAt(1);
			if (sub.CompareNoCase("open") == 0)
			{
				CInnerInterface::GetInstance().ShowGroupFocus(GAME_ITEM_SHOP_WINDOW);
				return true;
			}
			if (sub.CompareNoCase("reload") == 0)
			{
				GLGameItemShopClient::GetInstance().OpenItemShop();
				CInnerInterface::GetInstance().PrintConsoleText("[ItemShop] Refreshing catalog...");
				return true;
			}
			if (!GMConsole::HasPermission())
			{
				CInnerInterface::GetInstance().PrintConsoleText(ID2GAMEEXTEXT("TH_GMC_REQUIRE30"));
				return true;
			}
			if (sub.CompareNoCase("add") == 0)
			{
				if (strArray.GetSize() < 8)
				{
					CInnerInterface::GetInstance().PrintConsoleText("Usage: /shop add <mid> <sid> <price> <stock> <cat 0..5> <type 1|2>");
					return true;
				}
				GLMSG::SNET_LIVESHOP_ADMIN msg;
				msg.action = GLMSG::LIVESHOP_ADMIN_ADD;
				msg.mainID = (DWORD)atoi(strArray.GetAt(2).GetString());
				msg.subID = (DWORD)atoi(strArray.GetAt(3).GetString());
				msg.price = (DWORD)atoi(strArray.GetAt(4).GetString());
				msg.stock = (DWORD)atoi(strArray.GetAt(5).GetString());
				msg.category = (DWORD)atoi(strArray.GetAt(6).GetString());
				msg.shopType = (DWORD)atoi(strArray.GetAt(7).GetString());
				SITEM* pItem = GLItemMan::GetInstance().GetItem(SNATIVEID((WORD)msg.mainID, (WORD)msg.subID));
				if (!pItem)
				{
					CInnerInterface::GetInstance().PrintConsoleText("[ItemShop] Invalid Item ID (%u,%u)", msg.mainID, msg.subID);
					return true;
				}
				StringCchCopyA(msg.itemName, _countof(msg.itemName), pItem->GetName());
				NETSEND(&msg);
				CInnerInterface::GetInstance().PrintConsoleText("[ItemShop] Adding (%u,%u) %s price=%u stock=%u...", msg.mainID, msg.subID, msg.itemName, msg.price, msg.stock);
				return true;
			}
			if (sub.CompareNoCase("edit") == 0)
			{
				if (strArray.GetSize() < 5)
				{
					CInnerInterface::GetInstance().PrintConsoleText("Usage: /shop edit <idx> <price> <stock>");
					return true;
				}
				GLMSG::SNET_LIVESHOP_ADMIN msg;
				msg.action = GLMSG::LIVESHOP_ADMIN_EDIT;
				msg.index = (DWORD)atoi(strArray.GetAt(2).GetString());
				msg.price = (DWORD)atoi(strArray.GetAt(3).GetString());
				msg.stock = (DWORD)atoi(strArray.GetAt(4).GetString());
				NETSEND(&msg);
				CInnerInterface::GetInstance().PrintConsoleText("[ItemShop] Updating idx=%u price=%u stock=%u...", msg.index, msg.price, msg.stock);
				return true;
			}
			if (sub.CompareNoCase("del") == 0)
			{
				if (strArray.GetSize() < 3)
				{
					CInnerInterface::GetInstance().PrintConsoleText("Usage: /shop del <idx>");
					return true;
				}
				GLMSG::SNET_LIVESHOP_ADMIN msg;
				msg.action = GLMSG::LIVESHOP_ADMIN_DEL;
				msg.index = (DWORD)atoi(strArray.GetAt(2).GetString());
				NETSEND(&msg);
				CInnerInterface::GetInstance().PrintConsoleText("[ItemShop] Disabling idx=%u...", msg.index);
				return true;
			}
			CInnerInterface::GetInstance().PrintConsoleText("[ItemShop] Unknown subcommand. Type /shop help");
			return true;
		}

		// The arguments of a GM command can contain a command password.
		CDebugSet::ToListView("%s", strCOMMAND.GetString());

		//	Note : 제스쳐.
		int nMOTION = CEmoticon::GetInstance().GetEmoticonOfMotion ( strCOMMAND.GetString() );
		if ( nMOTION!=UINT_MAX )
		{
			bool bACTION = GLGaeaClient::GetInstance().GetCharacter()->ReqGESTURE ( nMOTION, true );
			if ( bACTION )								return true;
		}

		if ( strCOMMAND=="/GM" )
		{
			GLGaeaClient::GetInstance().GetCharacter()->SET_RECORD_CHAT();
			return true;
		}

		if ( strCOMMAND=="/?" )
		{
			LISTEMOTICON& listEMOTICON = CEmoticon::GetInstance().GetEmoticon();
			LISTEMOTICON_ITER pos = listEMOTICON.begin();
			LISTEMOTICON_ITER end = listEMOTICON.end();

			for ( ; pos!=end; ++pos )
			{
				SEMOTICON &sEMOTICON = (*pos);
				CInnerInterface::GetInstance().PrintConsoleText ( "%s", sEMOTICON.strMotion.c_str() );
			}

			return true;
		}

	
		if( strCOMMAND =="/pow")
		{
			if(strArray.GetSize() != 2)	
				return true;

			CString strPARAM_01 = strArray.GetAt(1);

			SCHARSTATS sStats;
			sStats.wPow = static_cast<WORD>( atoi( strPARAM_01.GetString() ));
			GLGaeaClient::GetInstance().GetCharacter()->ReqStatsUpModern( sStats, TRUE );
			return true;
		}

		if( strCOMMAND =="/dex")
		{
			if(strArray.GetSize() != 2)		
				return true;

			CString strPARAM_01 = strArray.GetAt(1);

			SCHARSTATS sStats;
			sStats.wDex = static_cast<WORD>( atoi( strPARAM_01.GetString() ));
			GLGaeaClient::GetInstance().GetCharacter()->ReqStatsUpModern( sStats, TRUE  );
			return true;
		}

		if( strCOMMAND =="/int" || strCOMMAND == "/spi" )
		{
			if(strArray.GetSize() != 2)		
				return true;

			CString strPARAM_01 = strArray.GetAt(1);

			SCHARSTATS sStats;
			sStats.wSpi = static_cast<WORD>( atoi( strPARAM_01.GetString() ));
			GLGaeaClient::GetInstance().GetCharacter()->ReqStatsUpModern( sStats, TRUE  );
			return true;
		}

		if( strCOMMAND =="/stm")
		{
			if(strArray.GetSize() != 2)		
				return true;

			CString strPARAM_01 = strArray.GetAt(1);

			SCHARSTATS sStats;
			sStats.wSta = static_cast<WORD>( atoi( strPARAM_01.GetString() ));
			GLGaeaClient::GetInstance().GetCharacter()->ReqStatsUpModern( sStats, TRUE  );
			return true;
		}

		if( strCOMMAND =="/vit")
		{
			if(strArray.GetSize() != 2)		
				return true;

			CString strPARAM_01 = strArray.GetAt(1);

			SCHARSTATS sStats;
			sStats.wStr = static_cast<WORD>( atoi( strPARAM_01.GetString() ));
			GLGaeaClient::GetInstance().GetCharacter()->ReqStatsUpModern( sStats, TRUE  );
			return true;
		}


		//	Note : GM 명령.
		DWORD dwUSERLVL = GLGaeaClient::GetInstance().GetCharacter()->m_dwUserLvl;

		if ( dwUSERLVL == NSUSER_TYPE::USER_TYPE_GM4 )
		{
			if ( szcommand[0]=='&' )
			{
				int nLEN = (int) strlen(szcommand) - 1;
				if ( nLEN==0 )								return true;

				if ( nLEN > CHAT_MSG_SIZE )	 nLEN = CHAT_MSG_SIZE;

				NET_CHAT NetMsg;	
				NetMsg.nmg.nType	= NET_MSG_CHAT;
				NetMsg.emType		= CHAT_TYPE_GLOBAL;
				::StringCchCopyN ( NetMsg.szChatMsg, CHAT_MSG_SIZE, szcommand+1, nLEN );

				/*item link, Juver, 2017/07/31 */
				if ( pItemLink )
					NetMsg.sItemLink = *pItemLink;

				NETSEND ( &NetMsg );

				return true;
			}
			else if ( strCOMMAND=="/move2gate" || strCOMMAND=="/m2g" )
			{
				if ( strArray.GetSize() != 2 )			return true;
				CString strPARAM_01 = strArray.GetAt(1);

				DWORD dwGATE = (DWORD) atoi ( strPARAM_01.GetString() );

				PLANDMANCLIENT pLand = GLGaeaClient::GetInstance().GetActiveMap();
				if ( !pLand )								return false;

				DxLandGateMan* pGateMan = &pLand->GetLandGateMan();
				if ( !pGateMan )							return false;

				PDXLANDGATE pGATE = pGateMan->FindLandGate ( dwGATE );
				if ( !pGATE )
				{
					CInnerInterface::GetInstance().PrintConsoleText ( "%d gate not exist", dwGATE );
				}

				if ( DxGlobalStage::GetInstance().IsEmulator() )
				{
					GLMSG::SNET_GM_MOVE2GATE_FLD NetMsgFld;
					NetMsgFld.dwGaeaID = 0;
					NetMsgFld.dwGATE = dwGATE;
					NETSEND ( &NetMsgFld );
				}
				else
				{
					GLMSG::SNET_GM_MOVE2GATE NetMsg;
					NetMsg.dwGATE = dwGATE;
					NETSEND ( &NetMsg );
				}
			}
			else if ( strCOMMAND=="/move2pos" || strCOMMAND=="/m2p" )
			{
				if ( strArray.GetSize() != 5 )			return true;
				CString strPARAM_01 = strArray.GetAt(1);
				CString strPARAM_02 = strArray.GetAt(2);
				CString strPARAM_03 = strArray.GetAt(3);
				CString strPARAM_04 = strArray.GetAt(4);

				if ( DxGlobalStage::GetInstance().IsEmulator() )
				{
					GLMSG::SNET_GM_MOVE2MAPPOS_FLD NetMsgFld;
					NetMsgFld.nidMAP.wMainID = ( WORD ) atoi( strPARAM_01.GetString() );
					NetMsgFld.nidMAP.wSubID = ( WORD ) atoi( strPARAM_02.GetString() );
					NetMsgFld.dwPOSX = ( DWORD ) atoi( strPARAM_03.GetString() );
					NetMsgFld.dwPOSY = ( DWORD ) atoi( strPARAM_04.GetString() );
					NetMsgFld.dwGaeaID = 0;

					NETSEND( &NetMsgFld );
				}
				else
				{
					GLMSG::SNET_GM_MOVE2MAPPOS NetMsg;
					NetMsg.nidMAP.wMainID = ( WORD ) atoi( strPARAM_01.GetString() );
					NetMsg.nidMAP.wSubID = ( WORD ) atoi( strPARAM_02.GetString() );
					NetMsg.dwPOSX = ( DWORD ) atoi( strPARAM_03.GetString() );
					NetMsg.dwPOSY = ( DWORD ) atoi( strPARAM_04.GetString() );

					NETSEND( &NetMsg );
				}
			}
			else if ( strCOMMAND=="/m2c")
			{
				if ( strArray.GetSize() != 2 )			return true;
				CString strPARAM_01 = strArray.GetAt(1);

				GLMSG::SNETPC_GM_MOVE2CHAR NetMsg;
				StringCchCopy ( NetMsg.szNAME, CHAR_SZNAME, strPARAM_01.GetString() );
				NETSEND(&NetMsg);

				CInnerInterface::GetInstance().PrintConsoleText ( "move to charactor : %s", NetMsg.szNAME );
			}

			else if ( strCOMMAND=="/move2char_ci" || strCOMMAND=="/m2c_ci" )
			{
				if ( strArray.GetSize() != 2 )			return true;
				CString strPARAM_01 = strArray.GetAt(1);
				DWORD dwCHARID = (DWORD) atoi (strPARAM_01.GetString());

				GLMSG::SNETPC_GM_MOVE2CHAR NetMsg;
				NetMsg.dwCHARID = dwCHARID;
				NETSEND(&NetMsg);

				CInnerInterface::GetInstance().PrintConsoleText ( "move to charactor : %s", NetMsg.szNAME );
			}
			else if ( strCOMMAND=="/visible" )
			{
				if ( strArray.GetSize() != 2 )			return true;
				CString strPARAM_01 = strArray.GetAt(1);

				if ( strPARAM_01=="none" )
				{
					GLGaeaClient::GetInstance().GetCharacter()->ReqVisibleNone(TRUE);
				}
				else if ( strPARAM_01=="off" )
				{
					GLGaeaClient::GetInstance().GetCharacter()->ReqVisibleOff(TRUE);
				}
				else if ( strPARAM_01=="on" )
				{
					GLGaeaClient::GetInstance().GetCharacter()->ReqVisibleOn(TRUE);
				}
			}

			return true;
		}


		if ( dwUSERLVL < NSUSER_TYPE::USER_TYPE_GM3 )						return true;

		if ( szcommand[0]=='&' )
		{
			int nLEN = (int) strlen(szcommand) - 1;
			if ( nLEN==0 )								return true;

			if ( nLEN > CHAT_MSG_SIZE )	 nLEN = CHAT_MSG_SIZE;

			NET_CHAT NetMsg;	
			NetMsg.nmg.nType	= NET_MSG_CHAT;
			NetMsg.emType		= CHAT_TYPE_GLOBAL;
			/* Chat Color, Mhundz 02/22/25 */
			::StringCchCopyN ( NetMsg.szName, CHR_ID_LENGTH, GLGaeaClient::GetInstance().GetCharacter()->m_szName, strlen(GLGaeaClient::GetInstance().GetCharacter()->m_szName) );


			/*item link, Juver, 2017/07/31 */
			if ( pItemLink )
				NetMsg.sItemLink = *pItemLink;
			/* Chat Color, Mhundz 02/22/25 */
			::StringCchCopyN ( NetMsg.szChatMsg, CHAT_MSG_SIZE, szcommand+1, nLEN );

			NETSEND ( &NetMsg );

			return true;
		}

		if ( strCOMMAND=="/dsp" )
		{
			if ( strArray.GetSize() != 2 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);

			if ( strPARAM_01=="off" )
			{
				bDISP_CONSOLE = false;
				bDISP_FPS = false;

				CInnerInterface::GetInstance().PrintConsoleText ( "%s  : %s", "console, fps", BOOL2STR(false) );
			}
			if ( strPARAM_01=="console" )
			{
				bDISP_CONSOLE = !bDISP_CONSOLE;

				CInnerInterface::GetInstance().PrintConsoleText ( "%s  : %s", strPARAM_01, BOOL2STR(bDISP_CONSOLE) );
			}
			else if ( strPARAM_01=="fps" )
			{
				bDISP_FPS = !bDISP_FPS;

				CInnerInterface::GetInstance().PrintConsoleText ( "%s  : %s", strPARAM_01, BOOL2STR(bDISP_FPS) );
			}
			else if ( strPARAM_01=="gate" )
			{
				PLANDMANCLIENT pLand = GLGaeaClient::GetInstance().GetActiveMap();
				if ( !pLand )							return false;
				
				DxLandGateMan* pGateMan = &pLand->GetLandGateMan();
				if ( !pGateMan )						return false;

				PDXLANDGATE pLandGate = pGateMan->GetListLandGate();
				while ( pLandGate )
				{
					CString strGATE;
					strGATE.Format ( "%d ", pLandGate->GetGateID() );
					
					strGATE += "[";
					if ( pLandGate->GetFlags() & DxLandGate::GATE_OUT )	strGATE += "out";
					if ( (pLandGate->GetFlags()&DxLandGate::GATE_OUT) && (pLandGate->GetFlags()&DxLandGate::GATE_IN) )
						strGATE += "/";
					if ( pLandGate->GetFlags() & DxLandGate::GATE_IN )	strGATE += "in";
					strGATE += "]";

					if ( pLandGate->GetFlags() & DxLandGate::GATE_OUT )
					{
						strGATE += "=>";

						/* multi gate out, Juver, 2020/11/17 */
						if ( pLandGate->GetNewSystem() )
						{
							for ( DWORD i=0; i<pLandGate->GetToMapNum(); ++i )
							{
								SNATIVEID sToMapID = pLandGate->GetToMapID(i);
								SMAPNODE *pMapNode = GLGaeaClient::GetInstance().FindMapNode ( sToMapID );
								if ( pMapNode )
								{
									DWORD dwNameINDEX = pLandGate->GetNameINDEX(i);
									std::string strNameKEY = pLandGate->GetNameKEY(i);

									std::string strTEMP("");

									if ( dwNameINDEX != DxLandGate::GATE_OUT_INDEX_NULL && strNameKEY.size() )
									{
										if ( CGameTextMan::GetInstance().HasGameWord( strNameKEY ) )
											strTEMP = ID2GAMEWORD( strNameKEY.c_str(), dwNameINDEX );
										else
											strTEMP = strNameKEY;
									}

									if ( strTEMP.empty() )
										strTEMP = pMapNode->strMapName.c_str();

									strGATE += strTEMP.c_str();
									strGATE += ",";
								}
							}		
						}
						else
						{
							const char *szMAPNAME = GLGaeaClient::GetInstance().GetMapName ( pLandGate->GetToMapID( DxLandGate::DEFAULT_GATE_OUT_INDEX ) );
							if ( szMAPNAME )	strGATE += szMAPNAME;
						}
						
					}

					CInnerInterface::GetInstance().PrintConsoleText ( strGATE.GetString() );

					pLandGate = pLandGate->m_pNext;
				};
			}
			else if ( strPARAM_01=="player" )
			{
				PLANDMANCLIENT pLand = GLGaeaClient::GetInstance().GetActiveMap();
				if ( !pLand )							return false;

				GLCHARCLIENTLIST* pLIST = pLand->GetCharList();
				GLCHARCLIENTNODE *pCharCur = pLIST->m_pHead;
				for ( ; pCharCur; pCharCur = pCharCur->pNext )
				{
					CInnerInterface::GetInstance().PrintConsoleText ( "%s	: charid = %d",
						pCharCur->Data->m_strName.c_str(), pCharCur->Data->GetCharData().dwCharID );
				}
			}
			else if ( strPARAM_01=="allplayer" )
			{
				GLMSG::SNET_GM_VIEWALLPLAYER NetMsg;
				NETSEND ( &NetMsg );
			}
			else if ( strPARAM_01=="event" )
			{
				GLMSG::SNET_GM_VIEWWORKEVENT NetMsg;
				NETSEND ( &NetMsg );
			}
		}

		else if ( strCOMMAND== "/shop_info" )
		{
			if ( strArray.GetSize() != 3 &&  strArray.GetSize() != 1  )			return true;

			SNATIVEID mapID = GLGaeaClient::GetInstance().GetActiveMapID();

			if( mapID.wMainID != 22 || mapID.wSubID != 0 )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "Can't use the command in this map." );
				return true;
			}

			GLMSG::SNET_GM_SHOP_INFO_REQ NetMsg;

			if( strArray.GetSize() == 3 )
			{
				CString strPARAM_01 = strArray.GetAt(1);
				CString strPARAM_02 = strArray.GetAt(2);

				NetMsg.bBasicInfo = FALSE;
				
				NetMsg.sSearchItemID.wMainID = (WORD) atoi ( strPARAM_01.GetString() );
				NetMsg.sSearchItemID.wSubID  = (WORD) atoi ( strPARAM_02.GetString() );
				NETSENDTOFIELD ( &NetMsg );
			}else{
				NETSENDTOFIELD( &NetMsg );
			}
		}
		else if ( strCOMMAND=="/profile")
		{
			if ( strArray.GetSize() != 2 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);

			if ( strPARAM_01=="on" )
			{
				g_bProfile = TRUE;
				CInnerInterface::GetInstance().PrintConsoleText ( "%s  : %s", "profile", "on" );
			}
			else if ( strPARAM_01=="off" )
			{
				g_bProfile = FALSE;
				CInnerInterface::GetInstance().PrintConsoleText ( "%s  : %s", "profile", "off" );
			}
		}

		else if ( strCOMMAND=="/chatlog")
		{
			const	int	NORMAL		= 0x0001;	//	일반
			const	int	PRIVATE		= 0x0002;	//	귓속말
			const	int	PARTY		= 0x0004;	//	파티
			const	int	GUILD		= 0x0008;	//	클럽
			const	int	TOALL		= 0x0010;	//	확성기
			const	int ALLIANCE	= 0x0020;	//	동맹
			const	int	SYSTEM		= 0x0100;	//	시스템
			const	int	ALL			= NORMAL | PRIVATE | PARTY | GUILD | TOALL | ALLIANCE | SYSTEM;


			if ( strArray.GetSize() != 3 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);
			CString strPARAM_02 = strArray.GetAt(2);

			int nChatLogType = 0;

			if ( strPARAM_02 == "normal" )			nChatLogType = NORMAL;
			else if ( strPARAM_02 == "private" )	nChatLogType = PRIVATE;
			else if ( strPARAM_02 == "party" )		nChatLogType = PARTY;
			else if ( strPARAM_02 == "guild" )		nChatLogType = GUILD;
			else if ( strPARAM_02 == "toall" )		nChatLogType = TOALL;
			else if ( strPARAM_02 == "alliance" )	nChatLogType = ALLIANCE;
			else if ( strPARAM_02 == "system" )		nChatLogType = SYSTEM;
			else if ( strPARAM_02 == "all" )		nChatLogType = ALL;
			else	return true;

			if ( strPARAM_01=="on" )
			{
				CInnerInterface::GetInstance().ChatLog( true, nChatLogType );
				CInnerInterface::GetInstance().PrintConsoleText ( "%s  : %s : %s", "chatlog", "on", strPARAM_02 );
			}
			else if ( strPARAM_01=="off" )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "%s  : %s : %s", "chatlog", "off", strPARAM_02 );
				CInnerInterface::GetInstance().ChatLog( false, nChatLogType );

			}
		}
		else if ( strCOMMAND=="/weather" )
		{
			if ( strArray.GetSize() < 2 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);

			DWORD dwWeather(NULL);
			bool bActiveWeather(true);
			WORD map_mID = 0, map_sID = 0;
			DWORD dwApplyTime = 0;
            bool  bEveryApply = TRUE;

			if( strArray.GetSize() == 2 )
			{
				bEveryApply = TRUE; 

				if ( strPARAM_01=="clear" )
				{
					if( strArray.GetSize() != 2 ) return true;

					bActiveWeather = FALSE;
					dwWeather	   = NULL;
					CInnerInterface::GetInstance().PrintConsoleText ( "%s  : %s", strPARAM_01, "clear" );
				}else if ( strPARAM_01=="rain" )
				{
					dwWeather = FGW_RAIN;

					CInnerInterface::GetInstance().PrintConsoleText ( "%s  : %s", strPARAM_01, "begin" );
				}
				else if ( strPARAM_01=="snow" )
				{
					dwWeather = FGW_SNOW;

					CInnerInterface::GetInstance().PrintConsoleText ( "%s  : %s", strPARAM_01, "begin" );
				}
				else if ( strPARAM_01=="spore" )
				{
					dwWeather = FGW_SPORE;

					CInnerInterface::GetInstance().PrintConsoleText( "%s  : %s", strPARAM_01, "begin" );
				}
				else if ( strPARAM_01=="leave" )
				{
					dwWeather = FGW_LEAVES;

					CInnerInterface::GetInstance().PrintConsoleText ( "%s  : %s", strPARAM_01, "begin" );
				}

			}
			// Add OneMap Weather
			else if( strArray.GetSize() == 5 )
			{

				bEveryApply = FALSE; 

				CString strPARAM_02 = strArray.GetAt(2);
				CString strPARAM_03 = strArray.GetAt(3);
				CString strPARAM_04 = strArray.GetAt(4);

				map_mID		= atoi(strPARAM_02.GetString());
				map_sID		= atoi(strPARAM_03.GetString());
				dwApplyTime = atoi(strPARAM_04.GetString());

				if ( strPARAM_01=="rain" )
				{
					dwWeather = FGW_RAIN;

					CInnerInterface::GetInstance().PrintConsoleText ( "One Map Weather MapID %d %d : %d Minutes : %s  : %s", 
																	  map_mID, map_sID, dwApplyTime, strPARAM_01, "begin" );
				}
				else if ( strPARAM_01=="snow" )
				{
					dwWeather = FGW_SNOW;

					CInnerInterface::GetInstance().PrintConsoleText ( "One Map Weather MapID %d %d : %d Minutes : %s  : %s", 
																	  map_mID, map_sID, dwApplyTime, strPARAM_01, "begin" );
				}
				else if ( strPARAM_01=="spore" )
				{
					dwWeather = FGW_SPORE;

					CInnerInterface::GetInstance().PrintConsoleText ( "One Map Weather MapID %d %d : %d Minutes : %s  : %s", 
																	  map_mID, map_sID, dwApplyTime, strPARAM_01, "begin" );
				}
				else if ( strPARAM_01=="leave" )
				{
					dwWeather = FGW_LEAVES;

					CInnerInterface::GetInstance().PrintConsoleText ( "One Map Weather MapID %d %d : %d Minutes : %s  : %s", 
																	  map_mID, map_sID, dwApplyTime, strPARAM_01, "begin" );
				}
			}else if( strArray.GetSize() == 4 )
			{
				CString strPARAM_02 = strArray.GetAt(2);
				CString strPARAM_03 = strArray.GetAt(3);

				map_mID		= atoi(strPARAM_02.GetString());
				map_sID		= atoi(strPARAM_03.GetString());

				if ( strPARAM_01=="clear" )
				{
					dwWeather	   = NULL;
					CInnerInterface::GetInstance().PrintConsoleText ( "One Map Weather MapID %d %d : Clear", 
																	   map_mID, map_sID );
				}

				bEveryApply = FALSE; 
			}else{
				return TRUE;
			}


			// Map 설정해서 보내는 메시지
			if( bEveryApply == FALSE )
			{
				GLMSG::SNETSERVER_CTRL_WEATHER2 NetMsg;
				NetMsg.dwWeather   = dwWeather;
				NetMsg.map_mID     = map_mID;
				NetMsg.map_sID     = map_sID;
				NetMsg.dwApplyTime = dwApplyTime;
				NETSEND(&NetMsg);
			// 전체 맵에 적용되는 메시지
			}else
			{
				GLMSG::SNETSERVER_CTRL_WEATHER NetMsg;
				NetMsg.bActive   = bActiveWeather;
				NetMsg.dwWeather = dwWeather;
				NETSEND(&NetMsg);
			}
		}
		else if ( strCOMMAND=="/time" )
		{
			if ( strArray.GetSize() != 2 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);

			DWORD dwTIME = (DWORD) atoi ( strPARAM_01.GetString() );
			if ( dwTIME > 24 )	return true;

			GLMSG::SNETSERVER_CTRL_TIME NetMsg;
			NetMsg.dwTime = dwTIME;
			NETSEND(&NetMsg);

			CInnerInterface::GetInstance().PrintConsoleText ( "%s  : %d", "time", dwTIME );
		}
		else if ( strCOMMAND=="/month" )
		{
			if ( strArray.GetSize() != 2 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);

			DWORD dwMONTH = (DWORD) atoi ( strPARAM_01.GetString() );
			if ( dwMONTH > 12 )	return true;

			GLMSG::SNETSERVER_CTRL_MONTH NetMsg;
			NetMsg.dwMonth = dwMONTH;
			NETSEND(&NetMsg);

			CInnerInterface::GetInstance().PrintConsoleText ( "%s  : %d", "month", dwMONTH );
		}
		else if ( strCOMMAND=="/itemhold" )
		{
			if ( strArray.GetSize() != 2 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);
		
			bool bHold(true);

			if ( strPARAM_01=="on" )
			{
				bHold = true;

				CInnerInterface::GetInstance().PrintConsoleText ( "%s  : %s", "itemhold", "on" );
			}
			else if ( strPARAM_01=="off" )
			{
				bHold = false;
				CInnerInterface::GetInstance().PrintConsoleText ( "%s  : %s", "itemhold", "off" );
			}

			GLMSG::SNETSERVER_CTRL_GENITEMHOLD NetMsg;
			NetMsg.bHold = bHold;
			NETSEND(&NetMsg);
		}
		else if ( strCOMMAND=="/move2gate" || strCOMMAND=="/m2g" )
		{
			if ( strArray.GetSize() != 2 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);
			
			DWORD dwGATE = (DWORD) atoi ( strPARAM_01.GetString() );

			PLANDMANCLIENT pLand = GLGaeaClient::GetInstance().GetActiveMap();
			if ( !pLand )								return false;
			
			DxLandGateMan* pGateMan = &pLand->GetLandGateMan();
			if ( !pGateMan )							return false;

			PDXLANDGATE pGATE = pGateMan->FindLandGate ( dwGATE );
			if ( !pGATE )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "%d gate not exist", dwGATE );
			}

			if ( DxGlobalStage::GetInstance().IsEmulator() )
			{
				GLMSG::SNET_GM_MOVE2GATE_FLD NetMsgFld;
				NetMsgFld.dwGaeaID = 0;
				NetMsgFld.dwGATE = dwGATE;
				NETSEND ( &NetMsgFld );
			}
			else
			{
				GLMSG::SNET_GM_MOVE2GATE NetMsg;
				NetMsg.dwGATE = dwGATE;
				NETSEND ( &NetMsg );
			}
		}
		else if ( strCOMMAND=="/move2pos" || strCOMMAND=="/m2p" )
		{
			if ( strArray.GetSize() != 5 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);
			CString strPARAM_02 = strArray.GetAt(2);
			CString strPARAM_03 = strArray.GetAt(3);
			CString strPARAM_04 = strArray.GetAt(4);

			if ( DxGlobalStage::GetInstance().IsEmulator() )
			{
				GLMSG::SNET_GM_MOVE2MAPPOS_FLD NetMsgFld;
				NetMsgFld.nidMAP.wMainID = ( WORD ) atoi( strPARAM_01.GetString() );
				NetMsgFld.nidMAP.wSubID = ( WORD ) atoi( strPARAM_02.GetString() );
				NetMsgFld.dwPOSX = ( DWORD ) atoi( strPARAM_03.GetString() );
				NetMsgFld.dwPOSY = ( DWORD ) atoi( strPARAM_04.GetString() );
				NetMsgFld.dwGaeaID = 0;

				NETSEND( &NetMsgFld );
			}
			else
			{
				GLMSG::SNET_GM_MOVE2MAPPOS NetMsg;
				NetMsg.nidMAP.wMainID = ( WORD ) atoi( strPARAM_01.GetString() );
				NetMsg.nidMAP.wSubID = ( WORD ) atoi( strPARAM_02.GetString() );
				NetMsg.dwPOSX = ( DWORD ) atoi( strPARAM_03.GetString() );
				NetMsg.dwPOSY = ( DWORD ) atoi( strPARAM_04.GetString() );

				NETSEND( &NetMsg );
			}
		}
		else if ( strCOMMAND=="/move2char_cn" || strCOMMAND=="/m2c" )
		{
			if ( strArray.GetSize() != 2 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);

			GLMSG::SNETPC_GM_MOVE2CHAR NetMsg;
			StringCchCopy ( NetMsg.szNAME, CHAR_SZNAME, strPARAM_01.GetString() );
			NETSEND(&NetMsg);

			CInnerInterface::GetInstance().PrintConsoleText ( "move to charactor : %s", NetMsg.szNAME );
		}

		else if ( strCOMMAND=="/move2char_ci" || strCOMMAND=="/m2c_ci" )
		{
			if ( strArray.GetSize() != 2 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);
			DWORD dwCHARID = (DWORD) atoi (strPARAM_01.GetString());

			GLMSG::SNETPC_GM_MOVE2CHAR NetMsg;
			NetMsg.dwCHARID = dwCHARID;
			NETSEND(&NetMsg);

			CInnerInterface::GetInstance().PrintConsoleText ( "move to charactor : %s", NetMsg.szNAME );
		}
		else if ( strCOMMAND=="/msgview" || strCOMMAND=="/spy" )
		{
			if ( strArray.GetSize() < 2 ) return true;
			CString strPARAM_01 = strArray.GetAt(1);

			GLMSG::SNETPC_GM_GETWHISPERMSG NetMsg;
			if ( strPARAM_01=="off" )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "message view : off" );
			}else{			
				StringCchCopy( NetMsg.szNAME, CHAR_SZNAME, strPARAM_01.GetString() );
				CInnerInterface::GetInstance().PrintConsoleText ( "message view : %s on", NetMsg.szNAME );
			}
			NETSEND(&NetMsg);		

		}
		else if ( strCOMMAND=="/genchar" )
		{
			if ( strArray.GetSize() != 2 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);

			GLMSG::SNETPC_GM_GENCHAR NetMsg;
			StringCchCopy ( NetMsg.szNAME, CHAR_SZNAME, strPARAM_01.GetString() );
			NETSEND(&NetMsg);

			CInnerInterface::GetInstance().PrintConsoleText ( "Recall charactor : %s", NetMsg.szNAME );
		}
		else if ( strCOMMAND=="/genchar_ci" )
		{
			if ( strArray.GetSize() != 2 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);
			DWORD dwCHARID = (DWORD) atoi (strPARAM_01.GetString());

			GLMSG::SNETPC_GM_GENCHAR NetMsg;
			NetMsg.dwCHARID = dwCHARID;
			NETSEND(&NetMsg);
		}
		/* genchar pt, Juver, 2020/12/03 */
		else if ( strCOMMAND=="/genchar_pt" )
		{
			if ( strArray.GetSize() != 2 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);

			DWORD dwPartyID = (DWORD) atoi (strPARAM_01.GetString());

			GLMSG::SNETPC_GM_GENCHAR_PARTY NetMsg;
			NetMsg.dwPartyID = dwPartyID;
			NETSEND(&NetMsg);
		}
		else if ( strCOMMAND=="/visible" )
		{
			if ( strArray.GetSize() != 2 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);

			if ( strPARAM_01=="none" )
			{
				GLGaeaClient::GetInstance().GetCharacter()->ReqVisibleNone(TRUE);
			}
			else if ( strPARAM_01=="off" )
			{
				GLGaeaClient::GetInstance().GetCharacter()->ReqVisibleOff(TRUE);
			}
			else if ( strPARAM_01=="on" )
			{
				GLGaeaClient::GetInstance().GetCharacter()->ReqVisibleOn(TRUE);
			}
		}
		else if ( strCOMMAND=="/kickuser" || strCOMMAND=="/kick_ci" )
		{
			if ( strArray.GetSize() != 2 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);
			
			DWORD dwID = (DWORD) atoi ( strPARAM_01.GetString() );

			GLMSG::SNET_GM_KICK_USER NetMsg;
			NetMsg.dwID = dwID;
			NETSEND ( &NetMsg );
		}
		else if ( strCOMMAND=="/kick_cn" )
		{
			if ( strArray.GetSize() != 2 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);

			GLMSG::SNET_GM_KICK_USER NetMsg;
			StringCchCopy( NetMsg.szNAME, CHAR_SZNAME, strPARAM_01.GetString() );
			NETSEND ( &NetMsg );
		}
		else if( strCOMMAND=="/btg" || strCOMMAND=="/bonus" )
		{
#ifdef CH_PARAM_USEGAIN 
			return true;
#endif
			if ( strArray.GetSize() != 7 && strArray.GetSize() != 8 ) return true;

			CString strPARAM_01 = strArray.GetAt(1);
			CString strPARAM_02 = strArray.GetAt(2);
			CString strPARAM_03 = strArray.GetAt(3);
			CString strPARAM_04 = strArray.GetAt(4);
			CString strPARAM_05 = strArray.GetAt(5);
			CString strPARAM_06 = strArray.GetAt(6);
			
			int start_Lv	  = (int)atoi(strPARAM_01.GetString());
			int end_Lv		  = (int)atoi(strPARAM_02.GetString());
			int play_Time	  = (int)atoi(strPARAM_03.GetString());
			int buster_Time   = (int)atoi(strPARAM_04.GetString());
			float expGain_Rate  = (float)atof(strPARAM_05.GetString());
			float itemGain_Rate = (float)atof(strPARAM_06.GetString());

			DWORD dwEventMinute = 0;			
			if( strArray.GetSize() == 8 ) 
			{
				CString strPARAM_07;
				strPARAM_07 = strArray.GetAt(7);
				dwEventMinute   = (DWORD)atoi(strPARAM_07.GetString());
			}
			

#if !defined(_RELEASED)
			if( expGain_Rate > 10.0f ) expGain_Rate = 10.0f;
			if( itemGain_Rate > 10.0f ) itemGain_Rate = 10.0f;
#endif


			CInnerInterface::GetInstance().PrintConsoleText ( 
				"Limit Event Start, StartLv: %d, EndLv: %d, PlayTime: %d, BusterTime: %d ExpGainRate: %.3f ItemGainRate: %.3f EventMinute %d",
				start_Lv, end_Lv, play_Time, buster_Time, expGain_Rate, itemGain_Rate, dwEventMinute );

			GLMSG::SNET_GM_LIMIT_EVENT_BEGIN NetMsg;
			NetMsg.start_Lv		 = start_Lv;
			NetMsg.end_Lv		 = end_Lv;
			NetMsg.play_Time	 = play_Time;
			NetMsg.buster_Time   = buster_Time;
			NetMsg.expGain_Rate  = expGain_Rate;
			NetMsg.itemGain_Rate = itemGain_Rate;
			NetMsg.dwEventMinute = dwEventMinute;
			NETSEND ( &NetMsg );

		}
		else if( strCOMMAND=="/limit_event_end" || strCOMMAND=="/bonus_end" )
		{
			CInnerInterface::GetInstance().PrintConsoleText ( "Limit Event End" );
			GLMSG::SNET_GM_LIMIT_EVENT_END NetMsg;
			NETSEND ( &NetMsg );

		}
		else if ( strCOMMAND=="/eventexp_begin" )
		{
			if ( strArray.GetSize() != 2 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);

			float fSCALE = (float) atof ( strPARAM_01.GetString() );

			GLMSG::SNET_GM_EVENT_EXP NetMsg;
			NetMsg.fRATE = fSCALE;
			NetMsg.dwCHARID = GLGaeaClient::GetInstance().GetCharacter()->m_dwCharID;
			NETSEND ( &NetMsg );
		}
		else if ( strCOMMAND=="/eventexp_end" )
		{
			GLMSG::SNET_GM_EVENT_EXP_END NetMsg;
			NetMsg.dwCHARID = GLGaeaClient::GetInstance().GetCharacter()->m_dwCharID;
			NETSEND ( &NetMsg );
		}
		else if ( strCOMMAND=="/eventitem_begin" )
		{
			if ( strArray.GetSize() != 2 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);

			float fSCALE = (float) atof ( strPARAM_01.GetString() );

			GLMSG::SNET_GM_EVENT_ITEM_GEN NetMsg;
			NetMsg.fRATE = fSCALE;
			NetMsg.dwCHARID = GLGaeaClient::GetInstance().GetCharacter()->m_dwCharID;
			NETSEND ( &NetMsg );
		}
		else if ( strCOMMAND=="/eventitem_end" )
		{
			GLMSG::SNET_GM_EVENT_ITEM_GEN_END NetMsg;
			NetMsg.dwCHARID = GLGaeaClient::GetInstance().GetCharacter()->m_dwCharID;
			NETSEND ( &NetMsg );
		}
		else if ( strCOMMAND=="/eventmoney_begin" )
		{
			if ( strArray.GetSize() != 2 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);

			float fSCALE = (float) atof ( strPARAM_01.GetString() );

			GLMSG::SNET_GM_EVENT_MONEY_GEN NetMsg;
			NetMsg.fRATE = fSCALE;
			NetMsg.dwCHARID = GLGaeaClient::GetInstance().GetCharacter()->m_dwCharID;
			NETSEND ( &NetMsg );
		}
		else if ( strCOMMAND=="/eventmoney_end" )
		{
			GLMSG::SNET_GM_EVENT_MONEY_GEN_END NetMsg;
			NetMsg.dwCHARID = GLGaeaClient::GetInstance().GetCharacter()->m_dwCharID;
			NETSEND ( &NetMsg );
		}
		else if ( strCOMMAND=="/pk_mode" )
		{
			if ( strArray.GetSize() != 2 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);

			BOOL bMODE(FALSE);
			if ( strPARAM_01=="off" )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "pk_mode : off" );
				bMODE = FALSE;
			}
			else if ( strPARAM_01=="on" )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "pk_mode : on" );
				bMODE = TRUE;
			}
			else
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "pk_mode : invalid param" );
				return true;
			}

			GLMSG::SNET_SERVER_PLAYERKILLING_MODE NetMsg;
			NetMsg.bMODE = bMODE;
			NetMsg.dwCHARID = GLGaeaClient::GetInstance().GetCharacter()->m_dwCharID;
			NETSEND ( &NetMsg );
		}
		else if ( strCOMMAND=="/where_npc" )
		{
			if ( strArray.GetSize() != 3 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);
			CString strPARAM_02 = strArray.GetAt(2);
		
			WORD mid = (WORD) atoi (strPARAM_01.GetString());
			WORD sid = (WORD) atoi (strPARAM_02.GetString());

			CInnerInterface::GetInstance().PrintConsoleText ( "where_npc : [%d/%d]", mid, sid );

			if ( DxGlobalStage::GetInstance().IsEmulator() )
			{
				GLMSG::SNET_GM_WHERE_NPC_FLD NetMsgFld;
				NetMsgFld.nidNPC   = SNATIVEID(mid,sid);
				NetMsgFld.dwGaeaID = 0;
				NETSEND ( &NetMsgFld );
			}
			else
			{
				GLMSG::SNET_GM_WHERE_NPC NetMsg;
				NetMsg.nidNPC = SNATIVEID(mid,sid);
				NETSEND ( &NetMsg );
			}
		}
		else if ( strCOMMAND=="/crow_list" )
		{
			if ( strArray.GetSize() > 2 )			return true;

			BYTE dwFindMob = 0;
			if( strArray.GetSize() != 1 )
			{
				CString strPARAM_01 = strArray.GetAt(1);				
				if ( strPARAM_01=="mob" )
				{
					dwFindMob = 1;
				}
				else if ( strPARAM_01=="npc" )
				{
					dwFindMob = 2;
				}
				/* crow zone, Juver, 2018/02/21 */
				else if ( strPARAM_01=="zone_name" )
				{
					dwFindMob = 3;
				}
				/* crow zone, Juver, 2018/02/21 */
				else if ( strPARAM_01=="gate_name" )
				{
					dwFindMob = 4;
				}
			}

			if ( DxGlobalStage::GetInstance().IsEmulator() )
			{
				GLMSG::SNET_GM_PRINT_CROWLIST_FLD NetMsgFld;
				NetMsgFld.dwGaeaID = 0;
				NetMsgFld.dwFindMob = dwFindMob;
				NETSEND ( &NetMsgFld );
			}
			else
			{
				GLMSG::SNET_GM_PRINT_CROWLIST NetMsg;
				NetMsg.dwFindMob = dwFindMob;
				NETSEND ( &NetMsg );
			}
		}
		else if ( strCOMMAND=="/bighead" )
		{
			if ( strArray.GetSize() != 2 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);

			bool bMODE(false);
			if ( strPARAM_01=="off" )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "bighead : off" );
				bMODE = false;
			}
			else if ( strPARAM_01=="on" )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "bighead : on" );
				bMODE = true;
			}
			else
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "bighead : invalid param" );
				return true;
			}

			GLMSG::SNET_GM_BIGHEAD NetMsg;
			NetMsg.bBIGHEAD = bMODE;
			NETSEND ( &NetMsg );
		}
		else if ( strCOMMAND=="/bighand" )
		{
			if ( strArray.GetSize() != 2 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);

			bool bMODE(false);
			if ( strPARAM_01=="off" )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "bighand : off" );
				bMODE = false;
			}
			else if ( strPARAM_01=="on" )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "bighand : on" );
				bMODE = true;
			}
			else
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "bighand : invalid param" );
				return true;
			}

			GLMSG::SNET_GM_BIGHAND NetMsg;
			NetMsg.bBIGHAND = bMODE;
			NETSEND ( &NetMsg );
		}
		else if ( strCOMMAND=="/mob_gen" )
		{
			if( strArray.GetSize() == 3 ) 
			{
				CString strPARAM_01 = strArray.GetAt(1);
				CString strPARAM_02 = strArray.GetAt(2);

				WORD wMainID = (WORD) atoi (strPARAM_01.GetString() );
				WORD wSubID = (WORD) atoi (strPARAM_02.GetString() );
				
				D3DXVECTOR3 vcharpos = GLGaeaClient::GetInstance().GetCharacter()->GetPosition();
				int posx, posy;
				GLGaeaClient::GetInstance().GetActiveMap()->GetMapAxisInfo().Convert2MapPos( vcharpos.x, vcharpos.z, posx, posy );

				PCROWDATA pCrowData = GLCrowDataMan::GetInstance().GetCrowData ( wMainID, wSubID );
				if ( !pCrowData )
				{
					CInnerInterface::GetInstance().PrintConsoleText ( "mob_gen : invalid mob_id" );
					return true;
				}

				if ( DxGlobalStage::GetInstance().IsEmulator() )
				{
					GLMSG::SNET_GM_MOB_GEN_FLD NetMsgFld;
					NetMsgFld.dwGaeaID = 0;
					NetMsgFld.wMainID = wMainID;
					NetMsgFld.wSubID = wSubID;
					NetMsgFld.wPosX = (WORD)posx;
					NetMsgFld.wPosY = (WORD)posy;
					NETSEND ( &NetMsgFld );
				}
				else
				{
					GLMSG::SNET_GM_MOB_GEN NetMsg;
					NetMsg.wMainID = wMainID;
					NetMsg.wSubID = wSubID;
					NetMsg.wPosX = (WORD)posx;
					NetMsg.wPosY = (WORD)posy;
					NETSEND ( &NetMsg );
				}
			}
			else if ( strArray.GetSize() == 5 )
			{
				CString strPARAM_01 = strArray.GetAt(1);
				CString strPARAM_02 = strArray.GetAt(2);
				CString strPARAM_03 = strArray.GetAt(3);
				CString strPARAM_04 = strArray.GetAt(4);

				WORD wMainID = (WORD) atoi (strPARAM_01.GetString() );
				WORD wSubID = (WORD) atoi (strPARAM_02.GetString() );
				WORD wPosX = (WORD) atoi (strPARAM_03.GetString() );
				WORD wPosY = (WORD) atoi (strPARAM_04.GetString() );

				PCROWDATA pCrowData = GLCrowDataMan::GetInstance().GetCrowData ( wMainID, wSubID );
				if ( !pCrowData )
				{
					CInnerInterface::GetInstance().PrintConsoleText ( "mob_gen : invalid mob_id" );
					return true;
				}

				if ( DxGlobalStage::GetInstance().IsEmulator() )
				{
					GLMSG::SNET_GM_MOB_GEN_FLD NetMsgFld;
					NetMsgFld.dwGaeaID = 0;
					NetMsgFld.wMainID = wMainID;
					NetMsgFld.wSubID = wSubID;
					NetMsgFld.wPosX = wPosX;
					NetMsgFld.wPosY = wPosY;
					NETSEND ( &NetMsgFld );
				}
				else
				{
					GLMSG::SNET_GM_MOB_GEN NetMsg;
					NetMsg.wMainID = wMainID;
					NetMsg.wSubID = wSubID;
					NetMsg.wPosX = wPosX;
					NetMsg.wPosY = wPosY;
					NETSEND ( &NetMsg );
				}
			}
			else
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "mob_gen : invalid param" );
				return true;
			}

			
		}
		else if ( strCOMMAND=="/mob_gen_ex" )
		{
			if ( strArray.GetSize() != 10 )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "mob_gen_ex : invalid param" );
				return true;
			}

			CString strPARAM_01 = strArray.GetAt(1);
			CString strPARAM_02 = strArray.GetAt(2);
			CString strPARAM_03 = strArray.GetAt(3);
			CString strPARAM_04 = strArray.GetAt(4);
			CString strPARAM_05 = strArray.GetAt(5);
			CString strPARAM_06 = strArray.GetAt(6);
			CString strPARAM_07 = strArray.GetAt(7);
			CString strPARAM_08 = strArray.GetAt(8);
			CString strPARAM_09 = strArray.GetAt(9);
			
			WORD wMobMID = (WORD) atoi (strPARAM_01.GetString() );
			WORD wMobSID = (WORD) atoi (strPARAM_02.GetString() );
			WORD wMapMID = (WORD) atoi (strPARAM_03.GetString() );
			WORD wMapSID = (WORD) atoi (strPARAM_04.GetString() );
			WORD wPosX	 = (WORD) atoi (strPARAM_05.GetString() );
			WORD wPosY	 = (WORD) atoi (strPARAM_06.GetString() );
			WORD wRange  = (WORD) atoi (strPARAM_07.GetString() );
			WORD wNum	 = (WORD) atoi (strPARAM_08.GetString() );
			WORD wChannel = (WORD) atoi (strPARAM_09.GetString() );

			PCROWDATA pCrowData = GLCrowDataMan::GetInstance().GetCrowData ( wMobMID, wMobSID );
			if ( !pCrowData )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "mob_gen_ex : invalid mob_id" );
				return false;
			}
			
			SNATIVEID sMapID(wMapMID, wMapSID);
			GLMapList::FIELDMAP MapsList = GLGaeaClient::GetInstance().GetMapList ();
			GLMapList::FIELDMAP_ITER iter = MapsList.find ( sMapID.dwID );
			if ( iter==MapsList.end() )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "mob_gen_ex : invalid map_id" );
				return false;
			}

			if ( wRange*100 < wNum )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "mob_gen_ex : out of mob amount in range" );
				return false;
			}

			if ( DxGlobalStage::GetInstance().IsEmulator() )
			{
				GLMSG::SNET_GM_MOB_GEN_EX_FLD NetMsgFld;
				NetMsgFld.wMobMID  = wMobMID;
				NetMsgFld.wMobSID  = wMobSID;
				NetMsgFld.wMapMID  = wMapMID;
				NetMsgFld.wMapSID  = wMapSID;
				NetMsgFld.wPosX	   = wPosX;
				NetMsgFld.wPosY    = wPosY;
				NetMsgFld.wRange   = wRange;
				NetMsgFld.wNum     = wNum;
				NetMsgFld.dwGaeaID = 0;
				NETSEND ( &NetMsgFld );
			}
			else
			{
				GLMSG::SNET_GM_MOB_GEN_EX NetMsg;
				NetMsg.wMobMID = wMobMID;
				NetMsg.wMobSID = wMobSID;
				NetMsg.wMapMID = wMapMID;
				NetMsg.wMapSID = wMapSID;
				NetMsg.wPosX   = wPosX;
				NetMsg.wPosY   = wPosY;
				NetMsg.wRange  = wRange;
				NetMsg.wNum	   = wNum;
				NetMsg.bThisChannel = wChannel;
				NETSEND ( &NetMsg );
			}
		}
		else if ( strCOMMAND=="/mob_del" )
		{
			if ( strArray.GetSize() > 3 )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "mob_del : invalid param" );
				return true;
			}

			WORD wMobMID = USHRT_MAX;
			WORD wMobSID = USHRT_MAX;
			bool bMaterial = false;

			if ( strArray.GetSize() == 2 )
			{
				 CString strPARAM_01 = strArray.GetAt(1);
				 bMaterial = (bool) atoi( strPARAM_01.GetString() );
			}

			if ( strArray.GetSize() == 3 )
			{
				CString strPARAM_01 = strArray.GetAt(1);
				CString strPARAM_02 = strArray.GetAt(2);
				wMobMID = (WORD) atoi (strPARAM_01.GetString() );
				wMobSID = (WORD) atoi (strPARAM_02.GetString() );
			}


			if ( DxGlobalStage::GetInstance().IsEmulator() )
			{
				GLMSG::SNET_GM_MOB_DEL_FLD NetMsgFld;
				NetMsgFld.dwGaeaID = 0;	
				NetMsgFld.sMobID.wMainID = wMobMID;
				NetMsgFld.sMobID.wSubID = wMobSID;
				NetMsgFld.bMaterial = bMaterial;
				NETSEND ( &NetMsgFld );
			}
			else
			{
				GLMSG::SNET_GM_MOB_DEL NetMsg;
				NetMsg.sMobID.wMainID = wMobMID;
				NetMsg.sMobID.wSubID = wMobSID;
				NetMsg.bMaterial = bMaterial;
				NETSEND ( &NetMsg );
			}
		}
		else if ( strCOMMAND=="/pvp" )
        {
            if (dwUSERLVL != NSUSER_TYPE::USER_TYPE_MASTER ||
                (strArray.GetSize() != 2 && strArray.GetSize() != 3))
            {
                CInnerInterface::GetInstance().PrintConsoleText("pvp : invalid param");
                return true;
            }
            const CString event = strArray.GetAt(1);
            GLMSG::SNET_GM_PVP_CONTROL msg;
            bool valid = true;
            if (strArray.GetSize() == 2)
            {
                if (event == "tw") msg.emType = PVP_CONTROL_TYPE_TW;
                else if (event == "sw") msg.emType = PVP_CONTROL_TYPE_SW;
                else if (event == "rr") msg.emType = PVP_CONTROL_TYPE_RR;
                else if (event == "cw") msg.emType = PVP_CONTROL_TYPE_CW;
                else if (event == "cdm") msg.emType = PVP_CONTROL_TYPE_CDM;
                else if (event == "ctf") msg.emType = PVP_CONTROL_TYPE_CTF;
                else if (event == "woe" || event == "emp") msg.emType = PVP_CONTROL_TYPE_WOE;
                else valid = false;
            }
            else
            {
                const CString stage = strArray.GetAt(2);
                if (event == "tw" && stage == "register") msg.emType = PVP_CONTROL_TW_REGISTER;
                else if (event == "tw" && stage == "start") msg.emType = PVP_CONTROL_TW_START;
                else if (event == "tw" && stage == "end") msg.emType = PVP_CONTROL_TW_END;
                else if (event == "tw" && stage == "reward") msg.emType = PVP_CONTROL_TW_REWARD_END;
                else if ((event == "emp" || event == "woe") && stage == "register") msg.emType = PVP_CONTROL_WOE_REGISTER;
                else if ((event == "emp" || event == "woe") && stage == "start") msg.emType = PVP_CONTROL_WOE_START;
                else if ((event == "emp" || event == "woe") && stage == "end") msg.emType = PVP_CONTROL_WOE_END;
                else if ((event == "emp" || event == "woe") && stage == "reward") msg.emType = PVP_CONTROL_WOE_REWARD_END;
                else if (event == "cw" && stage == "start") msg.emType = PVP_CONTROL_CW_START;
                else if (event == "cw" && stage == "end") msg.emType = PVP_CONTROL_CW_END;
                else valid = false;
            }
            if (valid) NETSEND(&msg);
            else CInnerInterface::GetInstance().PrintConsoleText("pvp : invalid param");
        }
		else if ( strCOMMAND=="/mob_del_ex" )
		{
			if ( strArray.GetSize() != 6 )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "mob_del_ex : invalid param" );
				return true;
			}

			CString strPARAM_01 = strArray.GetAt(1);
			CString strPARAM_02 = strArray.GetAt(2);
			CString strPARAM_03 = strArray.GetAt(3);
			CString strPARAM_04 = strArray.GetAt(4);
			CString strPARAM_05 = strArray.GetAt(5);
			
			WORD wMobMID = (WORD) atoi (strPARAM_01.GetString() );
			WORD wMobSID = (WORD) atoi (strPARAM_02.GetString() );
			WORD wMapMID = (WORD) atoi (strPARAM_03.GetString() );
			WORD wMapSID = (WORD) atoi (strPARAM_04.GetString() );
			WORD wChannel = (WORD) atoi (strPARAM_05.GetString() );

			PCROWDATA pCrowData = GLCrowDataMan::GetInstance().GetCrowData ( wMobMID, wMobSID );
			if ( !pCrowData )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "mob_gen_ex : invalid mob_id" );
				return false;
			}
			
			SNATIVEID sMapID(wMapMID, wMapSID);
			GLMapList::FIELDMAP MapsList = GLGaeaClient::GetInstance().GetMapList ();
			GLMapList::FIELDMAP_ITER iter = MapsList.find ( sMapID.dwID );
			if ( iter==MapsList.end() )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "mob_gen_ex : invalid map_id" );
				return false;
			}
			if ( DxGlobalStage::GetInstance().IsEmulator() )
			{
				GLMSG::SNET_GM_MOB_DEL_EX_FLD NetMsgFld;
				NetMsgFld.wMobMID = wMobMID;
				NetMsgFld.wMobSID = wMobSID;
				NetMsgFld.wMapMID = wMapMID;
				NetMsgFld.wMapSID = wMapSID;
				NETSEND ( &NetMsgFld );
			}
			else
			{
				GLMSG::SNET_GM_MOB_DEL_EX NetMsg;
				NetMsg.wMobMID = wMobMID;
				NetMsg.wMobSID = wMobSID;
				NetMsg.wMapMID = wMapMID;
				NetMsg.wMapSID = wMapSID;
				NETSEND ( &NetMsg );
			}			
		}
		else if ( strCOMMAND=="/lev_new" )
		{
			if ( strArray.GetSize() != 2 )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "lev_new : invalid param" );
				return true;
			}
			CString strPARAM_01 = strArray.GetAt(1);

			PLANDMANCLIENT pLAND = GLGaeaClient::GetInstance().GetActiveMap();
			if ( !pLAND )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "lev_new : unknown error" );
				return true;
			}

			SNATIVEID nidMAP = pLAND->GetMapID();

			GLMSG::SNET_GM_MOB_LEV NetMsg;
			NetMsg.wMAP_MID = nidMAP.wMainID;
			NetMsg.wMAP_SID = nidMAP.wSubID;
			StringCchCopy ( NetMsg.szLevelFile, GLMSG::SNET_GM_MOB_LEV::FILE_NAME, strPARAM_01.GetString() );
			NETSEND ( &NetMsg );
		}
		else if ( strCOMMAND=="/lev_del" )
		{
			PLANDMANCLIENT pLAND = GLGaeaClient::GetInstance().GetActiveMap();
			if ( !pLAND )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "lev_del : unknown error" );
				return true;
			}

			SNATIVEID nidMAP = pLAND->GetMapID();

			GLMSG::SNET_GM_MOB_LEV_CLEAR NetMsg;
			NetMsg.wMAP_MID = nidMAP.wMainID;
			NetMsg.wMAP_SID = nidMAP.wSubID;
			NETSEND ( &NetMsg );
		}
		/*chatblock reason, Juver, 2018/09/25 */
		else if ( strCOMMAND=="/chatblock_ua" )
		{
			if ( strArray.GetSize() != 4 )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "chatblock_ua : invalid param" );
				return true;
			}

			CString strPARAM_01 = strArray.GetAt(1);
			CString strPARAM_02 = strArray.GetAt(2);
			CString strPARAM_03 = strArray.GetAt(3);

			DWORD dwMinute = (DWORD) atoi (strPARAM_02.GetString());

			if ( dwMinute > RPARAM::dwChatBlockMaxMinute )
			{
				CTimeSpan tTimeSpan( 0, 0, RPARAM::dwChatBlockMaxMinute, 0 );
				CInnerInterface::GetInstance().PrintConsoleText ( "maximum chat block minute is %u or %I64d days", RPARAM::dwChatBlockMaxMinute, tTimeSpan.GetDays() );
				return true;
			}

			if ( dwMinute > MAXIMUM_CHATBLOCK_MINUTE )
				return true;

			GLMSG::SNET_GM_CHAT_BLOCK_UACCOUNT	NetMsg;
			StringCchCopy ( NetMsg.szUACCOUNT, USR_ID_LENGTH+1, strPARAM_01.GetString() );
			NetMsg.dwBLOCK_MINUTE = dwMinute;
			StringCchCopy ( NetMsg.szReason, sizeof NetMsg.szReason, strPARAM_03.GetString() );
			NETSEND ( &NetMsg );

			CInnerInterface::GetInstance().PrintConsoleText ( "request chat block : uaccount %s, minute %d, reason \"%s\"",
				NetMsg.szUACCOUNT, NetMsg.dwBLOCK_MINUTE, NetMsg.szReason );
		}
		/*chatblock reason, Juver, 2018/09/25 */
		else if ( strCOMMAND=="/chatblock_cn" )
		{
			if ( strArray.GetSize() != 4 )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "chatblock_cn : invalid param" );
				return true;
			}

			CString strPARAM_01 = strArray.GetAt(1);
			CString strPARAM_02 = strArray.GetAt(2);
			CString strPARAM_03 = strArray.GetAt(3);

			DWORD dwMinute = (DWORD) atoi (strPARAM_02.GetString());

			if ( dwMinute > RPARAM::dwChatBlockMaxMinute )
			{
				CTimeSpan tTimeSpan( 0, 0, RPARAM::dwChatBlockMaxMinute, 0 );
				CInnerInterface::GetInstance().PrintConsoleText ( "maximum chat block minute is %u or %I64d days", RPARAM::dwChatBlockMaxMinute, tTimeSpan.GetDays() );
				return true;
			}

			if ( dwMinute > MAXIMUM_CHATBLOCK_MINUTE )
				return true;

			GLMSG::SNET_GM_CHAT_BLOCK_CHARNAME	NetMsg;
			StringCchCopy ( NetMsg.szCHARNAME, CHAR_SZNAME, strPARAM_01.GetString() );
			NetMsg.dwBLOCK_MINUTE = dwMinute;
			StringCchCopy ( NetMsg.szReason, sizeof NetMsg.szReason, strPARAM_03.GetString() );
			NETSEND ( &NetMsg );

			CInnerInterface::GetInstance().PrintConsoleText ( "request chat block : charname %s, minute %d, reason \"%s\"",
				NetMsg.szCHARNAME, NetMsg.dwBLOCK_MINUTE, NetMsg.szReason );
		}
		/*chatblock reason, Juver, 2018/09/25 */
		else if ( strCOMMAND=="/chatblock_ci" )
		{
			if ( strArray.GetSize() != 4 )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "chatblock_ci : invalid param" );
				return true;
			}

			CString strPARAM_01 = strArray.GetAt(1);
			CString strPARAM_02 = strArray.GetAt(2);
			CString strPARAM_03 = strArray.GetAt(3);

			DWORD dwCHARID = (DWORD) atoi (strPARAM_01.GetString());
			DWORD dwMinute = (DWORD) atoi (strPARAM_02.GetString());

			if ( dwMinute > RPARAM::dwChatBlockMaxMinute )
			{
				CTimeSpan tTimeSpan( 0, 0, RPARAM::dwChatBlockMaxMinute, 0 );
				CInnerInterface::GetInstance().PrintConsoleText ( "maximum chat block minute is %u or %I64d days", RPARAM::dwChatBlockMaxMinute, tTimeSpan.GetDays() );
				return true;
			}

			if ( dwMinute > MAXIMUM_CHATBLOCK_MINUTE )
				return true;

			GLMSG::SNET_GM_CHAT_BLOCK_CHARID	NetMsg;
			NetMsg.dwCHARID = dwCHARID;
			NetMsg.dwBLOCK_MINUTE = dwMinute;
			StringCchCopy ( NetMsg.szReason, sizeof NetMsg.szReason, strPARAM_03.GetString() );
			NETSEND ( &NetMsg );

			CInnerInterface::GetInstance().PrintConsoleText ( "request chat block : charid %d, minute %d, reason \"%s\"",
				NetMsg.dwCHARID, NetMsg.dwBLOCK_MINUTE, NetMsg.szReason );
		}
		else if ( strCOMMAND=="/charinfo_cn" )
		{
			if ( strArray.GetSize() != 2 )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "charinfo_cn : invalid param" );
				return true;
			}

			CString strPARAM_01 = strArray.GetAt(1);

			GLMSG::SNET_GM_CHAR_INFO_4NAME NetMsg;
			StringCchCopy ( NetMsg.szCHARNAME, CHAR_SZNAME, strPARAM_01.GetString() );
			NETSEND ( &NetMsg );
		}
		else if ( strCOMMAND=="/charinfo_ci" )
		{
			if ( strArray.GetSize() != 2 )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "charinfo_ci : invalid param" );
				return true;
			}

			CString strPARAM_01 = strArray.GetAt(1);
			
			DWORD dwCHARID = (DWORD) atoi (strPARAM_01.GetString());

			GLMSG::SNET_GM_CHAR_INFO_4CHARID NetMsg;
			NetMsg.dwCHARID = dwCHARID;
			NETSEND ( &NetMsg );
		}
		else if ( strCOMMAND=="/freepk_on" )
		{
			if ( strArray.GetSize() != 4 )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "freepk : invalid param" );
				return true;
			}

			PLANDMANCLIENT pLAND = GLGaeaClient::GetInstance().GetActiveMap();
			if ( !pLAND )			return true;

			CString strPARAM_01 = strArray.GetAt(1);
			CString strPARAM_02 = strArray.GetAt(2);
			CString strPARAM_03 = strArray.GetAt(3);

			DWORD dwTIME = (DWORD) atoi (strPARAM_01.GetString());
			/*dmk14 freepk*/
			DWORD dwMid = (DWORD) atoi (strPARAM_02.GetString());
			DWORD dwSid = (DWORD) atoi (strPARAM_03.GetString());

			GLMSG::SNET_GM_FREEPK NetMsg;
			NetMsg.dwPKTIME = dwTIME;
			/*dmk14 freepk*/
			NetMsg.sMapID = pLAND->GetMapID();	
			NetMsg.sItemReward = SNATIVEID(dwMid,dwSid);
			NETSEND ( &NetMsg );
		}
		else if ( strCOMMAND=="/freepk_off" )
		{
			DWORD dwTIME(0);

			GLMSG::SNET_GM_FREEPK NetMsg;
			NetMsg.dwPKTIME = dwTIME;
			NETSEND ( &NetMsg );
		}
		else if ( strCOMMAND=="/warning_msg" )
		{
			if ( strArray.GetSize() != 2 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);

			bool bOn(false);
			if ( strPARAM_01=="off" )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "Warning Message : off" );
				bOn = false;
			}
			else if ( strPARAM_01=="on" )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "Warning Message : on" );
				bOn = true;
			}
			else
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "warning_msg : invalid param" );
				return true;
			}

			GLMSG::SNET_GM_WARNING_MSG NetMsg;
			NetMsg.bOn = bOn;
			NETSEND ( &NetMsg );
		}
		//	Memo :	(이동속도설정 1~50까지만 설정가능)
		//			(공격속도설정 1~50까지만 설정가능)
		//			(공격력설정 1~50까지만 설정가능)
		else if( strCOMMAND=="/event_ex_begin" )
		{
			if ( strArray.GetSize() != 3 )			return true;
			
			CString strPARAM_01 = strArray.GetAt(1);
			CString strPARAM_02 = strArray.GetAt(2);

			EMGM_EVENT_TYPE emType(EMGM_EVENT_NONE);
			WORD wValue = (WORD)atoi( strPARAM_02.GetString() );

			if ( strPARAM_01=="speed" )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "event_ex_begin : speed" );
				emType = EMGM_EVENT_SPEED;
			}
			else if ( strPARAM_01=="aspeed" )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "event_ex_begin : aspeed" );
				emType = EMGM_EVENT_ASPEED;
			}
			else if ( strPARAM_01=="attack" )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "event_ex_begin : attack" );
				emType = EMGM_EVENT_ATTACK;
			}
			else
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "event_ex_begin : invalid param" );
				return true;
			}

			GLMSG::SNET_GM_EVENT_EX NetMsg;
			NetMsg.emType = emType;
			NetMsg.wValue = wValue;
			NETSEND ( &NetMsg );
		}
		else if( strCOMMAND=="/event_ex_end" )
		{
			if ( strArray.GetSize() != 2 )			return true;

			CString strPARAM_01 = strArray.GetAt(1);
			EMGM_EVENT_TYPE emType(EMGM_EVENT_NONE);

			if ( strPARAM_01=="speed" )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "event_ex_end : speed" );
				emType = EMGM_EVENT_SPEED;
			}
			else if ( strPARAM_01=="aspeed" )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "event_ex_end : aspeed" );
				emType = EMGM_EVENT_ASPEED;
			}
			else if ( strPARAM_01=="attack" )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "event_ex_end : attack" );
				emType = EMGM_EVENT_ATTACK;
			}
			else
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "event_ex_end : invalid param" );
				return true;
			}

			GLMSG::SNET_GM_EVENT_EX_END NetMsg;
			NetMsg.emType = emType;
			NETSEND ( &NetMsg );
		}
		
		/*event map move, Juver, 2017/08/25 */
		else if ( strCOMMAND=="/m2mp" )
		{
			if ( strArray.GetSize() != 5 )			return true;

			CString strPARAM_01 = strArray.GetAt(1); //map mid
			CString strPARAM_02 = strArray.GetAt(2); //map sid
			CString strPARAM_03 = strArray.GetAt(3); //map posx
			CString strPARAM_04 = strArray.GetAt(4); //map posy

			if ( DxGlobalStage::GetInstance().IsEmulator() )
			{
				GLMSG::SNETPC_REQ_EVENT_MOVEMAP_FLD net_msg_command;
				net_msg_command.nidMAP.wMainID = (WORD)atoi( strPARAM_01.GetString() );
				net_msg_command.nidMAP.wSubID = (WORD)atoi( strPARAM_02.GetString() );
				net_msg_command.wPosX = (WORD)atoi( strPARAM_03.GetString() );
				net_msg_command.wPosY = (WORD)atoi( strPARAM_04.GetString() );
				net_msg_command.bCurMapCheck = FALSE;
				net_msg_command.bCalculatePos = TRUE;
				net_msg_command.dwCharID = 0;

				NETSEND(&net_msg_command);
			}
			else
			{
				GLMSG::SNETPC_GM_MOVE2_MAPPOS net_msg_command;
				net_msg_command.nidMAP.wMainID = (WORD)atoi( strPARAM_01.GetString() );
				net_msg_command.nidMAP.wSubID = (WORD)atoi( strPARAM_02.GetString() );
				net_msg_command.wPosX = (WORD)atoi( strPARAM_03.GetString() );
				net_msg_command.wPosY = (WORD)atoi( strPARAM_04.GetString() );

				NETSEND(&net_msg_command);
			}
			
		}
		/*private market set, Juver, 2018/01/02 */
		else if ( strCOMMAND=="/setvend_on" )
		{
			GLMSG::SNET_GM_SET_PRIVATE_MARKET NetMsg;
			NetMsg.bEnable = TRUE;
			NETSEND ( &NetMsg );
			CInnerInterface::GetInstance().PrintConsoleText ( "vend on" );
		}
		/*private market set, Juver, 2018/01/02 */
		else if ( strCOMMAND=="/setvend_off" )
		{
			GLMSG::SNET_GM_SET_PRIVATE_MARKET NetMsg;
			NetMsg.bEnable = FALSE;
			NETSEND ( &NetMsg );
			CInnerInterface::GetInstance().PrintConsoleText ( "vend off" );
		}
		/*megaphone set, Juver, 2018/01/02 */
		else if ( strCOMMAND=="/setmega_on" )
		{
			GLMSG::SNET_GM_SET_MEGAPHONE NetMsg;
			NetMsg.bEnable = TRUE;
			NETSEND ( &NetMsg );
			CInnerInterface::GetInstance().PrintConsoleText ( "mega on" );
		}
		/*megaphone set, Juver, 2018/01/02 */
		else if ( strCOMMAND=="/setmega_off" )
		{
			GLMSG::SNET_GM_SET_MEGAPHONE NetMsg;
			NetMsg.bEnable = FALSE;
			NETSEND ( &NetMsg );
			CInnerInterface::GetInstance().PrintConsoleText ( "mega off" );
		}
		/* additional gm commands, Juver, 2018/03/01 */
		else if ( strCOMMAND== "/km" )
		{
			// /km <item-main> <item-sub> <password> <amount>
			if ( dwUSERLVL != NSUSER_TYPE::USER_TYPE_MASTER || strArray.GetSize() != 5 )
				return true;
			const CString mainText = strArray.GetAt(1);
			const CString subText = strArray.GetAt(2);
			const CString countText = strArray.GetAt(4);
			std::uint32_t mainId = 0, subId = 0, count = 0;
			if (!GMItemValidate::ParseDword(mainText.GetString(), mainId) ||
				!GMItemValidate::ParseDword(subText.GetString(), subId) ||
				!GMItemValidate::ParseDword(countText.GetString(), count) ||
				mainId > USHRT_MAX || subId > USHRT_MAX || !count)
			{
				CInnerInterface::GetInstance().PrintConsoleText("km: invalid item ID or amount");
				return true;
			}
			GLGaeaClient::GetInstance().GetCharacter()->GMGetItem(
				static_cast<WORD>(mainId), static_cast<WORD>(subId), static_cast<DWORD>(count), strArray.GetAt(3).GetString(), true);
		}
		else if ( strCOMMAND== "/item" || strCOMMAND== "/get_item_range" ) 
		{
			CInnerInterface::GetInstance().PrintConsoleText ( "Command disabled." );
			return true;
		}
		/* additional gm commands, Juver, 2018/03/01 */
		else if ( strCOMMAND== "/get_inven_open" ) 
		{
			if ( strArray.GetSize() != 2 )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "invalid command!" );
				return true;
			}

			CString strPARAM = strArray.GetAt(1); 
			std::string strpass = strPARAM.GetString();
			GLGaeaClient::GetInstance().GetCharacter()->GMInvenOpen( strpass );
		}
		/* additional gm commands, Juver, 2018/03/01 */
		else if ( strCOMMAND== "/get_skill_all" ) 
		{
			if ( strArray.GetSize() != 2 )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "invalid command!" );
				return true;
			}

			CString strPARAM = strArray.GetAt(1); 
			std::string strpass = strPARAM.GetString();
			GLGaeaClient::GetInstance().GetCharacter()->GMGetSkillAll( strpass );
		}
		/* additional gm commands, Juver, 2018/03/01 */
		else if ( strCOMMAND== "/get_skill" ) 
		{
			if ( strArray.GetSize() != 4 )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "invalid command!" );
				return true;
			}

			CString strPARAM_01 = strArray.GetAt(1); //mid
			CString strPARAM_02 = strArray.GetAt(2); //sid
			CString strPARAM_03 = strArray.GetAt(3); //pass

			WORD wmid = (WORD) atoi ( strPARAM_01.GetString() );
			WORD wsid = (WORD) atoi ( strPARAM_02.GetString() );
			std::string strpass = strPARAM_03.GetString();

			GLGaeaClient::GetInstance().GetCharacter()->GMGetSkill( wmid, wsid, strpass );
		}
		/* additional gm commands, Juver, 2018/03/02 */
		else if ( strCOMMAND == "/get_level" )
		{
			if ( strArray.GetSize() != 3 )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "invalid command!" );
				return true;
			}

			CString strPARAM_01 = strArray.GetAt(1);
			CString strPARAM_02 = strArray.GetAt(2);

			WORD wLEVEL = (WORD) atoi ( strPARAM_01.GetString() );
			std::string strpass = strPARAM_02.GetString();

			GLGaeaClient::GetInstance().GetCharacter()->GMGetLevel( wLEVEL, strpass );
		}
		/* additional gm commands, Juver, 2018/03/02 */
		else if ( strCOMMAND == "/get_stats" )
		{
			if ( strArray.GetSize() != 3 && strArray.GetSize() != 4 )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "invalid command!" );
				return true;
			}

			if( strArray.GetSize() == 3 )
			{
				CString strPARAM_01 = strArray.GetAt(1);
				CString strPARAM_02 = strArray.GetAt(2);

				EMSTATS emSTAT( EMSIZE );
				WORD wNum = (WORD)atoi ( strPARAM_01.GetString() );
				std::string strpass = strPARAM_02.GetString();
				GLGaeaClient::GetInstance().GetCharacter()->GMGetStat( emSTAT, wNum, strpass );
			}
			else if( strArray.GetSize() == 4 )
			{
				CString strPARAM_01 = strArray.GetAt(1);
				CString strPARAM_02 = strArray.GetAt(2);
				CString strPARAM_03 = strArray.GetAt(3);

				EMSTATS emSTAT( EMSIZE );

				if ( strPARAM_01 == "pow" )
				{
					emSTAT = EMPOW;
				}
				else if ( strPARAM_01 == "dex" )
				{
					emSTAT = EMDEX;
				}
				else if ( strPARAM_01 == "int" )
				{
					emSTAT = EMSPI;
				}
				else if ( strPARAM_01 == "vit" )
				{
					emSTAT = EMSTR;
				}
				else if ( strPARAM_01 == "stm" )
				{
					emSTAT = EMSTA;
				}

				WORD wNum = (WORD)atoi ( strPARAM_02.GetString() );
				std::string strpass = strPARAM_03.GetString();
				GLGaeaClient::GetInstance().GetCharacter()->GMGetStat( emSTAT, wNum, strpass );
			}	
		}
		/* additional gm commands, Juver, 2018/03/02 */
		else if ( strCOMMAND == "/get_statpoint" )
		{
			if ( strArray.GetSize() != 3 )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "invalid command!" );
				return true;
			}

			CString strPARAM_01 = strArray.GetAt(1);
			CString strPARAM_02 = strArray.GetAt(2);

			WORD wNUM = (WORD)  atoi ( strPARAM_01.GetString() );
			std::string strpass = strPARAM_02.GetString();
			GLGaeaClient::GetInstance().GetCharacter()->GMGetStatP( wNUM, strpass );

		}
		/* additional gm commands, Juver, 2018/03/02 */
		else if ( strCOMMAND == "/get_skillpoint" )
		{
			if ( strArray.GetSize() != 3 )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "invalid command!" );
				return true;
			}

			CString strPARAM_01 = strArray.GetAt(1);
			CString strPARAM_02 = strArray.GetAt(2);

			WORD wNUM = (WORD)  atoi ( strPARAM_01.GetString() );
			std::string strpass = strPARAM_02.GetString();
			GLGaeaClient::GetInstance().GetCharacter()->GMGetSkillP( wNUM, strpass );

		}
		/*gm command send item, Juver, 2019/03/23 — disabled */
		else if ( strCOMMAND== "/send_item" ) 
		{
			CInnerInterface::GetInstance().PrintConsoleText ( "Command disabled." );
			return true;
		}
		else if ( strCOMMAND == "/get_crow_time" )
		{
			if ( strArray.GetSize() != 6 && strArray.GetSize() != 4 )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "invalid command!" );
				return true;
			}

			if ( strArray.GetSize() == 6)
			{
				CString strPARAM_01 = strArray.GetAt(1); //mob mid
				CString strPARAM_02 = strArray.GetAt(2); //mob sid
				CString strPARAM_03 = strArray.GetAt(3); //map mid
				CString strPARAM_04 = strArray.GetAt(4); //map sid
				CString strPARAM_05 = strArray.GetAt(5); //pass

				WORD wMobMID = (WORD) atoi ( strPARAM_01.GetString() );
				WORD wMobSID = (WORD) atoi ( strPARAM_02.GetString() );
				WORD wMapMID = (WORD) atoi ( strPARAM_03.GetString() );
				WORD wMapSID = (WORD) atoi ( strPARAM_04.GetString() );
				std::string strPass = strPARAM_05.GetString();

				GLGaeaClient::GetInstance().GetCharacter()->GMGetCrowTime( wMobMID, wMobSID, wMapMID, wMapSID, strPass );
			}
			else if ( strArray.GetSize() == 4 )
			{
				CString strPARAM_01 = strArray.GetAt(1); //mob mid
				CString strPARAM_02 = strArray.GetAt(2); //mob sid
				CString strPARAM_03 = strArray.GetAt(3); //pass

				WORD wMobMID = (WORD) atoi ( strPARAM_01.GetString() );
				WORD wMobSID = (WORD) atoi ( strPARAM_02.GetString() );
				std::string strPass = strPARAM_03.GetString();

				PLANDMANCLIENT pLAND = GLGaeaClient::GetInstance().GetActiveMap();
				if ( pLAND )
				{
					SNATIVEID nidMAP = pLAND->GetMapID();
					GLGaeaClient::GetInstance().GetCharacter()->GMGetCrowTime( wMobMID, wMobSID, nidMAP.wMainID, nidMAP.wSubID, strPass );
				}
			}
			
		}
		else if ( strCOMMAND == "/contri_event_tw_start" )
		{
			if ( strArray.GetSize() != 3 )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "invalid command!" );
				return true;
			}

			CString strPARAM_01 = strArray.GetAt(1); //multi
			CString strPARAM_02 = strArray.GetAt(2); //pass

			float fMulti  = (float)atof(strPARAM_01.GetString());
			std::string strPass = strPARAM_02.GetString();

			GLGaeaClient::GetInstance().GetCharacter()->GMEventContriTyranny( fMulti, strPass.c_str() );
		}
		else if ( strCOMMAND == "/contri_event_tw_end" )
		{
			if ( strArray.GetSize() != 2 )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "invalid command!" );
				return true;
			}

			CString strPARAM_01 = strArray.GetAt(1); //pass
			std::string strPass = strPARAM_01.GetString();

			GLGaeaClient::GetInstance().GetCharacter()->GMEventContriTyranny( 1.0f, strPass.c_str() );
		}
		else if ( strCOMMAND == "/contri_event_sw_start" )
		{
			if ( strArray.GetSize() != 3 )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "invalid command!" );
				return true;
			}

			CString strPARAM_01 = strArray.GetAt(1); //multi
			CString strPARAM_02 = strArray.GetAt(2); //pass

			float fMulti  = (float)atof(strPARAM_01.GetString());
			std::string strPass = strPARAM_02.GetString();

			GLGaeaClient::GetInstance().GetCharacter()->GMEventContriSchoolWar( fMulti, strPass.c_str() );
		}
		else if ( strCOMMAND == "/contri_event_sw_end" )
		{
			if ( strArray.GetSize() != 2 )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "invalid command!" );
				return true;
			}

			CString strPARAM_01 = strArray.GetAt(1); //pass
			std::string strPass = strPARAM_01.GetString();

			GLGaeaClient::GetInstance().GetCharacter()->GMEventContriSchoolWar( 1.0f, strPass.c_str() );
		}
		else if ( strCOMMAND == "/contri_event_ctf_start" )
		{
			if ( strArray.GetSize() != 3 )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "invalid command!" );
				return true;
			}

			CString strPARAM_01 = strArray.GetAt(1); //multi
			CString strPARAM_02 = strArray.GetAt(2); //pass

			float fMulti  = (float)atof(strPARAM_01.GetString());
			std::string strPass = strPARAM_02.GetString();

			GLGaeaClient::GetInstance().GetCharacter()->GMEventContrinCaptureTheFlag( fMulti, strPass.c_str() );
		}
		else if ( strCOMMAND == "/contri_event_ctf_end" )
		{
			if ( strArray.GetSize() != 2 )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "invalid command!" );
				return true;
			}

			CString strPARAM_01 = strArray.GetAt(1); //pass
			std::string strPass = strPARAM_01.GetString();

			GLGaeaClient::GetInstance().GetCharacter()->GMEventContrinCaptureTheFlag( 1.0f, strPass.c_str() );
		}
		else if ( strCOMMAND == "/kickout" )
		{
			if ( strArray.GetSize() != 4 )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "invalid command!" );
				return true;
			}

			CString strPARAM_01 = strArray.GetAt(1); //usernum
			CString strPARAM_02 = strArray.GetAt(2); //time
			CString strPARAM_03 = strArray.GetAt(3); //pass

			DWORD dwUserNum = (DWORD) atoi ( strPARAM_01.GetString() );
			float fTime = (float)atof(strPARAM_02.GetString());
			std::string strPass = strPARAM_03.GetString();

			GLGaeaClient::GetInstance().GetCharacter()->GMKickOut( dwUserNum, fTime, strPass );
		}
		else if ( strCOMMAND == "/pcid" )
		{
			if ( strArray.GetSize() != 4 )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "invalid command!" );
				return true;
			}

			CString strPARAM_01 = strArray.GetAt(1); //action type
			CString strPARAM_02 = strArray.GetAt(2); //charid
			CString strPARAM_03 = strArray.GetAt(3); //pass

			DWORD dwType = (DWORD) atoi ( strPARAM_01.GetString() );
			DWORD dwCharID = (DWORD) atoi ( strPARAM_02.GetString() );
			std::string strPass = strPARAM_03.GetString();

			GLGaeaClient::GetInstance().GetCharacter()->GMPCIDGet( dwType, dwCharID, strPass );
		}
		else if ( strCOMMAND == "/restrict" )
		{
			if ( strArray.GetSize() != 4 )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "invalid command!" );
				return true;
			}

			CString strPARAM_01 = strArray.GetAt(1); //charid
			CString strPARAM_02 = strArray.GetAt(2); //on off
			CString strPARAM_03 = strArray.GetAt(3); //pass

			DWORD dwCharID = (DWORD) atoi ( strPARAM_01.GetString() );

			bool bRestrict = false;
			if ( strPARAM_02 == "on" )
				bRestrict = true;
			
			std::string strPass = strPARAM_03.GetString();

			GLGaeaClient::GetInstance().GetCharacter()->GMUserRestrict( dwCharID, bRestrict, strPass );
		}
		/* gm command inven clear, Juver, 2020/05/08 */
		else if ( strCOMMAND == "/inven_clear" )
		{
			if ( strArray.GetSize() != 2 )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "invalid command!" );
				return true;
			}

			CString strPARAM_01 = strArray.GetAt(1); //pass
			std::string strPass = strPARAM_01.GetString();

			GLGaeaClient::GetInstance().GetCharacter()->GMInvenClear( strPass );
		}
		/* camera zoom gm command, Juver, 2020/06/10 */
		else if ( strCOMMAND == "/cz" )
		{
			if ( strArray.GetSize() != 2 )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "invalid command!" );
				return true;
			}

			CString strPARAM_01 = strArray.GetAt(1); //value
			float fValue = (float) atof (strPARAM_01.GetString());

			GLGaeaClient::GetInstance().GetCharacter()->GMCameraZoom( fValue );
		}
		/* game notice, Juver, 2021/06/12 */
		else if ( strCOMMAND == "/gn_reload" )
		{
			if ( strArray.GetSize() != 2 )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "invalid command!" );
				return true;
			}

			CString strPARAM_01 = strArray.GetAt(1); //pass
			std::string strPass = strPARAM_01.GetString();

			GLGaeaClient::GetInstance().GetCharacter()->GMGameNoticeReload( strPass );
		}
		else if ( strCOMMAND == "/gis_reload" )
		{
			if ( strArray.GetSize() != 2 )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "invalid command!" );
				return true;
			}

			CString strPARAM_01 = strArray.GetAt(1); //pass
			std::string strPass = strPARAM_01.GetString();

			GLGaeaClient::GetInstance().GetCharacter()->GMGISReload( strPass );
		}
		else
		{
			CString strPARAM_00 = strArray.GetAt(0);
			CInnerInterface::GetInstance().PrintConsoleText ( "invalid command : %s", strPARAM_00.GetString() );
		}

		return true;
	}
};

#include "../Lib_ClientUI/Interface/GMConsoleCatalog.inl"

namespace
{
    bool ResolveGMConsoleSlashCommand(const CString& name, CString& canonical)
    {
        size_t count = 0;
        const GMConsole::Command* commands = GMConsole::Commands(count);
        for (size_t i = 0; i < count; ++i)
        {
            const char* syntax = commands[i].syntax;
            if (*syntax != '/')
                continue;
            const CString command(syntax, static_cast<int>(strcspn(syntax, " \t")));
            if (name.CompareNoCase(command) == 0)
            {
                canonical = command;
                return true;
            }
        }

        const char* const aliases[] = {
            "/m2g", "/move2gate", "/m2p", "/move2pos",
            "/m2c", "/move2char_cn", "/m2c_ci", "/move2char_ci"
        };
        for (const char* alias : aliases)
        {
            if (name.CompareNoCase(alias) == 0)
            {
                canonical = alias;
                return true;
            }
        }
        return false;
    }
}

bool GMConsole::HasPermission()
{
    const GLCharacter* actor = GLGaeaClient::GetInstance().GetCharacter();
    return actor && actor->m_dwUserLvl == NSUSER_TYPE::USER_TYPE_MASTER;
}

bool GMConsole::Execute(const char* text, CString& feedback)
{
    if (!HasPermission())
    {
        feedback = ID2GAMEEXTEXT("TH_GMC_REQUIRE30");
        return false;
    }
    if (!text || strnlen_s(text, GLSERVERBOT_COMMAND_BYTES) >= GLSERVERBOT_COMMAND_BYTES)
    {
        feedback = ID2GAMEEXTEXT("TH_GMC_LONG");
        return false;
    }

    CString line(text);
    line.Trim();
    if (line.IsEmpty() || line == "&")
    {
        feedback = ID2GAMEEXTEXT("TH_GMC_EMPTY");
        return false;
    }
    if (line.FindOneOf("\r\n") >= 0)
    {
        feedback = ID2GAMEEXTEXT("TH_GMC_ONE");
        return false;
    }
    const int placeholder = line.Find('<');
    if (placeholder >= 0 && line.Find('>', placeholder + 1) >= 0)
    {
        feedback = ID2GAMEEXTEXT("TH_GMC_ARGS");
        return false;
    }

    const int delimiter = line.FindOneOf(" \t,");
    const int nameLength = delimiter >= 0 ? delimiter : line.GetLength();
    const CString name = line.Left(nameLength);
    if (line[0] == '&' || (line[0] == '/' && name.CompareNoCase("/bot") != 0))
    {
        if (line[0] == '/')
        {
            CString canonical;
            if (!ResolveGMConsoleSlashCommand(name, canonical))
            {
                feedback = ID2GAMEEXTEXT("TH_GMC_UNKNOWN");
                return false;
            }
            line = canonical + line.Mid(nameLength);
        }

        if (!dxincommand::command(line.GetString(), NULL))
        {
            feedback = ID2GAMEEXTEXT("TH_GMC_REJECT");
            return false;
        }
        feedback = ID2GAMEEXTEXT("TH_GMC_SENT");
        return true;
    }

    if (name.CompareNoCase("/bot") == 0)
        line = "/bot" + line.Mid(nameLength);

    GLMSG::SNETPC_FAKEAI_COMMAND request;
    if (FAILED(StringCchCopyA(request.command, _countof(request.command), line.GetString())))
    {
        feedback = ID2GAMEEXTEXT("TH_GMC_LONG");
        return false;
    }
    NETSENDTOFIELD(&request);
    feedback = ID2GAMEEXTEXT("TH_GMC_WAIT");
    return true;
}
