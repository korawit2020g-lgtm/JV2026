#include "stdafx.h"

#include "../Lib_Engine/Core//NSRProfile.h"
#include "../Lib_Engine/Core/NSROption.h"
#include "../Lib_Engine/Core/NSRGameGlobal.h"

#include "./DxGameStage.h"
#include "./DxGlobalStage.h"
#include "./DxParamSet.h"

#include "./G-Logic/GLGaeaClient.h"
#include "./G-Logic/GLClientGuard.h"
#include "./G-Logic/GLDungeonClient.h"
#include "./G-Logic/GLQUEST.h"
#include "./G-Logic/GLQUESTMAN.h"

#include "../Lib_ClientUI/Interface/UITextControl.h"
#include "../Lib_ClientUI/Interface/GameTextControl.h"
#include "../Lib_ClientUI/Interface/InnerInterface.h"
#include "../Lib_ClientUI/Interface/OuterInterface.h"
#include "../Lib_ClientUI/Interface/WaitServerDialogue.h"
#include "../Lib_ClientUI/Interface/ModalWindow.h"

#include "../Lib_Engine/Common/DXInputString.h"

#include "../Lib_Engine/DxCommon/DxInputDevice.h"
#include "../Lib_Engine/DxCommon/DxWeatherMan.h"
#include "../Lib_Engine/DxCommon/DxEnvironment.h"
#include "../Lib_Engine/DxCommon/DxGlowMan.h"
#include "../Lib_Engine/DxCommon/DxSceneGlow.h"
#include "../Lib_Engine/DxCommon/DxSurfaceTex.h"
#include "../Lib_Engine/DxCommon/DxPostProcess.h"
#include "../Lib_Engine/DxCommon/DxCubeMap.h"
#include "../Lib_Engine/DxCommon/DxSkyMan.h"
#include "../Lib_Engine/DxCommon/DxDynamicVB.h"	// 삭제 해야한다.
#include "../Lib_Engine/DxCommon/DxSurfaceTex.h"

#include "../Lib_Engine/DxEffect/DxEffectMan.h"
#include "../Lib_Engine/DxEffect/EffProj/DxEffProj.h"
#include "../Lib_Engine/DxEffect/Single/DxEffGroupPlayer.h"
#include "../Lib_Engine/DxEffect/Single/DxEffExtra.h"

#include "../Lib_Engine/Meshs/DxSkinAniControl.h"

/*pvp tyranny, Juver, 2017/08/24 */
#include "./G-Logic/GLPVPTyrannyClient.h"

/*school wars, Juver, 2018/01/19 */
#include "./G-Logic/GLPVPSchoolWarsClient.h"

/*pvp capture the flag, Juver, 2018/01/26 */
#include "./G-Logic/GLPVPCaptureTheFlagClient.h"

/* pvp club death match, Juver, 2020/11/23 */
#include "./G-Logic/PVPClubDeathMatchClient.h"

#include "./G-Logic/PVPPartyBattleGroundsClient.h"

/*woe Arc Development 08-06-2024*/
#include "./G-Logic/GLPVPWoeClient.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

void DxCharJoinData::ResetData ()
{
	m_bCharJoin = false;
	m_dwCharID = 0;

	m_dwClientID = 0;
	m_dwGaeaID = 0;
	m_sMapID = SNATIVEID(0,0);
	m_vPos = D3DXVECTOR3(0,0,0);

	m_dwPutOnItems = 0;
	m_dwNumInvenItem = 0;
	m_dwNumVNInvenItem = 0;
	m_dwNumSkill = 0;
	m_dwNumQuestProc = 0;
	m_dwNumQuestEnd = 0;
	m_dwChargeItem = 0;
	m_dwClubMember = 0;
	m_dwClubAlliance = 0;
	m_dwClubBattle = 0;
	m_dwItemCoolTime = 0;

	m_dwReceiveInvenItem = 0;
	m_dwReceiveVNInvenItem = 0;
	m_dwReceiveSkill = 0;
	m_dwReceiveQuestProc = 0;
	m_dwReceiveQuestEnd = 0;
	m_dwReceiveChargeItem = 0;
	m_dwReceiveClubMember = 0;
	m_dwReceiveClubAlliance = 0;
	m_dwReceiveClubBattle = 0;
	m_bReceiveClubInfo = false;
	m_dwReceiveItemCoolTime = 0;

	m_cCLUB.RESET();
	m_CharData2.Assign ( SCHARDATA2() );

	/*itemfood system, Juver, 2017/05/25 */
	m_bReceiveItemFood = false;

	/*activity system, Juver, 2017/10/30 */
	m_dwNumActivityProg = 0;
	m_dwNumActivityDone = 0;
	m_dwReceiveActivityProg = 0;
	m_dwReceiveActivityDone = 0;

	m_bReceivePersonalLock = false;

	/* pk combo, Juver, 2021/02/09 */
	m_bReceivePKComboCount = false;

	m_bReceiveCombatRecord = false;
	
	/*12-9-14, Battle Pass - CNDev*/
	m_dwNumBattlePassProg = 0;
	m_dwNumBattlePassDone = 0;
	m_dwReceiveBattlePassProg = 0;
	m_dwReceiveBattlePassDone = 0;

	m_dwNumBattlePassRewardData = 0;
	m_dwReceiveBattlePassRewardData = 0;
	/*12-16-24, daily login - CNDev*/
	m_dwNumDailyLoginData = 0;
	m_dwReceiveDailyLoginData = 0;
	
	/* Codex, Archie 02/16/24 */
	m_dwNumCodexProg = 0;
	m_dwNumCodexDone = 0;
	m_dwReceiveCodexProg = 0;
	m_dwReceiveCodexDone = 0;
}

DxGameStage::DxGameStage(void)
	: m_bUseInterface(TRUE)
{
}

DxGameStage::~DxGameStage(void)
{
}

HRESULT DxGameStage::ReSizeWindow ( WORD wWidth, WORD wHeight )
{
	//	Note : 인터페이스 초기화.
	//
	CInnerInterface::GetInstance().SetResolution (MAKELONG(wHeight,wWidth));

	//CInnerInterface::GetInstance().InvalidateDeviceObjects ();
	//CInnerInterface::GetInstance().RestoreDeviceObjects ( m_pd3dDevice );
	
	InvalidateDeviceObjects();
	RestoreDeviceObjects();

	return S_OK;
}

void DxGameStage::OnInitLogin ()
{
    GLDungeonClient::Get().Reset();
	m_CharJoinData.ResetData ();
}

void DxGameStage::SetSelectChar ( SCHARINFO_LOBBY *pCharInfo )
{
	m_CharJoinData.m_dwCharID = pCharInfo->m_dwCharID;
}

void DxGameStage::ResetCharJoinData ()
{
    GLDungeonClient::Get().Reset();
	m_CharJoinData.ResetData();
}

void DxGameStage::SetCharacterDead( BOOL bDead  )
{
	m_sGameStageInfo.bCharacterDead = bDead;

	if ( m_sGameStageInfo.bCharacterDead )
	{
		m_bUseInterface = TRUE;
	}
}

HRESULT DxGameStage::OneTimeSceneInit ( HWND hWnd, WORD wWidth, WORD wHeight, const char* szAppPath )
{
	GASSERT(hWnd);

	StringCchCopy ( m_szAppPath, MAX_PATH, szAppPath );
	m_hWnd = hWnd;

	GLGaeaClient::GetInstance().OneTimeSceneInit ( m_szAppPath, hWnd );

	return S_OK;
}

