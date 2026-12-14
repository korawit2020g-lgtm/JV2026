#include "StdAfx.h"
#include "../../Lib_Client/DxGlobalStage.h"
#include "./PartyFinderSlot.h"

#include "./BasicLineBoxEx.h"
#include "./BasicTextBox.h"
#include "./BasicTextButton.h"

#include "./UITextControl.h"
#include "./GameTextControl.h"

#include "../../Lib_Client/G-Logic/GLParty.h"
#include "../../Lib_Client/G-Logic/GLGaeaClient.h"
#include "../../Lib_Engine/DxCommon/d3dfont.h"
#include "../../Lib_Engine/DxCommon/DxClubMan.h"
#include "../../Lib_Engine/Core/NSRParam.h"
#include <math.h>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CPartyFinderSlot::CPartyFinderSlot ()
	: m_pTextLeaderInfo1(NULL)
	, m_pTextLeaderInfo2(NULL)
	, m_pTextLeaderInfo3(NULL)
	, m_pTextLeaderInfo4(NULL)
	, m_pTextLeaderInfo5(NULL)
	, m_pGuildMark(NULL)
	, m_pGuildRowBg(NULL)
	, m_pGuildRowLine(NULL)
	, m_pBaseLineBox(NULL)
	, m_pSelectImage(NULL)
	, m_pButtonJoin(NULL)
	, m_dwPartyID(PARTY_NULL)
	, m_dwMarkVer(0)
	, m_bGuildMode(false)
	, m_bGuildOnline(false)
	, m_bGuildLayout(false)
{
	for( int i=0; i<GLSCHOOL_NUM; ++i )
	{
		m_pSchoolImage[i] = NULL;
	}

	for ( int i=0; i<GLCI_NUM_8CLASS; ++i )
	{
		m_pClassImage[i] = NULL;
	}
}

CPartyFinderSlot::~CPartyFinderSlot ()
{
}

