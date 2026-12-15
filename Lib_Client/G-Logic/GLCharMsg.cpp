#include "stdafx.h"
#include "GLServerBots.h"
#include "BossViewRules.h"
#include "GLServerBotMsg.h"

#include "./UserTypeDefine.h"

#include "./GLChar.h"
#include "./GLGaeaServer.h"
#include "./GLSchoolFreePK.h"

#include "../NpcTalk/NpcTalk.h"
#include "./GLClubDeathMatch.h"

/*pvp tyranny, Juver, 2017/08/24 */
#include "./GLPVPTyrannyField.h" 

/*school wars, Juver, 2018/01/19 */
#include "./GLPVPSchoolWarsField.h" 

/*pvp capture the flag, Juver, 2018/01/31 */
#include "./GLPVPCaptureTheFlagField.h"

/* pvp club death match, Juver, 2020/11/26 */
#include "./PVPClubDeathMatchField.h"

#include "./GLSetOption.h"
#include "./GLAutoPilotS.h"
#include "./GLAutoQuestS.h"

#include "./PVPPartyBattleGroundsField.h"

#include "../../Lib_Engine/Core/NSRParam.h"

/*woe Arc Development 08-06-2024*/
#include "./GLPVPWoeField.h"
#ifdef _DEBUG
#define new DEBUG_NEW
#endif

#define MAX_MOVEDIST				40000.0f

void GLChar::MsgSendPeriod ()
{
	m_fPERIOD_TIMER = 0.0f;

	//	Note : Period Sync
	//
	GLMSG::SNET_PERIOD NetMsgPeriod;
	NetMsgPeriod.sPRERIODTIME = GLPeriod::GetInstance().GetPeriod();

	GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, (LPVOID) &NetMsgPeriod );
}

void GLChar::MsgSendUpdateState ( bool bparty, bool bconfront, bool bview )
{
	//	[자신에게] 회복상태 갱신.
	GLMSG::SNETPC_UPDATE_STATE NetMsg;
	NetMsg.sHP = GLCHARLOGIC_SERVER::m_sHP;
	NetMsg.sMP = GLCHARLOGIC_SERVER::m_sMP;
	NetMsg.sSP = GLCHARLOGIC_SERVER::m_sSP;
	NetMsg.bSafeTime = IsSafeTime(); /* SafeTime Logic - Montage, 3-28-25 */
	NetMsg.sCP = GLCHARLOGIC_SERVER::m_sCombatPoint; /*combatpoint logic, Juver, 2017/05/28 */

	//NetMsg.ENCODE ( m_dwGaeaID );
	GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsg );

	//	[파티원들에게]
	if ( m_dwPartyID!=PARTY_NULL && bparty )
	{
		GLMSG::SNET_PARTY_MBR_POINT NetMsg;
		NetMsg.dwGaeaID = m_dwGaeaID;
		NetMsg.sHP = m_sHP;
		NetMsg.sMP = m_sMP;
		GLGaeaServer::GetInstance().SENDTOPARTYCLIENT ( m_dwPartyID, (NET_MSG_GENERIC*) &NetMsg );
	}

	//	대련자에게 채력 변화 알림.
	GLMSG::SNETPC_UPDATE_STATE_BRD NetMsgBrd;
	NetMsgBrd.dwGaeaID = m_dwGaeaID;
	NetMsgBrd.sHP = GLCHARLOGIC_SERVER::m_sHP;
	NetMsgBrd.bSafeTime = IsSafeTime(); /* SafeTime Logic - Montage, 3-28-25 */

	if ( m_sCONFTING.IsCONFRONTING() && bconfront )
	{
		switch ( m_sCONFTING.emTYPE )
		{
		case EMCONFT_ONE:
			{
				PGLCHAR pCHAR = GLGaeaServer::GetInstance().GetChar ( m_sCONFTING.dwTAR_ID );
				if ( pCHAR )
				{
					GLGaeaServer::GetInstance().SENDTOCLIENT ( pCHAR->m_dwClientID, (NET_MSG_GENERIC*) &NetMsgBrd );
				}
			}
			break;
		case EMCONFT_PARTY:
			{
				GLPARTY_FIELD *pConftParty = GLGaeaServer::GetInstance().GetParty(m_sCONFTING.dwTAR_ID);
				if ( pConftParty )
				{
					GLPARTY_FIELD::MEMBER_ITER iter = pConftParty->m_cMEMBER.begin();
					GLPARTY_FIELD::MEMBER_ITER iter_end = pConftParty->m_cMEMBER.end();
					for ( ; iter!=iter_end; ++iter )
					{
						const GLPARTY_FNET &sMEMBER = (*iter).second;
						if ( !sMEMBER.m_bConfront )		continue;

						PGLCHAR pTAR = GLGaeaServer::GetInstance().GetChar(sMEMBER.m_dwGaeaID);
						if ( !pTAR )					continue;

						GLGaeaServer::GetInstance().SENDTOCLIENT ( pTAR->m_dwClientID, &NetMsgBrd );
					}
				}
			}
			break;
		case EMCONFT_GUILD:
			{
				GLClubMan &sClubMan = GLGaeaServer::GetInstance().GetClubMan();

				GLCLUB *pMY_CLUB = sClubMan.GetClub ( m_dwGuild );
				if ( pMY_CLUB )
				{
					CLUBMEMBERS_ITER pos = pMY_CLUB->m_mapMembers.begin();
					CLUBMEMBERS_ITER end = pMY_CLUB->m_mapMembers.end();
					for ( ; pos!=end; ++pos )
					{
						PGLCHAR pTAR = GLGaeaServer::GetInstance().GetCharID((*pos).first);
						if ( !pTAR )								continue;
						if ( !pTAR->m_sCONFTING.IsCONFRONTING() )	continue;

						GLGaeaServer::GetInstance().SENDTOCLIENT ( pTAR->m_dwClientID, &NetMsgBrd );
					}
				}

				GLCLUB *pTAR_CLUB = sClubMan.GetClub ( m_sCONFTING.dwTAR_ID );
				if ( pTAR_CLUB )
				{
					CLUBMEMBERS_ITER pos = pTAR_CLUB->m_mapMembers.begin();
					CLUBMEMBERS_ITER end = pTAR_CLUB->m_mapMembers.end();
					for ( ; pos!=end; ++pos )
					{
						PGLCHAR pTAR = GLGaeaServer::GetInstance().GetCharID((*pos).first);
						if ( !pTAR )								continue;
						if ( !pTAR->m_sCONFTING.IsCONFRONTING() )	continue;

						GLGaeaServer::GetInstance().SENDTOCLIENT ( pTAR->m_dwClientID, &NetMsgBrd );
					}
				}
			}
			break;
		};
	}

	//	Note : 적대 행위자의 타이머 갱신 및 관리.
	{
		PGLCHAR pTAR = NULL;
		for ( MAPPLAYHOSTILE_ITER pos = m_mapPlayHostile.begin(); pos != m_mapPlayHostile.end(); ++pos )
		{
			pTAR = GLGaeaServer::GetInstance().GetCharID( pos->first );
			if ( pTAR )
				GLGaeaServer::GetInstance().SENDTOCLIENT ( pTAR->m_dwClientID, &NetMsgBrd );

			if( !pos->second )
				CDebugSet::ToLogFile( "GLChar::MsgSendUpdateState, pos->second = NULL" );
		}
	}

	bool bGuidBattleMap = m_pLandMan->m_bGuidBattleMap;
	bool bClubDeathMatch = m_pLandMan->m_bClubDeathMatchMap;
	bool bSCHOOL_FREEPK = GLSchoolFreePK::GetInstance().IsON();
	bool bBRIGHTEVENT   = GLGaeaServer::GetInstance().IsBRIGHTEVENT( m_sMapID );	/*dmk14 freepk*/
	bool bPVPWoe = m_pLandMan->m_bPVPWoeMap;

	/* open pk function, Juver, 2019/12/24 */
	bool bOpenPK = false;
	if ( m_pLandMan && m_pLandMan->IsOpenPK() )
	{
		bOpenPK = true;
	}

	// 성향이벤트 이면 주변에도 
	/*pvp tyranny, Juver, 2017/08/24 */
	/*school wars, Juver, 2018/01/19 */
	/*pvp capture the flag, Juver, 2018/01/31 */
	/* open pk function, Juver, 2019/12/24 */
	/* pvp club death match, Juver, 2020/11/25 */
	if ( bview || 
		bGuidBattleMap || 
		bClubDeathMatch || 
		bSCHOOL_FREEPK ||
		bBRIGHTEVENT || 
		bOpenPK ||
		m_pLandMan->m_bPVPTyrannyMap || 
		m_pLandMan->m_bPVPSchoolWarsMap ||
		m_pLandMan->m_bPVPCaptureTheFlagMap ||
		m_pLandMan->m_bPVPClubDeathMatchLobbyMap || 
		m_pLandMan->m_bPVPClubDeathMatchBattleMap ||
		m_pLandMan->m_bPVPPBGLobbyMap ||
		m_pLandMan->m_bPVPPBGBattleMap ||
		m_pLandMan->m_bPVPWoeMap )
	{
		SendMsgViewAround((NET_MSG_GENERIC*)&NetMsgBrd);
	}
}

HRESULT GLChar::MsgReady ( NET_MSG_GENERIC* nmg )
{
	//	Note : 활성화 시킴.
	//
	ReSetSTATE(EM_ACT_WAITING);
	return S_OK;
}

inline HRESULT GLChar::MsgMoveState ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_MOVESTATE *pNetMsg = reinterpret_cast<GLMSG::SNETPC_MOVESTATE*> ( nmg );

	DWORD dwOldActState = m_dwActState;

	if ( m_dwUserLvl >= NSUSER_TYPE::USER_TYPE_GM3 )
	{
		if ( pNetMsg->dwActState & EM_REQ_VISIBLENONE )	SetSTATE ( EM_REQ_VISIBLENONE );
		else											ReSetSTATE ( EM_REQ_VISIBLENONE );
		
		if ( pNetMsg->dwActState & EM_REQ_VISIBLEOFF )	SetSTATE ( EM_REQ_VISIBLEOFF );
		else											ReSetSTATE ( EM_REQ_VISIBLEOFF );
	}

	if ( pNetMsg->dwActState&EM_ACT_RUN )			SetSTATE(EM_ACT_RUN);
	else											ReSetSTATE(EM_ACT_RUN);

	if ( pNetMsg->dwActState & EM_ACT_PEACEMODE )	SetSTATE ( EM_ACT_PEACEMODE );
	else											ReSetSTATE ( EM_ACT_PEACEMODE );

	if ( dwOldActState != m_dwActState )
	{
		//	Note : 딜래이를 반영한 이동 속도 측정.
		float fVelo = GetMoveVelo ();

		m_actorMove.SetMaxSpeed ( fVelo );

		//	Note : 자신의 주변 Char에게 자신의 Msg를 전달.
		//
		GLMSG::SNETPC_MOVESTATE_BRD NetMsgFB;
		NetMsgFB.dwGaeaID = m_dwGaeaID;
		NetMsgFB.dwActState = m_dwActState;
		SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgFB );
	}

	return S_OK;
}

// *****************************************************
// Desc: 이동 처리
// *****************************************************
HRESULT GLChar::MsgGoto ( NET_MSG_GENERIC* nmg )
{
	/*dmk14 stun fix*/
	if ( m_bSTATE_STUN )	   
	{
		if( m_actorMove.PathIsActive() )	m_actorMove.Stop();
		return E_FAIL;
	}
	// 상점이 개설된 상태에서 이동할 수 없다.
	if ( m_sPMarket.IsOpen() ) return E_FAIL;

	// 내상태가 DEAD 이면 DEAD Animation 처리
	if ( IsSTATE(EM_ACT_DIE) )
	{
		//	Note : 쓰러짐을 클라이언트 들에게 알림.
		GLMSG::SNET_ACTION_BRD NetMsgBrd;
		NetMsgBrd.emCrow	= CROW_PC;
		NetMsgBrd.dwID		= m_dwGaeaID;
		NetMsgBrd.emAction	= GLAT_FALLING;

		//	Note : 자신의 클라이언트에.
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, (NET_MSG_GENERIC*) &NetMsgBrd );

		return E_FAIL;
	}

	GLMSG::SNETPC_GOTO *pNetMsg = reinterpret_cast<GLMSG::SNETPC_GOTO*> ( nmg );

	BOOL bRun = IsSTATE ( EM_ACT_RUN );				// 달리는 상태인지
	BOOL bToRun = pNetMsg->dwActState&EM_ACT_RUN;   // 달려야 하는지

	// 상태 변경
	if ( bRun != bToRun )
	{
		if ( bToRun )		SetSTATE(EM_ACT_RUN);
		else				ReSetSTATE(EM_ACT_RUN);
	}

	D3DXVECTOR3 vDist = m_vPos - pNetMsg->vCurPos;
	float fDist = D3DXVec3Length(&vDist);
	if ( fDist > MAX_MOVEDIST )
	{
		// 제스쳐 중이면 제스쳐 끝내고 ( 댄스중 순간이동 방지 )
		if ( m_Action == GLAT_TALK || m_Action == GLAT_GATHERING )
			return E_FAIL;
			
		TurnAction ( GLAT_IDLE );

		//	Note : 자신의 클라이언트에 위치 강제 설정.
		//
		GLMSG::SNET_GM_MOVE2GATE_FB NetMsgFB;
		NetMsgFB.vPOS = m_vPos;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );

		//	Note : 클라이언트들에게 위치 강제 설정.
		//
		GLMSG::SNETPC_JUMP_POS_BRD NetMsgJump;
		NetMsgJump.dwGaeaID = m_dwGaeaID;
		NetMsgJump.vPOS = m_vPos;
		SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgJump );

		return S_OK;
	}

	m_TargetID.vPos = pNetMsg->vTarPos;
	TurnAction ( GLAT_MOVE );

	BOOL bSucceed = m_actorMove.GotoLocation
	(
		m_TargetID.vPos+D3DXVECTOR3(0,+10,0),
		m_TargetID.vPos+D3DXVECTOR3(0,-10,0)
	);

	if ( !bSucceed )
	{
		//CDebugSet::ToLogFile ( "m_actorMove.GotoLocation error : %f, %f, %f", m_TargetID.vPos.x, m_TargetID.vPos.y, m_TargetID.vPos.z );
	}

	if ( bSucceed )
	{
		float fVelo = GetMoveVelo ();
		m_actorMove.SetMaxSpeed ( fVelo );
	
		//	Note : 자신의 주변 Char에게 자신의 Msg를 전달.
		//
		GLMSG::SNETPC_GOTO_BRD NetMsgFB;
		NetMsgFB.dwGaeaID = m_dwGaeaID;
		NetMsgFB.dwActState = m_dwActState;
		NetMsgFB.vCurPos = m_vPos;
		NetMsgFB.vTarPos = m_TargetID.vPos;
		NetMsgFB.fDelay = 0.0f;

		SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgFB );

		/* skill turn/find invisible, Juver, 2020/04/26 */
		if ( m_bSkillTurnInvisible )
		{
			if ( m_wSkillTurnInvisibleAnimation != SKILL::EMSPEC_INVISIBLE_ANI_TYPE_NONE )
			{
				if ( m_wSkillTurnInvisibleAnimation == SKILL::EMSPEC_INVISIBLE_ANI_TYPE_WALK && IsSTATE(EM_ACT_RUN) )
				{
					SkillBuffCancel( m_sSkillTurnInvisibleID );
				}

				if ( m_wSkillTurnInvisibleAnimation == SKILL::EMSPEC_INVISIBLE_ANI_TYPE_RUN && !IsSTATE(EM_ACT_RUN) )
				{
					SkillBuffCancel( m_sSkillTurnInvisibleID );
				}
			}
		}
	}

	return S_OK;
}

HRESULT GLChar::MsgAttack ( NET_MSG_GENERIC* nmg )
{
	if ( !IsValidBody() )																			return E_FAIL;
	if ( m_pLandMan && m_pLandMan->IsPeaceZone() )													return E_FAIL;

	GLMSG::SNETPC_ATTACK *pNetMsg = reinterpret_cast<GLMSG::SNETPC_ATTACK*> ( nmg );
	m_dwANISUBSELECT = pNetMsg->dwAniSel;
	m_TargetID.emCrow = pNetMsg->emTarCrow;
	m_TargetID.dwID = pNetMsg->dwTarID;

	//	Note : 타겟 검사.
	//
	GLACTOR* pTARGET = GLGaeaServer::GetInstance().GetTarget ( m_pLandMan, m_TargetID );
	if ( !pTARGET )																					return E_FAIL;

	// 타겟과의 거리 검사
	D3DXVECTOR3 vTarPos = pTARGET->GetPosition();
	float fDist = D3DXVec3Length ( &D3DXVECTOR3(m_vPos-vTarPos) );
	WORD wAttackRange = pTARGET->GetBodyRadius() + GETBODYRADIUS() + GETATTACKRANGE() + 2;
	if ( ISLONGRANGE_ARMS() )	 wAttackRange += (WORD) GETSUM_TARRANGE();
	WORD wAttackAbleDis = wAttackRange + 7;

	if ( fDist > wAttackAbleDis )
	{
		//	Note : 자신에게.
		GLMSG::SNETPC_ATTACK_AVOID NetMsg;
		NetMsg.emTarCrow	= m_TargetID.emCrow;
		NetMsg.dwTarID		= m_TargetID.dwID;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, (NET_MSG_GENERIC*) &NetMsg );

		//	Note : 주변 클라이언트들에게 메세지 전송.
		//
		GLMSG::SNETPC_ATTACK_AVOID_BRD NetMsgBrd;
		NetMsgBrd.dwGaeaID	= m_dwGaeaID;
		NetMsgBrd.emTarCrow	= m_TargetID.emCrow;
		NetMsgBrd.dwTarID	= m_TargetID.dwID;
		SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgBrd );
			
		return E_FAIL;
	}

	bool bFreePKMap		= m_pLandMan->IsFreePK();
	bool bGuidBattleMap = m_pLandMan->m_bGuidBattleMap;
	bool bBRIGHTEVENT   = GLGaeaServer::GetInstance().IsBRIGHTEVENT( m_sMapID );	/*dmk14 freepk*/
	bool bSCHOOL_FREEPK = GLSchoolFreePK::GetInstance().IsON();

	/* open pk function, Juver, 2019/12/24 */
	bool bOpenPK = false;
	if ( m_pLandMan && m_pLandMan->IsOpenPK() )
	{
		bOpenPK = true;
	}

	if ( GetSchool() == pTARGET->GetSchool() )	bSCHOOL_FREEPK = false;

	bool bREACTIONALBE  = IsReActionable(pTARGET);
	if ( !bREACTIONALBE )																			return E_FAIL;

	//	Note : pc 이고 pk 모드일 경우 공격 가능.
	if ( pTARGET->GetCrow()==CROW_PC )
	{
		PGLCHAR pCHAR = GLGaeaServer::GetInstance().GetChar ( m_TargetID.dwID );
		if ( pCHAR )
		{

			// 상대방이 대련 종료후 무적타임이면 공격 무시
			if ( pCHAR->m_sCONFTING.IsPOWERFULTIME () )	
				return E_FAIL;
			// 내가 대련 종료후 무적타임이면 공격 무시
			if ( m_sCONFTING.IsPOWERFULTIME() )			
				return E_FAIL;

			bool bClubBattle = false;
			bool bClubDeathMatch = false;
			
			if ( m_pLandMan->IsClubBattleZone() )
			{	
				GLClubMan &cClubMan = m_pGLGaeaServer->GetClubMan();
				GLCLUB *pMyClub = cClubMan.GetClub ( m_dwGuild );
				GLCLUB *pTarClub = cClubMan.GetClub ( pCHAR->m_dwGuild );

				if ( pMyClub && pTarClub )
				{
					bool bClub = pMyClub->IsBattle( pCHAR->m_dwGuild );
					bool bAlliance = pMyClub->IsBattleAlliance ( pTarClub->m_dwAlliance );
					bClubBattle = (bClub || bAlliance);
				}				
			}

			if ( m_pLandMan->m_bClubDeathMatchMap )
			{
				GLClubDeathMatch* pCDM = GLClubDeathMatchFieldMan::GetInstance().Find( m_pLandMan->m_dwClubMapID );
				if ( pCDM && pCDM->IsBattle() ) bClubDeathMatch = true;
			}

			/*pvp tyranny, Juver, 2017/08/24 */
			bool bPVPTyranny = false;
			if ( m_pLandMan->m_bPVPTyrannyMap && GLPVPTyrannyField::GetInstance().IsBattle() )
				bPVPTyranny = true;

			/*school wars, Juver, 2018/01/19 */
			bool bPVPSchoolWars = false;
			if ( m_pLandMan->m_bPVPSchoolWarsMap && GLPVPSchoolWarsField::GetInstance().IsBattle() )
				bPVPSchoolWars = true;

			/*pvp capture the flag, Juver, 2018/01/31 */
			bool bPVPCaptureTheFlag = false;
			if ( m_pLandMan->m_bPVPCaptureTheFlagMap && GLPVPCaptureTheFlagField::GetInstance().IsBattle() )
				bPVPCaptureTheFlag = true;

			/* pvp club death match, Juver, 2020/11/25 */
			bool bPVPClubDeathMatch = false;
			if ( ( m_pLandMan->m_bPVPClubDeathMatchLobbyMap || m_pLandMan->m_bPVPClubDeathMatchBattleMap ) && 
				PVPClubDeathMatchField::GetInstance().IsBattle() )
			{
				bPVPClubDeathMatch = true;
			}

			bool bPBPPBG = false;
			if ( ( m_pLandMan->m_bPVPPBGLobbyMap || m_pLandMan->m_bPVPPBGBattleMap ) && 
				PVPPBG::ManagerField::GetInstance().IsBattle() )
			{
				bPBPPBG = true;
			}
			
			/*woe Arc Development 08-06-2024*/
			bool bPVPWoe = false;
			if (m_pLandMan->m_bPVPWoeMap && GLPVPWoeField::GetInstance().IsBattle())
				bPVPWoe = true;

			/*pvp tyranny, Juver, 2017/08/24 */
			/*school wars, Juver, 2018/01/19 */
			/*pvp capture the flag, Juver, 2018/01/31 */
			/* open pk function, Juver, 2019/12/24 */
			/* pvp club death match, Juver, 2020/11/25 */
			if ( !(bGuidBattleMap || 
				bClubDeathMatch || 
				bSCHOOL_FREEPK ||
				bFreePKMap || 
				bBRIGHTEVENT || 
				IsConflictTarget(pTARGET) || 
				bClubBattle || 
				bPVPTyranny || 
				bPVPSchoolWars || 
				bPVPCaptureTheFlag || 
				bPVPClubDeathMatch ||
				bPBPPBG || 
				bPVPWoe ||
				bOpenPK ) )
			{
				//	Note : 상대방이 범죄자가 아니고 정당방위 시간이 지정되지 않았을때는 
				//		자신이 적대행위를 시작함.
				if ( !IS_PLAYHOSTILE(pCHAR->m_dwCharID) && !pCHAR->ISOFFENDER() )
				{
					int nBRIGHT(GLCONST_CHAR::nPK_TRY_BRIGHT_POINT), nLIFE(GLCONST_CHAR::nPK_TRY_LIVING_POINT);

					//	Note : 속성수치 변화.
					m_nBright += nBRIGHT;

					GLMSG::SNETPC_UPDATE_BRIGHT NetMsg;
					NetMsg.nBright = m_nBright;
					GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg);

					GLMSG::SNETPC_UPDATE_BRIGHT_BRD NetMsgBrd;
					NetMsgBrd.dwGaeaID = m_dwGaeaID;
					NetMsgBrd.nBright = m_nBright;
					SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgBrd );

					//	Note : 생활점수 변화.
					m_nLiving += nLIFE;

					GLMSG::SNETPC_UPDATE_LP NetMsgLp;
					NetMsgLp.nLP = m_nLiving;
					GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgLp);

					//	Note : 적대행위 로그 기록.
					GLITEMLMT::GetInstance().ReqAction
					(
						m_dwCharID,					//	당사자.
						EMLOGACT_HOSTILE,			//	행위.
						ID_CHAR, pCHAR->m_dwCharID,	//	상대방.
						0,							//	exp
						nBRIGHT,					//	bright
						nLIFE,						//	life
						0							//	money
					);
				}
			}

			if ( !IsConflictTarget(pTARGET) )
			{
				//	Note : 적대 행위자에게 피해자 등록. ( pk )
				AddPlayHostile ( pCHAR->m_dwCharID, TRUE, bClubBattle );

				//	Note : 적대 피해자에게 적대자 등록. ( PK )
				pCHAR->AddPlayHostile ( m_dwCharID, FALSE, bClubBattle);
			}

			STARGETID sTargetID = STARGETID ( CROW_PC, m_dwGaeaID, m_vPos );
			
			// 공격자와 공격대상자 모두 팻을 공격모드로 변경
			// 맞는자
			PGLPETFIELD pEnemyPet = GLGaeaServer::GetInstance().GetPET ( pCHAR->m_dwPetGUID );
			if ( pEnemyPet && pEnemyPet->IsValid () && !pEnemyPet->IsSTATE ( EM_PETACT_ATTACK ) )
			{
				D3DXVECTOR3 vOwnerPos, vDist;
				float fDist;
				vOwnerPos = pCHAR->GetPosition ();
				vDist = pEnemyPet->m_vPos - vOwnerPos;
				fDist = D3DXVec3Length(&vDist);

				// 일정거리 안에 있으면 
				if ( fDist <= GLCONST_PET::fWalkArea )
				{
					pEnemyPet->ReSetAllSTATE ();
					pEnemyPet->SetSTATE ( EM_PETACT_ATTACK );

					GLMSG::SNETPET_ATTACK NetMsg;
					NetMsg.sTarID = sTargetID;
					GLGaeaServer::GetInstance().SENDTOCLIENT ( pCHAR->m_dwClientID, &NetMsg );
					
					GLMSG::SNETPET_ATTACK_BRD NetMsgBRD;
					NetMsgBRD.dwGUID = pEnemyPet->m_dwGUID;
					NetMsgBRD.sTarID = sTargetID;
					pCHAR->SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgBRD );
				}
			}
			// 맞는자만 Summon Attack 처리

			/*skill summon, Juver, 2017/10/09 */
			for ( int ii=0; ii<SKILL_SUMMON_MAX_CLIENT_NUM; ++ii )
			{
				PGLSUMMONFIELD pEnemySummon = GLGaeaServer::GetInstance().GetSummon ( pCHAR->m_dwSummonGUID_FLD[ii] );
				if ( pEnemySummon && pEnemySummon->IsValid () && !pEnemySummon->IsSTATE ( EM_SUMMONACT_ATTACK ) && 
					pEnemySummon->GetAttackTarget( sTargetID ) )
				{
					D3DXVECTOR3 vOwnerPos, vDist;
					float fDist;
					vOwnerPos = pCHAR->GetPosition ();
					vDist = pEnemySummon->m_vPos - vOwnerPos;
					fDist = D3DXVec3Length(&vDist);

					// 일정거리 안에 있으면 
					//if ( fDist <= pEnemySummon->m_fWalkArea )
					{
						pEnemySummon->SetAttackTarget( sTargetID );
					}
				}
			}
			

			// 공격자
			PGLPETFIELD pMyPet = GLGaeaServer::GetInstance().GetPET ( m_dwPetGUID );
			if ( pMyPet && pMyPet->IsValid () && !pMyPet->IsSTATE ( EM_PETACT_ATTACK ) )
			{
				D3DXVECTOR3 vDist;
				float fDist;
				vDist = pMyPet->m_vPos - m_vPos;
				fDist = D3DXVec3Length(&vDist);

				// 일정거리 안에 있으면 
				if ( fDist <= GLCONST_PET::fWalkArea )
				{
					pMyPet->ReSetAllSTATE ();
					pMyPet->SetSTATE ( EM_PETACT_ATTACK );

					m_TargetID.vPos = pCHAR->GetPosition ();

					GLMSG::SNETPET_ATTACK NetMsg;
					NetMsg.sTarID = m_TargetID;
					GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsg );
					
					GLMSG::SNETPET_ATTACK_BRD NetMsgBRD;
					NetMsgBRD.dwGUID = pMyPet->m_dwGUID;
					NetMsgBRD.sTarID = m_TargetID;
					SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgBRD );
				}
			}
		}
	}else if ( pTARGET->GetCrow()==CROW_SUMMON )
	{
		STARGETID sTargetID = STARGETID ( CROW_PC, m_dwGaeaID, m_vPos );

		// Summon Attack 처리
		PGLSUMMONFIELD pEnemySummon = GLGaeaServer::GetInstance().GetSummon ( m_TargetID.dwID );
		if ( pEnemySummon && pEnemySummon->IsValid () && !pEnemySummon->IsSTATE ( EM_SUMMONACT_ATTACK ) && 
			pEnemySummon->GetAttackTarget( sTargetID ) )
		{
			/*D3DXVECTOR3 vOwnerPos, vDist;
			float fDist;
			vOwnerPos = pEnemySummon->m_pOwner->GetPosition ();
			vDist = pEnemySummon->m_vPos - vOwnerPos;
			fDist = D3DXVec3Length(&vDist);

			if ( fDist <= pEnemySummon->m_fWalkArea )*/
			{
				pEnemySummon->SetAttackTarget( sTargetID );
			}
		}
	}

	EMSLOT emRHand = GetCurRHand();
	EMSLOT emLHand = GetCurLHand();
    
	/*skill transform, Juver, 2018/09/09 */
	EMANI_SUBTYPE emANISUBTYPE = CHECK_ATTACK_ANISUB ( m_pITEMS[emRHand], m_pITEMS[emLHand], m_skill_transform_data.is_skin_change_valid() );

	GLCONST_CHARCLASS &ConstCharClass = GLCONST_CHAR::cCONSTCLASS[m_CHARINDEX];
	VECANIATTACK &vecAniAttack = ConstCharClass.m_ANIMATION[AN_ATTACK][emANISUBTYPE];
	if ( vecAniAttack.empty() )		return E_FAIL;
	if ( vecAniAttack.size() <= m_dwANISUBSELECT )	m_dwANISUBSELECT = 0;

	const SANIATTACK &sAniAttack = vecAniAttack[m_dwANISUBSELECT];
	WORD wStrikeNum = sAniAttack.m_wDivCount;

	m_TargetID.vPos = pTARGET->GetPosition();

	//	Note : 공격이 가능한지 검사.
	//
	EMBEGINATTACK_FB emBeginFB = BEGIN_ATTACK(wStrikeNum);
	if ( emBeginFB!=EMBEGINA_OK && emBeginFB!=EMBEGINA_SP )		return E_FAIL;

	//	Note : 소모성 아이탬 유효성 검사후, 사라질때 메시지 발생.
	//
	CheckInstanceItem ();

	//	Note : 사전 명중치 계산.
	//
	BOOL bLowSP = (emBeginFB==EMBEGINA_SP) ? TRUE: FALSE;
	PreStrikeProc ( FALSE, bLowSP );

	//	Note : 공격 수행.
	//
	TurnAction ( GLAT_ATTACK );

	//	Note : 공격 성공시 - 자신의 주변 Char에게 자신의 Msg를 전달.
	//
	GLMSG::SNETPC_ATTACK_BRD NetMsgFB;
	NetMsgFB.dwGaeaID = m_dwGaeaID;
	NetMsgFB.emTarCrow = pNetMsg->emTarCrow;
	NetMsgFB.dwTarID = pNetMsg->dwTarID;
	NetMsgFB.dwAniSel = m_dwANISUBSELECT;
	SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgFB );

	// 몹을 공격하면 팻이 공격모션을 취함
	if ( pTARGET->GetCrow()==CROW_MOB )
	{
		PGLPETFIELD pMyPet = GLGaeaServer::GetInstance().GetPET ( m_dwPetGUID );
		if ( pMyPet && pMyPet->IsValid () && !pMyPet->IsSTATE ( EM_PETACT_ATTACK ) )
		{
			D3DXVECTOR3 vDist;
			float fDist;
			vDist = pMyPet->m_vPos - m_vPos;
			fDist = D3DXVec3Length(&vDist);

			// 일정거리 안에 있으면 
			if ( fDist <= GLCONST_PET::fWalkArea )
			{
				GLMSG::SNETPET_ATTACK NetMsg;
				NetMsg.sTarID = m_TargetID;
				GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsg );
				
				GLMSG::SNETPET_ATTACK_BRD NetMsgBRD;
				NetMsgBRD.dwGUID = m_dwPetGUID;
				NetMsgBRD.sTarID = m_TargetID;
				SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgBRD );
			}
		}
	}

	/*skill summon, Juver, 2017/10/11 */
	ReTargetSummon( STARID(m_TargetID.emCrow,m_TargetID.dwID) );


	/* skill turn/find invisible, Juver, 2020/04/26 */
	if ( m_bSkillTurnInvisible && m_bSkillTurnInvisibleDisableInCombat )
	{
		SkillBuffCancel( m_sSkillTurnInvisibleID );
	}


	return S_OK;
}