HRESULT DxGameStage::InitDeviceObjects ( LPDIRECT3DDEVICEQ pd3dDevice )
{
	GASSERT(pd3dDevice);

	HRESULT hr=S_OK;
	m_pd3dDevice = pd3dDevice;

	hr = m_pd3dDevice->GetDeviceCaps ( &m_d3dCaps );
	if ( FAILED(hr) )	return hr;

	WORD wWidth = 800;
	WORD wHeight = 600;

	//	Note : 현재해상도 받아오기.
	//
	LPDIRECT3DSURFACEQ pBackBuffer=NULL;
	m_pd3dDevice->GetBackBuffer ( 0, 0, D3DBACKBUFFER_TYPE_MONO, &pBackBuffer );

	if ( pBackBuffer )
	{
		pBackBuffer->GetDesc( &m_d3dsdBackBuffer );
		pBackBuffer->Release();

		wWidth = static_cast<WORD> ( m_d3dsdBackBuffer.Width );
		wHeight = static_cast<WORD> ( m_d3dsdBackBuffer.Height );
	}

	RGAME_GLOBAL::SETCHARID(m_CharJoinData.m_CharData2.m_szName);
	RPROFILE::Load ();
	DXPARAMSET::LOADDATA();

	//	Note : 인터페이스 초기화.
	//
	CInnerInterface::GetInstance().SetResolution(MAKELONG(wHeight,wWidth));
	CInnerInterface::GetInstance().OneTimeSceneInit();

	//	Note : 뷰포트.
	//
	DxViewPort::GetInstance().SetGameCamera ();
	D3DXVECTOR3 vFromPt		= D3DXVECTOR3( 0.0f, 70.0f, -70.0f );
	D3DXVECTOR3 vLookatPt	= D3DXVECTOR3( 0.0f, 0.0f, 0.0f );
	D3DXVECTOR3 vUpVec		= D3DXVECTOR3( 0.0f, 1.0f, 0.0f );
	DxViewPort::GetInstance().SetViewTrans ( vFromPt, vLookatPt, vUpVec );
	DxViewPort::GetInstance().SetActiveMap ( &GLGaeaClient::GetInstance() );

	hr = CInnerInterface::GetInstance().InitDeviceObjects ( m_pd3dDevice );
	GASSERT(!FAILED(hr)&&"CInnerInterface::GetInstance().InitDeviceObjects");
	if ( FAILED(hr) )	return hr;


	//	Note : 가이아클라이언트 초기화.
	//
	hr = GLGaeaClient::GetInstance().InitDeviceObjects ( m_pd3dDevice );
	GASSERT(!FAILED(hr)&&"GLGaeaClient::GetInstance().InitDeviceObjects");
	if ( FAILED(hr) )	return hr;

	//	Note : 캐릭터가 생성될 맵 생성.
	//
	SNATIVEID sMapID = m_CharJoinData.m_sMapID;
	hr = GLGaeaClient::GetInstance().SetActiveMap ( sMapID, m_CharJoinData.m_vPos );
	GASSERT(!FAILED(hr)&&"GLGaeaClient::GetInstance().SetActiveMap");
	if ( FAILED(hr) )	return hr;

	//	Note : 캐릭터를 맵상에 위치시킴.
	//
	NavigationMesh* pNavi = GLGaeaClient::GetInstance().GetActiveMap()->GetNaviMesh();
	GLCharacter* pCharacter = GLGaeaClient::GetInstance().GetCharacter();
	
	pCharacter->Create ( pNavi, &m_CharJoinData.m_CharData2, &m_CharJoinData.m_vPos, m_CharJoinData.m_dwGaeaID, m_pd3dDevice );
	pCharacter->m_sCLUB = m_CharJoinData.m_cCLUB;

	CInnerInterface::GetInstance().REFRESH_QUEST_WINDOW ();

#if defined( TH_PARAM ) 
	CInnerInterface::GetInstance().SetThaiCCafeClass( pCharacter->m_dwThaiCCafeClass );
#endif
	
	// 말레이시아 PC방 이벤트
#if defined( MYE_PARAM ) || defined(MY_PARAM)
	CInnerInterface::GetInstance().SetThaiCCafeClass( pCharacter->m_nMyCCafeClass );
#endif

	//	Note : 캐릭터 위치로 카메라 보냄.
	D3DXVECTOR3 vCamera = GLGaeaClient::GetInstance().GetCharacter()->GetPosition();
	vCamera.y += 10.0f;
	DxViewPort::GetInstance().CameraJump ( vCamera );

	CString strMiniMap;
	PLANDMANCLIENT pLandClient = GLGaeaClient::GetInstance().GetActiveMap();
	if ( pLandClient )
	{
		CString strText = GLGaeaClient::GetInstance().GetMapName ( pLandClient->GetMapID() );
		CInnerInterface::GetInstance().SetMiniMapInfo ( pLandClient->GetMapAxisInfo(), strText );
	}

	DxEffSinglePropGMan::GetInstance().LoadEffectGProp ( "Q.egp" );

	//	Note : InputString Off.
	//
	DXInputString::GetInstance().OffInput();

	return S_OK;
}

HRESULT DxGameStage::RestoreDeviceObjects ()
{
	HRESULT hr;
	LPDIRECT3DSURFACEQ pBackBuffer;
	m_pd3dDevice->GetBackBuffer ( 0, 0, D3DBACKBUFFER_TYPE_MONO, &pBackBuffer );

    pBackBuffer->GetDesc( &m_d3dsdBackBuffer );
    pBackBuffer->Release();

	//	Note : 뷰포트
	//
	DxViewPort::GetInstance().SetProjection ( D3DX_PI/4, (float)m_d3dsdBackBuffer.Width, 
		(float)m_d3dsdBackBuffer.Height, 5.0f, 1100.0f );
	
	hr = DxViewPort::GetInstance().SetViewPort ();
	if ( FAILED(hr) )	return hr;


	hr = GLGaeaClient::GetInstance().RestoreDeviceObjects ();
	if ( FAILED(hr) )	return hr;

	hr = CInnerInterface::GetInstance().RestoreDeviceObjects(m_pd3dDevice);
	if ( FAILED(hr) )	return hr;

	return S_OK;
}

HRESULT DxGameStage::InvalidateDeviceObjects ()
{
	HRESULT hr;
	hr = GLGaeaClient::GetInstance().InvalidateDeviceObjects ();
	if ( FAILED(hr) )	return hr;

	hr = CInnerInterface::GetInstance().InvalidateDeviceObjects();
	if ( FAILED(hr) )	return hr;

	return S_OK;
}

HRESULT DxGameStage::DeleteDeviceObjects ()
{
	HRESULT hr;
	RPROFILE::Save ();
	ROPTION::Save ();

	hr = GLGaeaClient::GetInstance().DeleteDeviceObjects ();
	if ( FAILED(hr) )	return hr;

	hr = CInnerInterface::GetInstance().DeleteDeviceObjects();
	if ( FAILED(hr) )	return hr;

	return S_OK;
}

HRESULT DxGameStage::FinalCleanup ()
{
	HRESULT hr;

	hr = CInnerInterface::GetInstance().FinalCleanup();
	if ( FAILED(hr) )	return hr;

	return S_OK;
}