void CPartyFinderSlot::CreateSubControl ()
{
	CD3DFontPar* pFont9 = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 9, _DEFAULT_FONT_SHADOW_FLAG );

	m_pBaseLineBox = new CBasicLineBox;
	m_pBaseLineBox->CreateSub ( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	m_pBaseLineBox->CreateBaseBoxQuestList( "PARTY_FINDER_SLOT_LINEBOX" );
	RegisterControl ( m_pBaseLineBox );

	m_pGuildRowBg = new CUIControl;
	m_pGuildRowBg->CreateSub ( this, "LIVE_SHOP_CART_DIVIDER", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	m_pGuildRowBg->SetVisibleSingle ( FALSE );
	m_pGuildRowBg->SetNoMessage ( TRUE );
	RegisterControl ( m_pGuildRowBg );

	m_pGuildRowLine = new CUIControl;
	m_pGuildRowLine->CreateSub ( this, "LIVE_SHOP_CART_DIVIDER", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	m_pGuildRowLine->SetVisibleSingle ( FALSE );
	m_pGuildRowLine->SetNoMessage ( TRUE );
	RegisterControl ( m_pGuildRowLine );

	m_pGuildMark = new CUIControl;
	m_pGuildMark->CreateSub ( this, "LIVE_SHOP_CART_DIVIDER", UI_FLAG_DEFAULT );
	m_pGuildMark->SetUseRender ( TRUE );
	m_pGuildMark->SetVisibleSingle ( FALSE );
	m_pGuildMark->SetNoMessage ( TRUE );
	RegisterControl ( m_pGuildMark );

	m_pSelectImage = new CBasicLineBox;
	m_pSelectImage->CreateSub ( this, "BASIC_LINE_BOX_WHITE", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	m_pSelectImage->CreateBaseBoxWhiteBlankBody( "PARTY_FINDER_SLOT_IMAGE_SELECT" );
	RegisterControl ( m_pSelectImage );

	m_pTextLeaderInfo1 = new CBasicTextBox;
	m_pTextLeaderInfo1->CreateSub ( this, "PARTY_FINDER_SLOT_TEXT_INFO_1" );
	m_pTextLeaderInfo1->SetFont ( pFont9 );
	m_pTextLeaderInfo1->SetTextAlign( TEXT_ALIGN_LEFT );
	//m_pTextLeaderInfo1->SetText( "leader name/level" );
	RegisterControl ( m_pTextLeaderInfo1 );

	m_pTextLeaderInfo2 = new CBasicTextBox;
	m_pTextLeaderInfo2->CreateSub ( this, "PARTY_FINDER_SLOT_TEXT_INFO_2" );
	m_pTextLeaderInfo2->SetFont ( pFont9 );
	m_pTextLeaderInfo2->SetTextAlign( TEXT_ALIGN_LEFT );
	//m_pTextLeaderInfo2->SetText( "leader class/school" );
	RegisterControl ( m_pTextLeaderInfo2 );

	m_pTextLeaderInfo3 = new CBasicTextBox;
	m_pTextLeaderInfo3->CreateSub ( this, "PARTY_FINDER_SLOT_TEXT_INFO_3" );
	m_pTextLeaderInfo3->SetFont ( pFont9 );
	m_pTextLeaderInfo3->SetTextAlign( TEXT_ALIGN_LEFT );
	//m_pTextLeaderInfo3->SetText( "location map" );
	RegisterControl ( m_pTextLeaderInfo3 );

	m_pTextLeaderInfo4 = new CBasicTextBox;
	m_pTextLeaderInfo4->CreateSub ( this, "PARTY_FINDER_SLOT_TEXT_INFO_4" );
	m_pTextLeaderInfo4->SetFont ( pFont9 );
	m_pTextLeaderInfo4->SetTextAlign( TEXT_ALIGN_LEFT );
	//m_pTextLeaderInfo4->SetText( "party option" );
	RegisterControl ( m_pTextLeaderInfo4 );

	m_pTextLeaderInfo5 = new CBasicTextBox;
	m_pTextLeaderInfo5->CreateSub ( this, "PARTY_FINDER_SLOT_TEXT_INFO_5" );
	m_pTextLeaderInfo5->SetFont ( pFont9 );
	m_pTextLeaderInfo5->SetTextAlign( TEXT_ALIGN_LEFT );
	//m_pTextLeaderInfo5->SetText( "party members/total" );
	RegisterControl ( m_pTextLeaderInfo5 );

	std::string strSchool[GLSCHOOL_NUM] = 
	{
		"PARTY_FINDER_SLOT_SCHOOL_00",
		"PARTY_FINDER_SLOT_SCHOOL_01",
		"PARTY_FINDER_SLOT_SCHOOL_02",
	};

	for( int i=0; i<GLSCHOOL_NUM; ++i )
	{
		m_pSchoolImage[i] = new CUIControl;
		m_pSchoolImage[i]->CreateSub ( this, strSchool[i].c_str() );	
		m_pSchoolImage[i]->SetVisibleSingle ( FALSE );
		RegisterControl ( m_pSchoolImage[i] );
	}

	//m_pSchoolImage[0]->SetVisibleSingle ( TRUE );

	std::string strClass[GLCI_NUM_8CLASS] = 
	{
		"PARTY_FINDER_SLOT_CLASS_BRAWLER_MALE",
		"PARTY_FINDER_SLOT_CLASS_SWORDMAN_MALE",
		"PARTY_FINDER_SLOT_CLASS_ARCHER_FEMALE",
		"PARTY_FINDER_SLOT_CLASS_SHAMAN_FEMALE",
		"PARTY_FINDER_SLOT_CLASS_EXTREME_MALE",
		"PARTY_FINDER_SLOT_CLASS_EXTREME_FEMALE",
		"PARTY_FINDER_SLOT_CLASS_BRAWLER_FEMALE",
		"PARTY_FINDER_SLOT_CLASS_SWORDMAN_FEMALE",
		"PARTY_FINDER_SLOT_CLASS_ARCHER_MALE",
		"PARTY_FINDER_SLOT_CLASS_SHAMAN_MALE",
		"PARTY_FINDER_SLOT_CLASS_SCIENTIST_MALE",
		"PARTY_FINDER_SLOT_CLASS_SCIENTIST_FEMALE",
		"PARTY_FINDER_SLOT_CLASS_ASSASSIN_MALE",
		"PARTY_FINDER_SLOT_CLASS_ASSASSIN_FEMALE",
		"PARTY_FINDER_SLOT_CLASS_TRICKER_MALE",
		"PARTY_FINDER_SLOT_CLASS_TRICKER_FEMALE",
	};

	for( int i=0; i<GLCI_NUM_8CLASS; ++i )
	{
		m_pClassImage[i] = new CUIControl;
		m_pClassImage[i]->CreateSub ( this, strClass[i].c_str() );	
		m_pClassImage[i]->SetVisibleSingle ( FALSE );
		RegisterControl ( m_pClassImage[i] );
	}

	//m_pClassImage[0]->SetVisibleSingle ( TRUE );


	m_pButtonJoin = new CBasicTextButton;
	m_pButtonJoin->CreateSub ( this, "BASIC_TEXT_BUTTON18", UI_FLAG_XSIZE, PARTY_FINDER_SLOT_JOIN_BUTTON );
	m_pButtonJoin->CreateBaseButton ( "PARTY_FINDER_SLOT_BUTTON_JOIN", CBasicTextButton::SIZE18, CBasicButton::CLICK_FLIP, ID2GAMEWORD("PARTY_FINDER_TEXT", 3) );
	RegisterControl ( m_pButtonJoin );
}

void CPartyFinderSlot::TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg )
{
	CUIGroup::TranslateUIMessage ( ControlID, dwMsg );

	switch( ControlID )
	{
	case PARTY_FINDER_SLOT_JOIN_BUTTON:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{
				if ( CHECK_LB_UP_LIKE ( dwMsg ) )	
				{
                    if (m_bGuildMode)
                    {
                        if (!m_bGuildOnline) return;
                        GLMSG::SNET_GUILDFINDER_APPLY req; req.clubId = m_dwPartyID; NETSEND(&req.nmg);
                    }
                    else GLGaeaClient::GetInstance().GetCharacter()->PartyFinderJoinRequest( m_dwPartyID );
				}
			}
		}break;
	};
}

void CPartyFinderSlot::Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{
	CUIGroup::Update ( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );

	if ( m_pButtonJoin )
	{
		float fPartyFinderJoinTimer = GLGaeaClient::GetInstance().GetCharacter()->m_fPartyFinderJoinDelayTimer;
		BOOL bCooldown = BOOL( fPartyFinderJoinTimer < RPARAM::fPartyFinderJoinDelay );

		m_pButtonJoin->SetVisibleSingle( !bCooldown && (!m_bGuildMode || m_bGuildOnline) );
	}
}

void CPartyFinderSlot::DataSet( const SPARTY_FINDER_RESULT* pParty )
{
	DataReset();

	if ( !pParty )	return;

	CString strText;
	int nIndex;

	if ( m_pTextLeaderInfo1 )
	{
		nIndex  = m_pTextLeaderInfo1->AddText( ID2GAMEWORD("PARTY_FINDER_SLOT_TEXT", 0 ), NS_UITEXTCOLOR::WHITE );
		m_pTextLeaderInfo1->AddString( nIndex, pParty->szLeaderName, NS_UITEXTCOLOR::BRIGHTGREEN );
	}

	if ( m_pTextLeaderInfo2 )
	{
		if ( pParty->wLeaderClass < GLCI_NUM_8CLASS )
		{
			nIndex = m_pTextLeaderInfo2->AddText( COMMENT::CHARCLASS[pParty->wLeaderClass].c_str(), NS_UITEXTCOLOR::WHITE );
		}

		m_pTextLeaderInfo2->AddString( nIndex, " / ", NS_UITEXTCOLOR::WHITE );

		if ( pParty->wLeaderSchool < GLSCHOOL_NUM )
		{
			m_pTextLeaderInfo2->AddString( nIndex, COMMENT::EMSCHOOL[pParty->wLeaderSchool].c_str(), NS_UITEXTCOLOR::WHITE );
		}
	}

	if ( m_pTextLeaderInfo3 )
	{
		nIndex = m_pTextLeaderInfo3->AddText( ID2GAMEWORD("PARTY_FINDER_SLOT_TEXT", 1 ), NS_UITEXTCOLOR::WHITE );
		m_pTextLeaderInfo3->AddString( nIndex, pParty->szMapName, NS_UITEXTCOLOR::ORNAGERED );
	}

	if ( m_pTextLeaderInfo4 )
	{
		if ( pParty->wPartyItemOption < EMPTYITEMOPT_SIZE && pParty->wPartyMoneyOption < EMPTYMONEYOPT_SIZE )
		{
			nIndex = m_pTextLeaderInfo4->AddText( ID2GAMEWORD("PARTY_FINDER_SLOT_TEXT", 3 ), NS_UITEXTCOLOR::WHITE );
			m_pTextLeaderInfo4->AddString( nIndex, ID2GAMEWORD("PARTY_MODAL_ITEM_OPTION", pParty->wPartyItemOption), NS_UITEXTCOLOR::GOLD );
			m_pTextLeaderInfo4->AddString( nIndex, "/", NS_UITEXTCOLOR::WHITE );
			m_pTextLeaderInfo4->AddString( nIndex, ID2GAMEWORD("PARTY_FINDER_SLOT_TEXT", 4 ), NS_UITEXTCOLOR::WHITE );
			m_pTextLeaderInfo4->AddString( nIndex, ID2GAMEWORD("PARTY_MODAL_MONEY_OPTION", pParty->wPartyMoneyOption), NS_UITEXTCOLOR::GOLD );
		}
	}

	if ( m_pTextLeaderInfo5 )
	{
		strText.Format( "%s %u/%u", ID2GAMEWORD("PARTY_FINDER_SLOT_TEXT", 2 ), pParty->dwPartyMembers, MAXPARTY );
		m_pTextLeaderInfo5->AddText( strText.GetString(), NS_UITEXTCOLOR::WHITE );
	}
		
	if ( pParty->wLeaderSchool < GLSCHOOL_NUM )
	{
		if ( m_pSchoolImage[pParty->wLeaderSchool] )
			m_pSchoolImage[pParty->wLeaderSchool]->SetVisibleSingle( TRUE );
	}

	if ( pParty->wLeaderClass < GLCI_NUM_8CLASS )
	{
		if ( m_pClassImage[pParty->wLeaderClass] )
			m_pClassImage[pParty->wLeaderClass]->SetVisibleSingle( TRUE );
	}

	m_dwPartyID = pParty->dwPartyID;
}

void CPartyFinderSlot::ConfigureGuildLayout( bool bAlternate )
{
	m_bGuildLayout = true;
	const UIRECT rcRow( 0.0f, 0.0f, 536.0f, 44.0f );

	if ( m_pBaseLineBox )
		m_pBaseLineBox->SetVisibleSingle ( FALSE );

	if ( m_pGuildRowBg )
	{
		m_pGuildRowBg->SetLocalPos ( rcRow );
		m_pGuildRowBg->SetDiffuse ( bAlternate ? D3DCOLOR_ARGB(225, 22, 29, 41) : D3DCOLOR_ARGB(225, 16, 21, 31) );
		m_pGuildRowBg->SetVisibleSingle ( TRUE );
	}

	if ( m_pGuildRowLine )
	{
		m_pGuildRowLine->SetLocalPos ( UIRECT( 0.0f, 43.0f, 536.0f, 1.0f ) );
		m_pGuildRowLine->SetDiffuse ( D3DCOLOR_ARGB(170, 56, 74, 102) );
		m_pGuildRowLine->SetVisibleSingle ( TRUE );
	}

	if ( m_pSelectImage )
	{
		const UIRECT oldSel = m_pSelectImage->GetLocalPos();
		m_pSelectImage->AlignSubControl ( oldSel, rcRow );
		m_pSelectImage->SetLocalPos ( rcRow );
	}

	if ( m_pGuildMark )
	{
		m_pGuildMark->SetLocalPos ( UIRECT( 10.0f, 16.0f, 16.0f, 11.0f ) );
		m_pGuildMark->SetVisibleSingle ( FALSE );
	}

	// Columns aligned with table header:
	// [0..34] Mark | [36..170] Guild Name | [172..276] Leader | [278..346] Rank | [348..414] Members | [416..472] Status | [474..532] Apply
	if ( m_pTextLeaderInfo1 )
	{
		m_pTextLeaderInfo1->SetLocalPos ( UIRECT( 36.0f, 12.0f, 134.0f, 20.0f ) );
		m_pTextLeaderInfo1->SetTextAlign ( TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y );
	}
	if ( m_pTextLeaderInfo2 )
	{
		m_pTextLeaderInfo2->SetLocalPos ( UIRECT( 172.0f, 12.0f, 104.0f, 20.0f ) );
		m_pTextLeaderInfo2->SetTextAlign ( TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y );
	}
	if ( m_pTextLeaderInfo4 )
	{
		m_pTextLeaderInfo4->SetLocalPos ( UIRECT( 278.0f, 12.0f, 68.0f, 20.0f ) );
		m_pTextLeaderInfo4->SetTextAlign ( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	}
	if ( m_pTextLeaderInfo5 )
	{
		m_pTextLeaderInfo5->SetLocalPos ( UIRECT( 348.0f, 12.0f, 66.0f, 20.0f ) );
		m_pTextLeaderInfo5->SetTextAlign ( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	}
	if ( m_pTextLeaderInfo3 )
	{
		m_pTextLeaderInfo3->SetLocalPos ( UIRECT( 416.0f, 12.0f, 56.0f, 20.0f ) );
		m_pTextLeaderInfo3->SetTextAlign ( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	}
	if ( m_pButtonJoin )
	{
		const UIRECT oldBtn = m_pButtonJoin->GetLocalPos();
		const UIRECT newBtn( 474.0f, 13.0f, 56.0f, 18.0f );
		m_pButtonJoin->AlignSubControl ( oldBtn, newBtn );
		m_pButtonJoin->SetLocalPos ( newBtn );
	}
}

HRESULT CPartyFinderSlot::Render ( LPDIRECT3DDEVICEQ pd3dDevice )
{
	if ( !IsVisible() ) return S_OK;

	if ( m_pGuildMark )
		m_pGuildMark->SetVisibleSingle ( FALSE );

	HRESULT hr = CUIGroup::Render ( pd3dDevice );
	if ( FAILED( hr ) ) return hr;

	if ( m_bGuildMode && m_bGuildLayout && m_pGuildMark && m_dwPartyID != PARTY_NULL && m_dwPartyID != CLUB_NULL )
	{
		GLCharacter* pChar = GLGaeaClient::GetInstance().GetCharacter();
		if ( pChar )
		{
			const int nServer = static_cast<int>( pChar->m_dwServerID );
			const DxClubMan::DXDATA& sMarkData = DxClubMan::GetInstance().GetClubData ( pd3dDevice, nServer, static_cast<int>(m_dwPartyID), m_dwMarkVer );
			if ( sMarkData.pddsTexture )
			{
				m_pGuildMark->SetVisibleSingle ( TRUE );
				m_pGuildMark->SetDiffuse ( D3DCOLOR_ARGB(255, 255, 255, 255) );
				m_pGuildMark->SetTexturePos ( 0, sMarkData.vTex_1_LU );
				m_pGuildMark->SetTexturePos ( 1, sMarkData.vTex_2_RU );
				m_pGuildMark->SetTexturePos ( 3, sMarkData.vTex_3_LD );
				m_pGuildMark->SetTexturePos ( 2, sMarkData.vTex_4_RD );
				const UIRECT& rcGlobal = m_pGuildMark->GetGlobalPos ();
				m_pGuildMark->SetGlobalPos ( UIRECT( ceil(rcGlobal.left), ceil(rcGlobal.top), ceil(rcGlobal.sizeX), ceil(rcGlobal.sizeY) ) );
				m_pGuildMark->SetTexture ( sMarkData.pddsTexture );
				hr = m_pGuildMark->Render ( pd3dDevice );
			}
		}
	}

	return hr;
}

void CPartyFinderSlot::DataSetGuild( const SGuildFinderRow* guild )
{
    DataReset();
    if (!guild) return;
    m_bGuildMode = true;
    m_bGuildOnline = guild->leaderOnline != FALSE;
    m_dwPartyID = guild->clubId;
    m_dwMarkVer = guild->markVersion;

    if ( m_pButtonJoin )
        m_pButtonJoin->SetOneLineText("\xCA\xC1\xD1\xA4\xC3");

    CString line;
    if ( m_pTextLeaderInfo1 )
        m_pTextLeaderInfo1->SetOneLineText( guild->clubName, NS_UITEXTCOLOR::GOLD );

    if ( m_pTextLeaderInfo2 )
        m_pTextLeaderInfo2->SetOneLineText( guild->leaderName, NS_UITEXTCOLOR::WHITE );

    if ( m_pTextLeaderInfo4 )
    {
        line.Format("\xC3\xD0\xB4\xD1\xBA\x20\x25\x75", guild->clubRank + 1);
        m_pTextLeaderInfo4->SetOneLineText( line.GetString(), NS_UITEXTCOLOR::ORANGE );
    }

    if ( m_pTextLeaderInfo5 )
    {
        line.Format("%u / %u", guild->memberCount, guild->memberLimit);
        const D3DCOLOR memColor = (guild->memberLimit > 0 && guild->memberCount >= guild->memberLimit) ? NS_UITEXTCOLOR::RED : NS_UITEXTCOLOR::PALEGREEN;
        m_pTextLeaderInfo5->SetOneLineText( line.GetString(), memColor );
    }

    if ( m_pTextLeaderInfo3 )
    {
        m_pTextLeaderInfo3->SetOneLineText(
            m_bGuildOnline ? "\xCD\xCD\xB9\xE4\xC5\xB9\xEC" : "\xCD\xCD\xBF\xE4\xC5\xB9\xEC",
            m_bGuildOnline ? NS_UITEXTCOLOR::BRIGHTGREEN : NS_UITEXTCOLOR::DARKGRAY );
    }
}

void CPartyFinderSlot::DataReset()
{
	if ( m_pTextLeaderInfo1 )	m_pTextLeaderInfo1->ClearText();
	if ( m_pTextLeaderInfo2 )	m_pTextLeaderInfo2->ClearText();
	if ( m_pTextLeaderInfo3 )	m_pTextLeaderInfo3->ClearText();
	if ( m_pTextLeaderInfo4 )	m_pTextLeaderInfo4->ClearText();
	if ( m_pTextLeaderInfo5 )	m_pTextLeaderInfo5->ClearText();

	for( int i=0; i<GLSCHOOL_NUM; ++i )
	{
		if ( m_pSchoolImage[i] )
			m_pSchoolImage[i]->SetVisibleSingle( FALSE );
	}

	for ( int i=0; i<GLCI_NUM_8CLASS; ++i )
	{
		if ( m_pClassImage[i] )
			m_pClassImage[i]->SetVisibleSingle( FALSE );
	}

	if ( m_pSelectImage )	
		m_pSelectImage->SetVisibleSingle( FALSE );

	if ( m_pGuildMark )
		m_pGuildMark->SetVisibleSingle( FALSE );

	m_dwPartyID = PARTY_NULL;
	m_dwMarkVer = 0;
	m_bGuildMode = false;
	m_bGuildOnline = false;
}

void CPartyFinderSlot::SlotSelect( BOOL bSelect )
{
	if ( m_pSelectImage )
		m_pSelectImage->SetVisibleSingle( bSelect );
}