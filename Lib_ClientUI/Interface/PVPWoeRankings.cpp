#include "StdAfx.h"
#include "./PVPWoeRankings.h"

#include "../../Lib_Engine/DxCommon/DxFontMan.h"
#include "../../Lib_Engine/DxCommon/DxClubMan.h"

#include "./GameTextControl.h"
#include "./UITextControl.h"
#include "./BasicTextBox.h"
#include "./BasicTextButton.h"
#include "./InnerInterface.h"

#include "../../Lib_Client/G-Logic/GLGaeaClient.h"
#include "../../Lib_Client/G-Logic/GLPVPWoeClient.h"
#include "../../Lib_Client/G-Logic/GLEventClubPointSystem.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

namespace
{
	static void ResizeCtrlWoe( CUIControl* pCtrl, const UIRECT& rc )
	{
		if ( !pCtrl ) return;
		const UIRECT oldR = pCtrl->GetLocalPos();
		pCtrl->AlignSubControl( oldR, rc );
		pCtrl->SetLocalPos( rc );
	}

	static const char* GetSchoolShortName( WORD wSchool )
	{
		if ( wSchool < GLSCHOOL_NUM )
			return GLCONST_CHAR::strSCHOOLNAME[wSchool].c_str();
		return "-";
	}
}

CPVPWoeRankings::CPVPWoeRankings()
	: m_pButtonClose(NULL)
	, m_pInfoExit(NULL)
	, m_pWinnerLogo(NULL)
	, m_pWinnerText(NULL)
	, m_pSelfRowBg(NULL)
	, m_pSelfLogo(NULL)
	, m_dwSelfClubID(CLUB_NULL)
	, m_dwSelfMarkVer(0)
	, m_nPage(WOE_TAB_GUILD)
	, m_fUpdateTime(0.0f)
{
	for ( int i = 0; i < WOE_TAB_SIZE; ++i )
	{
		m_pTabButton[i] = NULL;
		m_pTabIndicator[i] = NULL;
	}
	for ( int c = 0; c < WOE_MAX_COLS; ++c )
	{
		m_pColHeader[c] = NULL;
		m_pSelfCell[c] = NULL;
	}
	for ( int r = 0; r < WOE_MAX_ROWS; ++r )
	{
		m_pRowBg[r] = NULL;
		m_pRowLogo[r] = NULL;
		m_dwRowClubID[r] = CLUB_NULL;
		m_dwRowMarkVer[r] = 0;
		for ( int c = 0; c < WOE_MAX_COLS; ++c )
			m_pRowCell[r][c] = NULL;
	}
}

CPVPWoeRankings::~CPVPWoeRankings()
{
}

CUIControl* CPVPWoeRankings::CreateSolidRect( float x, float y, float w, float h, D3DCOLOR col )
{
	CUIControl* p = new CUIControl;
	p->CreateSub( this, "LIVE_SHOP_CART_DIVIDER", UI_FLAG_DEFAULT );
	p->SetLocalPos( UIRECT( x, y, w, h ) );
	p->SetDiffuse( col );
	p->SetNoMessage( TRUE );
	RegisterControl( p );
	return p;
}

CBasicTextBox* CPVPWoeRankings::CreateTextBox( float x, float y, float w, float h, CD3DFontPar* pFont, int nAlign )
{
	CBasicTextBox* tb = new CBasicTextBox;
	tb->CreateSub( this, "BASIC_WINDOW", UI_FLAG_DEFAULT );
	tb->SetLocalPos( UIRECT( x, y, w, h ) );
	tb->SetFont( pFont );
	tb->SetTextAlign( nAlign );
	tb->SetNoMessage( TRUE );
	RegisterControl( tb );
	return tb;
}

CBasicTextButton* CPVPWoeRankings::CreateTabButton( float x, float y, float w, float h, const char* szLabel, UIGUID id )
{
	CBasicTextButton* btn = new CBasicTextButton;
	btn->CreateSub( this, "BASIC_TEXT_BUTTON22", UI_FLAG_XSIZE, id );
	btn->CreateBaseButton( "CTF_RESULT_BUTTON_CLOSE", CBasicTextButton::SIZE22, CBasicButton::CLICK_FLIP, szLabel );
	ResizeCtrlWoe( btn, UIRECT( x, y, w, h ) );
	RegisterControl( btn );
	return btn;
}