inline HRESULT GLChar::MsgAttackCancel ( NET_MSG_GENERIC* nmg )
{
	//	Note : 액션 취소.
	if ( IsACTION(GLAT_ATTACK) )	TurnAction ( GLAT_IDLE );

	//	Note : 자신의 주변 Char에게 자신의 Msg를 전달.
	//
	GLMSG::SNETPC_ATTACK_CANCEL_BRD NetMsgFB;
	NetMsgFB.dwGaeaID = m_dwGaeaID;
	SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgFB );

	return S_OK;
}

inline HRESULT GLChar::MsgGatheringCancel ( NET_MSG_GENERIC* nmg )
{
	//	Note : 액션 취소.
	if ( IsACTION(GLAT_GATHERING) )	TurnAction ( GLAT_IDLE );
	return S_OK;
}

void GLChar::ReSetStartMap()
{
	// 게이트가 못 찾으면 최초 시작 위치로 이동한다.
	m_sStartMapID = GLCONST_CHAR::nidSTARTMAP[m_wSchool];
	m_dwStartGate = GLCONST_CHAR::dwSTARTGATE[m_wSchool];
	m_vStartPos   = D3DXVECTOR3(0.0f,0.0f,0.0f);

	// 시작위치 리셋 (각학원별 시작맵으로)
	GLMSG::SNETPC_UPDATE_STARTCALL NetMsg;
	NetMsg.sStartMapID   = m_sStartMapID;
	NetMsg.dwStartGateID = m_dwStartGate;
	NetMsg.vStartPos	 = m_vStartPos;

	// 클라이언트에 알림
	GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsg );

	// Agent에 알림
	GLGaeaServer::GetInstance().SENDTOAGENT ( m_dwClientID, &NetMsg );		

	return;
}

BOOL GLChar::CheckStartMap()
{
	GLLandMan *pLandMan=NULL;
	DWORD dwGenGate = 0;
	pLandMan = GLGaeaServer::GetInstance().GetByMapID ( m_sStartMapID );

	if ( pLandMan )
	{
		if ( pLandMan->m_bClubDeathMatchMap )
		{
			if ( GLCONST_CHAR::bPKLESS ) return FALSE;	

			GLClubDeathMatch *pCDM = GLClubDeathMatchFieldMan::GetInstance().Find ( pLandMan->m_dwClubMapID );
			if ( pCDM && !pCDM->IsEnterMap( m_dwGuild ) )	return FALSE;

			GLCLUB* pClub = GLGaeaServer::GetInstance().GetClubMan().GetClub ( m_dwGuild );
			if ( !pClub ) return FALSE;
			if ( pClub->GetAllBattleNum() > 0 ) return FALSE;
			if ( !pClub->IsMemberFlgCDM(m_dwCharID) )	return FALSE;
		}

		/*pvp tyranny, Juver, 2017/08/24 */
		/*school wars, Juver, 2018/01/19 */
		/*pvp capture the flag, Juver, 2018/01/31 */
		/* pvp club death match, Juver, 2020/11/25 */
		if ( pLandMan->m_bPVPTyrannyMap || 
			pLandMan->m_bPVPSchoolWarsMap || 
			pLandMan->m_bPVPCaptureTheFlagMap ||
			pLandMan->m_bPVPClubDeathMatchLobbyMap ||
			pLandMan->m_bPVPClubDeathMatchBattleMap ||
			pLandMan->m_bPVPPBGLobbyMap ||
			pLandMan->m_bPVPPBGBattleMap ||
			pLandMan->m_bPVPWoeMap )
		{
			return FALSE;
		}
	}
	

	if ( pLandMan && pLandMan->GetLandGateMan().FindLandGate(m_dwStartGate) ) 		
	{
		return TRUE;
	}
	
	return FALSE;

}


inline void GLChar::DoReBirth2StartMap ()
{
	SNATIVEID nidSTARTMAP = m_sStartMapID;
	DWORD dwSTARTGATE = m_dwStartGate;

	//	부활.
	GLLandMan *pLandMan=NULL;
	DWORD dwGenGate = 0;


	//	정상적인 상황 
	if ( CheckStartMap() )
	{
		pLandMan = GLGaeaServer::GetInstance().GetByMapID ( nidSTARTMAP );
		if ( pLandMan )
		{
			BOOL bOk = GLGaeaServer::GetInstance().RequestReBirth ( m_dwGaeaID, pLandMan->GetMapID(), dwSTARTGATE, D3DXVECTOR3(0,0,0) );
			if ( !bOk )	DEBUGMSG_WRITE ( "GLGaeaServer::GetInstance().RequestReBirth () bOk false" );
			return;
		}
		else
		{
			//	나올수 없는 상황
			DEBUGMSG_WRITE ( "GLGaeaServer::GetInstance().RequestReBirth () pLandMan NULL" );
			return;
		}
	}
	else	//	시작위치로 이동
	{
		// 게이트가 못 찾으면 최초 시작 위치로 이동한다.
		ReSetStartMap();

		pLandMan = GLGaeaServer::GetInstance().GetByMapID ( m_sStartMapID );
		if ( pLandMan )
		{
			DxLandGateMan* pLandGateMan = &pLandMan->GetLandGateMan();
			if ( !pLandGateMan->FindLandGate ( m_dwStartGate ) )
			{
				DEBUGMSG_WRITE ( "(Revive) - Default gate is a failure. school %d", m_wSchool );
				return;
			}
			else
			{
//				m_bEntryFailed = TRUE;
				BOOL bOk = GLGaeaServer::GetInstance().RequestReBirth ( m_dwGaeaID, pLandMan->GetMapID(), m_dwStartGate, D3DXVECTOR3(0,0,0) );	
				if ( !bOk )	DEBUGMSG_WRITE ( "GLGaeaServer::GetInstance().RequestReBirth () bOk false" );
				return;
			}
		}
		else
		{
			DEBUGMSG_WRITE ( "(Revive) - Default map is a failure. school %d", m_wSchool );
			return;
		}
	}

	return;

/*


	//	부활할 Map과 Gate 유효성 검사.
	if ( nidSTARTMAP!=NATIVEID_NULL() )
	{
		pLandMan = GLGaeaServer::GetInstance().GetByMapID ( nidSTARTMAP );

		if ( pLandMan )
		{
			DxLandGateMan* pLandGateMan = &pLandMan->GetLandGateMan();
			if ( pLandGateMan->FindLandGate(dwSTARTGATE)==NULL )
			{
				//PDXLANDGATE pLandGate = pLandGateMan->GetListLandGate();
				//if ( !pLandGate )	pLandMan = NULL;	//	Gate가 하나도 없는 곳엔 부활할 수 없음.
				//else
				//{
				//	dwGenGate = pLandGate->GetGateID();	//	첫번째 Gate 에서 생김.
				//}
				// 게이트가 못 찾으면 최초 시작 위치로 이동한다.
				m_sStartMapID = GLCONST_CHAR::nidSTARTMAP[m_wSchool];
				m_dwStartGate = GLCONST_CHAR::dwSTARTGATE[m_wSchool];
				m_vStartPos   = D3DXVECTOR3(0.0f,0.0f,0.0f);

				// 시작위치 리셋 (각학원별 시작맵으로)
				GLMSG::SNETPC_UPDATE_STARTCALL NetMsg;
				NetMsg.sStartMapID   = m_sStartMapID;
				NetMsg.dwStartGateID = m_dwStartGate;
				NetMsg.vStartPos	 = m_vStartPos;

				// 클라이언트에 알림
				GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsg );

				// Agent에 알림
				GLGaeaServer::GetInstance().SENDTOAGENT ( m_dwClientID, &NetMsg );

				pLandMan = GLGaeaServer::GetInstance().GetByMapID ( m_sStartMapID );
				DxLandGateMan* pLandGateMan = &pLandMan->GetLandGateMan();
				if ( !pLandGateMan->FindLandGate ( m_dwStartGate ) )
				{
					DEBUGMSG_WRITE ( "Gate == NULL (Revive) - Default gate is a failure. school %d", m_wSchool );
					return;
				}else{
					dwGenGate = m_dwStartGate;
				}

				m_bEntryFailed = TRUE;
			}
			else	dwGenGate = dwSTARTGATE;
		}
	}

	if ( !pLandMan )
	{
		SNATIVEID nidSTARTMAP = GLCONST_CHAR::nidSTARTMAP[m_wSchool];
		DWORD dwSTARTGATE = GLCONST_CHAR::dwSTARTGATE[m_wSchool];

		pLandMan = GLGaeaServer::GetInstance().GetByMapID ( nidSTARTMAP );
		if ( pLandMan )
		{
			DxLandGateMan* pLandGateMan = &pLandMan->GetLandGateMan();
			if ( !pLandGateMan->FindLandGate ( dwSTARTGATE ) )
			{
				DEBUGMSG_WRITE ( "(Revive) - Default gate is a failure. school %d", m_wSchool );
				return;
			}
			else
			{
				dwGenGate = dwSTARTGATE;
			}
		}
	}

	if ( !pLandMan )
	{
		DEBUGMSG_WRITE ( "(Revive) - Default map is a failure. school %d", m_wSchool );
		return;
	}

	//	Note : 부활 map과 부활 gate 지정, 위치는 의미 없는 값.
	BOOL bOk = GLGaeaServer::GetInstance().RequestReBirth ( m_dwGaeaID, pLandMan->GetMapID(), dwGenGate, D3DXVECTOR3(0,0,0) );
	if ( !bOk )
	{
		DEBUGMSG_WRITE ( "GLGaeaServer::GetInstance().RequestReBirth () bOk false" );
		return;
	}
*/
}

// *****************************************************
// Desc: 부활요청 처리 ( Ageng->Field )
// *****************************************************
inline HRESULT GLChar::MsgReqReBirth ( NET_MSG_GENERIC* nmg )
{
	if ( !IsSTATE(EM_ACT_DIE) )
	{
		DEBUGMSG_WRITE ( "GLChar::MsgReqReBirth IsSTATE(EM_ACT_DIE) false" );
		return S_OK;
	}

	//	부활 완료 체크.
	ReSetSTATE(EM_ACT_DIE);

	//  부활 지점으로 진입 불가시 부활 지점을 초기화한다.
	GLMSG::SNETPC_REQ_REBIRTH *pNetMsg = (GLMSG::SNETPC_REQ_REBIRTH *) nmg;
	if( pNetMsg->bRegenEntryFailed )
	{
		m_sStartMapID = GLCONST_CHAR::nidSTARTMAP[m_wSchool];
		m_dwStartGate = GLCONST_CHAR::dwSTARTGATE[m_wSchool];
		m_vStartPos   = D3DXVECTOR3(0.0f,0.0f,0.0f);
	}

	//	Note : 지정된 부활지역에서 부활되도록 위치 이동.
	//
	DoReBirth2StartMap ();

	//	부활시 채력 회복.
	m_fGenAge = 0.0f;
	GLCHARLOGIC_SERVER::INIT_RECOVER();
	TurnAction ( GLAT_IDLE );

	//	Note : 부활시 경험치 감소.
	ReBirthDecExp ();

	// PET
	// 맵이동시 Pet 삭제
	GLGaeaServer::GetInstance().ReserveDropOutPet ( SDROPOUTPETINFO(m_dwPetGUID,true,true) );
	//GLGaeaServer::GetInstance().ReserveDropOutSummon ( SDROPOUTSUMMONINFO(m_dwSummonGUID,true) );
	GLGaeaServer::GetInstance().SaveVehicle( m_dwClientID, m_dwGaeaID, true );

	/*skill summon, Juver, 2017/10/09 */
	for ( int i=0; i<SKILL_SUMMON_MAX_CLIENT_NUM; ++i )
		GLGaeaServer::GetInstance().ReserveDropOutSummon ( m_dwSummonGUID_FLD[i] );

	//	부활 확인 메시지.
	GLMSG::SNETPC_REQ_REBIRTH_FB NetMsg;
	NetMsg.sMapID = m_pLandMan->GetMapID();
	NetMsg.vPos = GetPosition();
	NetMsg.wNowHP = m_sHP.wNow;
	NetMsg.wNowMP = m_sMP.wNow;
	NetMsg.wNowSP = m_sSP.wNow;
	NetMsg.bRegenEntryFailed = pNetMsg->bRegenEntryFailed;

	//	Note : 죽을때 로그 기록.
	// 부활하기 버튼이 나오지 않아 로그를 못남기는 경우가 있어서 죽으면 무조건 남긴다.
	//{
	//	EMIDTYPE emKILL = ID_MOB;
	//	if ( m_sAssault.emCrow==CROW_PC )	emKILL = ID_CHAR;

	//	GLITEMLMT::GetInstance().ReqAction
	//		(
	//		m_dwCharID,					//	당사자.
	//		EMLOGACT_DIE,				//	행위.
	//		emKILL, 0,					//	상대방.
	//		m_nDECEXP,					// exp
	//		0,							// bright
	//		0,							// life
	//		0							// money
	//		);
	//}


	GLGaeaServer::GetInstance().SENDTOAGENT(m_dwClientID,&NetMsg);

	return S_OK;
}