HRESULT DxGameStage::FrameMove ( float m_fTime, float m_fElapsedTime )
{
	GLClientGuard::Tick( m_fElapsedTime );
	HRESULT hr;

	//if ( DxGlobalStage::GetInstance().GetBlockDetectState() )
	//{
	//	CInnerInterface::GetInstance().SetBlockProgramFound(true);

	//	static bool bCONSOLE_TEXT(false);
	//	if ( !bCONSOLE_TEXT )
	//	{
	//		bCONSOLE_TEXT = true;
	//		CInnerInterface::GetInstance().PrintConsoleText ( ID2GAMEINTEXT("BLOCK_PROGRAM_FOUND_CONSOLE") );
	//	}
	//}

	////	Note : 날씨 변화 강제 테스트.
	////
	//if ( DxInputDevice::GetInstance().GetKeyState(DIK_F6)&DXKEY_UP )
	//	DxWeatherMan::GetInstance()->SetCheckAuto	( !DxWeatherMan::GetInstance()->GetCheckAuto() );

	////	Note : 그림자 변화 강제 테스트.
	////
	//if ( DxInputDevice::GetInstance().GetKeyState(DIK_F5)&DXKEY_UP )
	//	DxShadowMap::GetInstance().SetShadowDetail	( (EMSHADOWDETAIL) ((DxShadowMap::GetInstance().GetShadowDetail()+1)%5) );

	// float 정확도 체크
	CheckControlfp();

	if ( DxInputDevice::GetInstance().GetKeyState(DIK_F12)&DXKEY_DOWN )
	{
		m_bUseInterface = !m_bUseInterface;
	}

	//	Note : 인터패이스 업대이트.
	//
	PROFILE_BEGIN("CInnerInterface::FrameMove");
	if( m_bUseInterface && CInnerInterface::GetInstance().IsDeviceObjectsReady() )
	{
		CInnerInterface::GetInstance().FrameMove(m_pd3dDevice, m_fTime, m_fElapsedTime);
	}
	PROFILE_END("CInnerInterface::FrameMove");

	hr = GLGaeaClient::GetInstance().FrameMove ( m_fTime, m_fElapsedTime, m_sGameStageInfo );
	if ( FAILED(hr) )	return hr;
    GLDungeonClient::Get().FrameMove(m_fElapsedTime);

	/*pvp tyranny, Juver, 2017/08/24 */
	PROFILE_BEGIN("GLPVPTyrannyClient::FrameMove");
	GLPVPTyrannyClient::GetInstance().FrameMove( m_fTime, m_fElapsedTime );
	PROFILE_END("GLPVPTyrannyClient::FrameMove");

	/*school wars, Juver, 2018/01/19 */
	PROFILE_BEGIN("GLPVPSchoolWarsClient::FrameMove");
	GLPVPSchoolWarsClient::GetInstance().FrameMove( m_fTime, m_fElapsedTime );
	PROFILE_END("GLPVPSchoolWarsClient::FrameMove");

	/*pvp capture the flag, Juver, 2018/01/26 */
	PROFILE_BEGIN("GLPVPCaptureTheFlagClient::FrameMove");
	GLPVPCaptureTheFlagClient::GetInstance().FrameMove( m_fTime, m_fElapsedTime );
	PROFILE_END("GLPVPCaptureTheFlagClient::FrameMove");

	/* pvp club death match, Juver, 2020/11/23 */
	PROFILE_BEGIN("PVPClubDeathMatchClient::FrameMove");
	PVPClubDeathMatchClient::GetInstance().FrameMove( m_fTime, m_fElapsedTime );
	PROFILE_END("PVPClubDeathMatchClient::FrameMove");

	PROFILE_BEGIN("PVPClubDeathMatchClient::FrameMove");
	PVPPBG::ManagerClient::GetInstance().FrameMove( m_fTime, m_fElapsedTime );
	PROFILE_END("PVPClubDeathMatchClient::FrameMove");

	//	Note : 케릭터 이동에 따른 카메라 제어.
	//
	D3DXVECTOR3 vCamera = GLGaeaClient::GetInstance().GetCharacter()->GetPosition();
	vCamera.y += 10.0f;
	DxViewPort::GetInstance().CameraJump ( vCamera );
	
	/*woe Arc Development 08-06-2024*/
	PROFILE_BEGIN("GLPVPWoeClient::FrameMove");
	GLPVPWoeClient::GetInstance().FrameMove(m_fTime, m_fElapsedTime);
	PROFILE_END("GLPVPWoeClient::FrameMove");

	// Note : 화면 효과
	DxEffProjMan::GetInstance().FrameMove( m_fElapsedTime );

	//CDebugSet::ToView ( 0, 11, "ime composition : %d", DXInputString::GetInstance().CheckComposition() );

	return S_OK;
}

