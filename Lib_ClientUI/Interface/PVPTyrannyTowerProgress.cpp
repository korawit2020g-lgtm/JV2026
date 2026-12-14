#include "StdAfx.h"
#include "./PVPTyrannyTowerProgress.h"

#include "./BasicProgressBar.h"
#include "./BasicTextBox.h"
#include "./UITextControl.h"
#include "./InnerInterface.h"
#include "../../Lib_Engine/DxCommon/DxFontMan.h"
#include "../../Lib_Client/G-Logic/GLGaeaClient.h"
#include "../../Lib_Client/G-Logic/GLCharDefine.h"
#include "../../Lib_Engine/DxCommon/DxClubMan.h"

#include <cmath>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

namespace
{
	static D3DCOLOR ComputeGaugeColor( float fPct )
	{
		if ( fPct >= 100.0f )
			return D3DCOLOR_ARGB( 245, 72, 235, 130 );
		if ( fPct >= 67.0f )
			return D3DCOLOR_ARGB( 245, 255, 76, 52 );
		if ( fPct >= 34.0f )
			return D3DCOLOR_ARGB( 245, 255, 184, 46 );
		return D3DCOLOR_ARGB( 245, 48, 200, 255 );
	}
}

CPVPTyrannyTowerProgress::CPVPTyrannyTowerProgress ()
	: m_pImageClub(NULL)
	, m_pPanelBg(NULL)
	, m_pPanelBorderTop(NULL)
	, m_pPanelBorderBot(NULL)
	, m_pPanelBorderLeft(NULL)
	, m_pPanelBorderRight(NULL)
	, m_pClubFrameBg(NULL)
	, m_pClubLogoBar(NULL)
	, m_pBarTrack(NULL)
	, m_pBarFill(NULL)
	, m_pBarGlow(NULL)
	, m_pTextOwner(NULL)
	, m_pTextPercent(NULL)
	, m_dwClubID(CLUB_NULL)
	, m_dwClubMarkVer(0)
	, m_wOwnerSchool(TYRANNY_SCHOOL_SIZE)
	, m_fTargetPercent(0.0f)
	, m_fDisplayPercent(0.0f)
	, m_fEffectTime(0.0f)
	, m_fBarMaxWidth(176.0f)
	, m_fBarX(0.0f)
	, m_fBarY(0.0f)
	, m_fBarH(14.0f)
{
	for ( int i=0; i<TYRANNY_SCHOOL_SIZE; ++i )
	{
		m_pTowerStatus[i] = NULL;
		m_pTowerOwner[i] = NULL;
	}
}

CPVPTyrannyTowerProgress::~CPVPTyrannyTowerProgress ()
{
}

CUIControl* CPVPTyrannyTowerProgress::CreateSolidControl( float x, float y, float w, float h, D3DCOLOR color )
{
	CUIControl* pCtrl = new CUIControl;
	pCtrl->CreateSub( this, "LIVE_SHOP_CART_DIVIDER", UI_FLAG_DEFAULT );
	pCtrl->SetLocalPos( UIRECT( x, y, w, h ) );
	pCtrl->SetDiffuse( color );
	pCtrl->SetNoMessage( TRUE );
	RegisterControl( pCtrl );
	return pCtrl;
}