// *****************************************************
// Desc: 부활요청 처리 (귀혼주 사용)
// *****************************************************
inline HRESULT GLChar::MsgReqRevive ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_REVIVE *pNetMsg = (GLMSG::SNETPC_REQ_REVIVE *)nmg;
	GLMSG::SNETPC_REQ_REVIVE_FB MsgFB;

	// 아아템이 있는지
	/*ep8 puton slots, Juver, 2018/03/30 */
	SITEM* pITEM = GET_SLOT_ITEMDATA(SLOT_LOGIC_NECKLACE);
	if ( !pITEM )
	{
		MsgFB.emFB = EMREQ_REVIVE_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	if ( CheckCoolTime ( pITEM->sBasicOp.sNativeID ) )
	{
		MsgFB.emFB = EMREQ_REVIVE_FB_COOLTIME;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

/*
	// 귀혼주 여부
	if ( pITEM->sBasicOp.emItemType != ITEM_REVIVE )
	{
		MsgFB.emFB = EMREQ_REVIVE_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}
*/
	// 아이템 속성이 부활기능인지
	if ( pITEM->sDrugOp.emDrug!=ITEM_DRUG_CALL_REVIVE )
	{
		MsgFB.emFB = EMREQ_REVIVE_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	// 선도맵인지
	if ( m_pLandMan && m_pLandMan->m_bGuidBattleMap )
	{
		MsgFB.emFB = EMREQ_REVIVE_FB_NOTUSE;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	// 클럽데스매치 존
	if ( m_pLandMan->m_bClubDeathMatchMap )
	{
		MsgFB.emFB = EMREQ_REVIVE_FB_NOTUSE;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	/*pvp tyranny, Juver, 2017/08/24 */
	if ( m_pLandMan->m_bPVPTyrannyMap )
	{
		MsgFB.emFB = EMREQ_REVIVE_FB_NOTUSE;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	/*school wars, Juver, 2018/01/19 */
	if ( m_pLandMan->m_bPVPSchoolWarsMap )
	{
		MsgFB.emFB = EMREQ_REVIVE_FB_NOTUSE;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	/*pvp capture the flag, Juver, 2018/01/31 */
	if ( m_pLandMan->m_bPVPCaptureTheFlagMap )
	{
		MsgFB.emFB = EMREQ_REVIVE_FB_NOTUSE;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	/* pvp club death match, Juver, 2020/11/25 */
	if ( m_pLandMan->m_bPVPClubDeathMatchLobbyMap ||
		m_pLandMan->m_bPVPClubDeathMatchBattleMap )
	{
		MsgFB.emFB = EMREQ_REVIVE_FB_NOTUSE;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	if ( m_pLandMan->m_bPVPPBGLobbyMap ||
		m_pLandMan->m_bPVPPBGBattleMap )
	{
		MsgFB.emFB = EMREQ_REVIVE_FB_NOTUSE;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}
	
	/*woe Arc Development 08-06-2024*/
	if (m_pLandMan->m_bPVPWoeMap)
	{
		MsgFB.emFB = EMREQ_REVIVE_FB_NOTUSE;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID, &MsgFB);
		return E_FAIL;
	}

	//	Note : 귀혼주 사용.
	//SITEMCUSTOM &sCUSTOM = m_PutOnItems[SLOT_NECK];

	//	Note : 소모된 귀혼주 처리.
	//
	/*ep8 puton slots, Juver, 2018/03/30 */
	DoDrugSlotItem(SLOT_LOGIC_NECKLACE);

	//	Note : 부활 map과 부활 gate 지정, 위치는 의미 없는 값.
	BOOL bOk = GLGaeaServer::GetInstance().RequestReBirth ( m_dwGaeaID, m_pLandMan->GetMapID(), UINT_MAX, m_vPos );
	if ( !bOk )
	{
		DEBUGMSG_WRITE ( "캐릭터 부활 시도중에 오류가 발생! GLGaeaServer::GetInstance().RequestReBirth ()" );
		return E_FAIL;
	}

	//	부활 완료 체크.
	ReSetSTATE(EM_ACT_DIE);

	//	부활시 채력 회복.
	m_fGenAge = 0.0f;
	GLCHARLOGIC_SERVER::INIT_RECOVER(100);
	TurnAction ( GLAT_IDLE );	

	// PET
	// 맵이동시 Pet 삭제
	GLGaeaServer::GetInstance().ReserveDropOutPet ( SDROPOUTPETINFO(m_dwPetGUID,true,true) );
	//GLGaeaServer::GetInstance().ReserveDropOutSummon ( SDROPOUTSUMMONINFO(m_dwSummonGUID,true) );
	GLGaeaServer::GetInstance().SaveVehicle( m_dwClientID, m_dwGaeaID, true );

	/*skill summon, Juver, 2017/10/09 */
	for ( int i=0; i<SKILL_SUMMON_MAX_CLIENT_NUM; ++i )
		GLGaeaServer::GetInstance().ReserveDropOutSummon ( m_dwSummonGUID_FLD[i] );

	//	부활 확인 메시지.
	GLMSG::SNETPC_REQ_REBIRTH_FB NetMsg;
	NetMsg.sMapID = m_pLandMan->GetMapID();
	NetMsg.vPos = GetPosition();
	NetMsg.wNowHP = m_sHP.wNow;
	NetMsg.wNowMP = m_sMP.wNow;
	NetMsg.wNowSP = m_sSP.wNow;

	GLGaeaServer::GetInstance().SENDTOAGENT(m_dwClientID,&NetMsg);

	// 귀혼주 사용 부활 성공을 알림
	MsgFB.emFB = EMREQ_REVIVE_FB_OK;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);

	////	Note : 죽을때 로그 기록.
	// 부활하기 버튼이 나오지 않아 로그를 못남기는 경우가 있어서 귀혼주 사용시 로그를 남긴다.
	{

		GLITEMLMT::GetInstance().ReqAction
			(
			m_dwCharID,					//	당사자.
			EMLOGACT_RESTORE,			//	행위.
			ID_CHAR, 0,					//	상대방.
			m_nDECEXP,					// exp
			0,							// bright
			0,							// life
			0							// money
			);
	}

	return S_OK;
}

HRESULT GLChar::MsgReqRecovery ( NET_MSG_GENERIC* nmg )
{
	/*recovery exp setting, Juver, 2017/11/18 */
	if ( !RPARAM::bUseRecoveryEXP )	return E_FAIL;

	GLMSG::SNETPC_REQ_RECOVERY *pNetMsg = (GLMSG::SNETPC_REQ_RECOVERY *)nmg;
	GLMSG::SNETPC_REQ_RECOVERY_FB MsgFB;

	LONGLONG nReExp = 0;
	LONGLONG nDecMoney = 0;

	nReExp = GetReExp();
	nDecMoney = GetReExpMoney ( nReExp );

	if ( nDecMoney > m_lnMoney )
	{
		MsgFB.emFB = EMREQ_RECOVERY_FB_NOMONEY;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	if ( nReExp <= 0  )
	{
		MsgFB.emFB = EMREQ_RECOVERY_FB_NOREEXP;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}


	// 선도맵인지
	if ( m_pLandMan && m_pLandMan->m_bGuidBattleMap )
	{
		MsgFB.emFB = EMREQ_RECOVERY_FB_NOTUSE;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	// 클럽데스매치존
	if ( m_pLandMan->m_bClubDeathMatchMap )
	{
		MsgFB.emFB = EMREQ_RECOVERY_FB_NOTUSE;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	/*pvp tyranny, Juver, 2017/08/24 */
	if ( m_pLandMan->m_bPVPTyrannyMap )
	{
		MsgFB.emFB = EMREQ_RECOVERY_FB_NOTUSE;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	/*school wars, Juver, 2018/01/19 */
	if ( m_pLandMan->m_bPVPSchoolWarsMap )
	{
		MsgFB.emFB = EMREQ_RECOVERY_FB_NOTUSE;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	/*pvp capture the flag, Juver, 2018/01/31 */
	if ( m_pLandMan->m_bPVPCaptureTheFlagMap )
	{
		MsgFB.emFB = EMREQ_RECOVERY_FB_NOTUSE;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	/* pvp club death match, Juver, 2020/11/25 */
	if ( m_pLandMan->m_bPVPClubDeathMatchLobbyMap ||
		m_pLandMan->m_bPVPClubDeathMatchBattleMap )
	{
		MsgFB.emFB = EMREQ_RECOVERY_FB_NOTUSE;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}
	
	/*woe Arc Development 08-06-2024*/
	if (m_pLandMan->m_bPVPWoeMap)
	{
		MsgFB.emFB = EMREQ_RECOVERY_FB_NOTUSE;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID, &MsgFB);
		return E_FAIL;
	}

	if ( m_pLandMan->m_bPVPPBGLobbyMap ||
		m_pLandMan->m_bPVPPBGBattleMap )
	{
		MsgFB.emFB = EMREQ_RECOVERY_FB_NOTUSE;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	//	Note : 부활 map과 부활 gate 지정, 위치는 의미 없는 값.
	BOOL bOk = GLGaeaServer::GetInstance().RequestReBirth ( m_dwGaeaID, m_pLandMan->GetMapID(), UINT_MAX, m_vPos );
	if ( !bOk )
	{
		DEBUGMSG_WRITE ( "캐릭터 부활 시도중에 오류가 발생! GLGaeaServer::GetInstance().RequestReBirth ()" );
		return E_FAIL;
	}

	//	부활 완료 체크.
	ReSetSTATE(EM_ACT_DIE);

	//	부활시 채력 회복.
	m_fGenAge = 0.0f;
	GLCHARLOGIC_SERVER::INIT_RECOVER(100);
	TurnAction ( GLAT_IDLE );
	
	if ( m_nDECEXP > m_sExperience.lnNow ) m_nDECEXP = m_sExperience.lnNow;

	if ( m_nDECEXP >= nReExp ) m_nDECEXP -= nReExp;

	CheckMoneyUpdate( m_lnMoney, nDecMoney, FALSE, "Recovery Exp" );
	m_bMoneyUpdate = TRUE;

	m_lnMoney -= nDecMoney;

	ReBirthDecExp ();

	m_lnReExp = 0;	// 경험치 회복 가능량 0으로 초기화

	// PET
	// 맵이동시 Pet 삭제
	GLGaeaServer::GetInstance().ReserveDropOutPet ( SDROPOUTPETINFO(m_dwPetGUID,true,true) );
	//GLGaeaServer::GetInstance().ReserveDropOutSummon ( SDROPOUTSUMMONINFO(m_dwSummonGUID,true) );
	GLGaeaServer::GetInstance().SaveVehicle( m_dwClientID, m_dwGaeaID, true );

	/*skill summon, Juver, 2017/10/09 */
	for ( int i=0; i<SKILL_SUMMON_MAX_CLIENT_NUM; ++i )
		GLGaeaServer::GetInstance().ReserveDropOutSummon ( m_dwSummonGUID_FLD[i] );

	//	부활 확인 메시지.
	GLMSG::SNETPC_REQ_REBIRTH_FB NetMsg;
	NetMsg.sMapID = m_pLandMan->GetMapID();
	NetMsg.vPos = GetPosition();
	NetMsg.wNowHP = m_sHP.wNow;
	NetMsg.wNowMP = m_sMP.wNow;
	NetMsg.wNowSP = m_sSP.wNow;

	GLGaeaServer::GetInstance().SENDTOAGENT(m_dwClientID,&NetMsg);

	// 경험치 회복 성공 알림
	MsgFB.emFB = EMREQ_RECOVERY_FB_OK;
	MsgFB.nReExp = nReExp;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);

	GLMSG::SNETPC_UPDATE_MONEY NetMsgMoney;
	NetMsgMoney.lnMoney = m_lnMoney;
	GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgMoney );

	
	//	경험치 부활 로그
	{

		GLITEMLMT::GetInstance().ReqAction
			(
			m_dwCharID,					//	당사자.
			EMLOGACT_RECOVERY,			//	행위.
			ID_CHAR, 0,					//	상대방.
			nReExp,						// exp
			0,							// bright
			0,							// life
			(int)nDecMoney				// money
			);
	}

	return S_OK;
}


// 복구할 경험치량을 묻는다.
HRESULT GLChar::MsgReqGetExpRecovery ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_GETEXP_RECOVERY *pNetMsg = (GLMSG::SNETPC_REQ_GETEXP_RECOVERY *)nmg;
	GLMSG::SNETPC_REQ_GETEXP_RECOVERY_FB MsgFB;

	LONGLONG nReExp = 0;
	LONGLONG nDecMoney = 0;
	LONGLONG nDecExp = 0;

	nDecExp = m_nDECEXP;
	if ( nDecExp > m_sExperience.lnNow ) nDecExp = m_sExperience.lnNow;

	nReExp = GetReExp();
	nDecMoney = GetReExpMoney ( nReExp );

	
	MsgFB.nDecExp = nDecExp;
	MsgFB.nReExp = nReExp;
	MsgFB.nDecMoney = nDecMoney;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);	

	return S_OK;
}
/*self buff via NPC, DevArt22, 2023/03/18 */
HRESULT GLChar::MsgReqSelfBuffBAOnly ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_SELFBUFF_BA_ONLY *pNetMsg = (GLMSG::SNETPC_REQ_SELFBUFF_BA_ONLY *)nmg;

	GLMSG::SNETPC_REQ_SELFBUFF_BA_ONLY_FB	MsgFB;

	PGLCROW pCrow = m_pLandMan->GetCrow ( pNetMsg->dwNpcID );

	if ( !pCrow )
	{
		MsgFB.emFB = EM_SELFBUFF_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return E_FAIL;
	}

	if ( pCrow->GETCROW() != CROW_NPC )
	{
		MsgFB.emFB = EM_SELFBUFF_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return E_FAIL;
	}

	bool bSelfBuffBAOnly = pCrow->m_pCrowData->m_sNpcTalkDlg.IsSelfBuffBAOnly();
	if ( !bSelfBuffBAOnly )
	{
		MsgFB.emFB = EM_SELFBUFF_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return E_FAIL;
	}

	SNpcTalk* pTalk = pCrow->m_pCrowData->m_sNpcTalkDlg.GetTalk( pNetMsg->dwGlobalID );
	if ( !pTalk )
	{
		MsgFB.emFB = EM_SELFBUFF_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return E_FAIL;
	}

	GLCHARLOGIC_CLIENT* pCharLogic = dynamic_cast<GLCHARLOGIC_CLIENT*>(this);
	if ( pCharLogic )
	{
		if ( !(pTalk->DoTEST ( pCharLogic )) )
		{
			MsgFB.emFB = EM_SELFBUFF_FAIL;
			GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
			return E_FAIL;
		}
	}

	float fDist = D3DXVec3Length ( &D3DXVECTOR3(m_vPos-pCrow->GetPosition()) );
	float fTalkRange = (float) (pCrow->GetBodyRadius() + GETBODYRADIUS() + 30);
	float fTalkableDis = fTalkRange + 20;

	if ( fDist>fTalkableDis )
	{
		MsgFB.emFB = EM_SELFBUFF_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return E_FAIL;
	}
	
	WORD wSelfBuffPayBA = GLCONST_CHAR::wSelfBuffPayBA;
	if ( wSelfBuffPayBA < 0 )
	{
		MsgFB.emFB = EM_SELFBUFF_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return E_FAIL;
	}
	
	if ( wSelfBuffPayBA > m_lnMoney )
	{
		MsgFB.emFB = EM_SELFBUFF_NO_MONEY;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return E_FAIL;
	}

	if ( m_lnMoney < 0 )
	{
		MsgFB.emFB = EM_SELFBUFF_NO_MONEY;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return E_FAIL;
	}
	
	DWORD dwSELSLOT(0);
	RECEIVE_SKILLFACT ( GLCONST_CHAR::m_sSelfBuffBAOnly.sidSkill, GLCONST_CHAR::m_sSelfBuffBAOnly.wLevel, dwSELSLOT, GETCROW(), m_dwGaeaID );

	if ( dwSELSLOT != SKILLFACT_SIZE )
	{
		//	Note : ??? ?? ? MSG.
		//
		GLMSG::SNETPC_SKILLHOLD_BRD NetMsgBRD;
		NetMsgBRD.emCrow = GETCROW();
		NetMsgBRD.dwID = m_dwGaeaID;

		NetMsgBRD.skill_id = GLCONST_CHAR::m_sSelfBuffBAOnly.sidSkill;
		NetMsgBRD.wLEVEL = GLCONST_CHAR::m_sSelfBuffBAOnly.wLevel;
		NetMsgBRD.wSELSLOT = static_cast<WORD>(dwSELSLOT);

		NetMsgBRD.wCasterCrow = GETCROW();
		NetMsgBRD.dwCasterID = m_dwGaeaID;

		GLGaeaServer::GetInstance().SENDTOCLIENT( m_dwClientID, &NetMsgBRD);
		SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgBRD );
	}
	
	CheckMoneyUpdate( m_lnMoney, wSelfBuffPayBA, FALSE, "SelfBuff Payment BA" );
	m_bMoneyUpdate = TRUE;

	m_lnMoney -= wSelfBuffPayBA;

	MsgFB.emFB = EM_SELFBUFF_SUCCESS;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
	
	GLMSG::SNETPC_UPDATE_MONEY NetMsgMoney;
	NetMsgMoney.lnMoney = m_lnMoney;
	GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgMoney );

	return S_OK;
}

/*self buff via NPC, DevArt22, 2023/03/18 */
HRESULT GLChar::MsgReqSelfBuffFull ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_SELFBUFF_FULL *pNetMsg = (GLMSG::SNETPC_REQ_SELFBUFF_FULL *)nmg;

	GLMSG::SNETPC_REQ_SELFBUFF_FULL_FB	MsgFB;

	PGLCROW pCrow = m_pLandMan->GetCrow ( pNetMsg->dwNpcID );

	if ( !pCrow )
	{
		MsgFB.emFB = EM_SELFBUFF_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return E_FAIL;
	}

	if ( pCrow->GETCROW() != CROW_NPC )
	{
		MsgFB.emFB = EM_SELFBUFF_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return E_FAIL;
	}

	bool bSelfBuffFull = pCrow->m_pCrowData->m_sNpcTalkDlg.IsSelfBuffFull();
	if ( !bSelfBuffFull )
	{
		MsgFB.emFB = EM_SELFBUFF_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return E_FAIL;
	}

	SNpcTalk* pTalk = pCrow->m_pCrowData->m_sNpcTalkDlg.GetTalk( pNetMsg->dwGlobalID );
	if ( !pTalk )
	{
		MsgFB.emFB = EM_SELFBUFF_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return E_FAIL;
	}

	GLCHARLOGIC_CLIENT* pCharLogic = dynamic_cast<GLCHARLOGIC_CLIENT*>(this);
	if ( pCharLogic )
	{
		if ( !(pTalk->DoTEST ( pCharLogic )) )
		{
			MsgFB.emFB = EM_SELFBUFF_FAIL;
			GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
			return E_FAIL;
		}
	}

	float fDist = D3DXVec3Length ( &D3DXVECTOR3(m_vPos-pCrow->GetPosition()) );
	float fTalkRange = (float) (pCrow->GetBodyRadius() + GETBODYRADIUS() + 30);
	float fTalkableDis = fTalkRange + 20;

	if ( fDist>fTalkableDis )
	{
		MsgFB.emFB = EM_SELFBUFF_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return E_FAIL;
	}
	
	WORD wSelfBuffPayFull = GLCONST_CHAR::wSelfBuffPayFull;
	if ( wSelfBuffPayFull < 0 )
	{
		MsgFB.emFB = EM_SELFBUFF_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return E_FAIL;
	}
	
	if ( wSelfBuffPayFull > m_lnMoney )
	{
		MsgFB.emFB = EM_SELFBUFF_NO_MONEY;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return E_FAIL;
	}

	if ( m_lnMoney < 0 )
	{
		MsgFB.emFB = EM_SELFBUFF_NO_MONEY;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return E_FAIL;
	}

	DWORD dwSELSLOT(0);
	for( int i=0; i<MAX_NPC_SELFBUFF; ++i )
	{
		RECEIVE_SKILLFACT ( GLCONST_CHAR::m_sSelfBuffFull[i].sidSkill, GLCONST_CHAR::m_sSelfBuffFull[i].wLevel, dwSELSLOT, GETCROW(), m_dwGaeaID );

		if ( dwSELSLOT != SKILLFACT_SIZE )
		{
			//	Note : ??? ?? ? MSG.
			//
			GLMSG::SNETPC_SKILLHOLD_BRD NetMsgBRD;
			NetMsgBRD.emCrow = GETCROW();
			NetMsgBRD.dwID = m_dwGaeaID;

			NetMsgBRD.skill_id = GLCONST_CHAR::m_sSelfBuffFull[i].sidSkill;
			NetMsgBRD.wLEVEL = GLCONST_CHAR::m_sSelfBuffFull[i].wLevel;
			NetMsgBRD.wSELSLOT = static_cast<WORD>(dwSELSLOT);

			NetMsgBRD.wCasterCrow = GETCROW();
			NetMsgBRD.dwCasterID = m_dwGaeaID;

			GLGaeaServer::GetInstance().SENDTOCLIENT( m_dwClientID, &NetMsgBRD);
			SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgBRD );
		}
	}
	
	CheckMoneyUpdate( m_lnMoney, wSelfBuffPayFull, FALSE, "SelfBuff Payment Full" );
	m_bMoneyUpdate = TRUE;

	m_lnMoney -= wSelfBuffPayFull;

	MsgFB.emFB = EM_SELFBUFF_SUCCESS;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
	
	GLMSG::SNETPC_UPDATE_MONEY NetMsgMoney;
	NetMsgMoney.lnMoney = m_lnMoney;
	GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgMoney );

	return S_OK;
}

/*self buff via NPC, DevArt22, 2023/03/18 */
HRESULT GLChar::MsgReqSelfBuffFullNoBA ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_SELFBUFF_FULL_NO_BA *pNetMsg = (GLMSG::SNETPC_REQ_SELFBUFF_FULL_NO_BA *)nmg;

	GLMSG::SNETPC_REQ_SELFBUFF_FULL_NO_BA_FB	MsgFB;

	PGLCROW pCrow = m_pLandMan->GetCrow ( pNetMsg->dwNpcID );

	if ( !pCrow )
	{
		MsgFB.emFB = EM_SELFBUFF_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return E_FAIL;
	}

	if ( pCrow->GETCROW() != CROW_NPC )
	{
		MsgFB.emFB = EM_SELFBUFF_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return E_FAIL;
	}

	bool bSelfBuffFullNoBA = pCrow->m_pCrowData->m_sNpcTalkDlg.IsSelfBuffFullNoBA();
	if ( !bSelfBuffFullNoBA )
	{
		MsgFB.emFB = EM_SELFBUFF_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return E_FAIL;
	}

	SNpcTalk* pTalk = pCrow->m_pCrowData->m_sNpcTalkDlg.GetTalk( pNetMsg->dwGlobalID );
	if ( !pTalk )
	{
		MsgFB.emFB = EM_SELFBUFF_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return E_FAIL;
	}

	GLCHARLOGIC_CLIENT* pCharLogic = dynamic_cast<GLCHARLOGIC_CLIENT*>(this);
	if ( pCharLogic )
	{
		if ( !(pTalk->DoTEST ( pCharLogic )) )
		{
			MsgFB.emFB = EM_SELFBUFF_FAIL;
			GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
			return E_FAIL;
		}
	}

	float fDist = D3DXVec3Length ( &D3DXVECTOR3(m_vPos-pCrow->GetPosition()) );
	float fTalkRange = (float) (pCrow->GetBodyRadius() + GETBODYRADIUS() + 30);
	float fTalkableDis = fTalkRange + 20;

	if ( fDist>fTalkableDis )
	{
		MsgFB.emFB = EM_SELFBUFF_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return E_FAIL;
	}
	
	WORD wSelfBuffPayFull = GLCONST_CHAR::wSelfBuffPayFull;
	if ( wSelfBuffPayFull < 0 )
	{
		MsgFB.emFB = EM_SELFBUFF_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return E_FAIL;
	}
	
	if ( wSelfBuffPayFull > m_lnMoney )
	{
		MsgFB.emFB = EM_SELFBUFF_NO_MONEY;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return E_FAIL;
	}

	if ( m_lnMoney < 0 )
	{
		MsgFB.emFB = EM_SELFBUFF_NO_MONEY;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return E_FAIL;
	}

	DWORD dwSELSLOT(0);
	for( int i=0; i<MAX_NPC_SELFBUFF-1; ++i )
	{
		RECEIVE_SKILLFACT ( GLCONST_CHAR::m_sSelfBuffFullNoBA[i].sidSkill, GLCONST_CHAR::m_sSelfBuffFullNoBA[i].wLevel, dwSELSLOT, GETCROW(), m_dwGaeaID );

		if ( dwSELSLOT != SKILLFACT_SIZE )
		{
			//	Note : ??? ?? ? MSG.
			//
			GLMSG::SNETPC_SKILLHOLD_BRD NetMsgBRD;
			NetMsgBRD.emCrow = GETCROW();
			NetMsgBRD.dwID = m_dwGaeaID;

			NetMsgBRD.skill_id = GLCONST_CHAR::m_sSelfBuffFullNoBA[i].sidSkill;
			NetMsgBRD.wLEVEL = GLCONST_CHAR::m_sSelfBuffFullNoBA[i].wLevel;
			NetMsgBRD.wSELSLOT = static_cast<WORD>(dwSELSLOT);

			NetMsgBRD.wCasterCrow = GETCROW();
			NetMsgBRD.dwCasterID = m_dwGaeaID;

			GLGaeaServer::GetInstance().SENDTOCLIENT( m_dwClientID, &NetMsgBRD);
			SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgBRD );
		}
	}

	CheckMoneyUpdate( m_lnMoney, wSelfBuffPayFull, FALSE, "SelfBuff Payment Full" );
	m_bMoneyUpdate = TRUE;

	m_lnMoney -= wSelfBuffPayFull;

	MsgFB.emFB = EM_SELFBUFF_SUCCESS;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
	
	GLMSG::SNETPC_UPDATE_MONEY NetMsgMoney;
	NetMsgMoney.lnMoney = m_lnMoney;
	GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgMoney );

	return S_OK;
}
//	회복할 경험치량을 알려준다. NPC
HRESULT GLChar::MsgReqGetExpRecoveryNpc ( NET_MSG_GENERIC* nmg )
{
// 경험치회복_정의_Npc
#if defined( _RELEASED ) || defined ( KRT_PARAM ) || defined ( KR_PARAM ) || defined ( TH_PARAM ) || defined ( MYE_PARAM ) || defined ( MY_PARAM ) || defined ( PH_PARAM ) || defined ( CH_PARAM ) || defined ( TW_PARAM ) || defined ( HK_PARAM ) || defined ( GS_PARAM )
	GLMSG::SNETPC_REQ_GETEXP_RECOVERY_NPC *pNetMsg = (GLMSG::SNETPC_REQ_GETEXP_RECOVERY_NPC *)nmg;
	GLMSG::SNETPC_REQ_GETEXP_RECOVERY_NPC_FB MsgFB;

	LONGLONG nReExp = 0;
	LONGLONG nDecMoney = 0;

	nReExp = m_lnReExp;
	nDecMoney = GetReExpMoney ( nReExp );	

	MsgFB.nReExp = nReExp;
	MsgFB.nDecMoney = nDecMoney;
	MsgFB.dwNPCID = pNetMsg->dwNPCID;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);	
#endif

	return S_OK;
}

//	경험치를 회복한다.
HRESULT GLChar::MsgReqRecoveryNpc ( NET_MSG_GENERIC* nmg )
{
// 경험치회복_정의_Npc
#if defined( _RELEASED ) || defined ( KRT_PARAM ) || defined ( KR_PARAM ) || defined ( TH_PARAM ) || defined ( MYE_PARAM ) || defined ( MY_PARAM ) || defined ( PH_PARAM ) || defined ( CH_PARAM ) || defined ( TW_PARAM ) || defined ( HK_PARAM ) || defined ( GS_PARAM )
	GLMSG::SNETPC_REQ_RECOVERY_NPC *pNetMsg = (GLMSG::SNETPC_REQ_RECOVERY_NPC *)nmg;
	GLMSG::SNETPC_REQ_RECOVERY_NPC_FB MsgFB;

	LONGLONG nReExp = 0;
	LONGLONG nDecMoney = 0;

	nReExp = m_lnReExp;
	nDecMoney = GetReExpMoney ( nReExp );

	if ( nDecMoney > m_lnMoney )
	{
		MsgFB.emFB = EMREQ_RECOVERY_NPC_FB_NOMONEY;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	if ( nReExp <= 0  )
	{
		MsgFB.emFB = EMREQ_RECOVERY_NPC_FB_NOREEXP;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	// NPC 체크 
	PGLCROW pCrow = m_pLandMan->GetCrow ( pNetMsg->dwNPCID );
	if ( !pCrow )
	{
		MsgFB.emFB = EMREQ_RECOVERY_NPC_FB_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	float fDist = D3DXVec3Length ( &D3DXVECTOR3(m_vPos-pCrow->GetPosition()) );
	float fTalkRange = (float) (pCrow->GetBodyRadius() + GETBODYRADIUS() + 30);
	float fTalkableDis = fTalkRange + 20;

	if ( fDist>fTalkableDis )
	{
		MsgFB.emFB = EMREQ_RECOVERY_NPC_FB_NOTUSE;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	CheckMoneyUpdate( m_lnMoney, nDecMoney, FALSE, "Recovery Exp To Npc" );
	m_bMoneyUpdate = TRUE;

	m_sExperience.lnNow += m_lnReExp;
	m_lnMoney -= nDecMoney;
	m_lnReExp = 0;	// 경험치 회복 가능량 0으로 초기화		
	
	// 경험치 회복 성공 알림
	MsgFB.emFB = EMREQ_RECOVERY_NPC_FB_OK;
	MsgFB.nReExp = nReExp;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);

	GLMSG::SNETPC_UPDATE_MONEY NetMsgMoney;
	NetMsgMoney.lnMoney = m_lnMoney;
	GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgMoney );

	
	//	경험치 부활 로그
	{

		GLITEMLMT::GetInstance().ReqAction
			(
			m_dwCharID,					//	당사자.
			EMLOGACT_RECOVERY_NPC,		//	행위.
			ID_CHAR, 0,					//	상대방.
			nReExp,						// exp
			0,							// bright
			0,							// life
			(int)nDecMoney				// money
			);
	}

#endif
	
	return S_OK;


}

// *****************************************************
// Desc: 친구이동 처리 (Agent->Field)
// *****************************************************
inline HRESULT GLChar::MsgReqFriendFld ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_2_FRIEND_FLD *pNetMsg = (GLMSG::SNETPC_2_FRIEND_FLD *)nmg;
	GLMSG::SNETPC_2_FRIEND_FB MsgFB;

	//	Note : 아이템 존재 유무 판단.
	SINVENITEM *pINVENITEM = m_cInventory.GetItem ( pNetMsg->wItemPosX, pNetMsg->wItemPosY );
	if ( !pINVENITEM )
	{
		MsgFB.emFB = EM2FRIEND_FB_NO_ITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return S_FALSE;
	}

	if ( CheckCoolTime( pINVENITEM->sItemCustom.sNativeID ) )	return S_FALSE;

	SITEM *pITEM_DATA = GLItemMan::GetInstance().GetItem ( pINVENITEM->sItemCustom.sNativeID );
	if ( !pITEM_DATA )
	{
		MsgFB.emFB = EM2FRIEND_FB_NO_ITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return S_FALSE;
	}

	if ( pITEM_DATA->sBasicOp.emItemType!=ITEM_2FRIEND )
	{
		MsgFB.emFB = EM2FRIEND_FB_NO_ITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return S_FALSE;
	}

	//	케릭이 정상 상태가 아닐 경우.
	if ( !IsValidBody() )
	{
		MsgFB.emFB = EM2FRIEND_FB_MY_CONDITION;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return FALSE;
	}

	//	대련 도중일 경우.
	if ( m_sCONFTING.IsCONFRONTING() )
	{
		MsgFB.emFB = EM2FRIEND_FB_MY_CONDITION;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return FALSE;
	}

	//	거래중일 경우.
	if ( m_sTrade.Valid() )
	{
		MsgFB.emFB = EM2FRIEND_FB_MY_CONDITION;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return FALSE;
	}

	SMAPNODE *pMapNode = GLGaeaServer::GetInstance().FindMapNode ( pNetMsg->sFriendMapID );
	if ( !pMapNode )
	{
		MsgFB.emFB = EM2FRIEND_FB_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return FALSE;
	}

	if ( pMapNode->bBattleZone )
	{
		MsgFB.emFB = EM2FRIEND_FB_MAP_CONDITION;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return FALSE;
	}

	if ( pMapNode->bCDMZone )
	{
		MsgFB.emFB = EM2FRIEND_FB_MAP_CONDITION;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return FALSE;
	}

	/*pvp tyranny, Juver, 2017/08/24 */
	if ( pMapNode->bPVPTyrannyZone )
	{
		MsgFB.emFB = EM2FRIEND_FB_MAP_CONDITION;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return FALSE;
	}

	/*school wars, Juver, 2018/01/19 */
	if ( pMapNode->bPVPSchoolWarsZone )
	{
		MsgFB.emFB = EM2FRIEND_FB_MAP_CONDITION;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return FALSE;
	}

	/*pvp capture the flag, Juver, 2018/01/31 */
	if ( pMapNode->bPVPCaptureTheFlagZone )
	{
		MsgFB.emFB = EM2FRIEND_FB_MAP_CONDITION;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return FALSE;
	}

	/* pvp club death match, Juver, 2020/11/25 */
	if ( pMapNode->bPVPClubDeathMatchLobbyZone || pMapNode->bPVPClubDeathMatchBattleZone )
	{
		MsgFB.emFB = EM2FRIEND_FB_MAP_CONDITION;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return FALSE;
	}
	
	/*woe Arc Development 08-06-2024*/
	if (pMapNode->bPVPWoeZone)
	{
		MsgFB.emFB = EM2FRIEND_FB_MAP_CONDITION;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID, &MsgFB);
		return FALSE;
	}

	if ( pMapNode->bPVPPBGLobbyZone || pMapNode->bPVPPBGBattleZone )
	{
		MsgFB.emFB = EM2FRIEND_FB_MAP_CONDITION;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return FALSE;
	}

	//	Note : 해당 레벨의 진입 조건 검사.
	const SLEVEL_REQUIRE* pLEVEL_REQUIRE = GLGaeaServer::GetInstance().GetLevelRequire(pNetMsg->sFriendMapID);
	if ( !pLEVEL_REQUIRE )
	{
		MsgFB.emFB = EM2FRIEND_FB_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return FALSE;
	}

	if ( m_dwUserLvl < NSUSER_TYPE::USER_TYPE_GM3 )
	{
		if ( pLEVEL_REQUIRE->ISCOMPLETE(this)!=EMREQUIRE_COMPLETE )
		{
			MsgFB.emFB = EM2FRIEND_FB_MAP_CONDITION;
			GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
			return FALSE;
		}

		/*map party setting, Juver, 2018/06/29 */
		if ( pMapNode->bBlockParty && m_dwPartyID != PARTY_NULL )
		{
			MsgFB.emFB = EM2FRIEND_FB_PARTY_BLOCK;
			GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
			return FALSE;
		}

		/* map entry user verified, Juver, 2020/02/27 */
		if ( pMapNode->bUserVerifiedMapEntry && !m_bUserFlagVerified )
		{
			MsgFB.emFB = EM2FRIEND_FB_USER_VERIFIED_MAP_ENTRY_BLOCK;
			GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
			return FALSE;
		}
	}

	//	Note : pk 등급이 살인자 등급 이상일 경우 귀환 카드의 사용을 막는다.
	//
	DWORD dwPK_LEVEL = GET_PK_LEVEL();
	if ( dwPK_LEVEL != UINT_MAX && dwPK_LEVEL>GLCONST_CHAR::dwPK_RECALL_ENABLE_LEVEL )
	{
		MsgFB.emFB = EM2FRIEND_FB_PK_CONDITION;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return E_FAIL;
	}

	//	Note : 아이템 소모.
	DoDrugInvenItem ( pNetMsg->wItemPosX, pNetMsg->wItemPosY, true );

	SNATIVEID sMAPID = pNetMsg->sFriendMapID;
	DWORD dwGATEID(UINT_MAX);
	D3DXVECTOR3 vPOS = pNetMsg->vFriendPos;

	// PET
	// 맵이동시 Pet 삭제
	GLGaeaServer::GetInstance().ReserveDropOutPet ( SDROPOUTPETINFO(m_dwPetGUID,true,true) );
	//GLGaeaServer::GetInstance().ReserveDropOutSummon ( SDROPOUTSUMMONINFO(m_dwSummonGUID,true) );
	GLGaeaServer::GetInstance().SaveVehicle( m_dwClientID, m_dwGaeaID, true );

	/*skill summon, Juver, 2017/10/09 */
	for ( int i=0; i<SKILL_SUMMON_MAX_CLIENT_NUM; ++i )
		GLGaeaServer::GetInstance().ReserveDropOutSummon ( m_dwSummonGUID_FLD[i] );

	//	Note : 다른 필드 서버일 경우.
	if ( pMapNode->dwFieldSID!=GLGaeaServer::GetInstance().GetFieldSvrID() )
	{
		GLMSG::SNETPC_REQ_RECALL_AG NetMsgAg;
		NetMsgAg.sMAPID = sMAPID;
		NetMsgAg.dwGATEID = dwGATEID;
		NetMsgAg.vPOS = vPOS;
		GLGaeaServer::GetInstance().SENDTOAGENT ( m_dwClientID, &NetMsgAg );
	}
	//	Note : 같은 필드 서버일 경우.
	else
	{
		GLMSG::SNETPC_REQ_RECALL_FB	NetMsgFB;
		SNATIVEID sCurMapID = m_sMapID;

		BOOL bOK = GLGaeaServer::GetInstance().RequestInvenRecallThisSvr ( this, sMAPID, dwGATEID, vPOS );
		if ( !bOK )
		{
			NetMsgFB.emFB = EMREQ_RECALL_FB_FAIL;
			GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );
			return FALSE;
		}

		// 버프와 상태이상 제거
		if ( sCurMapID != sMAPID )
		{
			for ( int i=0; i<EMBLOW_MULTI; ++i )		DISABLEBLOW ( i );
			for ( int i=0; i<SKILLFACT_SIZE; ++i )		DISABLESKEFF ( i );
			DISABLEALLLANDEFF();

			//pet skill bugfix
			//reset pet when moving to another map
			m_sPETSKILLFACT_A.RESET();
			m_sPETSKILLFACT_B.RESET();
		}

		ResetAction();

		//	Note : 멥 이동 성공을 알림.
		//
		NetMsgFB.emFB = EMREQ_RECALL_FB_OK;
		NetMsgFB.sMAPID = sMAPID;
		NetMsgFB.vPOS = m_vPos;
		GLGaeaServer::GetInstance().SENDTOAGENT ( m_dwClientID, &NetMsgFB );
	}

	return S_OK;
}

inline HRESULT GLChar::MsgReqMove2CharFld ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_GM_MOVE2CHAR_FLD *pNetMsg = (GLMSG::SNETPC_GM_MOVE2CHAR_FLD *)nmg;
	GLMSG::SNETPC_GM_MOVE2CHAR_FB MsgFB;

	//	케릭이 정상 상태가 아닐 경우.
	if ( !IsValidBody() )
	{
		MsgFB.emFB = EMGM_MOVE2CHAR_FB_MY_CONDITION;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return FALSE;
	}

	//	대련 도중일 경우.
	if ( m_sCONFTING.IsCONFRONTING() )
	{
		MsgFB.emFB = EMGM_MOVE2CHAR_FB_MY_CONDITION;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return FALSE;
	}

	//	거래중일 경우.
	if ( m_sTrade.Valid() )
	{
		MsgFB.emFB = EMGM_MOVE2CHAR_FB_MY_CONDITION;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return FALSE;
	}

	SMAPNODE *pMapNode = GLGaeaServer::GetInstance().FindMapNode ( pNetMsg->sToMapID );
	if ( !pMapNode )
	{
		MsgFB.emFB = EMGM_MOVE2CHAR_FB_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return FALSE;
	}

	SNATIVEID sMAPID = pNetMsg->sToMapID;
	DWORD dwGATEID(UINT_MAX);
	D3DXVECTOR3 vPOS = pNetMsg->vToPos;

	// PET
	// 맵이동시 Pet 삭제
	GLGaeaServer::GetInstance().ReserveDropOutPet ( SDROPOUTPETINFO(m_dwPetGUID,false,true) );
	//GLGaeaServer::GetInstance().ReserveDropOutSummon ( SDROPOUTSUMMONINFO(m_dwSummonGUID,true) );
	GLGaeaServer::GetInstance().SetActiveVehicle( m_dwClientID, m_dwGaeaID, false );

	/*skill summon, Juver, 2017/10/09 */
	for ( int i=0; i<SKILL_SUMMON_MAX_CLIENT_NUM; ++i )
		GLGaeaServer::GetInstance().ReserveDropOutSummon ( m_dwSummonGUID_FLD[i] );

	//	Note : 다른 필드 서버일 경우.
	if ( pMapNode->dwFieldSID!=GLGaeaServer::GetInstance().GetFieldSvrID() )
	{
		GLMSG::SNETPC_REQ_RECALL_AG NetMsgAg;
		NetMsgAg.sMAPID = sMAPID;
		NetMsgAg.dwGATEID = dwGATEID;
		NetMsgAg.vPOS = vPOS;
		GLGaeaServer::GetInstance().SENDTOAGENT ( m_dwClientID, &NetMsgAg );
	}
	//	Note : 같은 필드 서버일 경우.
	else
	{
		GLMSG::SNETPC_REQ_RECALL_FB	NetMsgFB;
		SNATIVEID sCurMapID = m_sMapID;

		BOOL bOK = GLGaeaServer::GetInstance().RequestInvenRecallThisSvr ( this, sMAPID, dwGATEID, vPOS );
		if ( !bOK )
		{
			NetMsgFB.emFB = EMREQ_RECALL_FB_FAIL;
			GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );
			return FALSE;
		}

		// 버프와 상태이상 제거
		if ( sCurMapID != sMAPID )
		{
			for ( int i=0; i<EMBLOW_MULTI; ++i )		DISABLEBLOW ( i );
			for ( int i=0; i<SKILLFACT_SIZE; ++i )		DISABLESKEFF ( i );
			DISABLEALLLANDEFF();

			//pet skill bugfix
			//reset pet when moving to another map
			m_sPETSKILLFACT_A.RESET();
			m_sPETSKILLFACT_B.RESET();
		}

		ResetAction();

		//	Note : 멥 이동 성공을 알림.
		//
		NetMsgFB.emFB = EMREQ_RECALL_FB_OK;
		NetMsgFB.sMAPID = sMAPID;
		NetMsgFB.vPOS = m_vPos;
		GLGaeaServer::GetInstance().SENDTOAGENT ( m_dwClientID, &NetMsgFB );
	}

	return S_OK;
}

