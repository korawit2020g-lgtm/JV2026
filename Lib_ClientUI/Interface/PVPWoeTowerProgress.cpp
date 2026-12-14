#include "stdafx.h"
#include "PVPWoeTowerProgress.h"

#include "BasicProgressBar.h"
#include "BasicTextBox.h"
#include "UITextControl.h"
#include "InnerInterface.h"
#include "../../Lib_Engine/DxCommon/DxFontMan.h"
#include "../../Lib_Engine/DxCommon/DxClubMan.h"
#include "../Lib_Client/G-Logic/GLGaeaClient.h"

#include <cmath>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

namespace
{
	static D3DCOLOR ComputeEmpGaugeColor( float fPct )
	{
		if ( fPct >= 100.0f )
			return D3DCOLOR_ARGB( 245, 72, 235, 130 );
		if ( fPct >= 67.0f )
			return D3DCOLOR_ARGB( 245, 255, 72, 52 );
		if ( fPct >= 34.0f )
			return D3DCOLOR_ARGB( 245, 255, 185, 45 );
		return D3DCOLOR_ARGB( 245, 50, 200, 255 );
	}
}

CPVPWoeTowerProgress::CPVPWoeTowerProgress ()
	: m_pPanelBg(NULL)
	, m_pBorderTop(NULL)
	, m_pBorderBot(NULL)
	, m_pBorderLeft(NULL)
	, m_pBorderRight(NULL)
	, m_pClubFrameBg(NULL)
	, m_pClubMark(NULL)
	, m_pBarTrack(NULL)
	, m_pBarFill(NULL)
	, m_pBarGlow(NULL)
	, m_pTextOwner(NULL)
	, m_pTextPercent(NULL)
	, m_dwClubID(CLUB_NULL)
	, m_dwClubMarkVer(0)
	, m_fTargetPercent(0.0f)
	, m_fDisplayPercent(0.0f)
	, m_fEffectTime(0.0f)
	, m_fBarX(8.0f)
	, m_fBarY(27.0f)
	, m_fBarMaxWidth(184.0f)
	, m_fBarH(15.0f)
{
}

CPVPWoeTowerProgress::~CPVPWoeTowerProgress ()
{
}

CUIControl* CPVPWoeTowerProgress::CreateSolidControl( float x, float y, float w, float h, D3DCOLOR color )
{
	CUIControl* pCtrl = new CUIControl;
	pCtrl->CreateSub( this, "LIVE_SHOP_CART_DIVIDER", UI_FLAG_DEFAULT );
	pCtrl->SetLocalPos( UIRECT( x, y, w, h ) );
	pCtrl->SetDiffuse( color );
	pCtrl->SetNoMessage( TRUE );
	RegisterControl( pCtrl );
	return pCtrl;
}