void CPVPTyrannyTowerProgress::CreateSubControl ()
{
	std::string strProgress[TYRANNY_SCHOOL_SIZE] = 
	{
		"AUTHENTICATOR_CTF_DISPLAY_IMAGE_SM",
		"AUTHENTICATOR_CTF_DISPLAY_IMAGE_HA",
		"AUTHENTICATOR_CTF_DISPLAY_IMAGE_BH",
	};

	std::string strProgressOver[TYRANNY_SCHOOL_SIZE] = 
	{
		"AUTHENTICATOR_CTF_DISPLAY_IMAGE_SM_OVER",
		"AUTHENTICATOR_CTF_DISPLAY_IMAGE_HA_OVER",
		"AUTHENTICATOR_CTF_DISPLAY_IMAGE_BH_OVER",	
	};

	std::string strOwner[TYRANNY_SCHOOL_SIZE] = 
	{
		"AUTHENTICATOR_CTF_DISPLAY_IMAGE_SM_OWNER",
		"AUTHENTICATOR_CTF_DISPLAY_IMAGE_HA_OWNER",
		"AUTHENTICATOR_CTF_DISPLAY_IMAGE_BH_OWNER",
	};

	for ( int i=0; i<TYRANNY_SCHOOL_SIZE; ++i )
	{
		m_pTowerStatus[i] = new CBasicProgressBar;
		m_pTowerStatus[i]->CreateSub ( this, strProgress[i].c_str() );
		m_pTowerStatus[i]->CreateOverImage ( (char*)strProgressOver[i].c_str() );
		m_pTowerStatus[i]->SetType( CBasicProgressBar::VERTICAL );
		m_pTowerStatus[i]->SetPercent( 0.0f );
		RegisterControl ( m_pTowerStatus[i] );

		m_pTowerOwner[i] = new CUIControl;
		m_pTowerOwner[i]->CreateSub ( this, strOwner[i].c_str() );
		m_pTowerOwner[i]->SetVisibleSingle( FALSE );
		RegisterControl ( m_pTowerOwner[i] );
	}

	m_pImageClub = new CUIControl;
	m_pImageClub->CreateSub ( this, "AUTHENTICATOR_CTF_DISPLAY_IMAGE_CLUB_OWNER", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	m_pImageClub->SetUseRender(TRUE);
	m_pImageClub->SetVisibleSingle( FALSE );
	RegisterControl ( m_pImageClub );

	// Build unified 0% -> 100% status effect gauge + guild logo card centered beneath the XML tower display
	const UIRECT rcRoot = GetLocalPos();
	const float fPanelW = 192.0f;
	const float fPanelH = 46.0f;
	const float fPanelX = (rcRoot.sizeX > 1.0f) ? ((rcRoot.sizeX - fPanelW) * 0.5f) : 0.0f;
	const float fPanelY = (rcRoot.sizeY > 1.0f) ? (rcRoot.sizeY + 2.0f) : 0.0f;

	m_pPanelBg          = CreateSolidControl( fPanelX, fPanelY, fPanelW, fPanelH, D3DCOLOR_ARGB( 215, 12, 16, 26 ) );
	m_pPanelBorderTop   = CreateSolidControl( fPanelX, fPanelY, fPanelW, 1.0f, D3DCOLOR_ARGB( 235, 110, 155, 225 ) );
	m_pPanelBorderBot   = CreateSolidControl( fPanelX, fPanelY + fPanelH - 1.0f, fPanelW, 1.0f, D3DCOLOR_ARGB( 235, 110, 155, 225 ) );
	m_pPanelBorderLeft  = CreateSolidControl( fPanelX, fPanelY, 1.0f, fPanelH, D3DCOLOR_ARGB( 235, 110, 155, 225 ) );
	m_pPanelBorderRight = CreateSolidControl( fPanelX + fPanelW - 1.0f, fPanelY, 1.0f, fPanelH, D3DCOLOR_ARGB( 235, 110, 155, 225 ) );

	// Guild Logo slot inside card
	m_pClubFrameBg = CreateSolidControl( fPanelX + 7.0f, fPanelY + 5.0f, 22.0f, 16.0f, D3DCOLOR_ARGB( 220, 32, 42, 62 ) );

	m_pClubLogoBar = new CUIControl;
	m_pClubLogoBar->CreateSub( this, "BASIC_WINDOW", UI_FLAG_DEFAULT );
	m_pClubLogoBar->SetUseRender( TRUE );
	m_pClubLogoBar->SetLocalPos( UIRECT( fPanelX + 9.0f, fPanelY + 7.0f, 18.0f, 12.0f ) );
	m_pClubLogoBar->SetVisibleSingle( FALSE );
	RegisterControl( m_pClubLogoBar );

	CD3DFontPar* pFont8 = DxFontMan::GetInstance().LoadDxFont( _DEFAULT_FONT, 8, _DEFAULT_FONT_SHADOW_FLAG );

	m_pTextOwner = new CBasicTextBox;
	m_pTextOwner->CreateSub( this, "BASIC_WINDOW", UI_FLAG_DEFAULT );
	m_pTextOwner->SetLocalPos( UIRECT( fPanelX + 34.0f, fPanelY + 5.0f, fPanelW - 40.0f, 16.0f ) );
	m_pTextOwner->SetFont( pFont8 );
	m_pTextOwner->SetTextAlign( TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y );
	m_pTextOwner->AddText( "\xC2\xD1\xA7\xE4\xC1\xE8\xB6\xD9\xA1\xC2\xD6\xB4\xA4\xC3\xCD\xA7", NS_UITEXTCOLOR::SILVER );
	RegisterControl( m_pTextOwner );

	// 0% -> 100% effect bar
	m_fBarX = fPanelX + 8.0f;
	m_fBarY = fPanelY + 25.0f;
	m_fBarMaxWidth = fPanelW - 16.0f;
	m_fBarH = 14.0f;

	m_pBarTrack = CreateSolidControl( m_fBarX, m_fBarY, m_fBarMaxWidth, m_fBarH, D3DCOLOR_ARGB( 235, 22, 28, 40 ) );
	m_pBarFill  = CreateSolidControl( m_fBarX, m_fBarY, 0.0f, m_fBarH, ComputeGaugeColor( 0.0f ) );
	m_pBarGlow  = CreateSolidControl( m_fBarX, m_fBarY, 0.0f, m_fBarH, D3DCOLOR_ARGB( 110, 255, 255, 255 ) );

	m_pTextPercent = new CBasicTextBox;
	m_pTextPercent->CreateSub( this, "BASIC_WINDOW", UI_FLAG_DEFAULT );
	m_pTextPercent->SetLocalPos( UIRECT( m_fBarX, m_fBarY, m_fBarMaxWidth, m_fBarH ) );
	m_pTextPercent->SetFont( pFont8 );
	m_pTextPercent->SetTextAlign( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	m_pTextPercent->AddText( "\xCA\xB6\xD2\xB9\xD0\xC2\xD6\xB4\xA4\xC3\xCD\xA7: 0%", NS_UITEXTCOLOR::WHITE );
	RegisterControl( m_pTextPercent );
}

void CPVPTyrannyTowerProgress::UpdateInfo( WORD wOwner, float* fDamage, DWORD dwClubID, DWORD dwClubMarkVer )
{
	m_dwClubID = dwClubID; 
	m_dwClubMarkVer = dwClubMarkVer; 
	m_wOwnerSchool = wOwner;

	for ( int i=0; i<TYRANNY_SCHOOL_SIZE; ++i )
	{
		if ( m_pTowerStatus[i] )
			m_pTowerStatus[i]->SetPercent( 0.0f );

		if ( m_pTowerOwner[i] )
			m_pTowerOwner[i]->SetVisibleSingle( FALSE );
	}

	if ( wOwner < TYRANNY_SCHOOL_SIZE )
	{
		if ( m_pTowerOwner[wOwner] )
			m_pTowerOwner[wOwner]->SetVisibleSingle( TRUE );
	}

	float fMaxPct = 0.0f;
	for ( int i=0; i<TYRANNY_SCHOOL_SIZE; ++i )
	{
		float fpercent = fDamage ? fDamage[i] : 0.0f;
		if ( fpercent < 0.0f ) fpercent = 0.0f;
		if ( fpercent > 100.0f ) fpercent = 100.0f;
		if ( m_pTowerStatus[i] && fpercent > 0.0f )
			m_pTowerStatus[i]->SetPercent( fpercent / 100.0f );
		if ( fpercent > fMaxPct )
			fMaxPct = fpercent;
	}

	m_fTargetPercent = fMaxPct;

	if ( m_pTextOwner )
	{
		m_pTextOwner->ClearText();
		if ( m_dwClubID != CLUB_NULL && m_dwClubID != 0 )
		{
			std::string strGuild;
			const TYRANNY_CLUB_RANK_VEC& vecClub = GLGaeaClient::GetInstance().m_vecTyrannyClubRank;
			for ( size_t i = 0; i < vecClub.size(); ++i )
			{
				if ( vecClub[i].dwClubID == m_dwClubID && vecClub[i].szClubName[0] )
				{
					strGuild = vecClub[i].szClubName;
					break;
				}
			}
			if ( strGuild.empty() && GLGaeaClient::GetInstance().GetCharacter() &&
				 GLGaeaClient::GetInstance().GetCharacter()->m_sCLUB.m_dwID == m_dwClubID )
			{
				strGuild = GLGaeaClient::GetInstance().GetCharacter()->m_sCLUB.m_szName;
			}
			if ( strGuild.empty() && wOwner < TYRANNY_SCHOOL_SIZE )
				strGuild = GLCONST_CHAR::strSCHOOLNAME[wOwner];

			CString strLine;
			strLine.Format( "\xC2\xD6\xB4\xA4\xC3\xCD\xA7: %s", strGuild.c_str() );
			m_pTextOwner->AddText( strLine.GetString(), NS_UITEXTCOLOR::GOLD );
		}
		else
		{
			m_pTextOwner->AddText( "\xC2\xD1\xA7\xE4\xC1\xE8\xB6\xD9\xA1\xC2\xD6\xB4\xA4\xC3\xCD\xA7", NS_UITEXTCOLOR::SILVER );
		}
	}

	UpdateProgressVisual();
}

void CPVPTyrannyTowerProgress::UpdateProgressVisual()
{
	float fPct = m_fDisplayPercent;
	if ( fPct < 0.0f ) fPct = 0.0f;
	if ( fPct > 100.0f ) fPct = 100.0f;

	const UIRECT rcRoot = GetGlobalPos();
	const float fFillW = (m_fBarMaxWidth * fPct) / 100.0f;

	if ( m_pBarFill )
	{
		m_pBarFill->SetLocalPos( UIRECT( m_fBarX, m_fBarY, fFillW, m_fBarH ) );
		m_pBarFill->SetGlobalPos( UIRECT( rcRoot.left + m_fBarX, rcRoot.top + m_fBarY, fFillW, m_fBarH ) );
		m_pBarFill->SetDiffuse( ComputeGaugeColor( fPct ) );
		m_pBarFill->SetVisibleSingle( fFillW >= 1.0f );
	}

	if ( m_pBarGlow )
	{
		if ( fFillW >= 6.0f )
		{
			float fPhase = fmodf( m_fEffectTime * 0.95f, 1.0f );
			float fGlowW = (fFillW < 28.0f) ? (fFillW * 0.45f) : 28.0f;
			float fGlowX = m_fBarX + (fFillW - fGlowW) * fPhase;
			int nAlpha = (int)(55.0f + 55.0f * sinf( m_fEffectTime * 5.0f ));
			if ( nAlpha < 20 ) nAlpha = 20;
			if ( nAlpha > 135 ) nAlpha = 135;

			m_pBarGlow->SetLocalPos( UIRECT( fGlowX, m_fBarY, fGlowW, m_fBarH ) );
			m_pBarGlow->SetGlobalPos( UIRECT( rcRoot.left + fGlowX, rcRoot.top + m_fBarY, fGlowW, m_fBarH ) );
			m_pBarGlow->SetDiffuse( D3DCOLOR_ARGB( nAlpha, 255, 255, 255 ) );
			m_pBarGlow->SetVisibleSingle( TRUE );
		}
		else
		{
			m_pBarGlow->SetVisibleSingle( FALSE );
		}
	}

	if ( m_pTextPercent )
	{
		m_pTextPercent->ClearText();
		CString strPct;
		strPct.Format( "\xCA\xB6\xD2\xB9\xD0\xC2\xD6\xB4\xA4\xC3\xCD\xA7: %.0f%%", fPct );
		m_pTextPercent->AddText( strPct.GetString(), NS_UITEXTCOLOR::WHITE );
	}
}

void CPVPTyrannyTowerProgress::Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{
	CUIGroup::Update( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );
	if ( !IsVisible() )
		return;

	m_fEffectTime += fElapsedTime;
	float fDiff = m_fTargetPercent - m_fDisplayPercent;
	if ( fabsf(fDiff) < 0.2f )
		m_fDisplayPercent = m_fTargetPercent;
	else
		m_fDisplayPercent += fDiff * ((fElapsedTime * 10.0f > 1.0f) ? 1.0f : (fElapsedTime * 10.0f));

	UpdateProgressVisual();
}

HRESULT CPVPTyrannyTowerProgress::Render ( LPDIRECT3DDEVICEQ pd3dDevice )
{
	GASSERT( pd3dDevice );

	if ( !IsVisible () )											return S_OK;
	
	HRESULT hr = S_OK;
	if ( m_pImageClub )		m_pImageClub->SetVisibleSingle ( FALSE );
	if ( m_pClubLogoBar )	m_pClubLogoBar->SetVisibleSingle ( FALSE );

	hr = CUIGroup::Render ( pd3dDevice );
	if( FAILED ( hr ) )												return hr;
	if ( m_dwClubID == CLUB_NULL || m_dwClubID == 0 )				return hr;

	int nID = static_cast<int>( m_dwClubID );
	int nServer = static_cast<int>(GLGaeaClient::GetInstance().GetCharacter()->m_dwServerID);
	DWORD dwVer = m_dwClubMarkVer;

	DxClubMan::DXDATA& sMarkData = DxClubMan::GetInstance().GetClubData ( pd3dDevice, nServer, nID, dwVer );

	if ( m_pImageClub )
	{
		m_pImageClub->SetTexturePos ( 0, sMarkData.vTex_1_LU );
		m_pImageClub->SetTexturePos ( 1, sMarkData.vTex_2_RU );
		m_pImageClub->SetTexturePos ( 3, sMarkData.vTex_3_LD );
		m_pImageClub->SetTexturePos ( 2, sMarkData.vTex_4_RD );
		m_pImageClub->SetVisibleSingle ( TRUE );
		m_pImageClub->SetTexture ( sMarkData.pddsTexture );
		hr = m_pImageClub->Render ( pd3dDevice );
		if( FAILED ( hr ) ) return hr;
	}

	if ( m_pClubLogoBar )
	{
		m_pClubLogoBar->SetTexturePos ( 0, sMarkData.vTex_1_LU );
		m_pClubLogoBar->SetTexturePos ( 1, sMarkData.vTex_2_RU );
		m_pClubLogoBar->SetTexturePos ( 3, sMarkData.vTex_3_LD );
		m_pClubLogoBar->SetTexturePos ( 2, sMarkData.vTex_4_RD );
		m_pClubLogoBar->SetVisibleSingle ( TRUE );
		m_pClubLogoBar->SetTexture ( sMarkData.pddsTexture );
		hr = m_pClubLogoBar->Render ( pd3dDevice );
		if( FAILED ( hr ) ) return hr;
	}

	return S_OK;
}