inline HRESULT GLChar::MsgReqLevelUp ( NET_MSG_GENERIC* nmg )
{
	if ( VALID_LEVELUP() )
	{

		//	래밸업 처리.
		LEVLEUP ( !m_bVietnamLevelUp );

		//	Note : 렙업에 따른 퀘스트 자동 시작.
		//
		QuestStartFromGetLEVEL ( m_wLevel );

		//	Note : 퀘스트 진행 조건 도달 여부.
		//
		DoQuestLevel ();

		/*activity system, Juver, 2017/10/30 */
		DoActivityLevel();

		//	[자신에게]
		GLMSG::SNETPC_REQ_LEVELUP_FB NetMsg;
		NetMsg.wLevel		 = m_wLevel;
		NetMsg.wStatsPoint	 = m_wStatsPoint;
		NetMsg.dwSkillPoint  = m_dwSkillPoint;
		NetMsg.bInitNowLevel = !m_bVietnamLevelUp;
		NetMsg.sMapID		 = m_sMapID;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg);

		//	[모두에게]
		GLMSG::SNETPC_REQ_LEVELUP_BRD NetMsgBrd;
		NetMsgBrd.dwGaeaID = m_dwGaeaID;
		NetMsgBrd.wLevel = m_wLevel;
		SendMsgViewAround ( reinterpret_cast<NET_MSG_GENERIC*>(&NetMsgBrd) );
	
		//	[파티,대련자] hp 변화 알림.
		MsgSendUpdateState();

		/* max level notice, Juver, 2021/07/26 */
		if( m_CHARINDEX == GLCI_EXTREME_M || m_CHARINDEX == GLCI_EXTREME_W )
		{
			if ( m_wLevel >= GLCONST_CHAR::wMAX_EXTREME_LEVEL )
			{
				GLMSG::SNETPC_MAX_LEVEL_NOTICE_AGENT netMsgAgent;
				netMsgAgent.dwUserID = m_dwUserID;
				netMsgAgent.dwCharID = m_dwCharID;
				StringCchCopy( netMsgAgent.szName, CHAR_SZNAME+1, m_szName );
				netMsgAgent.wLevel = m_wLevel;
				GLGaeaServer::GetInstance().SENDTOAGENT( &netMsgAgent );
				
				std::string strTIME = CDebugSet::GetCurTime();
				CDebugSet::ToFile("MaxLevelLogsExtreme.txt", "%s	userid= %s (%d), charid= %s (%d), Level: %d",
					strTIME.c_str(), m_szUID, GetUserID(), m_szName, GetCharID(), m_wLevel);
				strTIME.clear();
			}
		}
		else
		{
			if ( m_wLevel >= GLCONST_CHAR::wMAX_LEVEL )	
			{
				GLMSG::SNETPC_MAX_LEVEL_NOTICE_AGENT netMsgAgent;
				netMsgAgent.dwUserID = m_dwUserID;
				netMsgAgent.dwCharID = m_dwCharID;
				StringCchCopy( netMsgAgent.szName, CHAR_SZNAME+1, m_szName );
				netMsgAgent.wLevel = m_wLevel;
				GLGaeaServer::GetInstance().SENDTOAGENT( &netMsgAgent );
				
				std::string strTIME = CDebugSet::GetCurTime();
				CDebugSet::ToFile("MaxLevelLogs.txt", "%s	userid= %s (%d), charid= %s (%d), Level: %d",
					strTIME.c_str(), m_szUID, GetUserID(), m_szName, GetCharID(), m_wLevel);
				strTIME.clear();
			}
		}

		//	Note : 레벨업 로그 기록.(레벨 20이상에서)
		if( m_wLevel > 20 )
		{
			GLITEMLMT::GetInstance().ReqAction( m_dwCharID,				//	당사자.
												EMLOGACT_LEV_UP,		//	행위.
												ID_CHAR, 0,				//	상대방.
												m_sExperience.lnNow,	//	exp
												0,						//	bright
												0,						//	life
												0 );					//	money
		}

#if defined(_RELEASED) || defined(TW_PARAM) || defined(TH_PARAM) || defined(HK_PARAM) // ***Tracing Log print
		if( m_bTracingUser )
		{
			NET_LOG_UPDATE_TRACINGCHAR TracingMsg;
			TracingMsg.nUserNum  = GetUserID();
			StringCchCopy( TracingMsg.szAccount, USR_ID_LENGTH+1, m_szUID );

			CString strTemp;
			strTemp.Format( "LevelUp!!, [%s][%s], Level[%d]", m_szUID, m_szName, m_wLevel );

			StringCchCopy( TracingMsg.szLogMsg, TRACING_LOG_SIZE, strTemp.GetString() );

			m_pGLGaeaServer->SENDTOAGENT( m_dwClientID, &TracingMsg );
		}
#endif

		//** Add EventTime

		SEventState sEventState = GLGaeaServer::GetInstance().m_sEventState;
		if( sEventState.bEventStart )
		{
			if( m_bEventApply == TRUE )
			{
				if( sEventState.MinEventLevel > GETLEVEL() || sEventState.MaxEventLevel < GETLEVEL() )
				{
					m_bEventApply = FALSE;
				}
			}else{
				if( sEventState.MinEventLevel <= GETLEVEL() && sEventState.MaxEventLevel >= GETLEVEL() )
				{
					CTime	  crtTime     = CTime::GetCurrentTime();
					m_sEventTime.loginTime = crtTime.GetTime();

					GLMSG::SNET_GM_LIMIT_EVENT_RESTART NetMsg;
					NetMsg.restartTime = crtTime.GetTime();
					GLGaeaServer::GetInstance().SENDTOAGENT(m_dwClientID,&NetMsg);
					m_bEventApply = TRUE;
				}
			}
		}

		if( m_bVietnamLevelUp )
		{
			if ( m_sExperience.ISOVER() )
			{
				//	Note : 랩업 수행. ( 로컬 메시지 발생. )
				//
				GLMSG::SNETPC_REQ_LEVELUP NetMsg;
				MsgReqLevelUp ( (NET_MSG_GENERIC*) &NetMsg );

				m_lnLastSendExp = m_sExperience.lnNow;
			}
		}

	/////////////////////////////////////////////////////////////////////////////
		// LG-7 GlobalRanking
		STOP_RANK_KILL sPKLOSS;
		sPKLOSS.dwChaNum	= m_dwCharID;
		StringCchCopy(sPKLOSS.szChaName, CHAR_SZNAME, m_szName);
		sPKLOSS.wChaLevel	= m_wLevel;
		sPKLOSS.nChaClass	= (int)m_emClass;
		sPKLOSS.wChaSchool	= m_wSchool;
		{
			BOOL bGuild = m_dwGuild ? TRUE : FALSE;
			if (bGuild)
			{
				sPKLOSS.wGuNum		= (WORD)m_dwGuild;
				GLClubMan& cClubMan	= GLGaeaServer::GetInstance().GetClubMan();
				GLCLUB* pCLUB		= cClubMan.GetClub(m_dwGuild);
				if (pCLUB)
				{
					sPKLOSS.wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
					StringCchCopy(sPKLOSS.szGuName, CHAR_SZNAME, pCLUB->m_szName);
				}
			}
		}
		sPKLOSS.dwChaPKWin	= m_dwPKScore;
		sPKLOSS.dwChaPKLoss	= m_dwPKDeath;
		GLGaeaServer::GetInstance().ReqGlobalRankingKillUpdate(sPKLOSS, FALSE);
		/////////////////////////////////////////////////////////////////////////////
		
	}else{
		if( m_CHARINDEX == GLCI_EXTREME_M || m_CHARINDEX == GLCI_EXTREME_W )
		{
			if ( m_wLevel > GLCONST_CHAR::wMAX_EXTREME_LEVEL )
			{
				HACKINGLOG_WRITE( "Level up Failed!!, Account[%s], ID[%s], Level %d, NowExp %d, MaxExp %d", 
					m_szUID, m_szName, m_wLevel, m_sExperience.lnNow, m_sExperience.lnMax );	

				m_sExperience.lnMax = GLOGICEX::GLNEEDEXP2(GLCONST_CHAR::wMAX_EXTREME_LEVEL);
			}
		}else{
			if ( m_wLevel > GLCONST_CHAR::wMAX_LEVEL )	
			{
				HACKINGLOG_WRITE( "Level up Failed!!, Account[%s], ID[%s], Level %d, NowExp %d, MaxExp %d", 
					m_szUID, m_szName, m_wLevel, m_sExperience.lnNow, m_sExperience.lnMax );

				m_sExperience.lnMax = GLOGICEX::GLNEEDEXP(GLCONST_CHAR::wMAX_LEVEL);
			}
		}
		return E_FAIL;
	}

	m_bVietnamLevelUp = FALSE;

	return S_OK;
}

///////////////////////////////////////////////////////
//MMR Rank
inline HRESULT GLChar::MsgReqRankName ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_RANKNAME *pNetMsg = (GLMSG::SNETPC_REQ_RANKNAME *) nmg;

	ShowRankName (pNetMsg->bRankName );

	GLMSG::SNETPC_REQ_RANKNAME_FB NetMsg;
	NetMsg.bRankName = pNetMsg->bRankName;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg);

	GLMSG::SNETPC_REQ_RANKNAME_BRD NetMsgBrd;
	NetMsgBrd.dwGaeaID = m_dwGaeaID;
	NetMsgBrd.bRankName = pNetMsg->bRankName;
	SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgBrd );

	return S_OK;
}
inline HRESULT GLChar::MsgReqRankMark ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_RANKMARK *pNetMsg = (GLMSG::SNETPC_REQ_RANKMARK *) nmg;

	ShowRankMark ( pNetMsg->bRankMark );

	GLMSG::SNETPC_REQ_RANKMARK_FB NetMsg;
	NetMsg.bRankMark = pNetMsg->bRankMark;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg);

	GLMSG::SNETPC_REQ_RANKMARK_BRD NetMsgBrd;
	NetMsgBrd.dwGaeaID = m_dwGaeaID;
	NetMsgBrd.bRankMark = pNetMsg->bRankMark;
	SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgBrd );

	return S_OK;
}
///////////////////////////////////////////////////////
inline HRESULT GLChar::MsgReqStatsUp ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_STATSUP *pNetMsg = (GLMSG::SNETPC_REQ_STATSUP *) nmg;
	if ( m_wStatsPoint == 0 )	return S_FALSE;

	//	선택한 STATE를 증가시킴.
	STATSUP(pNetMsg->emStats);

	//	처리 결과 응답.
	GLMSG::SNETPC_REQ_STATSUP_FB NetMsg;
	NetMsg.emStats = pNetMsg->emStats;
	NetMsg.wStatsPoint = m_wStatsPoint;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg);

	//	[파티,대련자] hp 변화 알림.
	MsgSendUpdateState();

	return S_OK;
}

inline HRESULT GLChar::MsgReqActionQSet ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_ACTIONQUICK_SET *pNetMsg = (GLMSG::SNETPC_REQ_ACTIONQUICK_SET *) nmg;

	WORD wSLOT = pNetMsg->wSLOT;
	if ( EMACTIONQUICK_SIZE <= wSLOT )		return E_FAIL;
	if ( !VALID_HOLD_ITEM() )				return S_FALSE;

	const SITEMCUSTOM& sITEM = GET_HOLD_ITEM ();

#if defined(VN_PARAM) //vietnamtest%%%
	if ( sITEM.bVietnamGainItem ) return E_FAIL;
#endif

	SITEM* pITEM = GLItemMan::GetInstance().GetItem ( sITEM.sNativeID );
	if ( !pITEM )							return S_FALSE;

	if ( pITEM->sBasicOp.emItemType != ITEM_CURE && 
		 pITEM->sBasicOp.emItemType != ITEM_RECALL &&
		 pITEM->sBasicOp.emItemType != ITEM_TELEPORT_CARD &&
		 pITEM->sBasicOp.emItemType != ITEM_PET_CARD &&
		 pITEM->sBasicOp.emItemType != ITEM_QITEM &&
		 pITEM->sBasicOp.emItemType != ITEM_BUFF_CARD )
		return S_FALSE;

	//	Note : 슬롯 행동 정보 설정.
	//
	m_sACTIONQUICK[wSLOT].wACT = pNetMsg->wACT;
	m_sACTIONQUICK[wSLOT].sNID = sITEM.sNativeID;

	//	Note : 클라이언트에 통지.
	//
	GLMSG::SNETPC_REQ_ACTIONQUICK_FB NetMsgFB;
	NetMsgFB.wSLOT = wSLOT;
	NetMsgFB.sACT = m_sACTIONQUICK[wSLOT];
	GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );

	//	Note : hold 아이템 인벤에 되돌림.
	WORD wPosX, wPosY;
	BOOL bOk = m_cInventory.FindInsrtable ( pITEM->sBasicOp.wInvenSizeX, pITEM->sBasicOp.wInvenSizeY, wPosX, wPosY );
	if ( !bOk )		return S_OK;	//	인벤 공간 부족으로 되돌림 실패.

	//	들고있던 아이탬 인밴에 넣음.
	m_cInventory.InsertItem ( GET_HOLD_ITEM(), wPosX, wPosY );

	//	손에든 아이템 제거.
	RELEASE_HOLD_ITEM ();

	SINVENITEM *pInvenItem = m_cInventory.GetItem ( wPosX, wPosY );
	if ( !pInvenItem ) return E_FAIL;
	
	//	[자신에게] 메시지 발생.
	GLMSG::SNETPC_INVEN_INSERT NetMsg_Inven;
	NetMsg_Inven.Data = *pInvenItem;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_Inven);

	//	[자신에게] 손 있었던 아이탬 제거.
	GLMSG::SNETPC_PUTON_RELEASE NetMsg_ReleaseHold(SLOT_HOLD);
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_ReleaseHold);

	return S_OK;
}

inline HRESULT GLChar::MsgReqActionQReSet ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_ACTIONQUICK_RESET *pNetMsg = (GLMSG::SNETPC_REQ_ACTIONQUICK_RESET *) nmg;

	WORD wSLOT = pNetMsg->wSLOT;
	if ( EMACTIONQUICK_SIZE <= wSLOT )		return E_FAIL;

	m_sACTIONQUICK[wSLOT].RESET ();

	//	Note : 클라이언트에 통지.
	//
	GLMSG::SNETPC_REQ_ACTIONQUICK_FB NetMsgFB;
	NetMsgFB.wSLOT = wSLOT;
	NetMsgFB.sACT = m_sACTIONQUICK[wSLOT];
	GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );

	return S_OK;
}

// *****************************************************
// Desc: 부활위치요청 처리
// *****************************************************
HRESULT GLChar::MsgReqReGenGate ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_REGEN_GATE *pNetMsg = (GLMSG::SNETPC_REQ_REGEN_GATE *)nmg;

	GLMSG::SNETPC_REQ_REGEN_GATE_FB	MsgFB;
	MsgFB.emFB = EMREGEN_GATE_FAIL;

	PGLCROW pCrow = m_pLandMan->GetCrow ( pNetMsg->dwNpcID );
	if ( !pCrow )										goto _REQ_FAIL;
	if ( pCrow->GETCROW() != CROW_NPC )					goto _REQ_FAIL;

	GLMobSchedule* pMOBSCH = pCrow->GetMobSchedule();
	if ( !pMOBSCH )										goto _REQ_FAIL;

	if ( pMOBSCH->m_dwPC_REGEN_GATEID == UINT_MAX )		goto _REQ_FAIL;

	/*instance disable move, Juver, 2018/07/13 */
	if ( m_pLandMan->IsInstantMap() )					goto _REQ_FAIL;

	DxLandGateMan* pLandGateMan = &m_pLandMan->GetLandGateMan();
	PDXLANDGATE pLandGate = pLandGateMan->FindLandGate ( pMOBSCH->m_dwPC_REGEN_GATEID );
	if ( !pLandGate )									goto _REQ_FAIL;

	if ( !(pLandGate->GetFlags()&DxLandGate::GATE_IN) )	goto _REQ_FAIL;

	//	Note : 부활 위치 지정.
	//
	m_sStartMapID = m_pLandMan->GetMapID();
	m_dwStartGate = pLandGate->GetGateID();

	//	Note : 부활 위치 지정에 성공하였음을 알림.
	//
	MsgFB.emFB = EMREGEN_GATE_SUCCEED;
	MsgFB.sMapID = m_sStartMapID;
	MsgFB.dwGateID = m_dwStartGate;
	GLGaeaServer::GetInstance().SENDTOAGENT(m_dwClientID,&MsgFB);

	return S_OK;

_REQ_FAIL:
	//	Note : 부활 위치 지정에 실패하였음을 알림.
	//
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
	return E_FAIL;
}

HRESULT GLChar::MsgReqCure ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_CURE *pNetMsg = (GLMSG::SNETPC_REQ_CURE *)nmg;

	GLMSG::SNETPC_REQ_CURE_FB	MsgFB;
	MsgFB.emFB = EMREGEN_CURE_FAIL;

	PGLCROW pCrow = m_pLandMan->GetCrow ( pNetMsg->dwNpcID );
	
	if ( !pCrow )										goto _REQ_FAIL;
	if ( pCrow->GETCROW() != CROW_NPC )					goto _REQ_FAIL;

	//	Note : 치료가능한 NPC인지 검사 필요.
	//

	bool bCURE = pCrow->m_pCrowData->m_sNpcTalkDlg.IsCURE();
	if ( !bCURE )										goto _REQ_FAIL;

	// 치료가능한 상태인지 체크
	SNpcTalk* pTalk = pCrow->m_pCrowData->m_sNpcTalkDlg.GetTalk( pNetMsg->dwGlobalID );
	if ( !pTalk )										goto _REQ_FAIL;

    GLCHARLOGIC_SERVER* pCharLogic = dynamic_cast<GLCHARLOGIC_SERVER*>(this);
	if ( pCharLogic )
	{
		if ( !(pTalk->DoTEST ( pCharLogic )) )
		{
			goto _REQ_FAIL;
		}
	}

	// 거리 제한 테스트
	float fDist = D3DXVec3Length ( &D3DXVECTOR3(m_vPos-pCrow->GetPosition()) );
	float fTalkRange = (float) (pCrow->GetBodyRadius() + GETBODYRADIUS() + 30);
	float fTalkableDis = fTalkRange + 20;

	if ( fDist>fTalkableDis )							goto _REQ_FAIL;

	//	Note : 치료시킴.
	//
	m_sHP.TO_FULL();
	CURE_STATEBLOW ( DIS_ALL );

	//	Note : 결과 전송.
	//
	MsgFB.emFB = EMREGEN_CURE_SUCCEED;
	MsgFB.sHP = m_sHP;
	MsgFB.dwCUREFLAG = DIS_ALL;

	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);

	return S_OK;

_REQ_FAIL:
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);

	return S_OK;
}

HRESULT GLChar::MsgReqCharReset ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_CHARRESET *pNetMsg = (GLMSG::SNETPC_REQ_CHARRESET *)nmg;

	GLMSG::SNETPC_REQ_CHARRESET_FB	MsgFB;
	MsgFB.emFB = EMREGEN_CHARRESET_FAIL;

	GLMSG::SNETPC_INVEN_DELETE NetMsg_Inven_Delete;


	PGLCROW pCrow = m_pLandMan->GetCrow ( pNetMsg->dwNpcID );

	if ( !pCrow )										goto _REQ_FAIL;
	if ( pCrow->GETCROW() != CROW_NPC )					goto _REQ_FAIL;

	//	Note : 치료가능한 NPC인지 검사 필요.
	//
	bool bRESET = pCrow->m_pCrowData->m_sNpcTalkDlg.IsCHARRESET();
	if ( !bRESET )										goto _REQ_FAIL;

	//	Note : char reset 아이텡 수.
	//
	WORD wPosX(0), wPosY(0);
	bool bITEM = m_cInventory.GetCharResetItem ( wPosX, wPosY );
	if ( !bITEM )
	{
		MsgFB.emFB = EMREGEN_CHARRESET_ITEM_FAIL;
		goto _REQ_FAIL;
	}

	m_cInventory.DeleteItem ( wPosX, wPosY );

	//	[자신에게] 인밴에 아이탬 제거.
	NetMsg_Inven_Delete.wPosX = wPosX;
	NetMsg_Inven_Delete.wPosY = wPosY;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_Inven_Delete);


	//	Note : 정보 리셋. ( stats, skill )
	//
	RESET_STATS_SKILL();

	//	Note : 만약 SKILL 사용중이라면 모두 리셋.
	//
	if ( IsACTION(GLAT_SKILL) )
	{
		GLMSG::SNETPC_SKILL_CANCEL_BRD NetMsgBrd;
		NetMsgBrd.dwGaeaID = m_dwGaeaID;

		SendMsgViewAround ( (NET_MSG_GENERIC *)&NetMsgBrd );

		TurnAction(GLAT_IDLE);
	}

	//	Note : 결과 전송.
	//
	MsgFB.emFB = EMREGEN_CHARRESET_SUCCEED;
	MsgFB.dwSKILL_P = m_dwSkillPoint;
	MsgFB.dwSTATS_P = m_wStatsPoint;

	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);

	return S_OK;

_REQ_FAIL:

	//	Note : 정보 리셋 실패하였음을 알림.
	//
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);

	return S_OK;
}

void GLChar::DoConftStateBackup ()
{
	//	Note : 체력 스케일 변화.
	//
	m_sCONFTING.sBACKUP_HP = m_sHP;
	m_sCONFTING.sBACKUP_MP = m_sMP;
	m_sCONFTING.sBACKUP_SP = m_sSP;

	if ( !m_mapPlayHostile.empty() )
	{
		m_sCONFTING.sOption.fHP_RATE = 1.0f;
	}

	//	Note : 체력의 최대 수치 계산.
	UPDATE_MAX_POINT ( m_sCONFTING.sOption.fHP_RATE );

	//	Note : 대련에 따른 배율 조정.
	m_sHP.TO_FULL();
	m_sMP.TO_FULL();
	m_sSP.TO_FULL();

	//	Note : 체력 변화를 알림. [자신,파티,대련자]
	//
	MsgSendUpdateState();
}

void GLChar::DoConftStateRestore ()
{
	if ( !m_sCONFTING.IsCONFRONTING() )		return;

	//	Note : 체력 환원.
	//
	m_sHP = m_sCONFTING.sBACKUP_HP;
	m_sMP = m_sCONFTING.sBACKUP_MP;
	m_sSP = m_sCONFTING.sBACKUP_SP;

	//	Note : 체력의 최대 수치 계산.
	UPDATE_MAX_POINT ( 1.0f );

	//m_sHP.LIMIT();
	m_sMP.LIMIT();
	m_sSP.LIMIT();

	//	Note : 체력 변화를 알림. [자신,파티,대련자]
	//
	MsgSendUpdateState();

	//	Note : 행동을 취소한다.
	//
	TurnAction(GLAT_IDLE);
}

HRESULT GLChar::MsgReqConFrontStart ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_CONFRONT_START2_FLD *pNetMsg = (GLMSG::SNETPC_CONFRONT_START2_FLD *)nmg;
	
	m_sCONFTING.RESET();

	m_cDamageLog.clear ();

	PGLCHAR pTAR = GLGaeaServer::GetInstance().GetChar(pNetMsg->dwTARID);
	if ( !pTAR )
	{
		GLMSG::SNETPC_REQ_CONFRONT_FB NetMsgFB;
		NetMsgFB.emTYPE = EMCONFT_ONE;
		NetMsgFB.dwID = m_dwGaeaID;
		NetMsgFB.emFB = EMCONFRONT_FAIL;
		GLGaeaServer::GetInstance().SENDTOAGENT ( m_dwClientID, &NetMsgFB );

		return E_FAIL;
	}

	// 상대방이 죽은 상태
	if( pTAR->IsDie() )
	{
		GLMSG::SNETPC_REQ_CONFRONT_FB NetMsgFB;
		NetMsgFB.emTYPE = EMCONFT_ONE;
		NetMsgFB.dwID = m_dwGaeaID;
		NetMsgFB.emFB = EMCONFRONT_DIE_YOU;
		GLGaeaServer::GetInstance().SENDTOAGENT ( m_dwClientID, &NetMsgFB );

		return E_FAIL;
	}

	// 내가 죽은 상태
	if( IsDie() )
	{
		GLMSG::SNETPC_REQ_CONFRONT_FB NetMsgFB;
		NetMsgFB.emTYPE = EMCONFT_ONE;
		NetMsgFB.dwID = m_dwGaeaID;
		NetMsgFB.emFB = EMCONFRONT_DIE_ME;
		GLGaeaServer::GetInstance().SENDTOAGENT ( m_dwClientID, &NetMsgFB );

		return E_FAIL;
	}

	D3DXVECTOR3 vPosition = ( m_vPos + pTAR->m_vPos ) / 2.0f;

	//	Note : 적대행위자 삭제.
	//
	DelPlayHostile();

	//	Note : 대련 정보 설정.
	//
	m_sCONFTING.emTYPE = pNetMsg->emTYPE;
	m_sCONFTING.dwTAR_ID = pNetMsg->dwTARID;
	m_sCONFTING.vPosition = vPosition;
	m_sCONFTING.sOption = pNetMsg->sOption;

	//	Note : 대련 시작 클라이언트에 알림.
	GLMSG::SNETPC_CONFRONT_START2_CLT NetMsgClt;
	NetMsgClt.emTYPE = pNetMsg->emTYPE;
	NetMsgClt.dwTARID = pNetMsg->dwTARID;
	NetMsgClt.vPosition = vPosition;
	NetMsgClt.sOption = pNetMsg->sOption;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgClt);

	// 대련 시작시 소환수 제거
	//GLGaeaServer::GetInstance().DropOutSummon ( m_dwSummonGUID,true );

	/*skill summon, Juver, 2017/10/09 */
	for ( int i=0; i<SKILL_SUMMON_MAX_CLIENT_NUM; ++i )
		GLGaeaServer::GetInstance().DropOutSummon ( m_dwSummonGUID_FLD[i] );

	//	Note : 체력 백업.
	//
	DoConftStateBackup();

	return S_OK;
}