void CPVPWoeTowerProgress::CreateSubControl ()
{
	const float fPanelW = 200.0f;
	const float fPanelH = 50.0f;

	SetLocalPos( UIRECT( 0.0f, 0.0f, fPanelW, fPanelH ) );
	SetGlobalPos( UIRECT( 0.0f, 0.0f, fPanelW, fPanelH ) );

	m_pPanelBg     = CreateSolidControl( 0.0f, 0.0f, fPanelW, fPanelH, D3DCOLOR_ARGB( 220, 14, 16, 26 ) );
	m_pBorderTop   = CreateSolidControl( 0.0f, 0.0f, fPanelW, 1.0f, D3DCOLOR_ARGB( 240, 220, 175, 80 ) );
	m_pBorderBot   = CreateSolidControl( 0.0f, fPanelH - 1.0f, fPanelW, 1.0f, D3DCOLOR_ARGB( 240, 220, 175, 80 ) );
	m_pBorderLeft  = CreateSolidControl( 0.0f, 0.0f, 1.0f, fPanelH, D3DCOLOR_ARGB( 240, 220, 175, 80 ) );
	m_pBorderRight = CreateSolidControl( fPanelW - 1.0f, 0.0f, 1.0f, fPanelH, D3DCOLOR_ARGB( 240, 220, 175, 80 ) );

	m_pClubFrameBg = CreateSolidControl( 7.0f, 6.0f, 22.0f, 16.0f, D3DCOLOR_ARGB( 220, 38, 42, 58 ) );

	m_pClubMark = new CUIControl;
	m_pClubMark->CreateSub( this, "BASIC_WINDOW", UI_FLAG_DEFAULT );
	m_pClubMark->SetUseRender( TRUE );
	m_pClubMark->SetLocalPos( UIRECT( 9.0f, 8.0f, 18.0f, 12.0f ) );
	m_pClubMark->SetVisibleSingle( FALSE );
	RegisterControl( m_pClubMark );

	CD3DFontPar* pFont8 = DxFontMan::GetInstance().LoadDxFont( _DEFAULT_FONT, 8, _DEFAULT_FONT_SHADOW_FLAG );

	m_pTextOwner = new CBasicTextBox;
	m_pTextOwner->CreateSub( this, "BASIC_WINDOW", UI_FLAG_DEFAULT );
	m_pTextOwner->SetLocalPos( UIRECT( 34.0f, 6.0f, fPanelW - 40.0f, 16.0f ) );
	m_pTextOwner->SetFont( pFont8 );
	m_pTextOwner->SetTextAlign( TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y );
	m_pTextOwner->AddText( "\xCB\xD4\xB9 Emperium: \xC2\xD1\xA7\xE4\xC1\xE8\xB6\xD9\xA1\xC2\xD6\xB4", NS_UITEXTCOLOR::SILVER );
	RegisterControl( m_pTextOwner );

	m_fBarX = 8.0f;
	m_fBarY = 27.0f;
	m_fBarMaxWidth = fPanelW - 16.0f;
	m_fBarH = 15.0f;

	m_pBarTrack = CreateSolidControl( m_fBarX, m_fBarY, m_fBarMaxWidth, m_fBarH, D3DCOLOR_ARGB( 235, 22, 26, 38 ) );
	m_pBarFill  = CreateSolidControl( m_fBarX, m_fBarY, 0.0f, m_fBarH, ComputeEmpGaugeColor( 0.0f ) );
	m_pBarGlow  = CreateSolidControl( m_fBarX, m_fBarY, 0.0f, m_fBarH, D3DCOLOR_ARGB( 110, 255, 255, 255 ) );

	m_pTextPercent = new CBasicTextBox;
	m_pTextPercent->CreateSub( this, "BASIC_WINDOW", UI_FLAG_DEFAULT );
	m_pTextPercent->SetLocalPos( UIRECT( m_fBarX, m_fBarY, m_fBarMaxWidth, m_fBarH ) );
	m_pTextPercent->SetFont( pFont8 );
	m_pTextPercent->SetTextAlign( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	m_pTextPercent->AddText( "\xCA\xB6\xD2\xB9\xD0\xB7\xD3\xC5\xD2\xC2/\xC2\xD6\xB4: 0%", NS_UITEXTCOLOR::WHITE );
	RegisterControl( m_pTextPercent );
}

void CPVPWoeTowerProgress::UpdateInfo( WORD wOwner, float* fDamage )
{
	float fPct = (fDamage) ? fDamage[0] : 0.0f;
	UpdateEmperiumInfo( (DWORD)wOwner, 0, "", fPct );
}

void CPVPWoeTowerProgress::UpdateEmperiumInfo( DWORD dwClubID, DWORD dwClubMarkVer, const char* szGuildName, float fCapturePercent )
{
	m_dwClubID = dwClubID;
	m_dwClubMarkVer = dwClubMarkVer;
	m_strGuildName = (szGuildName) ? szGuildName : "";

	if ( fCapturePercent < 0.0f ) fCapturePercent = 0.0f;
	if ( fCapturePercent > 100.0f ) fCapturePercent = 100.0f;
	m_fTargetPercent = fCapturePercent;

	if ( m_pTextOwner )
	{
		m_pTextOwner->ClearText();
		if ( m_dwClubID != CLUB_NULL && m_dwClubID != 0 )
		{
			std::string strDisp = m_strGuildName;
			if ( strDisp.empty() )
			{
				const WOE_GUILD_RANK_VEC& vecGuild = GLGaeaClient::GetInstance().m_vecWoeGuild;
				for ( size_t i = 0; i < vecGuild.size(); ++i )
				{
					if ( vecGuild[i].dwClubID == m_dwClubID && vecGuild[i].szClubName[0] )
					{
						strDisp = vecGuild[i].szClubName;
						break;
					}
				}
			}
			if ( strDisp.empty() && GLGaeaClient::GetInstance().GetCharacter() &&
				 GLGaeaClient::GetInstance().GetCharacter()->m_sCLUB.m_dwID == m_dwClubID )
			{
				strDisp = GLGaeaClient::GetInstance().GetCharacter()->m_sCLUB.m_szName;
			}
			if ( strDisp.empty() )
				strDisp = "Emperium Guild";

			CString strLine;
			strLine.Format( "\xBC\xD9\xE9\xC2\xD6\xB4\xA4\xC3\xCD\xA7: %s", strDisp.c_str() );
			m_pTextOwner->AddText( strLine.GetString(), NS_UITEXTCOLOR::GOLD );
		}
		else
		{
			m_pTextOwner->AddText( "\xCB\xD4\xB9 Emperium: \xC2\xD1\xA7\xE4\xC1\xE8\xB6\xD9\xA1\xC2\xD6\xB4", NS_UITEXTCOLOR::SILVER );
		}
	}

	UpdateProgressVisual();
}

void CPVPWoeTowerProgress::UpdateProgressVisual()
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
		m_pBarFill->SetDiffuse( ComputeEmpGaugeColor( fPct ) );
		m_pBarFill->SetVisibleSingle( fFillW >= 1.0f );
	}

	if ( m_pBarGlow )
	{
		if ( fFillW >= 6.0f )
		{
			float fPhase = fmodf( m_fEffectTime * 0.95f, 1.0f );
			float fGlowW = (fFillW < 30.0f) ? (fFillW * 0.45f) : 30.0f;
			float fGlowX = m_fBarX + (fFillW - fGlowW) * fPhase;
			int nAlpha = (int)(60.0f + 55.0f * sinf( m_fEffectTime * 5.0f ));
			if ( nAlpha < 20 ) nAlpha = 20;
			if ( nAlpha > 140 ) nAlpha = 140;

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
		strPct.Format( "\xCA\xB6\xD2\xB9\xD0\xB7\xD3\xC5\xD2\xC2/\xC2\xD6\xB4: %.0f%%", fPct );
		m_pTextPercent->AddText( strPct.GetString(), NS_UITEXTCOLOR::WHITE );
	}
}