HRESULT DxGameStage::Render ()
{
	HRESULT hr;
	CLIPVOLUME &CV = DxViewPort::GetInstance().GetClipVolume ();

	//	Note : 날씨 메니져
	//
	PROFILE_BEGIN2("Weather Render_Prev");
	DxWeatherMan::GetInstance()->Render_Prev ( m_pd3dDevice );
	PROFILE_END2("Weather Render_Prev");

	PROFILE_BEGIN2("Environment Render");
	DxEnvironment::GetInstance().Render ( m_pd3dDevice, NULL, GLGaeaClient::GetInstance().GetActiveMap()->GetLandMan() );
	PROFILE_END2("Environment Render");

	//	Note : 지형 랜더.
	//
	if ( m_d3dCaps.RasterCaps & D3DPRASTERCAPS_FOGVERTEX )		m_pd3dDevice->SetRenderState ( D3DRS_FOGENABLE, TRUE );

	//	Note : 지형, 캐릭터, 캐릭터 그림자, 캐릭터 반사.
	PROFILE_BEGIN2("GLGaeaClient::Render");
	hr = GLGaeaClient::GetInstance().Render ( CV, m_sGameStageInfo  );
	PROFILE_END2("GLGaeaClient::Render");
	if ( FAILED(hr) )	return hr;

	//	Note : 지형에 관련된 효과 랜더, 하늘 랜더.
	PROFILE_BEGIN2("GLGaeaClient::RenderEff");
	GLGaeaClient::GetInstance().RenderEff ( CV );
	PROFILE_END2("GLGaeaClient::RenderEff");

	//	Note : 효과
	PROFILE_BEGIN2("DxEffGroupPlayer::Render");
	DxEffGroupPlayer::GetInstance().Render ( m_pd3dDevice );
	PROFILE_END2("DxEffGroupPlayer::Render");

	PROFILE_BEGIN2("DxEffExtra::Render");
	DxEffExtra::GetInstance().Render ( m_pd3dDevice );
	PROFILE_END2("DxEffExtra::Render");

	// Note : 최적화한 Eff
	OPTMManager::GetInstance().Render( m_pd3dDevice );

	PROFILE_BEGIN2("GLGaeaClient::RenderPickAlpha");
	GLGaeaClient::GetInstance().RenderPickAlpha( CV );
	PROFILE_END2("GLGaeaClient::RenderPickAlpha");

	if ( m_d3dCaps.RasterCaps & D3DPRASTERCAPS_FOGVERTEX )		m_pd3dDevice->SetRenderState ( D3DRS_FOGENABLE, FALSE );

	//	Note : 날씨 메니져
	//
	PROFILE_BEGIN2("Weather Render");
	DxWeatherMan::GetInstance()->Render ( m_pd3dDevice );
	PROFILE_END2("Weather Render");

	//	Note : 큐브 텍스쳐 렌더링..!!
	//
	DxCubeMap::GetInstance().Render ( m_pd3dDevice );

	//	Note : 글로우 처리를 하기위해 사용 한다.
	//
	
	//	Note : Glow 
	DxGlowMan::GetInstance().RenderTex ( m_pd3dDevice );
	DxGlowMan::GetInstance().Render ( m_pd3dDevice );
	DxGlowMan::GetInstance().RenderBURN( m_pd3dDevice );

	//	Note : Wave 되야 하는것을 저장후 마지막으로 뿌린다.
	//
	PROFILE_BEGIN2("DxEnvironment::UserToRefraction()");
	DxEnvironment::GetInstance().UserToRefraction ( m_pd3dDevice );
	PROFILE_END2("DxEnvironment::UserToRefraction()");
	
	PROFILE_BEGIN2("DxEnvironment::RenderWave()");
	DxEnvironment::GetInstance().RenderWave ( m_pd3dDevice, DxEffectMan::GetInstance().GetBumpTexture() );
	PROFILE_END2("DxEnvironment::RenderWave()");

	// Note : 후처리
	DxPostProcess::GetInstance().Render( m_pd3dDevice );

	// Note : 화면 효과
	DxEffProjMan::GetInstance().Render( m_pd3dDevice );

    // All visible 3D categories contribute their existing highlight colors.
    // Run after effects/projections and before the interface is drawn.
    if (DxGlowMan::GetInstance().IsOptionEnable() && DxSurfaceTex::GetInstance().IsEnable())
    {
        D3DVIEWPORT9 glowViewport;
        const bool hasViewport=SUCCEEDED(m_pd3dDevice->GetViewport(&glowViewport));
        const HRESULT sceneGlow=DxSceneGlow::GetInstance().RenderHighlights(
            m_pd3dDevice,DxSurfaceTex::GetInstance().m_pGlowSuf_SRC);
        if (sceneGlow==S_OK)
        {
            DxGlowMan::GetInstance().SetGlowON();
            DxGlowMan::GetInstance().RenderTex(m_pd3dDevice);
            DxGlowMan::GetInstance().Render(m_pd3dDevice);
        }
        else if (FAILED(sceneGlow))
        {
            static bool reported=false;
            if (!reported)
            {
                CDebugSet::ToFileWithTime("GlowSceneDiag.txt","Scene glow unavailable hr=0x%08X",sceneGlow);
                reported=true;
            }
        }
        if (hasViewport) m_pd3dDevice->SetViewport(&glowViewport);
    }

    // Modern post-processing pass (CAS sharpen + ACES filmic tone + vibrance + subtle vignette)
    // Runs on the 3D scene before UI so menus and Thai text remain crisp and untouched.
    if ( ROPTION::bPost )
    {
        DxSceneGlow::GetInstance().RenderModernLook( m_pd3dDevice );
    }

	PROFILE_BEGIN2("CInnerInterface Render");
	if( m_bUseInterface && CInnerInterface::GetInstance().IsDeviceObjectsReady() )
	{
		CInnerInterface::GetInstance().Render ( m_pd3dDevice );
	}
	PROFILE_END2("CInnerInterface Render");

	return S_OK;
}