HRESULT GLChar::MsgReqConFrontEnd ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_CONFRONT_END2_FLD *pNetMsg = (GLMSG::SNETPC_CONFRONT_END2_FLD *)nmg;

	EMCONFRONT_END emEND = pNetMsg->emEND;

	//	Note : 체력 환원.
	//
	DoConftStateRestore();

	//	Note : 클라이언트에 대련 취소를 통보.
	GLMSG::SNETPC_CONFRONT_END2_CLT NetMsgClt;
	NetMsgClt.emEND = emEND;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgClt);

	//	Note : 대련 종료 메시지.
	GLMSG::SNETPC_CONFRONT_END2_CLT_BRD NetMsgTarBrd;
	NetMsgTarBrd.dwGaeaID = m_dwGaeaID;
	NetMsgTarBrd.emEND = emEND;

	switch ( m_sCONFTING.emTYPE )
	{
	case EMCONFT_PARTY:
		{
			//	파티에 있는 '대련' 참가정보를 리셋.
			GLPARTY_FIELD *pParty = GLGaeaServer::GetInstance().GetParty(m_dwPartyID);
			if ( pParty )
			{
				//	대련 리스트에서 제거.
				pParty->MBR_CONFRONT_LEAVE(m_dwGaeaID);

				//	파티원에게 대련에서 빠져 나감을 알림.
				GLGaeaServer::GetInstance().SENDTOPARTYCLIENT ( m_dwPartyID, &NetMsgTarBrd );
			}
		}
		break;

	case EMCONFT_GUILD:
		{
			GLClubMan &cClubMan = GLGaeaServer::GetInstance().GetClubMan();
			GLCLUB *pCLUB = cClubMan.GetClub(m_dwGuild);
			if ( pCLUB )
			{
				pCLUB->DELCONFT_MEMBER ( m_dwCharID );

				//	클럽원에게 대련에서 빠져나감을 알림.
				GLGaeaServer::GetInstance().SENDTOCLUBCLIENT ( m_dwGuild, &NetMsgTarBrd );
			}
		}
		break;
	};

	//	Note : 주변 유닛들에 대련종료 통보.
	if ( emEND==EMCONFRONT_END_WIN || emEND==EMCONFRONT_END_LOSS )
	{
		SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgTarBrd );
	}

	float conft_safe_time = 10.0f;
	if ( m_pLandMan )
	{
		/*pvp tyranny, Juver, 2017/08/24 */
		/*school wars, Juver, 2018/01/19 */
		/*pvp capture the flag, Juver, 2018/01/31 */
		/* pvp club death match, Juver, 2020/11/25 */
		if ( m_pLandMan->m_bGuidBattleMap ||
			m_pLandMan->m_bClubDeathMatchMap || 
			m_pLandMan->m_bPVPTyrannyMap || 
			m_pLandMan->m_bPVPSchoolWarsMap || 
			m_pLandMan->m_bPVPCaptureTheFlagMap ||
			m_pLandMan->m_bPVPClubDeathMatchLobbyMap ||
			m_pLandMan->m_bPVPClubDeathMatchBattleMap ||
			m_pLandMan->m_bPVPPBGLobbyMap ||
			m_pLandMan->m_bPVPPBGBattleMap )
		{
			conft_safe_time = 0.5f;

			/*CDebugSet::ToFileWithTime( "conft.txt", "char:%s safe:%g cw:%d cdm:%d tw:%d sw:%d ctf:%d cdm2_l:%d cdm2_b:%d pbg_l:%d pbg_b:%d", 
				m_szName, 
				conft_safe_time,
				m_pLandMan->m_bGuidBattleMap, 
				m_pLandMan->m_bClubDeathMatchMap, 
				m_pLandMan->m_bPVPTyrannyMap,
				m_pLandMan->m_bPVPSchoolWarsMap, 
				m_pLandMan->m_bPVPCaptureTheFlagMap, 
				m_pLandMan->m_bPVPClubDeathMatchLobbyMap, 
				m_pLandMan->m_bPVPClubDeathMatchBattleMap,
				m_pLandMan->m_bPVPPBGLobbyMap,
				m_pLandMan->m_bPVPPBGBattleMap );*/
		}
	}

	// 대련정보 리셋
	m_sCONFTING.RESET();

	//	Note : 대련 종료, 무적 타임 설정 (자신 & 적)
	m_sCONFTING.SETPOWERFULTIME ( conft_safe_time );

	//	Note : 행동을 취소한다.
	TurnAction ( GLAT_IDLE );

	return S_OK;
}

HRESULT GLChar::MsgActState ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_ACTSTATE *pNetMsg = (GLMSG::SNETPC_ACTSTATE *)nmg;

	const DWORD dwOldActState = m_dwActState;

	// 배틀로얄 서버에서 강제적으로 Visible 모드 수정가능하도록 체크항목 추가.

	if ( m_dwUserLvl >= NSUSER_TYPE::USER_TYPE_GM4 || GLCONST_CHAR::bBATTLEROYAL )
	{
		if ( pNetMsg->dwActState & EM_REQ_VISIBLENONE )	SetSTATE ( EM_REQ_VISIBLENONE );
		else											ReSetSTATE ( EM_REQ_VISIBLENONE );
		
		if ( pNetMsg->dwActState & EM_REQ_VISIBLEOFF )	SetSTATE ( EM_REQ_VISIBLEOFF );
		else											ReSetSTATE ( EM_REQ_VISIBLEOFF );
	}

	if ( pNetMsg->dwActState & EM_ACT_PEACEMODE )	SetSTATE ( EM_ACT_PEACEMODE );
	else											ReSetSTATE ( EM_ACT_PEACEMODE );

	/*vehicle booster system, Juver, 2017/08/12 */
	if ( pNetMsg->dwActState & EM_ACT_VEHICLE_BOOSTER )	
		SetSTATE ( EM_ACT_VEHICLE_BOOSTER );
	else										
		ReSetSTATE ( EM_ACT_VEHICLE_BOOSTER );

	if ( dwOldActState != m_dwActState || GLCONST_CHAR::bBATTLEROYAL )
	{
		GLMSG::SNETPC_MOVESTATE_BRD NetMsgBrd;
		NetMsgBrd.dwGaeaID = m_dwGaeaID;
		NetMsgBrd.dwActState = m_dwActState;
		
		SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgBrd );
	}

	return S_OK;
}

HRESULT GLChar::MsgReqGesture ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_GESTURE *pNetMsg = (GLMSG::SNETPC_REQ_GESTURE *)nmg;

	// 제스쳐 액션
	TurnAction ( GLAT_TALK );
	m_dwANISUBSELECT = pNetMsg->dwID;

	//	Note : 제스쳐 행위를 모든 주변 사람들에게 보냄.
	GLMSG::SNETPC_REQ_GESTURE_BRD NetMsgBrd;
	NetMsgBrd.dwGaeaID = m_dwGaeaID;
	NetMsgBrd.dwID = pNetMsg->dwID;

	SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgBrd );

	return S_OK;
}

///////////////////////////////////////////////////////////////////////////
// 수정사항
// 2005-12-27 Jgkim
// 중국, 말레이지아에서 NpcTalk 파일을 개조하여 불법아이템으로 교환받음	
//
// pNetMsg->dwA_NID; // A:npc에게 줄 아이템
// pNetMsg->dwB_NID; // b:npc에게 받을 아이템
// pNetMsg->dwNpcID; // 요청을 받는 NPC ID
//
// 1. 요청한 NPC 가 있는지 확인
// 2. A 아이템을 캐릭터가 가지고 있는지 확인
// 3. NPC 가 B 아이템을 줄 수 있는지 확인
// 4. NPC 가 B 아이템을 줄 수 있다면, 캐릭터의 A 아이템을 소멸후 B 아이템을 지급
///////////////////////////////////////////////////////////////////////////
// PCROWDATA pCrowData = GLCrowDataMan::GetInstance().GetCrowData(pNetMsg->dwNpcID);
// pCrowData->m_sNpcTalkDlg
///////////////////////////////////////////////////////////////////////////
HRESULT GLChar::MsgReqNpcItemTrade ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_NPC_ITEM_TRADE *pNetMsg = (GLMSG::SNETPC_REQ_NPC_ITEM_TRADE *) nmg;

	GLMSG::SNETPC_INVEN_DELETE NetMsgDelete;
	GLMSG::SNETPC_INVEN_INSERT NetMsgInsert;

	GLMSG::SNETPC_REQ_NPC_ITEM_TRADE_FB	MsgFB;
	MsgFB.emFB = EMNPC_ITEM_TRADE_FAIL;


	PGLCROW pCrow = m_pLandMan->GetCrow ( pNetMsg->dwNpcID );

	WORD wPosX[] = { 0, 0, 0, 0, 0 };
	WORD wPosY[] = { 0, 0, 0, 0, 0 };
	WORD wInsertX(0), wInsertY(0);

	BOOL bITEM[] = { FALSE, FALSE, FALSE, FALSE, FALSE };
	SINVENITEM *pDEL_ITEM(NULL);
	SITEMCUSTOM sDEL_CUSTOM;

	BOOL bOK(FALSE);
	SITEMCUSTOM sITEM_NEW;
	CTime cTIME;

	SITEM *pITEM = GLItemMan::GetInstance().GetItem ( SNATIVEID(pNetMsg->dwB_NID) );
	if ( !pITEM )										goto _REQ_FAIL;

	if ( !pCrow )										goto _REQ_FAIL;
	if ( pCrow->GETCROW() != CROW_NPC )					goto _REQ_FAIL;

	SNpcTalk* pTalk = pCrow->m_pCrowData->m_sNpcTalkDlg.GetTalk( pNetMsg->dwGlobalID );

	if ( !pTalk )										goto _REQ_FAIL;

	// Need Add New Item Con.

	// NPC를 이용한 아이템 교환의 유효성 체크
//	if ( pTalk->m_dwACTION_PARAM1 != pNetMsg->dwA_NID 
//		|| pTalk->m_dwACTION_PARAM2 != pNetMsg->dwB_NID ) goto _REQ_FAIL;

	//jdevtodo
	//pending num logic and vector logic
	if ( pTalk->m_sNeedItem[0].dwItemID != pNetMsg->dwA_NID[0] ||
		 pTalk->m_sNeedItem[1].dwItemID != pNetMsg->dwA_NID[1] ||
		 pTalk->m_sNeedItem[2].dwItemID != pNetMsg->dwA_NID[2] ||
		 pTalk->m_sNeedItem[3].dwItemID != pNetMsg->dwA_NID[3] ||
		 pTalk->m_sNeedItem[4].dwItemID != pNetMsg->dwA_NID[4] ||
		 pTalk->m_dwACTION_PARAM2 != pNetMsg->dwB_NID ) goto _REQ_FAIL;

	//	Note : char reset 아이텡 수.
	//
	bITEM[0] = m_cInventory.GetPileItem ( SNATIVEID(pNetMsg->dwA_NID[0]), wPosX[0], wPosY[0] );
	BYTE i;
	// MAX_NEEDITEM_COUNT 5
	for( i = 1; i < MAX_NEEDITEM_COUNT; i++ )
	{
		if( pNetMsg->dwA_NID[i] == UINT_MAX )
			bITEM[i] = TRUE;
		else
			bITEM[i] = m_cInventory.GetPileItem ( SNATIVEID(pNetMsg->dwA_NID[i]), wPosX[i], wPosY[i] );
	}
	if( bITEM[0] == FALSE || bITEM[1] == FALSE || bITEM[2] == FALSE || bITEM[3] == FALSE || bITEM[4] == FALSE )
	{
		MsgFB.emFB = EMNPC_ITEM_TRADE_ITEM_FAIL;
		goto _REQ_FAIL;
	}

	//	제거할 아이템 백업.
	// MAX_NEEDITEM_COUNT 5
	for( i = 0; i < MAX_NEEDITEM_COUNT; i++ )
	{
		if( pNetMsg->dwA_NID[i] == UINT_MAX ) continue;

		pDEL_ITEM = m_cInventory.GetItem ( wPosX[i], wPosY[i] );
		if ( !pDEL_ITEM )									goto _REQ_FAIL;
		sDEL_CUSTOM = pDEL_ITEM->sItemCustom;

		//	Note : 제거할 아이템 삭제.
		m_cInventory.DeleteItem ( wPosX[i], wPosY[i] );

		//	Note : 교환될 아이템 넣어줄 공간있는지 검사.
		bOK = m_cInventory.FindInsrtable ( pITEM->sBasicOp.wInvenSizeX, pITEM->sBasicOp.wInvenSizeY, wInsertX, wInsertY );
		if ( !bOK )
		{
			//	Note : 교환될 아이템 넣어줄 공간이 없을때, 제거될 아이템 다시 반환.
			m_cInventory.InsertItem ( sDEL_CUSTOM, wPosX[i], wPosY[i] );

			MsgFB.emFB = EMNPC_ITEM_TRADE_INSERT_FAIL;
			goto _REQ_FAIL;
		}
	}

	//	Note :아이템의 소유 이전 경로 기록.
	//
	GLITEMLMT::GetInstance().ReqItemRoute ( sDEL_CUSTOM, ID_CHAR, m_dwCharID, ID_CHAR, 0, EMITEM_ROUTE_DELETE, sDEL_CUSTOM.wTurnNum );

	//	Note : 새로운 아이템 생성.
	//
	sITEM_NEW.sNativeID = SNATIVEID(pNetMsg->dwB_NID);
	cTIME = CTime::GetCurrentTime();
	sITEM_NEW.tBORNTIME = cTIME.GetTime();

	sITEM_NEW.wTurnNum = 1;
	sITEM_NEW.cGenType = EMGEN_NPC;
	sITEM_NEW.cChnID = (BYTE)GLGaeaServer::GetInstance().GetServerChannel();
	sITEM_NEW.cFieldID = (BYTE)GLGaeaServer::GetInstance().GetFieldSvrID();
	sITEM_NEW.lnGenNum = GLITEMLMT::GetInstance().RegItemGen ( sITEM_NEW.sNativeID, (EMITEMGEN)sITEM_NEW.cGenType );

	/*item color, Juver, 2018/01/08 */
	SITEM* pitem_data_check = GLItemMan::GetInstance().GetItem( sITEM_NEW.sNativeID );
	if ( pitem_data_check && pitem_data_check->sBasicOp.bItemColor )
	{
		sITEM_NEW.wColor1 = pitem_data_check->sBasicOp.wItemColor1;
		sITEM_NEW.wColor2 = pitem_data_check->sBasicOp.wItemColor2;
	}

	// 아이템 에디트에서 입력한 개조 등급 적용 ( 준혁 : NpcItem, 아직은 때가 아닌듯 )
	//sITEM_NEW.cDAMAGE = pITEM->sBasicOp.wGradeAttack;
	//sITEM_NEW.cDEFENSE = pITEM->sBasicOp.wGradeDefense;

	//	랜덤 옵션 생성.
	if( sITEM_NEW.GENERATE_RANDOM_OPT() )
	{
		GLITEMLMT::GetInstance().ReqRandomItem( sITEM_NEW );
	}

	/* set item option, Juver, 2021/09/01 */
	if ( pitem_data_check )
	{
		sITEM_NEW.wSetItemID = GLSetOptionGen::GetInstance().GenerateSetOptionID( pitem_data_check->sBasicOp.strGenSetOption );
	}

	m_cInventory.InsertItem ( sITEM_NEW, wInsertX, wInsertY );
	SINVENITEM *pINVENITEM = m_cInventory.GetItem ( wInsertX, wInsertY );
	if ( !pINVENITEM ) return E_FAIL;

	//	Note :아이템의 소유 이전 경로 기록.
	//
	GLITEMLMT::GetInstance().ReqItemRoute ( sITEM_NEW, ID_CHAR, 0, ID_CHAR, m_dwCharID, EMITEM_ROUTE_CHAR, sITEM_NEW.wTurnNum );

	//	Note : 아이템 습득시 자동 퀘스트 시작 점검.
	//
	QuestStartFromGetITEM ( sITEM_NEW.sNativeID );



	//	[자신에게] 인밴에 아이탬 제거, 교환된 아이템 넣어줌.
	for( i = 0; i < 5; i++ )
	{
		if( pNetMsg->dwA_NID[i] == UINT_MAX ) 
		{
			continue;
		}
		NetMsgDelete.wPosX = wPosX[i];
		NetMsgDelete.wPosY = wPosY[i];
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgDelete);
	}

	//	인밴에 아이탬 넣어주는 메시지.
	
	NetMsgInsert.Data = *pINVENITEM;
	NetMsgInsert.bAllLine = true;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgInsert);


	//	Note : 결과 전송.
	//
	MsgFB.emFB = EMNPC_ITEM_TRADE_SUCCEED;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);

	return S_OK;

_REQ_FAIL:

	//	Note : 정보 리셋 실패하였음을 알림.
	//
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);

	return S_OK;
}

HRESULT GLChar::MsgReqPhoneNumber( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_PHONE_NUMBER *pNetMsg = (GLMSG::SNETPC_PHONE_NUMBER*) nmg;

	// DB에 저장요청
	CSetChaPhoneNumber* pDBAction = new CSetChaPhoneNumber( m_dwClientID, m_dwCharID, pNetMsg->szPhoneNumber );

	if( GLGaeaServer::GetInstance().GetDBMan() )
	{
		GLGaeaServer::GetInstance().GetDBMan()->AddJob( pDBAction );
	}

	return S_OK;
}

// *****************************************************
// Desc: 폰번호 변경 결과 처리
// *****************************************************
HRESULT GLChar::MsgPhoneNumber( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_PHONE_NUMBER_FROM_DB *pNetMsg = (GLMSG::SNETPC_PHONE_NUMBER_FROM_DB *)nmg;

	// 클라이언트에 처리 결과 전송.
	GLMSG::SNETPC_PHONE_NUMBER_FB MsgFB;

	if ( pNetMsg->emFB == EMSMS_PHONE_NUMBER_FROM_DB_FAIL )
	{
		MsgFB.emFB = EMSMS_PHONE_NUMBER_FROM_DB_FAIL;
		StringCchCopy ( MsgFB.szPhoneNumber, SMS_RECEIVER, pNetMsg->szPhoneNumber );
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return S_FALSE;
	}

	StringCchCopy ( MsgFB.szPhoneNumber, SMS_RECEIVER, pNetMsg->szPhoneNumber );
	MsgFB.emFB = EMSMS_PHONE_NUMBER_FB_OK;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);

	// 폰번호 변경을 친구맴버들에게 알림
	GLMSG::SNETPC_PHONE_NUMBER_AGTBRD NetMsgAgt;
	NetMsgAgt.dwID = m_dwGaeaID;
	StringCchCopy ( NetMsgAgt.szName, CHAR_SZNAME, m_szName );
	StringCchCopy ( NetMsgAgt.szNewPhoneNumber, SMS_RECEIVER, pNetMsg->szPhoneNumber );
	GLGaeaServer::GetInstance().SENDTOAGENT ( m_dwClientID, &NetMsgAgt );

	GLGaeaServer::GetInstance().ChangeNameMap( this, pNetMsg->szPhoneNumber );

	return S_OK;
}

HRESULT	GLChar::MsgPetReviveInfo ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPET_REQ_PETREVIVEINFO* pNetMsg = ( GLMSG::SNETPET_REQ_PETREVIVEINFO* ) nmg;
	CGetRestorePetList *pDbAction = new CGetRestorePetList ( m_dwCharID, m_dwClientID );
	GLDBMan* pDBMan = GLGaeaServer::GetInstance().GetDBMan ();
	if ( pDBMan ) pDBMan->AddJob ( pDbAction );

	return S_OK;
}

HRESULT GLChar::ActiveVehicle ( bool bActive, bool bMoveMap )
{
    // 활성화
	if ( bActive )
	{
		GLMSG::SNETPC_ACTIVE_VEHICLE_FB NetMsgFB;

		if ( m_bVehicle ) 
		{
//			CDebugSet::ToLogFile ( "Current Active : %d, bActive : %d",m_bVehicle, bActive );
			NetMsgFB.bActive = bActive;
			NetMsgFB.emFB = EMVEHICLE_SET_FB_RESET;
			GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );
			return false;
		}

		m_bVehicle = TRUE;
		
		/*vehicle system, Juver, 2017/08/07 */
		int emType = m_sVehicle.m_emTYPE ;	
		if ( emType == VEHICLE_TYPE_BOARD )
		{
			m_emANISUBTYPE = (EMANI_SUBTYPE) ( AN_SUB_HOVERBOARD );
		}else{
			m_emANISUBTYPE = (EMANI_SUBTYPE) ( AN_SUB_NONE );
		}

		SetSTATE(EM_ACT_PEACEMODE);

		/*vehicle booster system, Juver, 2017/08/11 */
		VehicleBoosterStateReset();

		if ( m_sVehicle.m_bBooster )
			VehicleBoosterStateCharge( true );

		// 버프스킬 제거
		for ( int i = 0; i < SKILLFACT_SIZE; ++i )
		{
			if ( m_sSKILLFACT[i].sNATIVEID == NATIVEID_NULL() ) continue;
			
			PGLSKILL pSkill = GLSkillMan::GetInstance().GetData( m_sSKILLFACT[i].sNATIVEID );

			if ( pSkill && pSkill->m_sBASIC.emIMPACT_SIDE != SIDE_ENEMY )
			{
				DISABLESKEFF( i );
			}	
		}

		// 퀘션버프 종료 
		m_sQITEMFACT.RESET();

		// 탈것 탈때 소환수 제거
		//GLGaeaServer::GetInstance().DropOutSummon ( m_dwSummonGUID,true );

		/*skill summon, Juver, 2017/10/09 */
		for ( int i=0; i<SKILL_SUMMON_MAX_CLIENT_NUM; ++i )
			GLGaeaServer::GetInstance().DropOutSummon ( m_dwSummonGUID_FLD[i] );

		GLCHARLOGIC_SERVER::INIT_DATA ( FALSE, FALSE );
		ReSelectAnimation();

		NetMsgFB.bActive = true;
		NetMsgFB.emFB = EMVEHICLE_SET_FB_OK;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );
		
		// 주변에 알림
		GLMSG::SNETPC_ACTIVE_VEHICLE_BRD NetMsgBRD;

		NetMsgBRD.bActive = true;
		NetMsgBRD.dwGaeaID = m_dwGaeaID;

		SendMsgViewAround ( reinterpret_cast<NET_MSG_GENERIC*>(&NetMsgBRD) );

		
	}
	// 비활성화
	else 
	{
		GLMSG::SNETPC_ACTIVE_VEHICLE_FB NetMsgFB;

		if ( !m_bVehicle ) 
		{
//			CDebugSet::ToLogFile ( "Current Active : %d, bActive : %d",m_bVehicle, bActive );
			NetMsgFB.bActive = bActive;
			NetMsgFB.emFB = EMVEHICLE_SET_FB_RESET;
			GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );
			return false;
		}

		m_bVehicle = FALSE;		
		EMSLOT emRHand = GetCurRHand();
		EMSLOT emLHand = GetCurLHand();

		/*skill transform, Juver, 2018/09/09 */
		m_emANISUBTYPE = CHECK_ANISUB ( m_pITEMS[emRHand], m_pITEMS[emLHand], m_skill_transform_data.is_skin_change_valid() );

		/*vehicle booster system, Juver, 2017/08/11 */
		VehicleBoosterStateReset();

        // 버프스킬 제거
		for ( int i = 0; i < SKILLFACT_SIZE; ++i )
		{
			if ( m_sSKILLFACT[i].sNATIVEID == NATIVEID_NULL() ) continue;
			
			PGLSKILL pSkill = GLSkillMan::GetInstance().GetData( m_sSKILLFACT[i].sNATIVEID );

			if ( pSkill && pSkill->m_sBASIC.emIMPACT_SIDE != SIDE_ENEMY )
			{
				DISABLESKEFF( i );
			}	
		}

		// 퀘션버프 종료 
		m_sQITEMFACT.RESET();
		
		GLCHARLOGIC_SERVER::INIT_DATA ( FALSE, FALSE );
		ReSelectAnimation();

		NetMsgFB.bActive = false;
		NetMsgFB.emFB = EMVEHICLE_SET_FB_OK;
		NetMsgFB.bLeaveFieldServer = bMoveMap;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );
		
		// 주변에 알림
		GLMSG::SNETPC_ACTIVE_VEHICLE_BRD NetMsgBRD;

		NetMsgBRD.bActive = false;
		NetMsgBRD.dwGaeaID = m_dwGaeaID;

		SendMsgViewAround ( reinterpret_cast<NET_MSG_GENERIC*>(&NetMsgBRD) );

	}

	return S_OK;
}