void CPVPWoeRankings::CreateSubControl()
{
	// Match Tyranny result window size cleanly (680 x 430)
	const UIRECT curWin = GetLocalPos();
	const float W = 680.0f;
	const float H = 430.0f;
	ResizeCtrlWoe( this, UIRECT( curWin.left, curWin.top, W, H ) );
	SetTitleName( "\xCA\xC3\xD8\xBB\xBC\xC5\xA1\xD4\xA8\xA1\xC3\xC3\xC1 War of Emperium" );

	CD3DFontPar* pFont9 = DxFontMan::GetInstance().LoadDxFont( _DEFAULT_FONT, 9, _DEFAULT_FONT_SHADOW_FLAG );
	CD3DFontPar* pFont8 = DxFontMan::GetInstance().LoadDxFont( _DEFAULT_FONT, 8, _DEFAULT_FONT_SHADOW_FLAG );

	// Outer content backdrop
	CreateSolidRect( 10.0f, 26.0f, W - 20.0f, H - 36.0f, D3DCOLOR_ARGB( 215, 14, 18, 28 ) );
	CreateSolidRect( 10.0f, 26.0f, W - 20.0f, 1.0f, D3DCOLOR_ARGB( 220, 195, 155, 70 ) );
	CreateSolidRect( 10.0f, H - 11.0f, W - 20.0f, 1.0f, D3DCOLOR_ARGB( 220, 80, 95, 125 ) );

	// Winner Banner (y: 32 .. 62)
	CreateSolidRect( 16.0f, 32.0f, W - 32.0f, 30.0f, D3DCOLOR_ARGB( 225, 36, 30, 18 ) );
	CreateSolidRect( 16.0f, 32.0f, W - 32.0f, 1.0f, D3DCOLOR_ARGB( 235, 225, 180, 75 ) );
	CreateSolidRect( 16.0f, 61.0f, W - 32.0f, 1.0f, D3DCOLOR_ARGB( 200, 145, 115, 50 ) );

	CreateSolidRect( 24.0f, 39.0f, 22.0f, 16.0f, D3DCOLOR_ARGB( 220, 22, 24, 34 ) );
	m_pWinnerLogo = new CUIControl;
	m_pWinnerLogo->CreateSub( this, "BASIC_WINDOW", UI_FLAG_DEFAULT );
	m_pWinnerLogo->SetUseRender( TRUE );
	m_pWinnerLogo->SetLocalPos( UIRECT( 26.0f, 41.0f, 18.0f, 12.0f ) );
	m_pWinnerLogo->SetVisibleSingle( FALSE );
	RegisterControl( m_pWinnerLogo );

	m_pWinnerText = CreateTextBox( 54.0f, 34.0f, W - 76.0f, 26.0f, pFont9, TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y );

	// 3 Tab Buttons (y: 68 .. 92)
	const char* szTabs[WOE_TAB_SIZE] =
	{
		"\xCD\xD1\xB9\xB4\xD1\xBA\xA1\xD4\xC5\xB4\xEC (1-10)",
		"\xCD\xD1\xB9\xB4\xD1\xBA\xBC\xD9\xE9\xE0\xC5\xE8\xB9",
		"\xCD\xD1\xB9\xB4\xD1\xBA\xAA\xD8\xBA\xAA\xD5\xC7\xD4\xB5",
	};

	const float fTabW = 148.0f;
	const float fTabGap = 8.0f;
	for ( int i = 0; i < WOE_TAB_SIZE; ++i )
	{
		float tx = 16.0f + i * (fTabW + fTabGap);
		m_pTabButton[i] = CreateTabButton( tx, 68.0f, fTabW, 22.0f, szTabs[i], WOE_RANK_BUTTON_GUILD + i );
		m_pTabIndicator[i] = CreateSolidRect( tx, 90.0f, fTabW, 2.0f, D3DCOLOR_ARGB( 245, 255, 195, 65 ) );
		m_pTabIndicator[i]->SetVisibleSingle( i == 0 );
	}

	// Table Header Strip (y: 96 .. 118)
	CreateSolidRect( 16.0f, 96.0f, W - 32.0f, 22.0f, D3DCOLOR_ARGB( 235, 32, 42, 62 ) );
	CreateSolidRect( 16.0f, 117.0f, W - 32.0f, 1.0f, D3DCOLOR_ARGB( 220, 95, 125, 175 ) );

	for ( int c = 0; c < WOE_MAX_COLS; ++c )
		m_pColHeader[c] = CreateTextBox( 16.0f, 97.0f, 60.0f, 20.0f, pFont8, TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );

	// 10 Ranking Rows (y: 120 .. 340, 22px each)
	for ( int r = 0; r < WOE_MAX_ROWS; ++r )
	{
		float ry = 120.0f + r * 22.0f;
		D3DCOLOR bgCol = (r % 2 == 0) ? D3DCOLOR_ARGB( 190, 20, 25, 36 ) : D3DCOLOR_ARGB( 190, 26, 32, 46 );
		m_pRowBg[r] = CreateSolidRect( 16.0f, ry, W - 32.0f, 21.0f, bgCol );

		m_pRowLogo[r] = new CUIControl;
		m_pRowLogo[r]->CreateSub( this, "BASIC_WINDOW", UI_FLAG_DEFAULT );
		m_pRowLogo[r]->SetUseRender( TRUE );
		m_pRowLogo[r]->SetLocalPos( UIRECT( 66.0f, ry + 4.0f, 18.0f, 12.0f ) );
		m_pRowLogo[r]->SetVisibleSingle( FALSE );
		RegisterControl( m_pRowLogo[r] );

		for ( int c = 0; c < WOE_MAX_COLS; ++c )
			m_pRowCell[r][c] = CreateTextBox( 16.0f, ry, 60.0f, 21.0f, pFont8, TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	}

	// Own / Self Highlighted Row (y: 346 .. 370)
	CreateSolidRect( 16.0f, 344.0f, W - 32.0f, 1.0f, D3DCOLOR_ARGB( 230, 215, 170, 75 ) );
	m_pSelfRowBg = CreateSolidRect( 16.0f, 346.0f, W - 32.0f, 24.0f, D3DCOLOR_ARGB( 225, 42, 36, 22 ) );

	m_pSelfLogo = new CUIControl;
	m_pSelfLogo->CreateSub( this, "BASIC_WINDOW", UI_FLAG_DEFAULT );
	m_pSelfLogo->SetUseRender( TRUE );
	m_pSelfLogo->SetLocalPos( UIRECT( 66.0f, 352.0f, 18.0f, 12.0f ) );
	m_pSelfLogo->SetVisibleSingle( FALSE );
	RegisterControl( m_pSelfLogo );

	for ( int c = 0; c < WOE_MAX_COLS; ++c )
		m_pSelfCell[c] = CreateTextBox( 16.0f, 347.0f, 60.0f, 22.0f, pFont8, TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );

	// Footer: Exit Timer + Close/Exit Map Button (y: 382 .. 410)
	m_pInfoExit = CreateTextBox( 16.0f, 384.0f, W - 180.0f, 22.0f, pFont9, TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y );

	m_pButtonClose = new CBasicTextButton;
	m_pButtonClose->CreateSub( this, "BASIC_TEXT_BUTTON22", UI_FLAG_XSIZE, WOE_RANK_BUTTON_CLOSE );
	m_pButtonClose->CreateBaseButton( "CTF_RESULT_BUTTON_CLOSE", CBasicTextButton::SIZE22, CBasicButton::CLICK_FLIP, "\xBB\xD4\xB4 / \xCD\xCD\xA1\xA8\xD2\xA1\xE1\xC1\xBE" );
	ResizeCtrlWoe( m_pButtonClose, UIRECT( W - 156.0f, 383.0f, 140.0f, 24.0f ) );
	m_pButtonClose->SetFlip( TRUE );
	RegisterControl( m_pButtonClose );

	ApplyColumnLayout( WOE_TAB_GUILD );
}

void CPVPWoeRankings::ApplyColumnLayout( int nTab )
{
	struct ColSpec { float x; float w; int align; const char* header; };
	ColSpec specs[WOE_MAX_COLS];
	int nCols = 0;

	if ( nTab == WOE_TAB_GUILD )
	{
		// Total width inside 16..664 = 648px
		ColSpec s[9] =
		{
			{  18.0f,  42.0f, TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y, "\xCD\xD1\xB9\xB4\xD1\xBA" },
			{  88.0f, 134.0f, TEXT_ALIGN_LEFT     | TEXT_ALIGN_CENTER_Y, "\xA1\xD4\xC5\xB4\xEC" },
			{ 224.0f, 114.0f, TEXT_ALIGN_LEFT     | TEXT_ALIGN_CENTER_Y, "\xCB\xD1\xC7\xCB\xB9\xE9\xD2" },
			{ 340.0f,  46.0f, TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y, "\xA6\xE8\xD2" },
			{ 388.0f,  46.0f, TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y, "\xB5\xD2\xC2" },
			{ 436.0f,  52.0f, TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y, "\xE0\xBF\xCA" },
			{ 490.0f,  56.0f, TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y, "\xCD\xD1\xB9\xB4\xD1\xBA" },
			{ 548.0f,  56.0f, TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y, "\xC3\xC7\xC1\xC3\xCD\xBA" },
			{ 606.0f,  56.0f, TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y, "\xCA\xD0\xCA\xC1" },
		};
		nCols = 9;
		for ( int i = 0; i < nCols; ++i ) specs[i] = s[i];
	}
	else if ( nTab == WOE_TAB_PLAYER )
	{
		ColSpec s[6] =
		{
			{  18.0f,  56.0f, TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y, "\xCD\xD1\xB9\xB4\xD1\xBA" },
			{  80.0f, 200.0f, TEXT_ALIGN_LEFT     | TEXT_ALIGN_CENTER_Y, "\xAA\xD7\xE8\xCD\xB5\xD1\xC7\xC5\xD0\xA4\xC3" },
			{ 286.0f, 120.0f, TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y, "\xCA\xB6\xD2\xBA\xD1\xB9" },
			{ 412.0f,  84.0f, TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y, "\xB5\xD5\xCB\xD4\xB9" },
			{ 500.0f,  76.0f, TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y, "\xA6\xE8\xD2" },
			{ 580.0f,  76.0f, TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y, "\xB5\xD2\xC2" },
		};
		nCols = 6;
		for ( int i = 0; i < nCols; ++i ) specs[i] = s[i];
	}
	else
	{
		ColSpec s[4] =
		{
			{  18.0f,  70.0f, TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y, "\xCD\xD1\xB9\xB4\xD1\xBA" },
			{  96.0f, 250.0f, TEXT_ALIGN_LEFT     | TEXT_ALIGN_CENTER_Y, "\xAA\xD7\xE8\xCD\xB5\xD1\xC7\xC5\xD0\xA4\xC3" },
			{ 354.0f, 150.0f, TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y, "\xCA\xB6\xD2\xBA\xD1\xB9" },
			{ 512.0f, 140.0f, TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y, "\xAA\xD8\xBA\xAA\xD5\xC7\xD4\xB5" },
		};
		nCols = 4;
		for ( int i = 0; i < nCols; ++i ) specs[i] = s[i];
	}

	const UIRECT rcWin = GetGlobalPos();
	for ( int c = 0; c < WOE_MAX_COLS; ++c )
	{
		bool bUse = (c < nCols);
		if ( m_pColHeader[c] )
		{
			m_pColHeader[c]->ClearText();
			m_pColHeader[c]->SetVisibleSingle( bUse );
			if ( bUse )
			{
				m_pColHeader[c]->SetLocalPos( UIRECT( specs[c].x, 97.0f, specs[c].w, 20.0f ) );
				m_pColHeader[c]->SetGlobalPos( UIRECT( rcWin.left + specs[c].x, rcWin.top + 97.0f, specs[c].w, 20.0f ) );
				m_pColHeader[c]->SetTextAlign( specs[c].align );
				m_pColHeader[c]->AddText( specs[c].header, NS_UITEXTCOLOR::GOLD );
			}
		}

		for ( int r = 0; r < WOE_MAX_ROWS; ++r )
		{
			if ( !m_pRowCell[r][c] ) continue;
			m_pRowCell[r][c]->ClearText();
			m_pRowCell[r][c]->SetVisibleSingle( bUse );
			if ( bUse )
			{
				float ry = 120.0f + r * 22.0f;
				m_pRowCell[r][c]->SetLocalPos( UIRECT( specs[c].x, ry, specs[c].w, 21.0f ) );
				m_pRowCell[r][c]->SetGlobalPos( UIRECT( rcWin.left + specs[c].x, rcWin.top + ry, specs[c].w, 21.0f ) );
				m_pRowCell[r][c]->SetTextAlign( specs[c].align );
			}
		}

		if ( m_pSelfCell[c] )
		{
			m_pSelfCell[c]->ClearText();
			m_pSelfCell[c]->SetVisibleSingle( bUse );
			if ( bUse )
			{
				m_pSelfCell[c]->SetLocalPos( UIRECT( specs[c].x, 347.0f, specs[c].w, 22.0f ) );
				m_pSelfCell[c]->SetGlobalPos( UIRECT( rcWin.left + specs[c].x, rcWin.top + 347.0f, specs[c].w, 22.0f ) );
				m_pSelfCell[c]->SetTextAlign( specs[c].align );
			}
		}
	}
}

void CPVPWoeRankings::RefreshCurrentPage()
{
	ApplyColumnLayout( m_nPage );

	// Update Winner Banner
	GLPVPWoeClient& woeClient = GLPVPWoeClient::GetInstance();
	DWORD dwWinID = (woeClient.m_dwWinnerClubID != CLUB_NULL && woeClient.m_dwWinnerClubID != 0)
		? woeClient.m_dwWinnerClubID
		: woeClient.m_dwEmperiumGuildPrev;
	const char* szWinName = woeClient.m_szWinnerClubName[0] ? woeClient.m_szWinnerClubName : woeClient.strName;

	if ( m_pWinnerText )
	{
		m_pWinnerText->ClearText();
		if ( dwWinID != CLUB_NULL && dwWinID != 0 && szWinName && szWinName[0] )
		{
			CString strWin;
			strWin.Format( "\xA1\xD4\xC5\xB4\xEC\xBC\xD9\xE9\xA4\xC3\xCD\xA7\xCB\xD4\xB9 Emperium: %s", szWinName );
			m_pWinnerText->AddText( strWin.GetString(), NS_UITEXTCOLOR::GOLD );
		}
		else
		{
			m_pWinnerText->AddText( "\xE4\xC1\xE8\xC1\xD5\xA1\xD4\xC5\xB4\xEC\xBC\xD9\xE9\xA4\xC3\xCD\xA7\xCB\xD4\xB9 Emperium \xE3\xB9\xC3\xCD\xBA\xB9\xD5\xE9", NS_UITEXTCOLOR::SILVER );
		}
	}

	for ( int r = 0; r < WOE_MAX_ROWS; ++r )
	{
		m_dwRowClubID[r] = CLUB_NULL;
		m_dwRowMarkVer[r] = 0;
	}
	m_dwSelfClubID = CLUB_NULL;
	m_dwSelfMarkVer = 0;

	GLCharacter* pChar = GLGaeaClient::GetInstance().GetCharacter();
	CString strTmp;

	if ( m_nPage == WOE_TAB_GUILD )
	{
		const std::vector<SEVENT_CLUB_FINAL_ENTRY>& vecSummary = woeClient.m_vecFinalClubSummary;
		if ( !vecSummary.empty() )
		{
			for ( size_t i = 0; i < vecSummary.size() && i < WOE_MAX_ROWS; ++i )
			{
				const SEVENT_CLUB_FINAL_ENTRY& e = vecSummary[i];
				m_dwRowClubID[i] = e.dwClubID;
				m_dwRowMarkVer[i] = e.dwMarkVer;

				D3DCOLOR rowCol = (i == 0) ? NS_UITEXTCOLOR::GOLD : ((i < 3) ? NS_UITEXTCOLOR::ORANGE : NS_UITEXTCOLOR::WHITE);
				if ( e.wRank > 0 ) strTmp.Format( "#%u", e.wRank ); else strTmp = "-";
				m_pRowCell[i][0]->AddText( strTmp.GetString(), rowCol );
				m_pRowCell[i][1]->AddText( e.szClubName, rowCol );
				m_pRowCell[i][2]->AddText( e.szLeaderName[0] ? e.szLeaderName : "-", NS_UITEXTCOLOR::SILVER );
				strTmp.Format( "%u", e.wKillNum ); m_pRowCell[i][3]->AddText( strTmp.GetString(), NS_UITEXTCOLOR::PALEGREEN );
				strTmp.Format( "%u", e.wDeathNum ); m_pRowCell[i][4]->AddText( strTmp.GetString(), NS_UITEXTCOLOR::RED );
				strTmp.Format( "+%s", GLEventClubPointSystem::FormatPoints( e.nPhasePointsX10 ).c_str() );
				m_pRowCell[i][5]->AddText( strTmp.GetString(), NS_UITEXTCOLOR::BRIGHTGREEN );
				strTmp.Format( "+%s", GLEventClubPointSystem::FormatPoints( e.nRankPointsX10 ).c_str() );
				m_pRowCell[i][6]->AddText( strTmp.GetString(), NS_UITEXTCOLOR::GOLD );
				strTmp.Format( "%s", GLEventClubPointSystem::FormatPoints( e.nEventTotalX10 ).c_str() );
				m_pRowCell[i][7]->AddText( strTmp.GetString(), NS_UITEXTCOLOR::ORANGE );
				strTmp.Format( "%s", GLEventClubPointSystem::FormatPoints( e.nCumulativeTotalX10 ).c_str() );
				m_pRowCell[i][8]->AddText( strTmp.GetString(), NS_UITEXTCOLOR::WHITE );
			}
		}
		else
		{
			// Fallback to live guild ranking vector while waiting for Agent summary packet
			const WOE_GUILD_RANK_VEC& vecGuild = GLGaeaClient::GetInstance().m_vecWoeGuild;
			for ( size_t i = 0; i < vecGuild.size() && i < WOE_MAX_ROWS; ++i )
			{
				const SWOE_GUILD_RANK& g = vecGuild[i];
				WORD wRank = (g.wClubRanking > 0) ? g.wClubRanking : (WORD)(i + 1);
				int nRankPt = GLEventClubPointSystem::GetRankPointsX10( wRank );

				m_dwRowClubID[i] = g.dwClubID;
				m_dwRowMarkVer[i] = g.m_dwMarkVER;

				D3DCOLOR rowCol = (i == 0) ? NS_UITEXTCOLOR::GOLD : ((i < 3) ? NS_UITEXTCOLOR::ORANGE : NS_UITEXTCOLOR::WHITE);
				strTmp.Format( "#%u", wRank ); m_pRowCell[i][0]->AddText( strTmp.GetString(), rowCol );
				m_pRowCell[i][1]->AddText( g.szClubName, rowCol );
				m_pRowCell[i][2]->AddText( g.szLeaderName[0] ? g.szLeaderName : "-", NS_UITEXTCOLOR::SILVER );
				strTmp.Format( "%u", g.wKillNum ); m_pRowCell[i][3]->AddText( strTmp.GetString(), NS_UITEXTCOLOR::PALEGREEN );
				strTmp.Format( "%u", g.wDeathNum ); m_pRowCell[i][4]->AddText( strTmp.GetString(), NS_UITEXTCOLOR::RED );
				m_pRowCell[i][5]->AddText( "+0.0", NS_UITEXTCOLOR::SILVER );
				strTmp.Format( "+%s", GLEventClubPointSystem::FormatPoints( nRankPt ).c_str() );
				m_pRowCell[i][6]->AddText( strTmp.GetString(), NS_UITEXTCOLOR::GOLD );
				strTmp.Format( "%s", GLEventClubPointSystem::FormatPoints( nRankPt ).c_str() );
				m_pRowCell[i][7]->AddText( strTmp.GetString(), NS_UITEXTCOLOR::ORANGE );
				m_pRowCell[i][8]->AddText( "-", NS_UITEXTCOLOR::SILVER );
			}
		}

		// Own Guild Row
		if ( pChar && pChar->m_sCLUB.m_dwID != CLUB_NULL )
		{
			m_dwSelfClubID = pChar->m_sCLUB.m_dwID;
			m_dwSelfMarkVer = pChar->m_sCLUB.m_dwMarkVER;
			const SWOE_GUILD_RANK_EX& myRank = GLGaeaClient::GetInstance().m_sMyWoeRank;

			bool bFoundSummary = false;
			for ( size_t i = 0; i < vecSummary.size(); ++i )
			{
				if ( vecSummary[i].dwClubID == m_dwSelfClubID )
				{
					const SEVENT_CLUB_FINAL_ENTRY& e = vecSummary[i];
					if ( e.wRank > 0 ) strTmp.Format( "#%u", e.wRank ); else strTmp = "-";
					m_pSelfCell[0]->AddText( strTmp.GetString(), NS_UITEXTCOLOR::GOLD );
					m_pSelfCell[1]->AddText( e.szClubName, NS_UITEXTCOLOR::GOLD );
					m_pSelfCell[2]->AddText( e.szLeaderName[0] ? e.szLeaderName : pChar->m_sCLUB.m_szMasterName, NS_UITEXTCOLOR::WHITE );
					strTmp.Format( "%u", e.wKillNum ); m_pSelfCell[3]->AddText( strTmp.GetString(), NS_UITEXTCOLOR::PALEGREEN );
					strTmp.Format( "%u", e.wDeathNum ); m_pSelfCell[4]->AddText( strTmp.GetString(), NS_UITEXTCOLOR::RED );
					strTmp.Format( "+%s", GLEventClubPointSystem::FormatPoints( e.nPhasePointsX10 ).c_str() );
					m_pSelfCell[5]->AddText( strTmp.GetString(), NS_UITEXTCOLOR::BRIGHTGREEN );
					strTmp.Format( "+%s", GLEventClubPointSystem::FormatPoints( e.nRankPointsX10 ).c_str() );
					m_pSelfCell[6]->AddText( strTmp.GetString(), NS_UITEXTCOLOR::GOLD );
					strTmp.Format( "%s", GLEventClubPointSystem::FormatPoints( e.nEventTotalX10 ).c_str() );
					m_pSelfCell[7]->AddText( strTmp.GetString(), NS_UITEXTCOLOR::ORANGE );
					strTmp.Format( "%s", GLEventClubPointSystem::FormatPoints( e.nCumulativeTotalX10 ).c_str() );
					m_pSelfCell[8]->AddText( strTmp.GetString(), NS_UITEXTCOLOR::WHITE );
					bFoundSummary = true;
					break;
				}
			}

			if ( !bFoundSummary )
			{
				if ( myRank.wClubRanking > 0 ) strTmp.Format( "#%u", myRank.wClubRanking ); else strTmp = "-";
				m_pSelfCell[0]->AddText( strTmp.GetString(), NS_UITEXTCOLOR::GOLD );
				m_pSelfCell[1]->AddText( pChar->m_sCLUB.m_szName, NS_UITEXTCOLOR::GOLD );
				m_pSelfCell[2]->AddText( pChar->m_sCLUB.m_szMasterName, NS_UITEXTCOLOR::WHITE );
				strTmp.Format( "%u", myRank.wKillNum ); m_pSelfCell[3]->AddText( strTmp.GetString(), NS_UITEXTCOLOR::PALEGREEN );
				strTmp.Format( "%u", myRank.wDeathNum ); m_pSelfCell[4]->AddText( strTmp.GetString(), NS_UITEXTCOLOR::RED );
				m_pSelfCell[5]->AddText( "+0.0", NS_UITEXTCOLOR::SILVER );
				int nRankPt = GLEventClubPointSystem::GetRankPointsX10( myRank.wClubRanking );
				strTmp.Format( "+%s", GLEventClubPointSystem::FormatPoints( nRankPt ).c_str() );
				m_pSelfCell[6]->AddText( strTmp.GetString(), NS_UITEXTCOLOR::GOLD );
				m_pSelfCell[7]->AddText( GLEventClubPointSystem::FormatPoints( nRankPt ).c_str(), NS_UITEXTCOLOR::ORANGE );
				m_pSelfCell[8]->AddText( "-", NS_UITEXTCOLOR::SILVER );
			}
		}
	}
	else if ( m_nPage == WOE_TAB_PLAYER )
	{
		const WOE_PLAYER_RANK_VEC& vecPlayer = GLGaeaClient::GetInstance().m_vecWoePlayerRank;
		for ( size_t i = 0; i < vecPlayer.size() && i < WOE_MAX_ROWS; ++i )
		{
			const SWOE_PLAYER_RANK& p = vecPlayer[i];
			D3DCOLOR rowCol = (i == 0) ? NS_UITEXTCOLOR::GOLD : ((i < 3) ? NS_UITEXTCOLOR::ORANGE : NS_UITEXTCOLOR::WHITE);
			strTmp.Format( "#%u", (p.wRanking > 0) ? p.wRanking : (WORD)(i + 1) );
			m_pRowCell[i][0]->AddText( strTmp.GetString(), rowCol );
			m_pRowCell[i][1]->AddText( p.szName, rowCol );
			m_pRowCell[i][2]->AddText( GetSchoolShortName( p.wSchool ), NS_UITEXTCOLOR::SILVER );
			strTmp.Format( "%u", p.dwCountHit ); m_pRowCell[i][3]->AddText( strTmp.GetString(), NS_UITEXTCOLOR::GOLD );
			strTmp.Format( "%u", p.wKillNum ); m_pRowCell[i][4]->AddText( strTmp.GetString(), NS_UITEXTCOLOR::PALEGREEN );
			strTmp.Format( "%u", p.wDeathNum ); m_pRowCell[i][5]->AddText( strTmp.GetString(), NS_UITEXTCOLOR::RED );
		}

		const SWOE_PLAYER_RANK_EX& myP = GLGaeaClient::GetInstance().m_sSelfWoePlayerRank;
		if ( pChar )
		{
			if ( myP.wRanking > 0 ) strTmp.Format( "#%u", myP.wRanking ); else strTmp = "-";
			m_pSelfCell[0]->AddText( strTmp.GetString(), NS_UITEXTCOLOR::GOLD );
			m_pSelfCell[1]->AddText( myP.szName[0] ? myP.szName : pChar->m_szName, NS_UITEXTCOLOR::GOLD );
			m_pSelfCell[2]->AddText( GetSchoolShortName( pChar->m_wSchool ), NS_UITEXTCOLOR::WHITE );
			strTmp.Format( "%u", myP.dwHitCount ); m_pSelfCell[3]->AddText( strTmp.GetString(), NS_UITEXTCOLOR::GOLD );
			strTmp.Format( "%u", myP.wKillNum ); m_pSelfCell[4]->AddText( strTmp.GetString(), NS_UITEXTCOLOR::PALEGREEN );
			strTmp.Format( "%u", myP.wDeathNum ); m_pSelfCell[5]->AddText( strTmp.GetString(), NS_UITEXTCOLOR::RED );
		}
	}
	else
	{
		const WOE_RANK_RESU_VEC& vecResu = GLGaeaClient::GetInstance().m_vecWoeResuRank;
		for ( size_t i = 0; i < vecResu.size() && i < WOE_MAX_ROWS; ++i )
		{
			const SWOE_RANK_RESU& p = vecResu[i];
			D3DCOLOR rowCol = (i == 0) ? NS_UITEXTCOLOR::GOLD : ((i < 3) ? NS_UITEXTCOLOR::ORANGE : NS_UITEXTCOLOR::WHITE);
			strTmp.Format( "#%u", (p.wRanking > 0) ? p.wRanking : (WORD)(i + 1) );
			m_pRowCell[i][0]->AddText( strTmp.GetString(), rowCol );
			m_pRowCell[i][1]->AddText( p.szName, rowCol );
			m_pRowCell[i][2]->AddText( GetSchoolShortName( p.wSchool ), NS_UITEXTCOLOR::SILVER );
			strTmp.Format( "%u", p.wResuNum ); m_pRowCell[i][3]->AddText( strTmp.GetString(), NS_UITEXTCOLOR::BRIGHTGREEN );
		}

		const SWOE_RESU_RANK_EX& myR = GLGaeaClient::GetInstance().m_sSelfWoeResuRank;
		if ( pChar )
		{
			if ( myR.wRanking > 0 ) strTmp.Format( "#%u", myR.wRanking ); else strTmp = "-";
			m_pSelfCell[0]->AddText( strTmp.GetString(), NS_UITEXTCOLOR::GOLD );
			m_pSelfCell[1]->AddText( myR.szName[0] ? myR.szName : pChar->m_szName, NS_UITEXTCOLOR::GOLD );
			m_pSelfCell[2]->AddText( GetSchoolShortName( pChar->m_wSchool ), NS_UITEXTCOLOR::WHITE );
			strTmp.Format( "%u", myR.wResuNum ); m_pSelfCell[3]->AddText( strTmp.GetString(), NS_UITEXTCOLOR::BRIGHTGREEN );
		}
	}
}

void CPVPWoeRankings::SetVisibleSingle( BOOL bVisible )
{
	CUIWindowEx::SetVisibleSingle( bVisible );
	if ( bVisible )
	{
		SetVisiblePage( WOE_TAB_GUILD );
		RefreshCurrentPage();
	}
}

void CPVPWoeRankings::SetVisiblePage( int nPage )
{
	if ( nPage < 0 || nPage >= WOE_TAB_SIZE )
		return;
	m_nPage = nPage;

	for ( int i = 0; i < WOE_TAB_SIZE; ++i )
	{
		if ( m_pTabButton[i] )
			m_pTabButton[i]->SetFlip( i == nPage );
		if ( m_pTabIndicator[i] )
			m_pTabIndicator[i]->SetVisibleSingle( i == nPage );
	}
	RefreshCurrentPage();
}

void CPVPWoeRankings::UpdateRankings()
{
	RefreshCurrentPage();
}

void CPVPWoeRankings::TranslateUIMessage( UIGUID cID, DWORD dwMsg )
{
	CUIWindowEx::TranslateUIMessage( cID, dwMsg );

	switch ( cID )
	{
	case ET_CONTROL_TITLE:
	case ET_CONTROL_TITLE_F:
		{
			if ( (dwMsg & UIMSG_LB_DUP) && CHECK_MOUSE_IN( dwMsg ) )
				CInnerInterface::GetInstance().SetDefaultPosInterface( GetWndID() );
		}break;

	case WOE_RANK_BUTTON_GUILD:
	case WOE_RANK_BUTTON_PLAYER:
	case WOE_RANK_BUTTON_RESU:
		{
			if ( CHECK_MOUSEIN_LBUPLIKE( dwMsg ) )
				SetVisiblePage( cID - WOE_RANK_BUTTON_GUILD );
		}break;

	case ET_CONTROL_BUTTON:
	case WOE_RANK_BUTTON_CLOSE:
		{
			if ( CHECK_MOUSEIN_LBUPLIKE( dwMsg ) )
			{
				CInnerInterface::GetInstance().HideGroup( GetWndID() );
				GLPVPWoeClient::GetInstance().RequestMapExit();
			}
		}break;
	}
}

void CPVPWoeRankings::Update( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{
	CUIWindowEx::Update( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );
	if ( !IsVisible() )
		return;

	m_fUpdateTime += fElapsedTime;
	if ( m_fUpdateTime >= 0.5f )
	{
		m_fUpdateTime = 0.0f;
		if ( m_pInfoExit )
		{
			m_pInfoExit->ClearText();
			float fRemain = GLPVPWoeClient::GetInstance().m_fRemain;
			if ( fRemain > 0.0f )
			{
				CString strCombine;
				strCombine.Format( "< \xCD\xCD\xA1\xA8\xD2\xA1\xE1\xC1\xBE\xE3\xB9 %02d:%02d >", (DWORD)fRemain / 60, (DWORD)fRemain % 60 );
				m_pInfoExit->AddText( strCombine.GetString(), NS_UITEXTCOLOR::WHITE );
			}
		}
	}
}

HRESULT CPVPWoeRankings::Render( LPDIRECT3DDEVICEQ pd3dDevice )
{
	GASSERT( pd3dDevice );
	if ( !IsVisible() )
		return S_OK;

	if ( m_pWinnerLogo ) m_pWinnerLogo->SetVisibleSingle( FALSE );
	for ( int r = 0; r < WOE_MAX_ROWS; ++r )
	{
		if ( m_pRowLogo[r] ) m_pRowLogo[r]->SetVisibleSingle( FALSE );
	}
	if ( m_pSelfLogo ) m_pSelfLogo->SetVisibleSingle( FALSE );

	HRESULT hr = CUIWindowEx::Render( pd3dDevice );
	if ( FAILED(hr) )
		return hr;

	GLCharacter* pChar = GLGaeaClient::GetInstance().GetCharacter();
	if ( !pChar )
		return S_OK;

	const int nServer = static_cast<int>( pChar->m_dwServerID );
	auto renderLogo = [&]( CUIControl* pCtrl, DWORD dwClubID, DWORD dwMarkVer ) -> HRESULT
	{
		if ( !pCtrl || dwClubID == CLUB_NULL || dwClubID == 0 )
			return S_OK;
		DxClubMan::DXDATA& sMark = DxClubMan::GetInstance().GetClubData( pd3dDevice, nServer, static_cast<int>(dwClubID), dwMarkVer );
		pCtrl->SetTexturePos( 0, sMark.vTex_1_LU );
		pCtrl->SetTexturePos( 1, sMark.vTex_2_RU );
		pCtrl->SetTexturePos( 3, sMark.vTex_3_LD );
		pCtrl->SetTexturePos( 2, sMark.vTex_4_RD );
		pCtrl->SetTexture( sMark.pddsTexture );
		pCtrl->SetVisibleSingle( TRUE );
		return pCtrl->Render( pd3dDevice );
	};

	// Winner Banner Logo
	GLPVPWoeClient& woeClient = GLPVPWoeClient::GetInstance();
	DWORD dwWinID = (woeClient.m_dwWinnerClubID != CLUB_NULL && woeClient.m_dwWinnerClubID != 0)
		? woeClient.m_dwWinnerClubID
		: woeClient.m_dwEmperiumGuildPrev;
	DWORD dwWinVer = (woeClient.m_dwWinnerClubID != CLUB_NULL && woeClient.m_dwWinnerClubID != 0)
		? woeClient.m_dwWinnerMarkVer
		: woeClient.m_dwEmperiumMarkVerPrev;
	hr = renderLogo( m_pWinnerLogo, dwWinID, dwWinVer );
	if ( FAILED(hr) ) return hr;

	// Guild Tab Row Logos
	if ( m_nPage == WOE_TAB_GUILD )
	{
		for ( int r = 0; r < WOE_MAX_ROWS; ++r )
		{
			hr = renderLogo( m_pRowLogo[r], m_dwRowClubID[r], m_dwRowMarkVer[r] );
			if ( FAILED(hr) ) return hr;
		}
		hr = renderLogo( m_pSelfLogo, m_dwSelfClubID, m_dwSelfMarkVer );
		if ( FAILED(hr) ) return hr;
	}

	return S_OK;
}