void CPVPWoeTowerProgress::Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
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

HRESULT CPVPWoeTowerProgress::Render ( LPDIRECT3DDEVICEQ pd3dDevice )
{
	GASSERT( pd3dDevice );

	if ( !IsVisible() )
		return S_OK;

	HRESULT hr = S_OK;
	if ( m_pClubMark )
		m_pClubMark->SetVisibleSingle( FALSE );

	hr = CUIGroup::Render( pd3dDevice );
	if ( FAILED(hr) )
		return hr;

	if ( !m_pClubMark || m_dwClubID == CLUB_NULL || m_dwClubID == 0 )
		return S_OK;

	GLCharacter* pChar = GLGaeaClient::GetInstance().GetCharacter();
	if ( !pChar )
		return S_OK;

	const int nServer = static_cast<int>( pChar->m_dwServerID );
	DxClubMan::DXDATA& sMarkData = DxClubMan::GetInstance().GetClubData( pd3dDevice, nServer, static_cast<int>(m_dwClubID), m_dwClubMarkVer );

	m_pClubMark->SetTexturePos( 0, sMarkData.vTex_1_LU );
	m_pClubMark->SetTexturePos( 1, sMarkData.vTex_2_RU );
	m_pClubMark->SetTexturePos( 3, sMarkData.vTex_3_LD );
	m_pClubMark->SetTexturePos( 2, sMarkData.vTex_4_RD );
	m_pClubMark->SetTexture( sMarkData.pddsTexture );
	m_pClubMark->SetVisibleSingle( TRUE );
	hr = m_pClubMark->Render( pd3dDevice );
	return hr;
}