HRESULT GLChar::MsgVehicleSlotExHold( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNET_VEHICLE_REQ_SLOT_EX_HOLD* pNetMsg = ( GLMSG::SNET_VEHICLE_REQ_SLOT_EX_HOLD* )nmg;
	GLMSG::SNET_VEHICLE_REQ_SLOT_EX_HOLD_FB NetMsgFB;

	/* vehicle no accessory, Juver, 2018/02/14 */
	SITEM* pitem_vehicle = GLItemMan::GetInstance().GetItem( m_sVehicle.m_sVehicleID );
	if ( pitem_vehicle && pitem_vehicle->sVehicle.bNoAcc )	return E_FAIL;

	//	Note : 공격중이나 스킬 시전 중에 슬롯 변경을 수행 할 수 없다고 봄.

	SITEMCUSTOM sHoldItemCustom = GET_HOLD_ITEM ();
	SITEMCUSTOM	sSlotItemCustom = m_sVehicle.GetSlotitembySuittype ( pNetMsg->emSuit );

	SITEM* pHoldItem = GLItemMan::GetInstance().GetItem ( sHoldItemCustom.sNativeID );
	SITEM* pSlotItem = GLItemMan::GetInstance().GetItem ( sSlotItemCustom.sNativeID );

	if ( !pHoldItem || !pSlotItem ) 
	{
		// 일반오류
		NetMsgFB.emFB = EMVEHICLE_REQ_SLOT_EX_HOLD_FB_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	if ( pHoldItem->sBasicOp.emItemType != ITEM_SUIT )						return E_FAIL;

	if ( pHoldItem->sSuitOp.emSuit < SUIT_VEHICLE_SKIN && pHoldItem->sSuitOp.emSuit > SUIT_VEHICLE_PARTS_C )
	{
		// 탈것용 아이템이 아닐때
		NetMsgFB.emFB = EMVEHICLE_REQ_SLOT_EX_HOLD_FB_INVALIDITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	// 서로 다른 타입일때
	if ( pHoldItem->sSuitOp.emSuit != pSlotItem->sSuitOp.emSuit )
	{
		NetMsgFB.emFB = EMVEHICLE_REQ_SLOT_EX_HOLD_FB_NOMATCH;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL; 
	}

	if ( !m_sVehicle.CheckSlotItem( pHoldItem->sBasicOp.sNativeID, pNetMsg->emSuit ) ) return E_FAIL;

	// 손에든 아이템을 탈것에 장착시키고
	m_sVehicle.SetSlotItem ( pNetMsg->emSuit, sHoldItemCustom );
	m_fVehicleSpeedRate = m_sVehicle.GetSpeedRate();
	m_fVehicleSpeedVol = m_sVehicle.GetSpeedVol();
	INIT_DATA( FALSE, FALSE );

	// 장착됐던 아이템을 손에 든다
	HOLD_ITEM ( sSlotItemCustom );

	// 자신에게 알림
	NetMsgFB.emFB		 = EMVEHICLE_REQ_SLOT_EX_HOLD_FB_OK;
	NetMsgFB.emSuit		 = pNetMsg->emSuit;
	NetMsgFB.sItemCustom = m_sVehicle.m_PutOnItems[pNetMsg->emSuit];
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);


	// 다른 클라이언트 화면에 아이템이 바뀐 보드가 출력되어야 한다
	GLMSG::SNET_VEHICLE_REQ_SLOT_EX_HOLD_BRD NetMsgBRD;
	NetMsgBRD.dwGaeaID	  = m_dwGaeaID;
	NetMsgBRD.emSuit	  = pNetMsg->emSuit;
	NetMsgBRD.sItemCustom = m_sVehicle.GetSlotitembySuittype ( pNetMsg->emSuit );
	SendMsgViewAround ( ( NET_MSG_GENERIC* )&NetMsgBRD );

	// Require DB갱신
	
	return S_OK;
}

HRESULT GLChar::MsgVehicleHoldToSlot( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNET_VEHICLE_REQ_HOLD_TO_SLOT* pNetMsg = ( GLMSG::SNET_VEHICLE_REQ_HOLD_TO_SLOT* )nmg;
	GLMSG::SNET_VEHICLE_REQ_HOLD_TO_SLOT_FB NetMsgFB;

	/* vehicle no accessory, Juver, 2018/02/14 */
	SITEM* pitem_vehicle = GLItemMan::GetInstance().GetItem( m_sVehicle.m_sVehicleID );
	if ( pitem_vehicle && pitem_vehicle->sVehicle.bNoAcc )	return E_FAIL;

	SITEMCUSTOM sHoldItemCustom = GET_HOLD_ITEM ();

	SITEM* pHoldItem = GLItemMan::GetInstance().GetItem ( sHoldItemCustom.sNativeID );

	if ( !pHoldItem ) 
	{
		// 일반오류
		NetMsgFB.emFB = EMVEHICLE_REQ_SLOT_EX_HOLD_FB_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	if ( pHoldItem->sBasicOp.emItemType != ITEM_SUIT )						return E_FAIL;

	if ( pHoldItem->sSuitOp.emSuit < SUIT_VEHICLE_SKIN && pHoldItem->sSuitOp.emSuit > SUIT_VEHICLE_PARTS_C )
	{
		// 탈것용 아이템이 아닐때
		NetMsgFB.emFB = EMVEHICLE_REQ_SLOT_EX_HOLD_FB_INVALIDITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	// 서로 다른 타입일때
	if ( pHoldItem->sSuitOp.emSuit != pNetMsg->emSuit )
	{
		NetMsgFB.emFB = EMVEHICLE_REQ_SLOT_EX_HOLD_FB_NOMATCH;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL; 
	}

	if ( !m_sVehicle.CheckSlotItem( pHoldItem->sBasicOp.sNativeID, pNetMsg->emSuit ) ) return E_FAIL;

	// 손에든 아이템을 팻에게 장착시키고
	m_sVehicle.SetSlotItem ( pNetMsg->emSuit, sHoldItemCustom );
	m_fVehicleSpeedRate = m_sVehicle.GetSpeedRate();
	m_fVehicleSpeedVol = m_sVehicle.GetSpeedVol();
	INIT_DATA( FALSE, FALSE );

	// 손에든 아이템을 제거하고
	RELEASE_HOLD_ITEM ();

	// 자신에게 알림
	NetMsgFB.emFB		 = EMVEHICLE_REQ_SLOT_EX_HOLD_FB_OK;
	NetMsgFB.emSuit		 = pNetMsg->emSuit;
	NetMsgFB.sItemCustom = m_sVehicle.GetSlotitembySuittype ( pNetMsg->emSuit );
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);

	// 다른 클라이언트 화면에 아이템이 바뀐 팻이 출력되어야 한다
	GLMSG::SNET_VEHICLE_REQ_SLOT_EX_HOLD_BRD NetMsgBRD;
	NetMsgBRD.dwGaeaID	  = m_dwGaeaID;
	NetMsgBRD.emSuit	  = pNetMsg->emSuit;
	NetMsgBRD.sItemCustom = m_sVehicle.GetSlotitembySuittype ( pNetMsg->emSuit );
	SendMsgViewAround ( ( NET_MSG_GENERIC* )&NetMsgBRD );

	// Require DB갱신
	
	return S_OK;
}

HRESULT GLChar::MsgVehicleSlotToHold( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNET_VEHICLE_REQ_SLOT_TO_HOLD* pNetMsg = ( GLMSG::SNET_VEHICLE_REQ_SLOT_TO_HOLD* )nmg;
	GLMSG::SNET_VEHICLE_REQ_SLOT_TO_HOLD_FB NetMsgFB;

	/* vehicle no accessory, Juver, 2018/02/14 */
	SITEM* pitem_vehicle = GLItemMan::GetInstance().GetItem( m_sVehicle.m_sVehicleID );
	if ( pitem_vehicle && pitem_vehicle->sVehicle.bNoAcc )	return E_FAIL;

	SITEMCUSTOM	sSlotItemCustom = m_sVehicle.GetSlotitembySuittype ( pNetMsg->emSuit );
	SITEM* pSlotItem = GLItemMan::GetInstance().GetItem ( sSlotItemCustom.sNativeID );

	if ( !pSlotItem ) 
	{
		// 일반오류
		NetMsgFB.emFB = EMVEHICLE_REQ_SLOT_EX_HOLD_FB_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	// 장착된 아이템을 손에 든다
	HOLD_ITEM ( sSlotItemCustom );

	// 장착된 아이템을 제거한다.
	m_sVehicle.ReSetSlotItem ( pNetMsg->emSuit );
	m_fVehicleSpeedRate = m_sVehicle.GetSpeedRate();
	m_fVehicleSpeedVol = m_sVehicle.GetSpeedVol();
	INIT_DATA( FALSE, FALSE );

	// 자신에게 알림
	NetMsgFB.emFB		 = EMVEHICLE_REQ_SLOT_EX_HOLD_FB_OK;
	NetMsgFB.emSuit		 = pNetMsg->emSuit;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);

	// 다른 클라이언트 화면에 아이템이 바뀐 팻이 출력되어야 한다
	GLMSG::SNET_VEHICLE_REQ_SLOT_EX_HOLD_BRD NetMsgBRD;
	NetMsgBRD.dwGaeaID	  = m_dwGaeaID;
	NetMsgBRD.emSuit	  = pNetMsg->emSuit;
	NetMsgBRD.sItemCustom = SITEMCUSTOM ( NATIVEID_NULL() );
	SendMsgViewAround ( ( NET_MSG_GENERIC* )&NetMsgBRD );

	// Require DB갱신
	
	return S_OK;
}


HRESULT GLChar::MsgVehicleRemoveSlot( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNET_VEHICLE_REQ_REMOVE_SLOTITEM* pNetMsg = ( GLMSG::SNET_VEHICLE_REQ_REMOVE_SLOTITEM* )nmg;
	
	/* vehicle no accessory, Juver, 2018/02/14 */
	SITEM* pitem_vehicle = GLItemMan::GetInstance().GetItem( m_sVehicle.m_sVehicleID );
	if ( pitem_vehicle && pitem_vehicle->sVehicle.bNoAcc )	return E_FAIL;

	WORD wPosX(0), wPosY(0);
	SITEMCUSTOM	sSlotItemCustom = m_sVehicle.GetSlotitembySuittype ( pNetMsg->emSuit );

	SITEM* pSlotItem = GLItemMan::GetInstance().GetItem ( sSlotItemCustom.sNativeID );
	if ( !pSlotItem ) 
	{
		// 일반 오류
		return E_FAIL;
	}

	BOOL bOk = m_cInventory.FindInsrtable ( pSlotItem->sBasicOp.wInvenSizeX, pSlotItem->sBasicOp.wInvenSizeY, wPosX, wPosY );
	if ( !bOk )
	{
		//	인밴이 가득찻음.
		return E_FAIL;
	}

	// 인벤에 넣기
	m_cInventory.InsertItem ( sSlotItemCustom, wPosX, wPosY );

	// 슬롯아이템 제거
	m_sVehicle.ReSetSlotItem ( pNetMsg->emSuit );
	m_fVehicleSpeedRate = m_sVehicle.GetSpeedRate();
	m_fVehicleSpeedVol = m_sVehicle.GetSpeedVol();
	INIT_DATA( FALSE, FALSE );

	GLMSG::SNET_VEHICLE_REQ_REMOVE_SLOTITEM_FB NetMsgFB;
	NetMsgFB.emSuit = pNetMsg->emSuit;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);

	// 슬롯아이템 제거를 알림
	GLMSG::SNET_VEHICLE_REQ_REMOVE_SLOTITEM_BRD NetMsgBRD;
	NetMsgBRD.dwGaeaID = m_dwGaeaID;
	NetMsgBRD.emSuit = pNetMsg->emSuit;
	SendMsgViewAround ( ( NET_MSG_GENERIC* )&NetMsgBRD );

	return S_OK;
}

HRESULT GLChar::MsgVehicleGiveBattery( NET_MSG_GENERIC* nmg )
{

	GLMSG::SNET_VEHICLE_REQ_GIVE_BATTERY* pNetMsg = ( GLMSG::SNET_VEHICLE_REQ_GIVE_BATTERY* ) nmg;
	
	GLMSG::SNET_VEHICLE_REQ_GIVE_BATTERY_FB NetMsgFB;
	SNATIVEID sNativeID;

	SINVENITEM* pInvenItem = m_cInventory.FindPosItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	if ( !pInvenItem ) 
	{
		NetMsgFB.emFB = EMVEHICLE_REQ_GIVE_BATTERY_FB_INVALIDITEM;
		return E_FAIL;
	}

	SITEM* pItem = GLItemMan::GetInstance().GetItem ( pInvenItem->sItemCustom.sNativeID );
	if ( !pItem ) 
	{
		NetMsgFB.emFB = EMVEHICLE_REQ_GIVE_BATTERY_FB_INVALIDITEM;
		return E_FAIL;
	}

	// 탈것 여부 체크
	if ( pItem->sBasicOp.emItemType != ITEM_VEHICLE )	
	{
		NetMsgFB.emFB = EMVEHICLE_REQ_GIVE_BATTERY_FB_INVALIDITEM;
		return E_FAIL;
	}

	SITEM* pHold = GET_SLOT_ITEMDATA ( SLOT_HOLD );
	if ( !pHold ) 
	{
		NetMsgFB.emFB = EMVEHICLE_REQ_GIVE_BATTERY_FB_INVALIDBATTERY;
		return E_FAIL;
	}

	// 배터리 여부 체크
	if ( pHold->sBasicOp.emItemType != ITEM_VEHICLE_OIL )	
	{
		NetMsgFB.emFB = EMVEHICLE_REQ_GIVE_BATTERY_FB_INVALIDBATTERY;
		return E_FAIL;
	}

	// 아이템 정보가 서로 틀리면 실행하지 않는다.
	SITEM* pPutOnItem = GLItemMan::GetInstance().GetItem ( m_PutOnItems[SLOT_HOLD].sNativeID );
	if( pHold != pPutOnItem )
	{
		NetMsgFB.emFB = EMVEHICLE_REQ_GIVE_BATTERY_FB_INVALIDBATTERY;
		return E_FAIL;
	}

	sNativeID = pHold->sBasicOp.sNativeID;

	switch ( pHold->sDrugOp.emDrug )
	{
	case ITEM_DRUG_HP:
		{
			if ( pInvenItem->sItemCustom.dwVehicleID == 0 ) return E_FAIL;

			CGetVehicleBattery* pDbAction = new CGetVehicleBattery ( m_dwClientID,
														m_dwCharID,
														pInvenItem->sItemCustom.dwVehicleID,
														pInvenItem->sItemCustom.sNativeID,
														pHold->sDrugOp.wCureVolume, 
														pHold->sDrugOp.bRatio,
														sNativeID,
														pHold->sVehicle.emVehicleType );													   ;

			GLDBMan* pDBMan = GLGaeaServer::GetInstance().GetDBMan ();
			if ( pDBMan ) pDBMan->AddJob ( pDbAction );
		}
		break;

	default:
		break;
	}

	return S_OK;

}

HRESULT	GLChar::MsgGetVehicleFullFromDB ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNET_VEHICLE_REQ_GET_BATTERY_FROMDB_FB* pIntMsg = ( GLMSG::SNET_VEHICLE_REQ_GET_BATTERY_FROMDB_FB* ) nmg;
	switch ( pIntMsg->emFB )
	{
	case EMVEHICLE_REQ_GET_BATTERY_FROMDB_FAIL:
		{
			GLMSG::SNET_VEHICLE_REQ_GIVE_BATTERY_FB NetMsgFB;
			NetMsgFB.emFB = EMVEHICLE_REQ_GET_BATTERY_FROMDB_FAIL;
			GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );
		}
		break;

	case EMVEHICLE_REQ_GET_BATTERY_FROMDB_OK:
		{
			// 펫 포만감 이전 로그
			GLITEMLMT::GetInstance().ReqVehicleAction( pIntMsg->dwVehicleID, 
													pIntMsg->sBatteryID,
													EMVEHICLE_ACTION_BATTERY_BEFORE, 
													pIntMsg->nFull );

			int nFull = pIntMsg->nFull;
			int nMaxFull = GLCONST_VEHICLE::pGLVEHICLE[pIntMsg->emType]->m_nFull;
			if ( nFull >= nMaxFull ) break;

			if ( pIntMsg->bRatio )
			{
				nFull += ( nMaxFull*pIntMsg->wCureVolume )/100;
				if ( nFull > nMaxFull ) nFull = nMaxFull;
			}
			else
			{
				nFull += pIntMsg->wCureVolume;
				if ( nFull > nMaxFull ) nFull = nMaxFull;
			}

			CSetVehicleBattery* pDbAction = new CSetVehicleBattery( m_dwClientID, m_dwCharID, pIntMsg->dwVehicleID, nFull );
			GLDBMan* pDbMan = GLGaeaServer::GetInstance().GetDBMan ();
			if ( pDbMan ) pDbMan->AddJob ( pDbAction );
			DoDrugSlotItem ( SLOT_HOLD );

			// 펫 포만감 이전 로그
			GLITEMLMT::GetInstance().ReqVehicleAction(	pIntMsg->dwVehicleID,
													pIntMsg->sBatteryID,
													EMVEHICLE_ACTION_BATTERY_AFTER,
													nFull );

			// 현재 로직에 가진 탈것과 동일한거라면 로직을 수정해준다.
			// 정보가 비활성화 되어있지만 나중에 바로 사용하기 위해 갱신
			if ( m_sVehicle.m_dwGUID == pIntMsg->dwVehicleID )	
				m_sVehicle.IncreaseFull ( pIntMsg->wCureVolume, pIntMsg->bRatio );


			GLMSG::SNET_VEHICLE_REQ_GIVE_BATTERY_FB NetMsgFB;
			NetMsgFB.emFB	   = EMVEHICLE_REQ_GIVE_BATTERY_FB_OK;
			NetMsgFB.dwVehicleID = pIntMsg->dwVehicleID;
			NetMsgFB.sItemID	= pIntMsg->sItemID;
			NetMsgFB.sBatteryID = pIntMsg->sBatteryID;
			NetMsgFB.nFull	   = nFull;
			GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );
		}
	}

	return S_OK;
}

/*vehicle booster system, Juver, 2017/08/10 */
HRESULT GLChar::MsgVehicleEnableBooster( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNET_VEHICLE_REQ_ENABLE_BOOSTER* pNetMsg = ( GLMSG::SNET_VEHICLE_REQ_ENABLE_BOOSTER* ) nmg;

	GLMSG::SNET_VEHICLE_REQ_ENABLE_BOOSTER_FB NetMsgFB;
	SNATIVEID sNativeID;

	SINVENITEM* pInvenItem = m_cInventory.FindPosItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	if ( !pInvenItem ) 
	{
		NetMsgFB.emFB = EMVEHICLE_REQ_ENABLE_BOOSTER_FB_INVALID_ITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	SITEM* pItem = GLItemMan::GetInstance().GetItem ( pInvenItem->sItemCustom.sNativeID );
	if ( !pItem ) 
	{
		NetMsgFB.emFB = EMVEHICLE_REQ_ENABLE_BOOSTER_FB_INVALID_ITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	if ( pItem->sBasicOp.emItemType != ITEM_VEHICLE )	
	{
		NetMsgFB.emFB = EMVEHICLE_REQ_ENABLE_BOOSTER_FB_INVALID_ITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	SITEM* pHold = GET_SLOT_ITEMDATA ( SLOT_HOLD );
	if ( !pHold ) 
	{
		NetMsgFB.emFB = EMVEHICLE_REQ_ENABLE_BOOSTER_FB_INVALID_CARD;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	if ( pHold->sBasicOp.emItemType != ITEM_CARD_BIKEBOOST )	
	{
		NetMsgFB.emFB = EMVEHICLE_REQ_ENABLE_BOOSTER_FB_INVALID_CARD;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	SITEM* pPutOnItem = GLItemMan::GetInstance().GetItem ( m_PutOnItems[SLOT_HOLD].sNativeID );
	if( pHold != pPutOnItem )
	{
		NetMsgFB.emFB = EMVEHICLE_REQ_ENABLE_BOOSTER_FB_INVALID_CARD;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	if ( pHold->sVehicle.emVehicleType != pItem->sVehicle.emVehicleType )	
	{
		NetMsgFB.emFB = EMVEHICLE_REQ_ENABLE_BOOSTER_FB_INVALID_TYPE;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	if ( pHold->sVehicle.emVehicleSubType != pItem->sVehicle.emVehicleSubType )	
	{
		NetMsgFB.emFB = EMVEHICLE_REQ_ENABLE_BOOSTER_FB_INVALID_TYPE;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	DWORD dwVehicleID = pInvenItem->sItemCustom.dwVehicleID;
	if (  dwVehicleID == 0 )
	{
		NetMsgFB.emFB = EMVEHICLE_REQ_ENABLE_BOOSTER_FB_INVALID_ITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	if ( m_sVehicle.m_dwGUID == dwVehicleID && m_sVehicle.IsBooster() )	
	{
		NetMsgFB.emFB = EMVEHICLE_REQ_ENABLE_BOOSTER_FB_ALREADY_ENABLED;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	CSetVehicleBooster* pDbAction = new CSetVehicleBooster( m_dwClientID, m_dwCharID, dwVehicleID, TRUE );
	GLDBMan* pDbMan = GLGaeaServer::GetInstance().GetDBMan ();
	if ( pDbMan ) pDbMan->AddJob ( pDbAction );

	DoDrugSlotItem ( SLOT_HOLD );

	if ( m_sVehicle.m_dwGUID == dwVehicleID )	
	{
		m_sVehicle.SetBooster( TRUE );
	}

	GLITEMLMT::GetInstance().ReqVehicleAction( dwVehicleID, pHold->sBasicOp.sNativeID, EMVEHICLE_ACTION_BOOSTER_ENABLE, m_sVehicle.m_bBooster );


	NetMsgFB.emFB = EMVEHICLE_REQ_ENABLE_BOOSTER_FB_OK;
	NetMsgFB.dwVehicleID = dwVehicleID;
	NetMsgFB.sCardID = pHold->sBasicOp.sNativeID;
	NetMsgFB.sItemID = pItem->sBasicOp.sNativeID;
	GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );

	return S_OK;

}

HRESULT GLChar::MsgReqVietnamGainType ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_VIETNAM_TIME_REQ_FB NetMsgFB;
	NetMsgFB.gameTime  = m_sVietnamSystem.gameTime;
	NetMsgFB.loginTime = m_sVietnamSystem.loginTime;
	GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );

	GLMSG::SNETPC_VIETNAM_GAINTYPE NetMsg;
	NetMsg.dwGainType = (BYTE)m_dwVietnamGainType;
	GLGaeaServer::GetInstance().SENDTOCLIENT( m_dwClientID, &NetMsg );
	return S_OK;
}
//
//HRESULT GLChar::MsgItemShopOpen( NET_MSG_GENERIC* nmg ) // ItemShopOpen
//{
//#if defined ( JP_PARAM ) || defined ( _RELEASED)	// JAPAN Item Shop
//	
//	GLMSG::SNETPC_OPEN_ITEMSHOP* NetMsg = ( GLMSG::SNETPC_OPEN_ITEMSHOP* ) nmg;
//
//	if ( m_bItemShopOpen == NetMsg->bOpen ) return E_FAIL;
//
//	m_bItemShopOpen = NetMsg->bOpen;
//
//	GLMSG::SNETPC_OPEN_ITEMSHOP_BRD NetMsgBrd;
//	NetMsgBrd.bOpen = m_bItemShopOpen;
//	NetMsgBrd.dwGaeaID = m_dwGaeaID;
//	SendMsgViewAround ( reinterpret_cast<NET_MSG_GENERIC*>(&NetMsgBrd) );
//
//#endif
//	
//	return S_OK;
//}

HRESULT GLChar::MsgAttendReward ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_ATTEND_REWARD_FLD* NetMsg = ( GLMSG::SNETPC_REQ_ATTEND_REWARD_FLD* ) nmg;

	GLMSG::SNETPC_REQ_ATTEND_REWARD_CLT	NetMsgFb;

	if ( NetMsg->idAttendReward == NATIVEID_NULL() )
	{
		NetMsgFb.idAttendReward = NetMsg->idAttendReward;
		GLGaeaServer::GetInstance().SENDTOCLIENT( m_dwClientID, &NetMsgFb );
		return S_OK;
	}

	NetMsgFb.idAttendReward = NetMsg->idAttendReward;
	GLGaeaServer::GetInstance().SENDTOCLIENT( m_dwClientID, &NetMsgFb );	

	CString strPurKey;
	CString strUserID = m_szUID;
	CTime cCurTime ( CTime::GetCurrentTime() );
	strPurKey.Format( "%04d%02d%02d%s", cCurTime.GetYear(), cCurTime.GetMonth(), cCurTime.GetDay(), strUserID.GetString() );

	CInsertAttendItem* pDbAction = new CInsertAttendItem( strPurKey, strUserID, NetMsg->idAttendReward.wMainID, NetMsg->idAttendReward.wSubID );
	GLDBMan* pDbMan = GLGaeaServer::GetInstance().GetDBMan ();
	if ( pDbMan ) pDbMan->AddJob ( pDbAction );

	return S_OK;
}

HRESULT	GLChar::MsgGathering( NET_MSG_GENERIC* nmg )
{
	if ( !m_pLandMan )	return E_FAIL;

	GLMSG::SNETPC_REQ_GATHERING *pNetMsg = reinterpret_cast<GLMSG::SNETPC_REQ_GATHERING*> ( nmg );

	

	PGLMATERIAL pMaterial = m_pLandMan->GetMaterial ( pNetMsg->dwTargetID );

	if ( !pMaterial )
	{
		//	아이탬이 사라졌습니다.
		GLMSG::SNETPC_REQ_GATHERING_FB NetMsg;
		NetMsg.emFB = EMREQ_GATHER_FB_NOCROW;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsg );
		return E_FAIL;
	}

	if ( pMaterial->GetCrow() != CROW_MATERIAL )
	{
		//	아이탬이 사라졌습니다.
		GLMSG::SNETPC_REQ_GATHERING_FB NetMsg;
		NetMsg.emFB = EMREQ_GATHER_FB_NOTTYPE;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsg );
		return E_FAIL;
	}

	if ( !pMaterial->IsValidBody()  )
	{
		//	아이탬이 사라졌습니다.
		GLMSG::SNETPC_REQ_GATHERING_FB NetMsg;
		NetMsg.emFB = EMREQ_GATHER_FB_NOCROW;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsg );
		return E_FAIL;
	}

	// 사망확인
	if ( !IsValidBody() )	return E_FAIL;
	if ( IsACTION( GLAT_GATHERING ) )
	{
		GLMSG::SNETPC_REQ_GATHERING_FB NetMsg;
		NetMsg.emFB = EMREQ_GATHER_FB_GATHERING;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsg );
		return E_FAIL;
	}

	//	거리 체크
	D3DXVECTOR3 vPos;
	vPos = m_vPos;

	const D3DXVECTOR3 &vTarPos = pMaterial->GetPosition();

	D3DXVECTOR3 vDistance = vPos - vTarPos;
	float fDistance = D3DXVec3Length ( &vDistance );

	WORD wTarBodyRadius = 4;
	WORD wGatherRange = wTarBodyRadius + GETBODYRADIUS() + 2;
	WORD wGatherAbleDis = wGatherRange + 15;

	if ( fDistance>wGatherAbleDis )
	{
		//	거리가 멉니다.
		GLMSG::SNETPC_REQ_GATHERING_FB NetMsg;
		NetMsg.emFB = EMREQ_GATHER_FB_DISTANCE;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsg );

		return E_FAIL;
	}


	// 이미 다른사람이 사용중이라면???

	if ( pMaterial->m_dwGatherCharID != GAEAID_NULL )
	{
		//	거리가 멉니다.
		GLMSG::SNETPC_REQ_GATHERING_FB NetMsg;
		NetMsg.emFB = EMREQ_GATHER_FB_USE;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsg );
		return E_FAIL;
	}

	int nTime = RandomNumber( pMaterial->m_pCrowData->m_sBasic.m_wGatherTimeLow, pMaterial->m_pCrowData->m_sBasic.m_wGatherTimeHigh );
	// crow에 셋팅
	pMaterial->m_dwGatherCharID = m_dwGaeaID;
	pMaterial->m_fGatherTime = (float)nTime;

	// random 타입 구현후에 시간 체크

	//	User에 셋팅
	TurnAction ( GLAT_GATHERING );

	m_dwANISUBSELECT = pMaterial->m_pCrowData->m_sBasic.m_wGatherAnimation;

	//	거리가 멉니다.
	GLMSG::SNETPC_REQ_GATHERING_FB NetMsg;
	NetMsg.emFB = EMREQ_GATHER_FB_OK;
	NetMsg.dwTime = nTime; // pCrow->dwTime;
	NetMsg.dwAniSel = m_dwANISUBSELECT;
	NetMsg.dwGaeaID = pMaterial->m_dwGlobID;
	GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsg );

	GLMSG::SNETPC_REQ_GATHERING_BRD NetMsgBrd;
	NetMsgBrd.dwGaeaID = m_dwGaeaID;
	NetMsgBrd.dwAniSel = m_dwANISUBSELECT;
	SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgBrd );

	return S_OK;
}