void DxGameStage::MsgProcess ( NET_MSG_GENERIC* nmg )
{
	switch ( nmg->nType )
	{
	case NET_MSG_LOBBY_CHAR_JOIN:
		{
			GLMSG::SNETLOBBY_CHARJOIN *pCharJoin = (GLMSG::SNETLOBBY_CHARJOIN *) nmg;
			if ( m_CharJoinData.m_dwCharID != pCharJoin->Data.m_dwCharID )	return;

			m_CharJoinData.m_bCharJoin = true;
			m_CharJoinData.m_dwClientID = pCharJoin->dwClientID;
			m_CharJoinData.m_dwGaeaID = pCharJoin->dwGaeaID;
			m_CharJoinData.m_sMapID = pCharJoin->sMapID;
			m_CharJoinData.m_vPos = pCharJoin->vPos;

			m_CharJoinData.m_CharData2.GETCHARDATA() = pCharJoin->Data;

			StringCchCopy ( m_CharJoinData.m_CharData2.m_szUID , USR_ID_LENGTH+1, pCharJoin->szUserID );

			m_CharJoinData.m_CharData2.m_wSKILLQUICK_ACT = pCharJoin->wSKILLQUICK_ACT;
			memcpy ( m_CharJoinData.m_CharData2.m_sSKILLQUICK, pCharJoin->sSKILLQUICK, sizeof(SNATIVEID)*EMSKILLQUICK_SIZE );
			memcpy ( m_CharJoinData.m_CharData2.m_sACTIONQUICK, pCharJoin->sACTIONQUICK, sizeof(SACTION_SLOT)*EMACTIONQUICK_SIZE );

			m_CharJoinData.m_dwNumInvenItem = pCharJoin->dwNumInvenItems;
#if defined(VN_PARAM) //vietnamtest%%%
			m_CharJoinData.m_dwNumVNInvenItem = pCharJoin->dwNumVNInvenItems;
#endif

			m_CharJoinData.m_dwNumSkill = pCharJoin->dwNumSkill;
			m_CharJoinData.m_dwNumQuestProc = pCharJoin->dwNumQuestProc;
			m_CharJoinData.m_dwNumQuestEnd = pCharJoin->dwNumQuestEnd;
			m_CharJoinData.m_dwChargeItem = pCharJoin->dwChargeItem;
			m_CharJoinData.m_dwItemCoolTime = pCharJoin->dwItemCoolTime;
			
			/*activity system, Juver, 2017/10/30 */
			m_CharJoinData.m_dwNumActivityProg = pCharJoin->dwNumActivityProg;
			m_CharJoinData.m_dwNumActivityDone = pCharJoin->dwNumActivityDone;


			/*12-9-14, Battle Pass - CNDev*/
			m_CharJoinData.m_dwNumBattlePassProg = pCharJoin->dwNumBattlePassProg;
			m_CharJoinData.m_dwNumBattlePassDone = pCharJoin->dwNumBattlePassDone;
			m_CharJoinData.m_dwNumBattlePassRewardData = pCharJoin->dwNumBattlePassRewardData;
			m_CharJoinData.m_CharData2.m_sStartMapID = pCharJoin->sStartMapID;
			m_CharJoinData.m_CharData2.m_dwStartGate = pCharJoin->dwStartGate;
			m_CharJoinData.m_CharData2.m_sLastCallMapID = pCharJoin->sLastCallMapID;
			m_CharJoinData.m_CharData2.m_vLastCallPos = pCharJoin->vLastCallPos;
			m_CharJoinData.m_CharData2.m_dwThaiCCafeClass = pCharJoin->dwThaiCCafeClass;
			m_CharJoinData.m_CharData2.m_nMyCCafeClass	  = pCharJoin->nMyCCafeClass;	// 말레이시아 PC방 이벤트
			/*12-16-24, daily login - CNDev*/
			m_CharJoinData.m_dwNumDailyLoginData = pCharJoin->dwNumDailyLoginData;
			
			/* Codex, Archie 02/16/24 */
			m_CharJoinData.m_dwNumCodexProg = pCharJoin->dwNumCodexProg;
			m_CharJoinData.m_dwNumCodexDone = pCharJoin->dwNumCodexDone;

#if defined(_RELEASED) || defined(TW_PARAM) || defined(TH_PARAM) || defined(HK_PARAM) // ***Tracing Log print
			m_CharJoinData.m_CharData2.m_bTracingUser  = pCharJoin->bTracingChar;
#endif

			CDebugSet::ToListView ( "NET_MSG_LOBBY_CHAR_JOIN" );

			if ( m_CharJoinData.CheckReceive() )
			{
				NET_MSG_GENERIC nmg = { sizeof(NET_MSG_GENERIC), NET_MSG_LOBBY_GAME_COMPLETE };
				COuterInterface::GetInstance().MsgProcess ( &nmg );
			}

			DxSkinAniControl::m_bBIGHEAD = pCharJoin->bBIGHEAD;			
		}
		break;

	case NET_MSG_LOBBY_CHAR_PUTON:
		{
			GLMSG::SNETLOBBY_CHARPUTON *pCharJoin = (GLMSG::SNETLOBBY_CHARPUTON *) nmg;

			m_CharJoinData.m_dwPutOnItems = SLOT_TSIZE;
			memcpy ( m_CharJoinData.m_CharData2.m_PutOnItems, pCharJoin->PutOnItems, sizeof(SITEMCUSTOM)*SLOT_TSIZE );
		}
		break;
	case NET_MSG_LOBBY_CHAR_PUTON_EX:
		{
			GLMSG::SNETLOBBY_CHARPUTON_EX *pCharJoin = (GLMSG::SNETLOBBY_CHARPUTON_EX *) nmg;

			m_CharJoinData.m_dwPutOnItems++;
			m_CharJoinData.m_CharData2.m_PutOnItems[pCharJoin->nSlot] = pCharJoin->PutOnItem;
		}	
		break;

	case NET_MSG_LOBBY_CHAR_ITEM:
		{
			GLMSG::SNETLOBBY_INVENITEM *pNetInvenItem = (GLMSG::SNETLOBBY_INVENITEM *) nmg;
			SINVENITEM &InvenItem = pNetInvenItem->Data;

			++m_CharJoinData.m_dwReceiveInvenItem;
			GLInventory &cInventory = m_CharJoinData.m_CharData2.m_cInventory;
			BOOL bOk = cInventory.InsertItem ( InvenItem.sItemCustom, InvenItem.wPosX, InvenItem.wPosY, true );

			CDebugSet::ToListView ( "NET_MSG_LOBBY_CHAR_ITEM" );
			if ( m_CharJoinData.CheckReceive() )
			{
				NET_MSG_GENERIC nmg = { sizeof(NET_MSG_GENERIC), NET_MSG_LOBBY_GAME_COMPLETE };
				COuterInterface::GetInstance().MsgProcess ( &nmg );
			}
		}
		break;

#if defined(VN_PARAM) //vietnamtest%%%
	case NET_MSG_LOBBY_CHAR_VIETNAM_ITEM:
		{
			GLMSG::SNETLOBBY_VIETNAM_INVENITEM *pNetInvenItem = (GLMSG::SNETLOBBY_VIETNAM_INVENITEM *) nmg;
			SINVENITEM &InvenItem = pNetInvenItem->Data;

			++m_CharJoinData.m_dwReceiveVNInvenItem;
			GLInventory &cInventory = m_CharJoinData.m_CharData2.m_cVietnamInventory;
			BOOL bOk = cInventory.InsertItem ( InvenItem.sItemCustom, InvenItem.wPosX, InvenItem.wPosY, true );

			CDebugSet::ToListView ( "NET_MSG_LOBBY_CHAR_VIETNAM_ITEM" );
			if ( m_CharJoinData.CheckReceive() )
			{
				NET_MSG_GENERIC nmg = { sizeof(NET_MSG_GENERIC), NET_MSG_LOBBY_GAME_COMPLETE };
				COuterInterface::GetInstance().MsgProcess ( &nmg );
			}
		}
		break;
#endif

	case NET_MSG_LOBBY_CHAR_SKILL:
		{
			GLMSG::SNETLOBBY_CHARSKILL *pNetMsg = (GLMSG::SNETLOBBY_CHARSKILL *) nmg;
			
			m_CharJoinData.m_dwReceiveSkill += pNetMsg->wNum;
			for ( WORD i=0; i<pNetMsg->wNum; ++i )
			{
				m_CharJoinData.m_CharData2.m_ExpSkills.insert ( std::make_pair ( pNetMsg->sSKILL[i].sNativeID.dwID, pNetMsg->sSKILL[i] ) );
			}

			CDebugSet::ToListView ( "NET_MSG_LOBBY_CHAR_SKILL" );
			if ( m_CharJoinData.CheckReceive() )
			{
				NET_MSG_GENERIC nmg = { sizeof(NET_MSG_GENERIC), NET_MSG_LOBBY_GAME_COMPLETE };
				COuterInterface::GetInstance().MsgProcess ( &nmg );
			}
		}
		break;

	case NET_MSG_LOBBY_QUEST_END:
		{
			GLMSG::SNETLOBBY_QUEST_END *pNetMsg = (GLMSG::SNETLOBBY_QUEST_END *) nmg;

			//	Note : 버퍼 생성.
			//
			CByteStream sByteStream;
			sByteStream.WriteBuffer ( pNetMsg->arraySTREAM, pNetMsg->dwLengthStream );
			
			//	Note : 퀘스트 생성.
			//
			GLQUESTPROG sQUEST_PROG_END;
			sQUEST_PROG_END.GET_BYBUFFER ( sByteStream );

			//	Note : 리스트에 등록.
			//
			
			GLQuestPlay::MAPQUEST& mapQUEST = m_CharJoinData.m_CharData2.m_cQuestPlay.GetQuestEnd();
			if ( m_CharJoinData.m_CharData2.m_cQuestPlay.InsertEnd ( sQUEST_PROG_END ) )
			{
				// 성공 할때 증가
				++m_CharJoinData.m_dwReceiveQuestEnd;
			}

			if ( m_CharJoinData.CheckReceive() )
			{
				NET_MSG_GENERIC nmg = { sizeof(NET_MSG_GENERIC), NET_MSG_LOBBY_GAME_COMPLETE };
				COuterInterface::GetInstance().MsgProcess ( &nmg );
			}
		}
		break;

	case NET_MSG_LOBBY_QUEST_PROG:
		{
			GLMSG::SNETLOBBY_QUEST_PROG *pNetMsg = (GLMSG::SNETLOBBY_QUEST_PROG *) nmg;
		
			CByteStream sByteStream;
			sByteStream.WriteBuffer ( pNetMsg->arraySTREAM, pNetMsg->dwLengthStream );
			
			//	Note : 퀘스트 생성.
			//
			GLQUESTPROG sQUEST_PROG_NEW;
			sQUEST_PROG_NEW.GET_BYBUFFER ( sByteStream );

			//	Note : 리스트에 등록.
			//
			
			GLQuestPlay::MAPQUEST& mapQUEST = m_CharJoinData.m_CharData2.m_cQuestPlay.GetQuestProc();
			if ( m_CharJoinData.m_CharData2.m_cQuestPlay.InsertProc ( sQUEST_PROG_NEW ) )
			{
				++m_CharJoinData.m_dwReceiveQuestProc;
			}

			if ( m_CharJoinData.CheckReceive() )
			{
				NET_MSG_GENERIC nmg = { sizeof(NET_MSG_GENERIC), NET_MSG_LOBBY_GAME_COMPLETE };
				COuterInterface::GetInstance().MsgProcess ( &nmg );
			}
		}
		break;

	case NET_MSG_LOBBY_CHARGE_ITEM:
		{
			GLMSG::SNETLOBBY_CHARGE_ITEM *pNetMsg = (GLMSG::SNETLOBBY_CHARGE_ITEM *) nmg;

			++m_CharJoinData.m_dwReceiveChargeItem;
			m_CharJoinData.m_CharData2.ADDSHOPPURCHASE ( pNetMsg->szPurKey, pNetMsg->nidITEM );

			if ( m_CharJoinData.CheckReceive() )
			{
				NET_MSG_GENERIC nmg = { sizeof(NET_MSG_GENERIC), NET_MSG_LOBBY_GAME_COMPLETE };
				COuterInterface::GetInstance().MsgProcess ( &nmg );
			}
		}
		break;

	case NET_MSG_LOBBY_ITEM_COOLTIME:
		{
			GLMSG::SNETLOBBY_ITEM_COOLTIME *pNetMsg = (GLMSG::SNETLOBBY_ITEM_COOLTIME *) nmg;
			
			m_CharJoinData.m_dwReceiveItemCoolTime += pNetMsg->dwNum;
			for ( WORD i=0; i<pNetMsg->dwNum; ++i )
			{
				ITEM_COOLTIME& sCoolTime = pNetMsg->sItemCoolTime[i];
				if ( pNetMsg->emCoolType == EMCOOL_ITEMID )
				{
					m_CharJoinData.m_CharData2.m_mapCoolTimeID[sCoolTime.dwCoolID] = sCoolTime;
				}
				else if ( pNetMsg->emCoolType == EMCOOL_ITEMTYPE )
				{
					m_CharJoinData.m_CharData2.m_mapCoolTimeType[sCoolTime.dwCoolID] = sCoolTime;
				}
			}

			CDebugSet::ToListView ( "NET_MSG_LOBBY_ITEM_COOLTIME" );
			if ( m_CharJoinData.CheckReceive() )
			{
				NET_MSG_GENERIC nmg = { sizeof(NET_MSG_GENERIC), NET_MSG_LOBBY_GAME_COMPLETE };
				COuterInterface::GetInstance().MsgProcess ( &nmg );
			}
		}
		break;

	case NET_MSG_LOBBY_CLUB_INFO:
		{
			GLMSG::SNETLOBBY_CLUB_INFO *pNetMsg = (GLMSG::SNETLOBBY_CLUB_INFO *) nmg;
			m_CharJoinData.m_cCLUB.m_dwID = pNetMsg->dwClubID;
			StringCchCopy ( m_CharJoinData.m_cCLUB.m_szName, CHAR_SZNAME, pNetMsg->szClubName );

			m_CharJoinData.m_cCLUB.m_dwMasterID = pNetMsg->dwMasterID;
			StringCchCopy ( m_CharJoinData.m_cCLUB.m_szMasterName, CHAR_SZNAME, pNetMsg->szMasterName );
			m_CharJoinData.m_cCLUB.m_dwCDCertifior = pNetMsg->dwCDCertifior;

			m_CharJoinData.m_cCLUB.m_dwRank = pNetMsg->dwRank;
			m_CharJoinData.m_cCLUB.m_dwMarkVER = pNetMsg->dwMarkVER;

			m_CharJoinData.m_cCLUB.m_tOrganize = pNetMsg->tOrganize;
			m_CharJoinData.m_cCLUB.m_tDissolution = pNetMsg->tDissolution;

			StringCchCopy ( m_CharJoinData.m_cCLUB.m_szNotice, EMCLUB_NOTICE_LEN+1, pNetMsg->szNotice );

			m_CharJoinData.m_cCLUB.m_dwBattleWin = pNetMsg->dwBattleWin;
			m_CharJoinData.m_cCLUB.m_dwBattleLose = pNetMsg->dwBattleLose;
			m_CharJoinData.m_cCLUB.m_dwBattleDraw = pNetMsg->dwBattleDraw;

			m_CharJoinData.m_cCLUB.m_dwAllianceBattleWin = pNetMsg->dwAllianceBattleWin;
			m_CharJoinData.m_cCLUB.m_dwAllianceBattleLose = pNetMsg->dwAllianceBattleLose;
			m_CharJoinData.m_cCLUB.m_dwAllianceBattleDraw = pNetMsg->dwAllianceBattleDraw;

			//	Note : 클럽 멤버원 지정.
			m_CharJoinData.m_bReceiveClubInfo = true;
			m_CharJoinData.m_dwClubMember = pNetMsg->dwMEMBER_NUM;
			m_CharJoinData.m_dwClubAlliance = pNetMsg->dwALLIANCE_NUM;
			m_CharJoinData.m_dwClubBattle = pNetMsg->dwBATTLE_NUM;

			m_CharJoinData.m_cCLUB.m_dwAlliance = pNetMsg->dwAlliance;

			if ( m_CharJoinData.CheckReceive() )
			{
				NET_MSG_GENERIC nmg = { sizeof(NET_MSG_GENERIC), NET_MSG_LOBBY_GAME_COMPLETE };
				COuterInterface::GetInstance().MsgProcess ( &nmg );
			}
		}
		break;

	case NET_MSG_LOBBY_CLUB_MEMBER:
		{
			GLMSG::SNETLOBBY_CLUB_MEMBER *pNetMsg = (GLMSG::SNETLOBBY_CLUB_MEMBER *) nmg;

			m_CharJoinData.m_dwReceiveClubMember += pNetMsg->dwMemberNum;
			for ( DWORD i=0; i<pNetMsg->dwMemberNum; ++i )
			{
				m_CharJoinData.m_cCLUB.AddMember ( pNetMsg->sMEMBER[i].dwID, pNetMsg->sMEMBER[i].szMember, pNetMsg->sMEMBER[i].dwFlag ); 
			}

			if ( m_CharJoinData.CheckReceive() )
			{
				NET_MSG_GENERIC nmg = { sizeof(NET_MSG_GENERIC), NET_MSG_LOBBY_GAME_COMPLETE };
				COuterInterface::GetInstance().MsgProcess ( &nmg );
			}
		}
		break;

	case NET_MSG_LOBBY_CLUB_ALLIANCE:
		{
			GLMSG::SNETLOBY_CLUB_ANCE_2CLT *pNetMsg = (GLMSG::SNETLOBY_CLUB_ANCE_2CLT *) nmg;

			m_CharJoinData.m_dwReceiveClubAlliance += pNetMsg->dwAllianceNum;
			for ( DWORD i=0; i<pNetMsg->dwAllianceNum; ++i )
			{
				m_CharJoinData.m_cCLUB.AddAlliance ( pNetMsg->sALLIANCE[i].m_dwID, pNetMsg->sALLIANCE[i].m_szName ); 
			}

			if ( m_CharJoinData.CheckReceive() )
			{
				NET_MSG_GENERIC nmg = { sizeof(NET_MSG_GENERIC), NET_MSG_LOBBY_GAME_COMPLETE };
				COuterInterface::GetInstance().MsgProcess ( &nmg );
			}
		}
		break;

	case NET_MSG_LOBBY_CLUB_BATTLE:
		{
			GLMSG::SNETLOBBY_CLUB_BATTLE *pNetMsg = (GLMSG::SNETLOBBY_CLUB_BATTLE *) nmg;

			m_CharJoinData.m_dwReceiveClubBattle += pNetMsg->dwBattleNum;
			GLCLUBBATTLE sBattle;

			for ( DWORD i=0; i<pNetMsg->dwBattleNum; ++i )
			{
				sBattle = pNetMsg->sBATTLE[i];
				m_CharJoinData.m_cCLUB.ADDBATTLECLUB ( sBattle ); 
			}

			if ( m_CharJoinData.CheckReceive() )
			{
				NET_MSG_GENERIC nmg = { sizeof(NET_MSG_GENERIC), NET_MSG_LOBBY_GAME_COMPLETE };
				COuterInterface::GetInstance().MsgProcess ( &nmg );
			}
		}
		break;

		/*itemfood system, Juver, 2017/05/25 */
	case NET_MSG_LOBBY_CHAR_ITEMFOOD:
		{
			GLMSG::SNETLOBBY_ITEMFOOD *pNetMsg = (GLMSG::SNETLOBBY_ITEMFOOD *) nmg;

			for( int i=0; i<FITEMFACT_SIZE; ++i )
			{
				m_CharJoinData.m_CharData2.m_sFITEMFACT[i] = pNetMsg->sFITEMFACT[i];
			}

			m_CharJoinData.m_bReceiveItemFood = true;

			CDebugSet::ToListView ( "NET_MSG_LOBBY_CHAR_ITEMFOOD" );
			if ( m_CharJoinData.CheckReceive() )
			{
				NET_MSG_GENERIC nmg = { sizeof(NET_MSG_GENERIC), NET_MSG_LOBBY_GAME_COMPLETE };
				COuterInterface::GetInstance().MsgProcess ( &nmg );
			}
		}break;

		/*activity system, Juver, 2017/10/30 */
	case NET_MSG_LOBBY_CHAR_ACTIVITY_PROG:
		{
			GLMSG::SNETLOBBY_ACTIVITY_PROG *pNetMsg = (GLMSG::SNETLOBBY_ACTIVITY_PROG *) nmg;

			m_CharJoinData.m_dwReceiveActivityProg += pNetMsg->dwNum;
			for ( DWORD i=0; i<pNetMsg->dwNum; ++i )
			{
				m_CharJoinData.m_CharData2.m_mapActivityProg.insert ( std::make_pair ( pNetMsg->sActivity[i].dwActivityID, pNetMsg->sActivity[i] ) );
			}

			CDebugSet::ToListView ( "NET_MSG_LOBBY_CHAR_ACTIVITY_PROG" );
			if ( m_CharJoinData.CheckReceive() )
			{
				NET_MSG_GENERIC nmg = { sizeof(NET_MSG_GENERIC), NET_MSG_LOBBY_GAME_COMPLETE };
				COuterInterface::GetInstance().MsgProcess ( &nmg );
			}
		}break;

		/*activity system, Juver, 2017/10/30 */
	case NET_MSG_LOBBY_CHAR_ACTIVITY_DONE:
		{
			GLMSG::SNETLOBBY_ACTIVITY_DONE *pNetMsg = (GLMSG::SNETLOBBY_ACTIVITY_DONE *) nmg;

			m_CharJoinData.m_dwReceiveActivityDone += pNetMsg->dwNum;
			for ( DWORD i=0; i<pNetMsg->dwNum; ++i )
			{
				m_CharJoinData.m_CharData2.m_mapActivityDone.insert ( std::make_pair ( pNetMsg->sActivity[i].dwActivityID, pNetMsg->sActivity[i] ) );
			}

			CDebugSet::ToListView ( "NET_MSG_LOBBY_CHAR_ACTIVITY_DONE" );
			if ( m_CharJoinData.CheckReceive() )
			{
				NET_MSG_GENERIC nmg = { sizeof(NET_MSG_GENERIC), NET_MSG_LOBBY_GAME_COMPLETE };
				COuterInterface::GetInstance().MsgProcess ( &nmg );
			}
		}break;
		
		/*12-9-14, Battle Pass - CNDev*/
	case NET_MSG_LOBBY_CHAR_BATTLEPASS_PROG:
		{
			GLMSG::SNETLOBBY_BATTLEPASS_PROG *pNetMsg = (GLMSG::SNETLOBBY_BATTLEPASS_PROG *) nmg;

			m_CharJoinData.m_dwReceiveBattlePassProg += pNetMsg->dwNum;
			for ( DWORD i=0; i<pNetMsg->dwNum; ++i )
			{
				m_CharJoinData.m_CharData2.m_mapBattlePassProg.insert ( std::make_pair ( pNetMsg->sBattlePass[i].dwBattlePassID, pNetMsg->sBattlePass[i] ) );
			}

			CDebugSet::ToListView ( "SNETLOBBY_BATTLEPASS_PROG" );
			if ( m_CharJoinData.CheckReceive() )
			{
				NET_MSG_GENERIC nmg = { sizeof(NET_MSG_GENERIC), NET_MSG_LOBBY_GAME_COMPLETE };
				COuterInterface::GetInstance().MsgProcess ( &nmg );
			}
		}break;

	case NET_MSG_LOBBY_CHAR_BATTLEPASS_DONE:
		{
			GLMSG::SNETLOBBY_BATTLEPASS_DONE *pNetMsg = (GLMSG::SNETLOBBY_BATTLEPASS_DONE *) nmg;

			m_CharJoinData.m_dwReceiveBattlePassDone += pNetMsg->dwNum;
			for ( DWORD i=0; i<pNetMsg->dwNum; ++i )
			{
				m_CharJoinData.m_CharData2.m_mapBattlePassDone.insert ( std::make_pair ( pNetMsg->sBattlePass[i].dwBattlePassID, pNetMsg->sBattlePass[i] ) );
			}

			CDebugSet::ToListView ( "SNETLOBBY_BATTLEPASS_DONE" );
			if ( m_CharJoinData.CheckReceive() )
			{
				NET_MSG_GENERIC nmg = { sizeof(NET_MSG_GENERIC), NET_MSG_LOBBY_GAME_COMPLETE };
				COuterInterface::GetInstance().MsgProcess ( &nmg );
			}
		}break;

	case NET_MSG_LOBBY_CHAR_BATTLEPASS_REWARD_DATA:
		{
			GLMSG::SNETLOBBY_BATTLEPASS_REWARD_DATA *pNetMsg = (GLMSG::SNETLOBBY_BATTLEPASS_REWARD_DATA *) nmg;

			m_CharJoinData.m_dwReceiveBattlePassRewardData += pNetMsg->dwNum;
			for ( WORD i=0; i<pNetMsg->dwNum; ++i )
			{
				m_CharJoinData.m_CharData2.m_mapBattlePassReward.insert ( std::make_pair ( pNetMsg->sBattlePass[i].dwLevel, pNetMsg->sBattlePass[i] ) );
			}

			CDebugSet::ToListView ( "SNETLOBBY_BATTLEPASS_REWARD_DATA" );

			if ( m_CharJoinData.CheckReceive() )
			{
				NET_MSG_GENERIC nmg = { sizeof(NET_MSG_GENERIC), NET_MSG_LOBBY_GAME_COMPLETE };
				COuterInterface::GetInstance().MsgProcess ( &nmg );
			}
		}
		break;

		/* personal lock system, Juver, 2019/12/06 */
	case NET_MSG_LOBBY_CHAR_INFO_PERSONAL_LOCK:
		{
			GLMSG::SNETLOBBY_CHAR_INFO_PERSONAL_LOCK *pNetMsg = (GLMSG::SNETLOBBY_CHAR_INFO_PERSONAL_LOCK *) nmg;

			for( int i=0; i<EMPERSONAL_LOCK_SIZE; ++i )
			{
				m_CharJoinData.m_CharData2.m_sPersonalLock[i] = pNetMsg->sPersonalLock[i];
			}
			
			m_CharJoinData.m_bReceivePersonalLock = true;

			CDebugSet::ToListView ( "NET_MSG_LOBBY_CHAR_INFO_PERSONAL_LOCK" );

			if ( m_CharJoinData.CheckReceive() )
			{
				NET_MSG_GENERIC nmg = { sizeof(NET_MSG_GENERIC), NET_MSG_LOBBY_GAME_COMPLETE };
				COuterInterface::GetInstance().MsgProcess ( &nmg );
			}
		}break;

		/* pk combo, Juver, 2021/02/09 */
	case NET_MSG_LOBBY_CHAR_INFO_PK_COMBO_COUNT:
		{
			GLMSG::SNETLOBBY_CHAR_INFO_PK_COMBO_COUNT *pNetMsg = (GLMSG::SNETLOBBY_CHAR_INFO_PK_COMBO_COUNT *) nmg;

			m_CharJoinData.m_CharData2.m_sPKComboCount = pNetMsg->sPKComboCount;

			m_CharJoinData.m_bReceivePKComboCount = true;

			CDebugSet::ToListView ( "SNETLOBBY_CHAR_INFO_PK_COMBO_COUNT" );

			if ( m_CharJoinData.CheckReceive() )
			{
				NET_MSG_GENERIC nmg = { sizeof(NET_MSG_GENERIC), NET_MSG_LOBBY_GAME_COMPLETE };
				COuterInterface::GetInstance().MsgProcess ( &nmg );
			}
		}break;

	case NET_MSG_LOBBY_CHAR_INFO_COMBAT_RECORD:
		{
			GLMSG::SNETLOBBY_CHAR_INFO_COMBAT_RECORD *pNetMsg = (GLMSG::SNETLOBBY_CHAR_INFO_COMBAT_RECORD *) nmg;

			m_CharJoinData.m_CharData2.m_sCombatRecord = pNetMsg->sCombatRecord;

			m_CharJoinData.m_bReceiveCombatRecord = true;

			CDebugSet::ToListView ( "SNETLOBBY_CHAR_INFO_COMBAT_RECORD" );

			if ( m_CharJoinData.CheckReceive() )
			{
				NET_MSG_GENERIC nmg = { sizeof(NET_MSG_GENERIC), NET_MSG_LOBBY_GAME_COMPLETE };
				COuterInterface::GetInstance().MsgProcess ( &nmg );
			}
		}
		break;

	/*12-16-24, daily login - CNDev*/
	case NET_MSG_LOBBY_CHAR_DAILYLOGIN_DATA:
		{
			GLMSG::SNETLOBBY_DAILYLOGIN_DATA *pNetMsg = (GLMSG::SNETLOBBY_DAILYLOGIN_DATA *) nmg;

			m_CharJoinData.m_dwReceiveDailyLoginData += pNetMsg->dwNum;
			for ( DWORD i=0; i<pNetMsg->dwNum; ++i )
			{
				m_CharJoinData.m_CharData2.m_mapDailyLogin.insert ( std::make_pair ( pNetMsg->sDailyLogin[i].dwDay, pNetMsg->sDailyLogin[i] ) );
			}

			CDebugSet::ToListView ( "SNETLOBBY_DAILYLOGIN_DATA" );
			if ( m_CharJoinData.CheckReceive() )
			{
				NET_MSG_GENERIC nmg = { sizeof(NET_MSG_GENERIC), NET_MSG_LOBBY_GAME_COMPLETE };
				COuterInterface::GetInstance().MsgProcess ( &nmg );
			}
		}break;
		
	/* Codex, Archie 02/16/24 */
	case NET_MSG_LOBBY_CHAR_CODEX_PROG:
		{
			GLMSG::SNETLOBBY_CODEX_PROG *pNetMsg = (GLMSG::SNETLOBBY_CODEX_PROG *) nmg;

			m_CharJoinData.m_dwReceiveCodexProg += pNetMsg->dwNum;
			for ( DWORD i=0; i<pNetMsg->dwNum; ++i )
			{
				m_CharJoinData.m_CharData2.m_mapCodexProg.insert ( std::make_pair ( pNetMsg->sCodex[i].dwCodexID, pNetMsg->sCodex[i] ) );
			}


			CDebugSet::ToListView ( "NET_MSG_LOBBY_CHAR_CODEX_PROG" );
			if ( m_CharJoinData.CheckReceive() )
			{
				NET_MSG_GENERIC nmg = { sizeof(NET_MSG_GENERIC), NET_MSG_LOBBY_GAME_COMPLETE };
				COuterInterface::GetInstance().MsgProcess ( &nmg );
			}
		}break;

	/* Codex, Archie 02/16/24 */
	case NET_MSG_LOBBY_CHAR_CODEX_DONE:
		{
			GLMSG::SNETLOBBY_CODEX_DONE *pNetMsg = (GLMSG::SNETLOBBY_CODEX_DONE *) nmg;

			m_CharJoinData.m_dwReceiveCodexDone += pNetMsg->dwNum;
			for ( DWORD i=0; i<pNetMsg->dwNum; ++i )
			{
				m_CharJoinData.m_CharData2.m_mapCodexDone.insert ( std::make_pair ( pNetMsg->sCodex[i].dwCodexID, pNetMsg->sCodex[i] ) );
			}

			CDebugSet::ToListView ( "NET_MSG_LOBBY_CHAR_CODEX_DONE" );
			if ( m_CharJoinData.CheckReceive() )
			{
				NET_MSG_GENERIC nmg = { sizeof(NET_MSG_GENERIC), NET_MSG_LOBBY_GAME_COMPLETE };
				COuterInterface::GetInstance().MsgProcess ( &nmg );
			}
		}break;

	case NET_MSG_CHAT_FB:				// 채팅메시지
	case NET_MSG_CHAT_CTRL_FB:			// 관리자용 채팅메시지
	case NET_MSG_SERVER_GENERALCHAT:
	case NET_MSG_CHAT_PRIVATE_FAIL:
	case NET_MSG_CHAT_GENERAL_FAIL:
	case NET_MSG_CHAT_BLOCK:
	case NET_MSG_APEX_ANSWER:			// APEX 메세지
	case NET_MSG_GCTRL_REQ_TAKE_FB:
	case NET_MSG_GCTRL_DROP_OUT_FORCED:
	case NET_MSG_GCTRL_PARTY_LURE_TAR:	//	파티 가입 요청 응답 절차 필요.
	case NET_MSG_GCTRL_TRADE_TAR:
	case NET_MSG_GCTRL_CONFRONT_TAR:
	case NET_MSG_EVENT_LOTTERY_FB:		//	복권
		if ( DxGlobalStage::GetInstance().GetActiveStage() == DxGlobalStage::GetInstance().GetGameStage() )
		{
			CInnerInterface::GetInstance().MsgProcess ( nmg );
		}
		break;

	default:
		CDebugSet::ToListView ( "DxGameStage::MsgProcess() 분류되지 않은 메시지 수신. TYPE[%d]", nmg->nType );
		break;
	};
}