/*woe Arc Development 08-06-2024*/
HRESULT GLChar::WoeCaptureField(NET_MSG_GENERIC* nmg)
{
	return S_OK;
}
HRESULT GLChar::MsgProcess ( NET_MSG_GENERIC* nmg )
{
    if(!nmg)return E_INVALIDARG;
    switch ( nmg->nType )
    {
    case NET_MSG_GCTRL_FAKEAI_COMMAND:
    {
        if(nmg->dwSize!=sizeof(GLMSG::SNETPC_FAKEAI_COMMAND))return E_INVALIDARG;
        const auto* req=reinterpret_cast<const GLMSG::SNETPC_FAKEAI_COMMAND*>(nmg);
        if(req->version!=GLSERVERBOT_WIRE_VERSION||!memchr(req->command,0,sizeof(req->command)))return E_INVALIDARG;
        GLMSG::SNETPC_FAKEAI_FB fb;std::string reply;
        fb.result=GLServerBots::GetInstance().ExecuteAdminCommand(this,req->command,reply)?0:1;
        StringCchCopyA(fb.message,GLSERVERBOT_REPLY_BYTES,reply.c_str());
        m_pGLGaeaServer->SENDTOCLIENT(m_dwClientID,&fb);return S_OK;
    }
    case NET_MSG_GCTRL_OFFLINE_MODE_REQ:
    {
        if(nmg->dwSize!=sizeof(GLMSG::SNETPC_OFFLINE_MODE_REQ))return E_INVALIDARG;
        const auto* req=reinterpret_cast<const GLMSG::SNETPC_OFFLINE_MODE_REQ*>(nmg);
        if(req->version!=GLOFFLINE_WIRE_VERSION||!req->request||req->mode>GLOFFLINE_HUNT)return E_INVALIDARG;
        GLMSG::SNETPC_OFFLINE_MODE_FB fb;fb.mode=req->mode;fb.request=req->request;std::string reply;
        bool ok=false;
        if(req->mode==GLOFFLINE_DISABLED){ok=GLServerBots::GetInstance().CancelOffline(this,req->request);reply="Offline mode disabled.";}
        else {ok=GLServerBots::GetInstance().ArmOffline(this,req->mode==GLOFFLINE_HUNT,req->request,reply);if(ok)reply="Offline mode ready. You may close the game. Log in again to stop.";}
        // Wait for the Agent to reserve the transport before telling the client it may exit.
        if(ok&&req->mode!=GLOFFLINE_DISABLED)return S_OK;
        fb.result=ok?0:1;StringCchCopyA(fb.message,GLSERVERBOT_REPLY_BYTES,reply.c_str());
        m_pGLGaeaServer->SENDTOCLIENT(m_dwClientID,&fb);return S_OK;
    }
	/*woe Arc Development 08-06-2024*/
	case NET_MSG_WOE_CAPTURE_FLD:		WoeCaptureField(nmg);		break;
	// pandora kuno
	case NET_MSG_PANDORA_BOX_OPEN_REQ:
		{
			GLMSG::SNET_PANDORA_BOX_OPEN_REQ* pNetMsg =
				static_cast< GLMSG::SNET_PANDORA_BOX_OPEN_REQ* >( nmg );

			GLMSG::SNET_PANDORA_BOX_OPEN_FB NetMsgFB;

			if ( m_mapPandoraResults.size() >= GLPANDORA_BOX::PANDORA_RESULT_SIZE )
			{
				std::string strText( "Remove 1 or more Pandora Item to Continue..." );

				GLMSG::SNET_SERVER_GENERALCHAT SendData;
				SendData.SETTEXT(strText.c_str());
				//SendData.bNotify = true;
				//SendData.iColor = 0;
				GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&SendData);
				return S_FALSE;
			}

			if ( m_sPandoraStatus.fReqDelay > 0.0f )
			{
				CString strText;
				strText.Format("Please wait for %.2fsecond(s)...", m_sPandoraStatus.fReqDelay);

				GLMSG::SNET_SERVER_GENERALCHAT SendData;
				SendData.SETTEXT(strText.GetString());
				//SendData.bNotify = true;
				//SendData.iColor = 0;
				GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&SendData);
				return S_FALSE;
			}

			switch ( pNetMsg->emReq )
			{
			case EMPANDORA_OPEN_BOX_GOLD:
				{
					if ( m_lnMoney < GLCONST_CHAR::sPandoraSetting.llGold )
					{
						NetMsgFB.emFB = EMPANDORA_OPEN_BOX_FB_NOGOLD;
						GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
						return S_FALSE;
					}
					NetMsgFB.emFB = EMPANDORA_OPEN_BOX_GOLD_FB_OK;
					if ( m_sPandoraStatus.emStatus != EMPANDORA_STATUS_FREE )
					{
						m_lnMoney -= GLCONST_CHAR::sPandoraSetting.llGold;

						GLMSG::SNETPC_UPDATE_MONEY NetMsgMoney;
						NetMsgMoney.lnMoney = m_lnMoney;
						GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgMoney );
					}
				}break;
			case EMPANDORA_OPEN_BOX_PREM:
				{
					if ( m_dwPPoints < GLCONST_CHAR::sPandoraSetting.wEP )
					{
						NetMsgFB.emFB = EMPANDORA_OPEN_BOX_FB_NOEP;
						GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
						return S_FALSE;
					}
					NetMsgFB.emFB = EMPANDORA_OPEN_BOX_PREM_FB_OK;
					if ( m_sPandoraStatus.emStatus != EMPANDORA_STATUS_FREE )
					{
						m_dwPPoints -= GLCONST_CHAR::sPandoraSetting.wEP;
						CSetPoints* pDbAction = new CSetPoints ( m_dwCharID, m_dwUserID, m_dwClientID, 1, -((int)GLCONST_CHAR::sPandoraSetting.wEP) );
						GLDBMan* pDbMan = GLGaeaServer::GetInstance().GetDBMan ();
						if ( pDbMan ) pDbMan->AddJob ( pDbAction );	

						CGetPoints* pDbAction2 = new CGetPoints ( m_dwCharID, m_dwUserID , m_dwClientID );
						if ( pDbMan ) pDbMan->AddJob ( pDbAction2 );
					}
				}break;
			}

			float fNowRate = seqrandom::getpercent();
			float fLOW = 0;
			for ( DWORD i=0; i<GLCONST_CHAR::vecPandoraBoxes.size(); ++i )
			{
				GLPANDORA_BOX sITEM = GLCONST_CHAR::vecPandoraBoxes[i];

				if ( fLOW <= fNowRate && fNowRate < ( fLOW + sITEM.fRate ) )
				{
					const SITEM* pItem = GLItemMan::GetInstance().GetItem(sITEM.sItemID);
					if ( pItem )
					{
						/* Pandora Rare Item Announcement - Jxyy 17/10/2024 */
						SITEM* pItem = GLItemMan::GetInstance().GetItem(sITEM.sItemID);
						if (sITEM.fRate <= 10.0f)
						{
							CString strMessage;	
							strMessage.Format(" %s luckily opened '%s' in Pandora's Box ", m_szName, pItem->GetName());
							GLMSG::SNET_SERVER_GENERALCHAT NetMsgPandoraOpened;
							NetMsgPandoraOpened.SETTEXT(strMessage.GetString());
							NetMsgPandoraOpened.bNotify = true;
							NetMsgPandoraOpened.iColor = 4;
							//SendAllClient(&netmsgchat);
							m_pGLGaeaServer->SENDTOALLCLIENT(&NetMsgPandoraOpened);
						}
						/* Pandora Rare Item Announcement END - Jxyy 17/10/2024 */

						sITEM.nIndex = m_mapPandoraResults.size() + 1;
						m_mapPandoraResults.insert ( std::make_pair( sITEM.nIndex, sITEM ) );

						m_sPandoraStatus.uCount ++;
						m_sPandoraStatus.fReqDelay = GLCONST_CHAR::sPandoraSetting.fReqDelay;

						break;
					}
				}
				fLOW += sITEM.fRate;
			}

			GLMSG::SNET_PANDORA_BOX_RESULT NetMsgRes;
			int i=0;
			for ( PANDORABOXMAP_ITER iter = m_mapPandoraResults.begin();
				iter!= m_mapPandoraResults.end(); ++iter )
				NetMsgRes.sBOX[i++] = iter->second;

			switch ( m_sPandoraStatus.uCount )
			{
			case 10:
				m_sPandoraStatus.emStatus = EMPANDORA_STATUS_RARE;
				break;
			case 20:
				m_sPandoraStatus.emStatus = EMPANDORA_STATUS_FREE;
				break;
			default:
				m_sPandoraStatus.emStatus = EMPANDORA_STATUS_OPEN;
				if ( m_sPandoraStatus.uCount > 20 )
					m_sPandoraStatus.uCount = 0;
				break;
			}
			NetMsgRes.sStatus = m_sPandoraStatus;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgRes);
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		}
		break;
	case NET_MSG_PANDORA_BOX_BUY_ITEM:
		{
			GLMSG::SNET_PANDORA_BOX_BUY_ITEM* pNetMsg =
				static_cast< GLMSG::SNET_PANDORA_BOX_BUY_ITEM* >( nmg );

			GLMSG::SNET_PANDORA_BOX_BUY_ITEM_FB NetMsgFB;

			PANDORABOXMAP_ITER iter_find = m_mapPandoraResults.find(pNetMsg->nIndex);
			if ( iter_find == m_mapPandoraResults.end() )
			{
				NetMsgFB.emFB = EMPANDORA_ITEM_BUY_FAILED;
				GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
				return S_FALSE;
			}

			switch ( pNetMsg->emReq )
			{
			case EMPANDORA_ITEM_REMOVE_REQ:
				{
					m_mapPandoraResults.erase(iter_find);
					NetMsgFB.emFB = EMPANDORA_ITEM_REMOVE_OK;
					GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
				}
				break;
			case EMPANDORA_ITEM_BUY_GOLD_REQ:
				{
					if ( m_lnMoney < iter_find->second.llGold )
					{
						NetMsgFB.emFB = EMPANDORA_ITEM_BUY_NOGOLD;
						GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
						return S_FALSE;
					}

					// 아이템 생성
					SITEMCUSTOM sITEM_NEW;
					sITEM_NEW.sNativeID = iter_find->second.sItemID;
					if ( sITEM_NEW.sNativeID==SNATIVEID(false) )				return E_FAIL;

					SITEM *pITEM = GLItemMan::GetInstance().GetItem ( sITEM_NEW.sNativeID );
					if ( !pITEM )											return E_FAIL;

					CTime cTIME = CTime::GetCurrentTime();
					sITEM_NEW.tBORNTIME = cTIME.GetTime();

					sITEM_NEW.cGenType = EMGEN_SYSTEM;
					sITEM_NEW.cChnID = (BYTE)GLGaeaServer::GetInstance().GetServerChannel();
					sITEM_NEW.cFieldID = (BYTE)GLGaeaServer::GetInstance().GetFieldSvrID();
					sITEM_NEW.lnGenNum = GLITEMLMT::GetInstance().RegItemGen ( sITEM_NEW.sNativeID, (EMITEMGEN)sITEM_NEW.cGenType );

					sITEM_NEW.cDAMAGE = (BYTE)pITEM->sBasicOp.wGradeAttack; //item is +
					sITEM_NEW.cDEFENSE = (BYTE)pITEM->sBasicOp.wGradeDefense;//item is +

					if( sITEM_NEW.GENERATE_RANDOM_OPT() )
					{
						GLITEMLMT::GetInstance().ReqRandomItem( sITEM_NEW );
					}

					WORD wInsertPosX, wInsertPosY;
					BOOL bOk = m_cInventory.FindInsrtable ( pITEM->sBasicOp.wInvenSizeX, pITEM->sBasicOp.wInvenSizeY, wInsertPosX, wInsertPosY );
					if ( !bOk )		return S_OK;	

					m_cInventory.InsertItem ( sITEM_NEW, wInsertPosX, wInsertPosY );
					SINVENITEM *pInsertItem = m_cInventory.GetItem ( wInsertPosX, wInsertPosY );

					if ( pInsertItem )
					{
						GLITEMLMT::GetInstance().ReqItemRoute ( pInsertItem->sItemCustom, ID_CHAR, 0, ID_CHAR, m_dwCharID, EMITEM_ROUTE_CHAR, pInsertItem->sItemCustom.wTurnNum );

						GLMSG::SNETPC_INVEN_INSERT NetMsg_Inven;
						NetMsg_Inven.Data = *pInsertItem;
						GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_Inven);

						m_lnMoney -= iter_find->second.llGold;

						GLMSG::SNETPC_UPDATE_MONEY NetMsgMoney;
						NetMsgMoney.lnMoney = m_lnMoney;
						GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgMoney );

						m_mapPandoraResults.erase(iter_find);
						NetMsgFB.emFB = EMPANDORA_ITEM_BUY_GOLD_OK;
						GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
					}
				}break;
			case EMPANDORA_ITEM_BUY_PREM_REQ:
				{
					if ( m_dwPPoints < GLCONST_CHAR::sPandoraSetting.wEP )
					{
						NetMsgFB.emFB = EMPANDORA_ITEM_BUY_NOEP;
						GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
						return S_FALSE;
					}
					// 아이템 생성
					SITEMCUSTOM sITEM_NEW;
					sITEM_NEW.sNativeID = iter_find->second.sItemID;
					if ( sITEM_NEW.sNativeID==SNATIVEID(false) )				return E_FAIL;

					SITEM *pITEM = GLItemMan::GetInstance().GetItem ( sITEM_NEW.sNativeID );
					if ( !pITEM )											return E_FAIL;

					CTime cTIME = CTime::GetCurrentTime();
					sITEM_NEW.tBORNTIME = cTIME.GetTime();

					sITEM_NEW.cGenType = EMGEN_SYSTEM;
					sITEM_NEW.cChnID = (BYTE)GLGaeaServer::GetInstance().GetServerChannel();
					sITEM_NEW.cFieldID = (BYTE)GLGaeaServer::GetInstance().GetFieldSvrID();
					sITEM_NEW.lnGenNum = GLITEMLMT::GetInstance().RegItemGen ( sITEM_NEW.sNativeID, (EMITEMGEN)sITEM_NEW.cGenType );

					sITEM_NEW.cDAMAGE = (BYTE)pITEM->sBasicOp.wGradeAttack; //item is +
					sITEM_NEW.cDEFENSE = (BYTE)pITEM->sBasicOp.wGradeDefense;//item is +

					if( sITEM_NEW.GENERATE_RANDOM_OPT() )
					{
						GLITEMLMT::GetInstance().ReqRandomItem( sITEM_NEW );
					}

					WORD wInsertPosX, wInsertPosY;
					BOOL bOk = m_cInventory.FindInsrtable ( pITEM->sBasicOp.wInvenSizeX, pITEM->sBasicOp.wInvenSizeY, wInsertPosX, wInsertPosY );
					if ( !bOk )		return S_OK;	

					m_cInventory.InsertItem ( sITEM_NEW, wInsertPosX, wInsertPosY );
					SINVENITEM *pInsertItem = m_cInventory.GetItem ( wInsertPosX, wInsertPosY );

					if ( pInsertItem )
					{
						GLITEMLMT::GetInstance().ReqItemRoute ( pInsertItem->sItemCustom, ID_CHAR, 0, ID_CHAR, m_dwCharID, EMITEM_ROUTE_CHAR, pInsertItem->sItemCustom.wTurnNum );

						GLMSG::SNETPC_INVEN_INSERT NetMsg_Inven;
						NetMsg_Inven.Data = *pInsertItem;
						GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_Inven);

						CSetPoints* pDbAction = new CSetPoints ( m_dwCharID, m_dwUserID, m_dwClientID, 1, -((int)GLCONST_CHAR::sPandoraSetting.wEP) );
						GLDBMan* pDbMan = GLGaeaServer::GetInstance().GetDBMan ();
						if ( pDbMan ) pDbMan->AddJob ( pDbAction );	

						CGetPoints* pDbAction2 = new CGetPoints ( m_dwCharID, m_dwUserID , m_dwClientID );
						if ( pDbMan ) pDbMan->AddJob ( pDbAction2 );

						m_mapPandoraResults.erase(iter_find);
						NetMsgFB.emFB = EMPANDORA_ITEM_BUY_PREM_OK;
						GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
					}

				}break;
			};

			VECPANDORABOX vecTemp;
			vecTemp.reserve(m_mapPandoraResults.size());

			for ( PANDORABOXMAP_ITER iter = m_mapPandoraResults.begin(); 
				iter!= m_mapPandoraResults.end(); ++iter )
			{
				GLPANDORA_BOX sPandora = iter->second;
				vecTemp.push_back(sPandora);
			}

			m_mapPandoraResults.clear();

			std::sort(vecTemp.begin(),vecTemp.end());

			for ( int i = 0; i < vecTemp.size(); ++i )
				vecTemp[i].nIndex = i + 1;

			for ( int i = 0; i < vecTemp.size(); ++i )
				m_mapPandoraResults.insert( std::make_pair( vecTemp[i].nIndex, vecTemp[i] ) );

			GLMSG::SNET_PANDORA_BOX_RESULT NetMsgRes;
			int i=0;
			for ( PANDORABOXMAP_ITER iter = m_mapPandoraResults.begin(); 
				iter!= m_mapPandoraResults.end(); ++iter )
				NetMsgRes.sBOX[i++] = iter->second;

			NetMsgRes.sStatus = m_sPandoraStatus;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgRes);
		}
		break;
	case NET_MSG_PANDORA_BOX_CLEAR_RESULTS_REQ:
		{
			m_mapPandoraResults.clear();
			GLMSG::SNET_PANDORA_BOX_RESULT NetMsgRes;
			NetMsgRes.sStatus = m_sPandoraStatus;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgRes);
		}
		break;
	case NET_MSG_GCTRL_REQ_READY:			MsgReady(nmg);					break;
	case NET_MSG_GCTRL_ACTSTATE:			MsgActState(nmg);				break;
	case NET_MSG_GCTRL_MOVESTATE:			MsgMoveState(nmg);				break;

	case NET_MSG_GCTRL_GOTO:				MsgGoto(nmg);					break;

	case NET_MSG_GCTRL_ATTACK:				MsgAttack(nmg);					break;

	case NET_MSG_GCTRL_ATTACK_CANCEL:		MsgAttackCancel(nmg);			break;

	case NET_MSG_GCTRL_REQ_FIELD_TO_INVEN:	MsgReqFieldToInven(nmg);		break;
	case NET_MSG_GCTRL_REQ_FIELD_TO_HOLD:	MsgReqFieldToHold(nmg);			break;

	case NET_MSG_GCTRL_REQ_INVEN_TO_HOLD:	MsgReqInvenToHold(nmg); 		break;
	case NET_MSG_GCTRL_REQ_INVEN_EX_HOLD:	MsgReqInvenExHold(nmg); 		break;
	case NET_MSG_GCTRL_REQ_INVEN_TO_SLOT:	MsgReqInvenToSlot(nmg);			break;

	case NET_MSG_GCTRL_REQ_VNGAIN_TO_HOLD:  MsgReqVNGainToHold(nmg);		break;
	case NET_MSG_GCTRL_REQ_VNGAIN_EX_HOLD:  MsgReqVNGainExHold(nmg);		break;
	case NET_MSG_GCTRL_REQ_HOLD_TO_VNGAIN:	MsgReqHoldToVNGain(nmg);		break;
	case NET_MSG_GCTRL_REQ_VNINVEN_TO_INVEN: MsgReqVNInvenToInven(nmg);		break;

	case NET_MSG_GCTRL_REQ_VNGAIN_INVEN_RESET: MsgReqVNGainInvenReset(nmg);		break;

	case NET_MSG_GCTRL_REQ_SLOT_TO_HOLD:	MsgReqSlotToHold(nmg);			break;
	case NET_MSG_GCTRL_REQ_SLOT_EX_HOLD:	MsgReqSlotExHold(nmg);			break;


	case NET_MSG_GCTRL_REQ_INVEN_SPLIT:		MsgReqInvenSplit(nmg);			break;


	case NET_MSG_GCTRL_REQ_HOLD_TO_FIELD:	MsgReqHoldToField(nmg); 		break;
	case NET_MSG_GCTRL_REQ_HOLD_TO_INVEN:	MsgReqHoldToInven(nmg); 		break;
	case NET_MSG_GCTRL_REQ_HOLD_TO_SLOT:	MsgReqHoldToSlot(nmg);			break;
	case NET_MSG_GCTRL_REQ_SLOT_CHANGE:		MsgReqSlotChange(nmg);			break;

	case NET_MSG_GCTRL_REQ_BUY_FROM_NPC:	MsgReqBuyFromNpc(nmg);			break;
	case NET_MSG_GCTRL_REQ_SALE_TO_NPC:		MsgReqSaleToNpc(nmg);			break;

	//////////////////////////////////////////////////////////////////////////////////
	//MMR Rank
	case NET_MSG_GCTRL_REQ_RANKNAME:		MsgReqRankName(nmg);			break;
	case NET_MSG_GCTRL_REQ_RANKMARK:		MsgReqRankMark(nmg);			break;
	//////////////////////////////////////////////////////////////////////////////////
	case NET_MSG_GCTRL_REQ_REBIRTH:			MsgReqReBirth(nmg);				break;
	case NET_MSG_GCTRL_REQ_LEVELUP:			MsgReqLevelUp(nmg);				break;
	case NET_MSG_GCTRL_REQ_STATSUP:			MsgReqStatsUp(nmg);				break;

	case NET_MSG_GCTRL_REQ_LEARNSKILL:		MsgReqLearnSkill(nmg);			break;
	case NET_MSG_GCTRL_REQ_SKILLUP:			MsgReqSkillUp(nmg);				break;

	case NET_MSG_GCTRL_FIRECRACKER:			MsgReqFireCracker(nmg);			break;
	case NET_MSG_GCTRL_REQ_INVENDRUG:		MsgReqInvenDrug(nmg);			break;
	case NET_MSG_GCTRL_INVEN_BOXOPEN:		MsgReqInvenBoxOpen(nmg);		break;
	case NET_MSG_GCTRL_REGISTER_CODEX:		MsgReqRegisterCodex(nmg);		break; /* Codex, Archie 02/16/24 */
	case NET_MSG_GCTRL_SET_POINTS_FB:
		{
			if ( !IsValidBody() ) break;
			GLMSG::SNETPC_SET_POINTS_FB *pNetMsg = (GLMSG::SNETPC_SET_POINTS_FB *) nmg;

			GLMSG::SNETPC_SET_POINTS_FB pNetMsgFB;
			pNetMsgFB.emFB = pNetMsg->emFB;
			pNetMsgFB.nPoint = pNetMsg->nPoint;
			pNetMsgFB.wType = pNetMsg->wType;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&pNetMsgFB);

			if ( GLGaeaServer::GetInstance().GetDBMan() )
			{
				CGetPoints* pDbAction = new CGetPoints ( m_dwCharID, m_dwUserID , m_dwClientID );
				GLGaeaServer::GetInstance().GetDBMan()->AddJob ( pDbAction );
			}
		}
		break;	
	case NET_MSG_GCTRL_GET_CHARGEDITEM_FROMDB: MsgReqInvenBoxInfo(nmg);		break;
	case NET_MSG_GCTRL_INVEN_DISGUISE:		MsgReqInvenDisguise(nmg);		break;
	case NET_MSG_GCTRL_INVEN_CLEANSER:		MsgReqInvenCleanser(nmg);		break;
	case NET_MSG_GCTRL_CHARGED_ITEM_GET:	MsgReqInvenChargedItem(nmg);	break;
	case NET_MSG_GCTRL_INVEN_RANDOMBOXOPEN:	MsgReqInvenRandomBoxOpen(nmg);	break;
	/* Gacha System, MontageDev 7/10/24 */
	case NET_MSG_GCTRL_OPEN_GACHA:			MsgReqOpenGacha(nmg);			break;
	case NET_MSG_GCTRL_INVEN_DISJUNCTION:	MsgReqInvenDisJunction(nmg);	break;

	//Item Card Extend Costume Expiration
	case NET_MSG_GCTRL_INVEN_DISGUISE_EXTEND: MsgReqInvenDisguiseExtend(nmg);		break;

	case NET_MSG_GCTRL_REQ_SKILL:			MsgReqSkill(nmg);				break;
	case NET_MSG_GCTRL_SKILL_CANCEL:		MsgReqSkillCancel(nmg);			break;

	case NET_MSG_GCTRL_REQ_SKILLQ_ACTIVE:	MsgReqSkillQSetActive(nmg);		break;
	case NET_MSG_GCTRL_REQ_SKILLQ_SET:		MsgReqSkillQSet(nmg);			break;
	case NET_MSG_GCTRL_REQ_SKILLQ_RESET:	MsgReqSkillQReSet(nmg);			break;

	case NET_MSG_GCTRL_REQ_ACTIONQ_SET:		MsgReqActionQSet(nmg);			break;
	case NET_MSG_GCTRL_REQ_ACTIONQ_RESET:	MsgReqActionQReSet(nmg);		break;

	case NET_MSG_GCTRL_REQ_GETSTORAGE:		MsgReqGetStorage(nmg);			break;
	case NET_MSG_GCTRL_REQ_STORAGEDRUG:		MsgReqStorageDrug(nmg);			break;
	case NET_MSG_GCTRL_REQ_STORAGESKILL:	MsgReqStorageSkill(nmg);		break;

	case NET_MSG_GCTRL_REQ_STORAGE_TO_HOLD:	MsgReqStorageToHold(nmg);		break;
	case NET_MSG_GCTRL_REQ_STORAGE_EX_HOLD:	MsgReqStorageExHold(nmg);		break;
	case NET_MSG_GCTRL_REQ_HOLD_TO_STORAGE:	MsgReqHoldToStorage(nmg);		break;

	case NET_MSG_GCTRL_STORAGE_SAVE_MONEY:	MsgReqStorageSaveMoney(nmg);	break;
	case NET_MSG_GCTRL_STORAGE_DRAW_MONEY:	MsgReqStorageDrawMoney(nmg);	break;


	case NET_MSG_GCTRL_REQ_STORAGE_SPLIT:	MsgReqStorageSplit(nmg);		break;


	case NET_MSG_GCTRL_REQ_MONEY_TO_FIELD:	MsgReqMoneyToField(nmg);		break;
	case NET_MSG_GCTRL_INVEN_GRINDING:		MsgReqInvenGrinding(nmg);		break;
	case NET_MSG_GCTRL_INVEN_RESET_SKST:	MsgReqInvenResetSkSt(nmg);		break;

	case NET_MSG_GCTRL_REGEN_GATE:			MsgReqReGenGate(nmg);			break;
	case NET_MSG_GCTRL_CURE:				MsgReqCure(nmg);				break;
	case NET_MSG_GCTRL_REVIVE:				MsgReqRevive(nmg);				break;
	case NET_MSG_GCTRL_2_FRIEND_FLD:		MsgReqFriendFld(nmg);			break;
	case NET_MSG_GM_MOVE2CHAR_FLD:			MsgReqMove2CharFld(nmg);		break;

	case NET_MSG_GCTRL_GETEXP_RECOVERY:		MsgReqGetExpRecovery(nmg);		break;
	case NET_MSG_GCTRL_RECOVERY:			MsgReqRecovery(nmg);			break;
	case NET_MSG_GCTRL_GETEXP_RECOVERY_NPC:	MsgReqGetExpRecoveryNpc(nmg);	break;
	case NET_MSG_GCTRL_RECOVERY_NPC:		MsgReqRecoveryNpc(nmg);			break;

	case NET_MSG_GCTRL_CHARRESET:			MsgReqCharReset(nmg);			break;
	case NET_MSG_GCTRL_INVEN_CHARCARD:		MsgReqCharCard(nmg);			break;
	case NET_MSG_GCTRL_INVEN_STORAGECARD:	MsgReqStorageCard(nmg);			break;
	case NET_MSG_GCTRL_INVEN_INVENLINE:		MsgReqInvenLine(nmg);			break;
	case NET_MSG_GCTRL_INVEN_STORAGEOPEN:	MsgReqInvenStorageOpen(nmg);	break;
	case NET_MSG_GCTRL_INVEN_REMODELOPEN:	MsgReqInvenRemodelOpen(nmg);	break;
	case NET_MSG_GCTRL_INVEN_GARBAGEOPEN:	MsgReqInvenGarbageOpen(nmg);	break;
	case NET_MSG_GCTRL_INVEN_STORAGECLOSE:	MsgReqInvenStorageClose(nmg);	break;
	case NET_MSG_GCTRL_INVEN_PREMIUMSET:	MsgReqInvenPremiumSet(nmg);		break;

	/*self buff via NPC, DevArt22, 2023/03/18 */
	case NET_MSG_GCTRL_SELFBUFF_BA_ONLY:		MsgReqSelfBuffBAOnly(nmg);				break;
	case NET_MSG_GCTRL_SELFBUFF_FULL:			MsgReqSelfBuffFull(nmg);				break;
	case NET_MSG_GCTRL_SELFBUFF_FULL_NO_BA:		MsgReqSelfBuffFullNoBA(nmg);			break;

	case NET_MSG_GCTRL_INVEN_HAIR_CHANGE:	MsgReqInvenHairChange(nmg);		break;
	case NET_MSG_GCTRL_INVEN_FACE_CHANGE:	MsgReqInvenFaceChange(nmg);		break;
	case NET_MSG_GCTRL_INVEN_HAIRSTYLE_CHANGE: MsgReqInvenHairStyleChange(nmg);		break;
	case NET_MSG_GCTRL_INVEN_HAIRCOLOR_CHANGE: MsgReqInvenHairColorChange(nmg);		break;
	case NET_MSG_GCTRL_INVEN_FACESTYLE_CHANGE: MsgReqInvenFaceStyleChange(nmg);		break;
	case NET_MSG_GCTRL_INVEN_GENDER_CHANGE:	MsgReqInvenGenderChange(nmg);	break;
	case NET_MSG_GCTRL_INVEN_RENAME:		MsgReqInvenRename(nmg);			break;
	case NET_MSG_GCTRL_INVEN_RENAME_FROM_DB: MsgInvenRename(nmg);			break;

		// Contribution Item - JX
	case NET_MSG_GCTRL_CARD_CONTRIBUTION:	MsgReqCardContribution(nmg);	break;

	case NET_MSG_GCTRL_INVEN_VIETNAM_INVENGET: MsgInvenVietnamGet(nmg);		break;

	case NET_MSG_GCTRL_CONFRONT_START2_FLD:	MsgReqConFrontStart(nmg);		break;
	case NET_MSG_GCTRL_CONFRONT_END2_FLD:	MsgReqConFrontEnd(nmg);			break;

	case NET_MSG_GCTRL_NPC_ITEM_TRADE:		MsgReqNpcItemTrade(nmg);		break;

	case NET_MSG_GCTRL_REQ_QUEST_START:		MsgReqNpcQuestStart(nmg);		break;
	case NET_MSG_GCTRL_QUEST_PROG_NPCTALK:	MsgReqNpcQuestTalk(nmg);		break;

	case NET_MSG_GCTRL_QUEST_PROG_GIVEUP:	MsgReqQuestGiveUp(nmg);			break;
	case NET_MSG_GCTRL_QUEST_PROG_READ:		MsgReqQuestReadReset(nmg);		break;
	case NET_MSG_GCTRL_REQ_QUEST_COMPLETE:	MsgReqQuestComplete(nmg);		break;

	case NET_MSG_GCTRL_REQ_GESTURE:			MsgReqGesture ( nmg );			break;

	case NET_MSG_CHAT_LOUDSPEAKER:			MsgLoudSpeaker(nmg);			break;

	case NET_MSG_GCTRL_PMARKET_TITLE:		MsgPMarketTitle(nmg);			break;
	case NET_MSG_GCTRL_PMARKET_REGITEM:		MsgPMarketReqItem(nmg);			break;
	case NET_MSG_GCTRL_PMARKET_DISITEM:		MsgPMarketDisItem(nmg);			break;
	case NET_MSG_GCTRL_PMARKET_OPEN:		MsgPMarketOpen(nmg);			break;
	case NET_MSG_GCTRL_PMARKET_CLOSE:		MsgPMarketClose(nmg);			break;
	case NET_MSG_GCTRL_PMARKET_ITEM_INFO:	MsgPMarketItemInfo(nmg);		break;
	case NET_MSG_GCTRL_PMARKET_BUY:			MsgPMarketBuy(nmg);				break;

	case NET_MSG_GCTRL_CLUB_NEW:			MsgClubNew(nmg);				break;
	case NET_MSG_GCTRL_CLUB_RANK:			MsgClubRank(nmg);				break;
	case NET_MSG_GCTRL_CLUB_NEW_2FLD:		MsgClubNew2FLD(nmg);			break;
	case NET_MSG_GCTRL_CLUB_MEMBER_REQ:		MsgClubMemberReq(nmg);			break;
	case NET_MSG_GCTRL_CLUB_MEMBER_REQ_ANS:	MsgClubMemberAns(nmg);			break;
	case NET_MSG_GCTRL_CLUB_MEMBER_NICK:	MsgClubMemberNick(nmg);			break;

	case NET_MSG_GCTRL_CLUB_CD_CERTIFY:		MsgClubCDCertify(nmg);			break;
	case NET_MSG_GCTRL_CLUB_GETSTORAGE:		MsgReqClubGetStorage(nmg);		break;

	case NET_MSG_GCTRL_CLUB_STORAGE_TO_HOLD:	MsgReqClubStorageToHold(nmg);	break;
	case NET_MSG_GCTRL_CLUB_STORAGE_EX_HOLD:	MsgReqClubStorageExHold(nmg);	break;
	case NET_MSG_GCTRL_CLUB_HOLD_TO_STORAGE:	MsgReqClubHoldToStorage(nmg);	break;
	case NET_MSG_GCTRL_CLUB_STORAGE_SPLIT:		MsgReqClubStorageSplit(nmg);	break;
	case NET_MSG_GCTRL_CLUB_STORAGE_SAVE_MONEY:	MsgReqClubStorageSaveMoney(nmg);break;
	case NET_MSG_GCTRL_CLUB_STORAGE_DRAW_MONEY:	MsgReqClubStorageDrawMoney(nmg);break;

	case NET_MSG_GCTRL_CLUB_INCOME_RENEW:	MsgReqClubInComeReNew(nmg);		break;

	case NET_MSG_REBUILD_RESULT:			MsgReqRebuildResult(nmg);		break;	// ITEMREBUILD_MARK
	case NET_MSG_REBUILD_MOVE_ITEM:			MsgReqRebuildMoveItem(nmg);		break;
	case NET_MSG_REBUILD_INPUT_MONEY:		MsgReqRebuildInputMoney(nmg);	break;

	case NET_MSG_GCTRL_GARBAGE_RESULT:		MsgReqGarbageResult(nmg);		break;

	case NET_MSG_SMS_PHONE_NUMBER:			MsgReqPhoneNumber(nmg);			break;
	case NET_MSG_SMS_PHONE_NUMBER_FROM_DB:	MsgPhoneNumber(nmg);			break;
	case NET_MSG_SMS_SEND:					MsgReqSendSMS(nmg);				break;
	case NET_MSG_SMS_SEND_FROM_DB:			MsgSendSMS(nmg);				break;

	case NET_MSG_MGAME_ODDEVEN:				MsgReqMGameOddEvenEvent(nmg);	break; // 미니게임 - 홀짝

	case NET_MSG_GCTRL_ITEMSHOPOPEN:		MsgItemShopOpen ( nmg );		break;
	
	case NET_MSG_GCTRL_INVEN_ITEM_MIX:		MsgReqItemMix( nmg );			break;

		// PET
		/*dual pet skill, Juver, 2017/12/28 */
	case NET_MSG_PET_GETRIGHTOFITEM_A:		MsgReqGetRightOfItem_A ( nmg );	break;
	case NET_MSG_PET_GETRIGHTOFITEM_B:		MsgReqGetRightOfItem_B ( nmg );	break;

	case NET_MSG_PET_REQ_GIVEFOOD:			MsgGiveFood ( nmg );			break;
	case NET_MSG_PET_REQ_GETFULL_FROMDB_FB: MsgGetPetFullFromDB ( nmg );    break;
	case NET_MSG_PET_REQ_PETREVIVEINFO:     MsgPetReviveInfo ( nmg );       break;

		/*dual pet skill, Juver, 2017/12/29 */
	case NET_MSG_PET_REQ_ENABLE_DUAL_SKILL:	MsgEnableDualSkill ( nmg );		break;

	// vehicle
	case NET_MSG_VEHICLE_REQ_SLOT_EX_HOLD:	MsgVehicleSlotExHold ( nmg );	break;
	case NET_MSG_VEHICLE_REQ_HOLD_TO_SLOT:	MsgVehicleHoldToSlot ( nmg );	break;
	case NET_MSG_VEHICLE_REQ_SLOT_TO_HOLD:	MsgVehicleSlotToHold ( nmg );	break;
	case NET_MSG_VEHICLE_REMOVE_SLOTITEM:	MsgVehicleRemoveSlot ( nmg );	break;
	case NET_MSG_VEHICLE_REQ_GIVE_BATTERY:	MsgVehicleGiveBattery ( nmg );	break;
	case NET_MSG_VEHICLE_REQ_GET_BATTERY_FROMDB_FB:	MsgGetVehicleFullFromDB ( nmg );	break;

	/*vehicle booster system, Juver, 2017/08/10 */
	case NET_MSG_VEHICLE_REQ_ENABLE_BOOSTER:	MsgVehicleEnableBooster ( nmg );	break; 
	case NET_MSG_GCTRL_REQ_VEHICLE_BOOSTER:		MsgReqVehicleBooster ( nmg );		break; 

	// vietNam GainType System
	case NET_MSG_VIETNAM_TIME_REQ:				MsgReqVietnamGainType ( nmg );  break;

	case NET_MSG_REQ_ATTEND_REWARD_FLD:			MsgAttendReward( nmg );	break;
	
	case NET_MSG_REQ_GATHERING:					MsgGathering(nmg);	break;
	case NET_MSG_REQ_GATHERING_CANCEL:			MsgGatheringCancel(nmg);			break;

	//itemmall
	case NET_MSG_RETRIEVE_POINTS:				MsgRetrievePoints(nmg); break;
	case NET_MSG_RETRIEVE_POINTS_FB:				MsgGetPoints(nmg); break;
	
	/*itemfood system, Juver, 2017/05/25 */
	case NET_MSG_GCTRL_INVEN_CONSUME_FOOD:		MsgReqConsumeFood( nmg );			break;
	case NET_MSG_GCTRL_INVEN_UNLOCK_FOOD:		MsgReqUnlockFood( nmg );			break;

	/*game stats, Juver, 2017/06/21 */
	case NET_MSG_GCTRL_PING_PACKET_FIELD:		MsgReplyPing( nmg );			break;

	/*rightclick wear/unwear, Juver, 2017/06/24 */
	case NET_MSG_GCTRL_REQ_INVEN_TO_WEAR:		MsgReqInvenToWear( nmg );		break;
	case NET_MSG_GCTRL_REQ_WEAR_TO_INVEN:		MsgReqWearToInven( nmg );		break;

	/*npc shop, Juver, 2017/07/27 */
	case NET_MSG_GCTRL_NPCSHOP_PURCHASE_MONEY:	ReqNpcShopPurchaseMoney( nmg );		break;

	/*item exchange, Juver, 2017/10/13 */
	case NET_MSG_GCTRL_NPC_ITEM_EXCHANGE_TRADE: ReqNpcItemExchangeTrade( nmg );		break;

	/*product item, Juver, 2017/10/18 */
	case NET_MSG_GCTRL_ITEM_COMPOUND_START:		ReqItemCompoundStart( nmg );		break;

	/*activity system, Juver, 2017/11/05 */
	case NET_MSG_GCTRL_CHARACTER_BADGE_CHANGE:	ReqCharacterBadgeChange( nmg );		break;

	/*bike color , Juver, 2017/11/13 */
	case NET_MSG_VEHICLE_REQ_CHANGE_COLOR:		MsgVehicleChangeColor ( nmg );	break;

	/*rv card, Juver, 2017/11/25 */
	case NET_MSG_GCTRL_INVEN_RANDOM_OPTION_CHANGE:	MsgRandomOptionChange( nmg );	break;

	/*nondrop card, Juver, 2017/11/26 */
	case NET_MSG_GCTRL_INVEN_NONDROP_CARD:		MsgNonDropCard( nmg );	break;

	/*regional chat, Juver, 2017/12/06 */
	case NET_MSG_GCTRL_REGIONAL_CHAT_PAY:		MsgRegionalChatPay( nmg );	break;

	/*change scale card, Juver, 2018/01/04 */
	case NET_MSG_GCTRL_INVEN_SCALE_CHANGE:		MsgChangeScale( nmg );	break;

	/*item color, Juver, 2018/01/10 */
	case NET_MSG_GCTRL_INVEN_ITEMCOLOR_CHANGE:	MsgReqInvenItemColorChange( nmg );	break;

		/*item wrapper, Juver, 2018/01/11 */
	case NET_MSG_GCTRL_INVEN_WRAP:				MsgReqInvenItemWrap( nmg );		break;
	case NET_MSG_GCTRL_INVEN_UNWRAP:			MsgReqInvenItemUnWrap( nmg );	break;

		/*change school card, Juver, 2018/01/12 */
	case NET_MSG_GCTRL_INVEN_CHANGE_SCHOOL:		MsgReqInvenChangeSchool( nmg );	break;

		/*12-16-24, daily login - CNDev*/
	case NET_MSG_GCTRL_REQ_DAILYLOGIN_REWARD_CLAIM:		MsgReqDailyLoginRewardClaim(nmg);	break;
		/*item transfer card, Juver, 2018/01/18 */
	case NET_MSG_GCTRL_INVEN_ITEM_TRANSFER:		MsgReqInvenItemTransfer( nmg );	break;

		/* car, cart color, Juver, 2018/02/14 */
	case NET_MSG_VEHICLE_REQ_CHANGE_CAR_COLOR:	MsgCarChangeColor ( nmg );	break;

		/* booster all vehicle, Juver, 2018/02/14 */
	case NET_MSG_ALLVEHICLE_REQ_ENABLE_BOOSTER:	MsgAllVehicleEnableBooster ( nmg );	break;

		/* Add ItemShop, Ssodomain, 11-09-2023, Start */
	case NET_MSG_GCTRL_BUY_ITEMSHOP:		MsgReqInvenItemShop(nmg);		break;
	case NET_MSG_GCTRL_BUY_ITEMSHOP_ITEM:	MsgBuyItemShop ( nmg );			break;
		/* Add ItemShop, Ssodomain, 11-09-2023, End */

		/* qitem inven, 2024/01/07 */
	case NET_MSG_GCTRL_REQ_USE_INVENQITEM:			MsgReqUseInvenQitem(nmg);		break;

		/* additional gm commands, Juver, 2018/03/01 */
	case NET_MSG_GCTRL_GM_COMMAND_GET_ITEM:		GMGetItem ( nmg );		break;
	case NET_MSG_GCTRL_GM_COMMAND_INVEN_OPEN:	GMInvenOpen ( nmg );	break;
	case NET_MSG_GCTRL_GM_COMMAND_GET_SKILL:	GMGetSkill ( nmg );		break;
	case NET_MSG_GCTRL_GM_COMMAND_GET_LEVEL:	GMGetLevel ( nmg );		break;
	case NET_MSG_GCTRL_GM_COMMAND_GET_STATS:	GMGetStats ( nmg );		break;
	case NET_MSG_GCTRL_GM_COMMAND_GET_STATSP:	GMGetStatsP ( nmg );	break;
	case NET_MSG_GCTRL_GM_COMMAND_GET_SKILLP:	GMGetSkillP ( nmg );	break;

		/*modern character window, Juver, 2018/03/17 */
	case NET_MSG_GCTRL_REQ_STATSUP_MODERN:		MsgReqStatsUpModern(nmg);	break;

		/*hackshield implementation, Juver, 2018/06/21 */
	case NET_MSG_GCTRL_HS_CALLBACK:	
#ifdef USE_HACK_SHIELD
		hs_client_callback( nmg );	
#endif
		break;

	case NET_MSG_GCTRL_HS_CLIENT_CLOSE:	
#ifdef USE_HACK_SHIELD
		hs_client_close_request( nmg );	
#endif
		break;

		/*item random option rebuild, Juver, 2018/07/04 */
	case NET_MSG_GCTRL_INVEN_ITEM_RANDOM_OPTION_REBUILD:	MsgReqInvenItemRandomOptionRebuild( nmg );	break;

		/*inventory sort, Juver, 2018/07/07 */
	case NET_MSG_GCTRL_INVEN_ITEM_SORT:						MsgReqInvenItemSort( nmg );	break;

	/*Platinum Buff, 2025/03/26 */
	case NET_MSG_GCTRL_PLATINUM_BUFF: 								MsgReqPlatinumBuff(nmg);		break;
	
		/*buffs manual remove, Juver, 2018/08/14 */
	case NET_MSG_GCTRL_BUFF_REMOVE:							MsgReqBuffRemove( nmg );	break;

		/*specific item box, Juver, 2018/09/03 */
	case NET_MSG_GCTRL_INVEN_REQ_OPEN_ITEM_BOX_SPECIFIC:	msg_req_inven_open_item_box_specific( nmg );	break;

		/*manual lunchbox remove, Juver, 2018/09/19 */
	case NET_MSG_GCTRL_LUNCHBOX_MANUAL_REMOVE:				msg_req_lunchbox_remove( nmg );	break;

	//	/*hide costume, EJCode, 2018/11/18 */
	//case NET_MSG_GCTRL_HIDE_COSTUME:						msg_hide_costume( nmg );		break;

		/*extreme auto tab, Juver, 2018/09/10 */
	case NET_MSG_GCTRL_REQ_SKILL_TAB_CHANGE:				skill_tab_change_broadcast( nmg );			break;	

		/*client tick count check, EJCode, 2018/11/26 */
	case NET_MSG_GCTRL_CLIENT_TICK_COUNT_CHECK_RESULT:		client_tick_count_check_reply( nmg );		break;	

	case NET_MSG_GCTRL_GM_COMMAND_GET_CROW_TIME:			GMGetCrowTime( nmg );	break;

	case NET_MSG_GCTRL_CURRENCY_SHOP_PURCHASE:				MsgReqCurrencyShopPurchase( nmg );		break;

		/* personal lock system, Juver, 2019/12/06 */
	case NET_MSG_GCTRL_PERSONAL_LOCK_REQUEST:				MsgPersonalLockRequest( nmg );			break;
	case NET_MSG_GCTRL_PERSONAL_LOCK_CREATE_PIN:			MsgPersonalLockCreatePin( nmg );		break;
	case NET_MSG_GCTRL_PERSONAL_LOCK_INPUT_PIN:				MsgPersonalLockInputPin( nmg );			break;
	case NET_MSG_GCTRL_PERSONAL_LOCK_RESET_PIN:				MsgPersonalLockResetPin( nmg );			break;
	case NET_MSG_GCTRL_PERSONAL_LOCK_CHANGE_PIN:			MsgPersonalLockChangePin( nmg );		break;
	case NET_MSG_GCTRL_PERSONAL_LOCK_RECOVER_PIN:			MsgPersonalLockRecoverPin( nmg );		break;

		/* gm command inven clear, Juver, 2020/05/09 */
	case NET_MSG_GCTRL_GM_INVEN_CLEAR:
		GMInvenClear( nmg );	
		break;

		/* pvp club death match, Juver, 2020/11/26 */
	case NET_MSG_GCTRL_PVP_CLUB_DEATH_MATCH_C2AF_REVIVE_REQ:
		MsgReqPVPClubDeathMatchReBirth( nmg );
		break;

		/* chaos machine, Juver, 2021/07/09 */
	case NET_MSG_GCTRL_INVEN_CHAOS_MACHINE:
		MsgInvenChaosMachine( nmg );
		break;

		/* tyranny AFK disconnect, Juver, 2021/08/07 */
	case NET_MSG_GCTRL_TYRANNY_AFK_DISCONNECT:
		MsgAFKTyrannyDisconnect( nmg );
		break;

		/* set item option, Juver, 2021/09/04 */
	case NET_MSG_GCTRL_INVEN_SET_OPTION_INSERT:
		MsgSetOptionInsert( nmg );
		break;

		/* set item option, Juver, 2021/09/04 */
	case NET_MSG_GCTRL_INVEN_SET_OPTION_REROLL:
		MsgSetOptionReroll( nmg );
		break;

	case NET_MSG_GCTRL_CAPTURE_THE_FLAG_AFK_DISCONNECT:
		MsgAFKCaptureTheFlagDisconnect(nmg);
		break;

	case NET_MSG_GCTRL_NPC_CONTRIBUTION_SHOP_PURCHASE:
		ReqNpcContributionShopPurchase(nmg);
		break;

	case NET_MSG_GCTRL_REQ_MAXRV_PREVIEW:
		ReqMaxRVPreview(nmg);
		break;

	case NET_MSG_GCTRL_REQ_PURCHASE_SKILL:		
		MsgReqPurchaseSkill(nmg);			
		break;

	case NET_MSG_GCTRL_REQ_AUTO_POTION:
		MsgReqAutoPotion(nmg);	
		break;

	case NET_MSG_GCTRL_AUTOBOT_CONFIG:
	case NET_MSG_GCTRL_REQ_AUTO_PILOT_SET:
	case NET_MSG_GCTRL_REQ_AUTO_PILOT_RESET:
		{
			if ( m_pAutoPilot )
				m_pAutoPilot->MsgProcess(nmg);
		}
		break;

	case NET_MSG_GCTRL_AUTOQUEST_REQ:
		{
			if ( m_pAutoQuest )
				m_pAutoQuest->MsgProcess(nmg);
		}
		break;

	case NET_MSG_GCTRL_CARD_REBORN_A:
		MsgReqRebornA(nmg);	
		break;

	case NET_MSG_GCTRL_CARD_REBORN_B:
		MsgReqRebornB(nmg);	
		break;

	case NET_MSG_GCTRL_REQ_EXCHANGE_ITEM:
		MsgReqExhangeItem(nmg);
		break;

	case NET_MSG_GCTRL_REQ_EXCHANGE_ITEM_CARD:
		MsgReqExhangeItemCard(nmg);
		break;

	case NET_MSG_GCTRL_PVP_PBG_C2AF_REVIVE_REQ:
		MsgReqPVPPBGReBirth( nmg );
		break;

		/*dmk14 send notif less data*/
	case NET_MSG_GCTRL_REQ_RECMSG_NOTIF:
		{
			GLMSG::SNETPC_REQ_RECMSG_NOTIF *pNetMsg = (GLMSG::SNETPC_REQ_RECMSG_NOTIF *) nmg;
			m_bRecMsgNotif = pNetMsg->bRecMsg;
		}
		break;
	/* Boss Spawn Viewer, Review000 */
	case NET_MSG_GCTRL_BOSS_DETAIL_REQ:				MsgBossDetailsReq ( nmg ); break;

		/*12-9-14, Battle Pass - CNDev*/
	case NET_MSG_GCTRL_REQ_BATTLEPASS_PREMIUM_CARD:		MsgReqInvenBattlePassPremiumCard(nmg);	break;
	case NET_MSG_GCTRL_REQ_BATTLEPASS_LEVELUP_CARD:		MsgReqInvenBattlePassLevelUpCard(nmg);	break;
	case NET_MSG_GCTRL_REQ_BATTLEPASS_REWARD_CLAIM:		MsgReqBattlePassRewardClaim(nmg);	break;
	default:
		{			
			DEBUGMSG_WRITE(_T("[WARNING] GLCharMsg::MsgProcess illigal message (%d)"),
				nmg->nType );
		}
		break;
	}

	return S_OK;
}

/*modern character window, Juver, 2018/03/17 */
inline HRESULT GLChar::MsgReqStatsUpModern ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_STATSUP_MODERN *pNetMsg = (GLMSG::SNETPC_REQ_STATSUP_MODERN *) nmg;
	if ( m_wStatsPoint == 0 )							return S_FALSE;
	if ( pNetMsg->sStats.GetTotal() >  m_wStatsPoint )	return S_FALSE;
	if ( pNetMsg->sStats.GetTotal() ==  0 )				return S_FALSE;
	if ( pNetMsg->sStats.isOverFlow() )					return S_FALSE;

	//	선택한 STATE를 증가시킴.
	STATSUP_MODERN(pNetMsg->sStats);

	//	처리 결과 응답.
	GLMSG::SNETPC_REQ_STATSUP_MODERN_FB NetMsg;
	NetMsg.sStats = pNetMsg->sStats;
	NetMsg.wStatsPoint = m_wStatsPoint;
	NetMsg.bCommand = pNetMsg->bCommand;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg);

	//	[파티,대련자] hp 변화 알림.
	MsgSendUpdateState();

	return S_OK;
}
/* Boss Spawn Viewer, Review000 */
HRESULT GLChar::MsgBossDetailsReq( NET_MSG_GENERIC* nmg )
{
    if (!IsValidBody() || !nmg || nmg->dwSize!=sizeof(GLMSG::SNETPC_BOSS_DETAILS_REQ)) return E_FAIL;
    const GLMSG::SNETPC_BOSS_DETAILS_REQ* request=(const GLMSG::SNETPC_BOSS_DETAILS_REQ*)nmg;
    const GLMapList::FIELDMAP& maps=GLGaeaServer::GetInstance().GetMapList();
    GLMapList::FIELDMAP::const_iterator map=maps.find(request->sMapID.dwID);
    if (map==maps.end() || !map->second.bBossMap) return E_FAIL;
    GLLandMan* land=GLGaeaServer::GetInstance().GetByMapID(map->second.sNativeID);
    if (!land || !land->GetMobSchMan()) return E_FAIL;
    GLMobScheduleMan* manager=land->GetMobSchMan();
    MOBSCHEDULELIST* schedules=manager->GetMobSchList();
    if (!schedules) return E_FAIL;
    for (MOBSCHEDULENODE* node=schedules->m_pHead;node;node=node->pNext)
    {
        GLMobSchedule* timing=node->Data;
        if (!timing) continue;
        SCROWDATA* crow=GLCrowDataMan::GetInstance().GetCrowData(timing->m_CrowID);
        if (!crow || !(crow->m_sAction.m_dwActFlag&EMCROWACT_BOSS)) continue;
        bool authoritative=true;
        if (timing->m_bGroub)
        {
            MAPMOBGROUB& groups=manager->GetMobGroubMap();
            MAPMOBGROUB_ITER group=groups.find(timing->m_CrowID.dwID);
            if (group==groups.end()) continue;
            GLMobSchedule* selected=JuverBossView::Selected(group->second.m_vecSchedule,group->second.m_dwRendGenIndex);
            if (!selected || timing!=selected) continue;
            authoritative=group->second.m_dwRendGenIndex<group->second.m_vecSchedule.size() &&
                group->second.m_vecSchedule[group->second.m_dwRendGenIndex]==selected;
        }
        GLCrow* live=land->GetCrow(timing->m_dwGlobID);
        GLMSG::SNETPC_BOSS_DETAILS_FB reply;
        reply.sMobID=timing->m_CrowID;
        reply.bIsAlive=JuverBossView::ActuallyAlive(timing->m_bALive!=FALSE,
            live && live->m_sNativeID==timing->m_CrowID,live?live->GetNowHP():0)?TRUE:FALSE;
        reply.fTimer=JuverBossView::ConditionalTimer;
        if (!reply.bIsAlive)
        {
            if (!authoritative) reply.fTimer=JuverBossView::UnknownTimer;
            else if (timing->m_dwVolatFlags&GLMobSchedule::EM_ONCE) reply.fTimer=JuverBossView::ConditionalTimer;
            else if (timing->GetUseRegenTime())
                reply.fTimer=JuverBossView::CalendarRemaining(_time64(NULL),timing->m_RegenTime.GetTime(),
                    timing->m_nRegenHour,timing->m_nRegenMin,timing->m_bDayOfWeek);
            else if (_finite(timing->m_fTimer)) reply.fTimer=timing->m_fTimer>0?timing->m_fTimer:0.f;
            else reply.fTimer=JuverBossView::UnknownTimer;
        }
        GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&reply);
    }
    return S_OK;
}

/* Add ItemShop, Ssodomain, 11-09-2023, Start */
HRESULT GLChar::MsgReqInvenItemShop ( NET_MSG_GENERIC* nmg )
{
    if (!IsValidBody() || !nmg || nmg->dwSize!=sizeof(GLMSG::SNET_ITEMSHOP_BUY)) return E_FAIL;
    // All purchases in the current shop must pass the Agent's authoritative
    // quote/commit transaction, including the catalog's IsSale state.
    if (RPARAM::bGameItemShop)
    {
        GLMSG::SNET_ITEMSHOP_ITEM_BUY rejected;rejected.dwUserID=m_dwUserID;rejected.bBuy=false;
        GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&rejected);
        return E_FAIL;
    }
    const GLMSG::SNET_ITEMSHOP_BUY* request=(const GLMSG::SNET_ITEMSHOP_BUY*)nmg;
    if (!memchr(request->szPurKey,0,sizeof(request->szPurKey)) || !request->szPurKey[0]) return E_FAIL;
    if (!GLGaeaServer::GetInstance().GetDBMan()) return E_FAIL;
    CItemShop_Get* job=new CItemShop_Get(m_dwClientID,m_dwUserID,request->szPurKey);
    GLGaeaServer::GetInstance().GetDBMan()->AddJob(job);
    return S_OK;
}
HRESULT GLChar::MsgBuyItemShop ( NET_MSG_GENERIC* nmg )
{
    if (!IsValidBody() || !nmg || nmg->dwSize!=sizeof(GLMSG::SNET_ITEMSHOP_ITEM_BUY)) return E_FAIL;
    const GLMSG::SNET_ITEMSHOP_ITEM_BUY* request=(const GLMSG::SNET_ITEMSHOP_ITEM_BUY*)nmg;
    GLMSG::SNET_ITEMSHOP_ITEM_BUY reply;
    reply.dwUserID=m_dwUserID;
    reply.bBuy=!RPARAM::bGameItemShop && request->dwUserID==m_dwUserID && request->bBuy;
    GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&reply);
    return RPARAM::bGameItemShop?E_FAIL:S_OK;
}
HRESULT GLChar::MsgItemShopOpen( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_OPEN_ITEMSHOP* NetMsg = ( GLMSG::SNETPC_OPEN_ITEMSHOP* ) nmg;

	if ( m_bItemShopOpen == NetMsg->bOpen ) return E_FAIL;

	m_bItemShopOpen = NetMsg->bOpen;

	GLMSG::SNETPC_OPEN_ITEMSHOP_BRD NetMsgBrd;
	NetMsgBrd.bOpen = m_bItemShopOpen;
	NetMsgBrd.dwGaeaID = m_dwGaeaID;
	SendMsgViewAround ( reinterpret_cast<NET_MSG_GENERIC*>(&NetMsgBrd) );
	GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgBrd );

	if ( !m_bItemShopOpen )		return S_OK;

	if ( GLGaeaServer::GetInstance().GetDBMan() )
	{
		CGetItemShop* pDbAction = new CGetItemShop (m_dwCharID);
		GLGaeaServer::GetInstance().GetDBMan()->AddJob ( pDbAction );
	}

	if ( GLGaeaServer::GetInstance().GetDBMan() )
	{
		CGetPoints* pDbAction = new CGetPoints ( m_dwCharID, m_dwUserID , m_dwClientID );
		GLGaeaServer::GetInstance().GetDBMan()->AddJob ( pDbAction );
	}

	return S_OK;
}
/* Add ItemShop, Ssodomain, 11-09-2023, End */
#ifdef USE_HACK_SHIELD
/*hackshield implementation, Juver, 2018/06/21 */
void GLChar::hs_client_callback( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_HS_CALLBACK *pnetmsg = (GLMSG::SNETPC_HS_CALLBACK *) nmg;

	CDebugSet::ToFileWithTime( "_hs_server_log.txt", "[%u] %s detected:%x  %s %s", m_dwCharID, m_szName, pnetmsg->type, pnetmsg->info, pnetmsg->file );

	GLGaeaServer::GetInstance().character_disconnect_request_char_id( m_dwCharID );
}

/*hackshield implementation, Juver, 2018/06/21 */
void GLChar::hs_client_close_request( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_HS_CALLBACK *pnetmsg = (GLMSG::SNETPC_HS_CALLBACK *) nmg;

	if( GLGaeaServer::GetInstance().IsEmulatorMode() )	return;

	CDebugSet::ToFileWithTime( "_hs_server_log.txt", "[%u] %s request close", m_dwCharID, m_szName );

	GLGaeaServer::GetInstance().character_disconnect_request_char_id( m_dwCharID );
}

#endif

/*Platinum Buff, 2025/03/26 */
HRESULT GLChar::MsgReqPlatinumBuff ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_PLATINUM_BUFF *pNetMsg = (GLMSG::SNETPC_REQ_PLATINUM_BUFF *)nmg;
	GLMSG::SNETPC_REQ_PLATINUM_BUFF_FB	MsgFB;

	m_nIndexType = pNetMsg->nIndex;
	m_dwDuration = pNetMsg->dwDuration;

	if( m_nIndexType <= 0 && m_nIndexType > 6 )
	{
		MsgFB.emFB = EM_PLATINUM_BUFF_FB_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return E_FAIL;
	}

	LONGLONG llGoldDurationCost = GLCONST_CHAR::llGoldDurationCost[m_dwDuration];
	DWORD dwPointDurationCost = GLCONST_CHAR::dwPointDurationCost[m_dwDuration];

	if( pNetMsg->bGold )
	{
		if( m_lnMoney < llGoldDurationCost )
		{
			MsgFB.emFB = EM_PLATINUM_BUFF_FB_NOMONEY;
			GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
			return E_FAIL;
		}
			
		if( m_lnMoney < 0 )
		{
			MsgFB.emFB = EM_PLATINUM_BUFF_FB_NOMONEY;
			GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
			return E_FAIL;
		}

		CheckMoneyUpdate( m_lnMoney, llGoldDurationCost, FALSE, "Platinum Buff" );
		m_bMoneyUpdate = TRUE;

		m_lnMoney -= llGoldDurationCost;
		
		GLMSG::SNETPC_UPDATE_MONEY NetMsgMoney;
		NetMsgMoney.lnMoney = m_lnMoney;
	//	NetMsgMoney.lnPremiumPoint = m_lnPremiumPoint;
	//	NetMsgMoney.dwPremium = m_dwPremiumPoints;
	//	NetMsgMoney.dwCombat = m_dwCombatPoints;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgMoney);
	}
	else
	{
		if( m_dwPPoints < dwPointDurationCost )
		{
			MsgFB.emFB = EM_PLATINUM_BUFF_FB_NOPOINT;
			GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
			return E_FAIL;
		}
			
		if( m_dwPPoints < 0 )
		{
			MsgFB.emFB = EM_PLATINUM_BUFF_FB_NOPOINT;
			GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
			return E_FAIL;
		}

		CSetPoints* pDbAction = new CSetPoints ( m_dwCharID, m_dwUserID, m_dwClientID, 1, -((int)dwPointDurationCost));
		GLDBMan* pDbMan = GLGaeaServer::GetInstance().GetDBMan ();
		if ( pDbMan ) pDbMan->AddJob ( pDbAction );	

		m_dwPPoints -= dwPointDurationCost;

		/*GLMSG::SNETPC_UPDATE_MONEY NetMsgMoney;
		NetMsgMoney.lnMoney = m_lnMoney;
		NetMsgMoney.lnPremiumPoint = m_lnPremiumPoint;
		NetMsgMoney.dwPremium = m_dwPremiumPoints;
		NetMsgMoney.dwCombat = m_dwCombatPoints;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgMoney);*/
	}

	DWORD dwDayCount = 0;
	switch( pNetMsg->dwDuration )
	{
	case 0:
		dwDayCount = 7;
		break;
	case 1:
		dwDayCount = 15;
		break;
	case 2:
		dwDayCount = 30;
		break;
	};
	
	const CTime cTIME_CUR = CTime::GetCurrentTime();
	CTimeSpan cAddDay (dwDayCount,0,0,0);
	CTime cExpiryDate = cTIME_CUR + cAddDay;
	
	m_bPlatinumUsing = true;
	m_tPlatinumExpiryTime = cExpiryDate.GetTime();

	PLATINUM_BUFF( m_nIndexType, m_dwDuration );

	MsgFB.emFB = EM_PLATINUM_BUFF_FB_OK;
	MsgFB.m_tPlatinumExpiryTime = m_tPlatinumExpiryTime;
	MsgFB.m_bPlatinumUsing = m_bPlatinumUsing;
	MsgFB.dwPlatinumAttack = m_dwPlatinumAttack;
	MsgFB.dwPlatinumDefense = m_dwPlatinumDefense;
	MsgFB.dwPlatinumShooting = m_dwPlatinumShooting;
	MsgFB.dwPlatinumMelee = m_dwPlatinumMelee;
	MsgFB.dwPlatinumEnergy = m_dwPlatinumEnergy;
	MsgFB.dwPlatinumHitrate = m_dwPlatinumHitrate;
	MsgFB.dwPlatinumAvoidrate = m_dwPlatinumAvoidrate;
	MsgFB.dwDuration = pNetMsg->dwDuration;
	MsgFB.nIndex = pNetMsg->nIndex;
	MsgFB.bGold = pNetMsg->bGold;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);

	return S_OK;
}