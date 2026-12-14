#include "StdAfx.h"
#include "../../Lib_Client/DxGlobalStage.h"
#include "./PartyFinderWindow.h"

#include "./PartyFinderSlot.h"

#include "./BasicLineBoxEx.h"
#include "./BasicTextBoxEx.h"
#include "./BasicTextBox.h"
#include "./BasicScrollBarEx.h"
#include "./BasicScrollThumbFrame.h"
#include "./BasicButton.h"
#include "./BasicTextButton.h"

#include "./UITextControl.h"
#include "./GameTextControl.h"

#include "../../Lib_Client/G-Logic/GLGaeaClient.h"
#include "../../Lib_Client/G-Logic/GLPartyFinder.h"
#include "../../Lib_Engine/DxCommon/DxFontMan.h"

#include "../../Lib_Engine/Core/NSRParam.h"
#include "../../Lib_Helper/CommonContainer.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CPartyFinderWindow::CPartyFinderWindow ( bool bGuildMode ) 
	: m_bGuildMode(bGuildMode)
	, m_nSelectIndexType(-1)
	, m_nCurrentPage(1)
	, m_nMaxPage(1)
	, m_dwSelectedIndex(SPARTY_FINDER_SEARCH_INDEX_NULL)
	, m_pListTextBox(NULL)
	, m_pListScrollBar(NULL)
	, m_pButtonSearch(NULL)
	, m_pButtonPrev(NULL)
	, m_pButtonNext(NULL)
	, m_pTextPage(NULL)
	, m_pTextGuildCount(NULL)
	, m_pTextGuildEmpty(NULL)
{
	for( int i=0; i<PARTY_FINDER_MAX_SLOT; ++i )
	{
		m_pSlot[i] = NULL;
	}
}

CPartyFinderWindow::~CPartyFinderWindow ()
{
}

void CPartyFinderWindow::CreateSubControl ()
{
	CD3DFontPar* pFont9 = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 9, _DEFAULT_FONT_SHADOW_FLAG );

	if ( m_bGuildMode )
	{
		auto addFill = [this](const UIRECT& rc, D3DCOLOR col)
		{
			CUIControl* p = new CUIControl;
			p->CreateSub ( this, "LIVE_SHOP_CART_DIVIDER", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
			p->SetLocalPos ( rc );
			p->SetDiffuse ( col );
			p->SetNoMessage ( TRUE );
			RegisterControl ( p );
		};
		auto addBorder = [&addFill](const UIRECT& rc, D3DCOLOR col)
		{
			addFill( UIRECT(rc.left, rc.top, rc.sizeX, 1.0f), col );
			addFill( UIRECT(rc.left, rc.top + rc.sizeY - 1.0f, rc.sizeX, 1.0f), col );
			addFill( UIRECT(rc.left, rc.top, 1.0f, rc.sizeY), col );
			addFill( UIRECT(rc.left + rc.sizeX - 1.0f, rc.top, 1.0f, rc.sizeY), col );
		};
		auto addHeaderText = [this, pFont9](const UIRECT& rc, int align, const char* txt, D3DCOLOR col)
		{
			CBasicTextBox* pTxt = new CBasicTextBox;
			pTxt->CreateSub ( this, "PARTY_FINDER_RESULT_REGION_TEXT_HEAD" );
			pTxt->SetFont ( pFont9 );
			pTxt->SetTextAlign ( align );
			pTxt->SetLocalPos ( rc );
			pTxt->SetOneLineText ( txt, col );
			pTxt->SetNoMessage ( TRUE );
			RegisterControl ( pTxt );
			return pTxt;
		};

		// Left guide panel
		const UIRECT rcLeft( 6.0f, 24.0f, 208.0f, 412.0f );
		addFill( rcLeft, D3DCOLOR_ARGB(236, 17, 22, 32) );
		addFill( UIRECT(rcLeft.left, rcLeft.top, rcLeft.sizeX, 24.0f), D3DCOLOR_ARGB(248, 28, 42, 64) );
		addBorder( rcLeft, D3DCOLOR_ARGB(210, 68, 92, 128) );
		addFill( UIRECT(rcLeft.left + 1.0f, rcLeft.top + 24.0f, rcLeft.sizeX - 2.0f, 1.0f), D3DCOLOR_ARGB(210, 68, 92, 128) );
		addHeaderText( UIRECT(12.0f, 26.0f, 196.0f, 20.0f), TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y, "\xA4\xD9\xE8\xC1\xD7\xCD\xA4\xE9\xB9\xCB\xD2\xA1\xD4\xC5\xB4\xEC", NS_UITEXTCOLOR::GOLD );

		// Summary box inside left panel
		const UIRECT rcSummary( 14.0f, 386.0f, 192.0f, 38.0f );
		addFill( rcSummary, D3DCOLOR_ARGB(230, 24, 34, 50) );
		addBorder( rcSummary, D3DCOLOR_ARGB(190, 76, 108, 152) );
		m_pTextGuildCount = addHeaderText( UIRECT(18.0f, 394.0f, 184.0f, 22.0f), TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y, "\xBE\xBA\xB7\xD1\xE9\xA7\xCB\xC1\xB4\x20\x30\x20\xA1\xD4\xC5\xB4\xEC", NS_UITEXTCOLOR::PALEGREEN );

		// Right guild table panel
		const UIRECT rcRight( 220.0f, 24.0f, 544.0f, 412.0f );
		addFill( rcRight, D3DCOLOR_ARGB(238, 14, 18, 27) );
		addFill( UIRECT(rcRight.left, rcRight.top, rcRight.sizeX, 24.0f), D3DCOLOR_ARGB(248, 28, 42, 64) );
		addBorder( rcRight, D3DCOLOR_ARGB(210, 68, 92, 128) );
		addFill( UIRECT(rcRight.left + 1.0f, rcRight.top + 24.0f, rcRight.sizeX - 2.0f, 1.0f), D3DCOLOR_ARGB(210, 86, 118, 164) );

		// Column headers aligned with slot layout (slot origin X=224)
		addHeaderText( UIRECT(224.0f, 26.0f, 34.0f, 20.0f), TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y, "\xB5\xC3\xD2", NS_UITEXTCOLOR::GOLD );
		addHeaderText( UIRECT(260.0f, 26.0f, 134.0f, 20.0f), TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y, "\xAA\xD7\xE8\xCD\xA1\xD4\xC5\xB4\xEC", NS_UITEXTCOLOR::GOLD );
		addHeaderText( UIRECT(396.0f, 26.0f, 104.0f, 20.0f), TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y, "\xCB\xD1\xC7\xCB\xB9\xE9\xD2\xA1\xD4\xC5\xB4\xEC", NS_UITEXTCOLOR::GOLD );
		addHeaderText( UIRECT(502.0f, 26.0f, 68.0f, 20.0f), TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y, "\xC3\xD0\xB4\xD1\xBA\xA2\xD1\xE9\xB9", NS_UITEXTCOLOR::GOLD );
		addHeaderText( UIRECT(572.0f, 26.0f, 66.0f, 20.0f), TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y, "\xCA\xC1\xD2\xAA\xD4\xA1", NS_UITEXTCOLOR::GOLD );
		addHeaderText( UIRECT(640.0f, 26.0f, 120.0f, 20.0f), TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y, "\xCA\xB6\xD2\xB9\xD0\x20\x2F\x20\xCA\xC1\xD1\xA4\xC3", NS_UITEXTCOLOR::GOLD );

		// Column divider hairlines in header bar
		const float divX[] = { 258.0f, 394.0f, 500.0f, 570.0f, 638.0f };
		for ( int d = 0; d < 5; ++d )
			addFill( UIRECT(divX[d], 27.0f, 1.0f, 18.0f), D3DCOLOR_ARGB(140, 96, 126, 168) );

		// Bottom paging bar
		const UIRECT rcPage( 220.0f, 440.0f, 544.0f, 42.0f );
		addFill( rcPage, D3DCOLOR_ARGB(236, 17, 22, 32) );
		addBorder( rcPage, D3DCOLOR_ARGB(210, 68, 92, 128) );

		m_pTextGuildEmpty = addHeaderText( UIRECT(230.0f, 210.0f, 524.0f, 24.0f), TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y, "\xC2\xD1\xA7\xE4\xC1\xE8\xC1\xD5\xC3\xD2\xC2\xAA\xD7\xE8\xCD\xA1\xD4\xC5\xB4\xEC\x20\xA1\xB4\xBB\xD8\xE8\xC1\xA4\xE9\xB9\xCB\xD2\xA1\xD4\xC5\xB4\xEC", NS_UITEXTCOLOR::SILVER );
	}
	else
	{
		CBasicLineBox* pBasicLineBox = new CBasicLineBox;
		pBasicLineBox->CreateSub ( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		pBasicLineBox->CreateBaseBoxQuestList( "PARTY_FINDER_SEARCH_REGION_LINEBOX" );
		RegisterControl ( pBasicLineBox );

		pBasicLineBox = new CBasicLineBox;
		pBasicLineBox->CreateSub ( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		pBasicLineBox->CreateBaseBoxQuestList( "PARTY_FINDER_RESULT_REGION_LINEBOX" );
		RegisterControl ( pBasicLineBox );

		pBasicLineBox = new CBasicLineBox;
		pBasicLineBox->CreateSub ( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		pBasicLineBox->CreateBaseBoxQuestList( "PARTY_FINDER_SEARCH_REGION_LINEBOX_HEAD" );
		RegisterControl ( pBasicLineBox );

		pBasicLineBox = new CBasicLineBox;
		pBasicLineBox->CreateSub ( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		pBasicLineBox->CreateBaseBoxQuestList( "PARTY_FINDER_RESULT_REGION_LINEBOX_HEAD" );
		RegisterControl ( pBasicLineBox );

		pBasicLineBox = new CBasicLineBox;
		pBasicLineBox->CreateSub ( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		pBasicLineBox->CreateBaseBoxQuestList( "PARTY_FINDER_RESULT_REGION_LINEBOX_PAGES" );
		RegisterControl ( pBasicLineBox );

		CBasicTextBox* pTextBox = new CBasicTextBox;
		pTextBox->CreateSub ( this, "PARTY_FINDER_SEARCH_REGION_TEXT_HEAD" );
		pTextBox->SetFont ( pFont9 );
		pTextBox->SetTextAlign ( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
		pTextBox->SetText( ID2GAMEWORD( "PARTY_FINDER_TEXT", 0), NS_UITEXTCOLOR::WHITE );
		RegisterControl ( pTextBox );

		pTextBox = new CBasicTextBox;
		pTextBox->CreateSub ( this, "PARTY_FINDER_RESULT_REGION_TEXT_HEAD" );
		pTextBox->SetFont ( pFont9 );
		pTextBox->SetTextAlign ( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
		pTextBox->SetText( ID2GAMEWORD( "PARTY_FINDER_TEXT", 1), NS_UITEXTCOLOR::WHITE );
		RegisterControl ( pTextBox );
	}


	m_pListTextBox = new CBasicTextBoxEx;
	m_pListTextBox->CreateSub ( this, "PARTY_FINDER_SEARCH_REGION_TEXT_SELECT", UI_FLAG_DEFAULT, PARTY_FINDER_SELECTION_TEXTBOX );
	m_pListTextBox->SetFont ( pFont9 );		
	m_pListTextBox->SetLineInterval ( 4.0f );
	m_pListTextBox->SetSensitive ( true );
	m_pListTextBox->SetLimitLine ( 10000 );
	if ( m_bGuildMode )
		m_pListTextBox->SetLocalPos ( UIRECT( 14.0f, 56.0f, 192.0f, 320.0f ) );
	RegisterControl ( m_pListTextBox );

	int nTotalLine = m_pListTextBox->GetVisibleLine ();

	m_pListScrollBar = new CBasicScrollBarEx;
	m_pListScrollBar->CreateSub ( this, "BASIC_SCROLLBAR", UI_FLAG_RIGHT | UI_FLAG_YSIZE, PARTY_FINDER_SELECTION_SCROLLBAR );
	m_pListScrollBar->CreateBaseScrollBar ( "PARTY_FINDER_SEARCH_REGION_SCROLL_SELECT" );
	m_pListScrollBar->GetThumbFrame()->SetState ( 1, nTotalLine );
	if ( m_bGuildMode ) m_pListScrollBar->SetVisibleSingle ( FALSE );
	RegisterControl ( m_pListScrollBar );

	m_pButtonSearch = new CBasicTextButton;
	m_pButtonSearch->CreateSub ( this, "BASIC_TEXT_BUTTON40", UI_FLAG_XSIZE, PARTY_FINDER_BUTTON_SEARCH );
	m_pButtonSearch->CreateBaseButton ( "PARTY_FINDER_SEARCH_BUTTON_SEARCH", CBasicTextButton::SIZE40, CBasicButton::CLICK_FLIP, m_bGuildMode ? "\xA4\xE9\xB9\xCB\xD2\xA1\xD4\xC5\xB4\xEC" : ID2GAMEWORD("PARTY_FINDER_TEXT", 2) );
	RegisterControl ( m_pButtonSearch );


	std::string strSlot[PARTY_FINDER_MAX_SLOT] = 
	{
		"PARTY_FINDER_SLOT_00",
		"PARTY_FINDER_SLOT_01",
		"PARTY_FINDER_SLOT_02",
		"PARTY_FINDER_SLOT_03",
		"PARTY_FINDER_SLOT_04",
		"PARTY_FINDER_SLOT_05",
		"PARTY_FINDER_SLOT_06",
		"PARTY_FINDER_SLOT_07",
	};

	for( int i=0; i<PARTY_FINDER_MAX_SLOT; ++i )
	{
		m_pSlot[i] = new CPartyFinderSlot;
		m_pSlot[i]->CreateSub ( this, strSlot[i].c_str(), UI_FLAG_DEFAULT, PARTY_FINDER_SLOT_00 + i );
		m_pSlot[i]->CreateSubControl ();
		if ( m_bGuildMode )
		{
			m_pSlot[i]->SetLocalPos ( UIRECT( 224.0f, 52.0f + i * 47.0f, 536.0f, 44.0f ) );
			m_pSlot[i]->ConfigureGuildLayout ( (i % 2) == 1 );
		}
		m_pSlot[i]->SetVisibleSingle ( TRUE );
		RegisterControl ( m_pSlot[i] );
	}

	m_pButtonPrev = new CBasicButton;
	m_pButtonPrev->CreateSub ( this, "PARTY_FINDER_RESULT_REGION_PRE_PAGE_BUTTON", UI_FLAG_DEFAULT, PARTY_FINDER_BUTTON_PREV );
	m_pButtonPrev->CreateFlip ( "PARTY_FINDER_RESULT_REGION_PRE_PAGE_BUTTON_F", CBasicButton::CLICK_FLIP );
	m_pButtonPrev->CreateMouseOver ( "PARTY_FINDER_RESULT_REGION_PRE_PAGE_BUTTON_OVER" );
	RegisterControl ( m_pButtonPrev );

	m_pButtonNext = new CBasicButton;
	m_pButtonNext->CreateSub ( this, "PARTY_FINDER_RESULT_REGION_NEXT_PAGE_BUTTON", UI_FLAG_DEFAULT, PARTY_FINDER_BUTTON_NEXT );
	m_pButtonNext->CreateFlip ( "PARTY_FINDER_RESULT_REGION_NEXT_PAGE_BUTTON_F", CBasicButton::CLICK_FLIP );
	m_pButtonNext->CreateMouseOver ( "PARTY_FINDER_RESULT_REGION_NEXT_PAGE_BUTTON_OVER" );
	RegisterControl ( m_pButtonNext );

	m_pTextPage = new CBasicTextBox;
	m_pTextPage->CreateSub ( this, "PARTY_FINDER_RESULT_REGION_CUR_PAGE_TEXT" );
	m_pTextPage->SetFont ( pFont9 );
	m_pTextPage->SetTextAlign ( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	m_pTextPage->SetText( "0" );
	RegisterControl ( m_pTextPage );
}

void CPartyFinderWindow::Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{
	m_pListTextBox->SetUseOverColor ( FALSE );
	if ( m_pListTextBox->GetCount () && 0 <= m_nSelectIndexType )
		m_pListTextBox->SetUseTextColor ( m_nSelectIndexType, FALSE );

	CUIWindowEx::Update ( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );

	if ( m_pListTextBox->GetCount () && 0 <= m_nSelectIndexType )
	{
		m_pListTextBox->SetUseTextColor ( m_nSelectIndexType, TRUE );
		m_pListTextBox->SetTextColor ( m_nSelectIndexType, NS_UITEXTCOLOR::ORANGE );
	}

	CBasicScrollThumbFrame* const pThumbFrame = m_pListScrollBar->GetThumbFrame ();
	const int nTotalLine = m_pListTextBox->GetTotalLine ();
	const int nLinePerOneView = m_pListTextBox->GetVisibleLine ();
	pThumbFrame->SetState ( nTotalLine, nLinePerOneView );
	if ( nLinePerOneView < nTotalLine )
	{
		const int nMovableLine = nTotalLine - nLinePerOneView;
		float fPercent = pThumbFrame->GetPercent ();
		int nPos = (int)floor(fPercent * nMovableLine);
		m_pListTextBox->SetCurLine ( nPos );			
	}

	if ( m_pButtonSearch )
	{
		float fPartyFinderDelayTimer = GLGaeaClient::GetInstance().GetCharacter()->m_fPartyFinderSearchDelayTimer;
		BOOL bCooldown = BOOL( fPartyFinderDelayTimer < RPARAM::fPartyFinderSearchDelay );
	
		m_pButtonSearch->SetVisibleSingle( !bCooldown );
	}
}

void CPartyFinderWindow::TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg )
{
	CUIWindowEx::TranslateUIMessage ( ControlID, dwMsg );

	switch( ControlID )
	{
	case PARTY_FINDER_SELECTION_TEXTBOX:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{
				int nIndex = m_pListTextBox->GetSelectPos ();
				if ( m_pListTextBox->GetCount () <= nIndex || nIndex < 0  ) return ;

				if ( UIMSG_LB_UP & dwMsg )
				{
					DWORD dwType = m_pListTextBox->GetTextData ( nIndex );
					m_nSelectIndexType = nIndex;
					SelectType( dwType );
				}

				m_pListTextBox->SetUseOverColor ( TRUE );
				m_pListTextBox->SetOverColor ( nIndex, NS_UITEXTCOLOR::ORANGE );
			}
		}
		break;

	case PARTY_FINDER_SLOT_00:
	case PARTY_FINDER_SLOT_01:
	case PARTY_FINDER_SLOT_02:
	case PARTY_FINDER_SLOT_03:
	case PARTY_FINDER_SLOT_04:
	case PARTY_FINDER_SLOT_05:
	case PARTY_FINDER_SLOT_06:
	case PARTY_FINDER_SLOT_07:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{
				int nSelect = ControlID - PARTY_FINDER_SLOT_00;
				if ( m_pSlot[nSelect] )
				{
					if ( CHECK_LB_UP_LIKE ( dwMsg ) )	
					{
						SelectSlot(nSelect);
					}
				}
			}
		}break;

	case PARTY_FINDER_BUTTON_PREV:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{
				if ( CHECK_LB_UP_LIKE ( dwMsg ) )	
				{
					m_nCurrentPage --;
					if ( m_nCurrentPage < 1 )
						m_nCurrentPage = 1;
					ShowSlot( m_nCurrentPage );
				}
			}
		}break;

	case PARTY_FINDER_BUTTON_NEXT:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{
				if ( CHECK_LB_UP_LIKE ( dwMsg ) )	
				{
					if ( m_nCurrentPage >= m_nMaxPage )	return;

					m_nCurrentPage ++;
					ShowSlot( m_nCurrentPage );
				}
			}
		}break;

	case PARTY_FINDER_BUTTON_SEARCH:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{
				if ( CHECK_LB_UP_LIKE ( dwMsg ) )	
				{
					SearchParty();
				}
			}
		}break;
	};
}

void CPartyFinderWindow::SetVisibleSingle ( BOOL bVisible )
{
	CUIWindowEx::SetVisibleSingle( bVisible );

	if( bVisible )
	{
		InitData();
	}
	else
	{
		ResetData();
	}
}

void CPartyFinderWindow::InitData()
{
	ResetData();

    if (m_bGuildMode)
    {
        m_pListTextBox->AddText("\x31\x2E\x20\xA1\xB4\xBB\xD8\xE8\xC1\xA4\xE9\xB9\xCB\xD2\xA1\xD4\xC5\xB4\xEC\xE0\xBE\xD7\xE8\xCD\xE1\xCA\xB4\xA7\xC3\xD2\xC2\xAA\xD7\xE8\xCD\xC5\xE8\xD2\xCA\xD8\xB4", NS_UITEXTCOLOR::WHITE);
        m_pListTextBox->AddText("\x32\x2E\x20\xA1\xB4\xCA\xC1\xD1\xA4\xC3\xE0\xBE\xD7\xE8\xCD\xCA\xE8\xA7\xA4\xD3\xA2\xCD\xE0\xA2\xE9\xD2\xC3\xE8\xC7\xC1\xA1\xD4\xC5\xB4\xEC", NS_UITEXTCOLOR::SILVER);
        m_pListTextBox->AddText("\x33\x2E\x20\xCA\xE8\xA7\xA4\xD3\xA2\xCD\xE4\xB4\xE9\xE0\xA9\xBE\xD2\xD0\xCB\xD1\xC7\xCB\xB9\xE9\xD2\xA1\xD4\xC5\xB4\xEC\xB7\xD5\xE8\xCD\xCD\xB9\xE4\xC5\xB9\xEC", NS_UITEXTCOLOR::SILVER);
        SearchParty();
        UpdateGuildSearchResult();
        return;
    }
	SPARTY_FINDER_MAP_DATA_MAP& mapData = GLPartyFinder::GetInstance().m_mapPartyFinderMap;

	SPARTY_FINDER_MAP_DATA_MAP_ITER it_b = mapData.begin();
	SPARTY_FINDER_MAP_DATA_MAP_ITER it_e = mapData.end();
	for ( ; it_b != it_e; ++it_b )
	{
		const SPARTY_FINDER_MAP_DATA& sData = (*it_b).second;

		int nIndex = m_pListTextBox->AddText ( sData.strMapName.c_str(), NS_UITEXTCOLOR::WHITE );
		m_pListTextBox->SetTextData ( nIndex, sData.dwIndex );
	}

	//select first line 
	if ( m_pListTextBox->GetCount () > 0 )
	{
		m_pListTextBox->SetSelectPos( 0 );
		int nIndex = m_pListTextBox->GetSelectPos ();
		if ( m_pListTextBox->GetCount () <= nIndex || nIndex < 0 ) return;
		DWORD dwType = m_pListTextBox->GetTextData ( nIndex );
		m_nSelectIndexType = nIndex;
		SelectType( dwType );
		m_pListTextBox->SetUseOverColor ( TRUE );
		m_pListTextBox->SetOverColor ( nIndex, NS_UITEXTCOLOR::ORANGE );
	}

	UpdateSearchResult();
}

void CPartyFinderWindow::ResetData()
{
	common_vector_free( m_vecResult );
	m_vecGuildResult.clear();

	m_dwSearchType = 0;

	m_nCurrentPage = 1;
	m_nSelectIndexType = -1;

	m_nMaxPage = 1;
	
	m_dwSelectedIndex = SPARTY_FINDER_SEARCH_INDEX_NULL;

	if ( m_pListTextBox )
		m_pListTextBox->ClearText();

	for ( int i=0; i<PARTY_FINDER_MAX_SLOT; ++i )
	{
		if( m_pSlot[i] )
		{
			m_pSlot[i]->DataReset();
			m_pSlot[i]->SetVisibleSingle( FALSE );
		}
	}

	if ( m_pTextPage )
	{
		CString strTemp;
		strTemp.Format( "%d", m_nCurrentPage );
		m_pTextPage->ClearText();
		m_pTextPage->SetText( strTemp.GetString() );
	}
}

void CPartyFinderWindow::ShowSlot( int nPage )
{
	for ( int i=0; i< PARTY_FINDER_MAX_SLOT; ++ i )
	{
		if( m_pSlot[i] )
		{
			m_pSlot[i]->DataReset();
			m_pSlot[i]->SetVisibleSingle( FALSE );
		}
	}

	SelectSlot( PARTY_FINDER_MAX_SLOT );

	if ( nPage < 1 )	return;

	int nEnd = nPage * PARTY_FINDER_MAX_SLOT;
	int nStart = nEnd - PARTY_FINDER_MAX_SLOT;
	int nSlot = 0;

	for ( int i=nStart; i<nEnd; ++i )
	{
        if (m_bGuildMode ? i >= (int)m_vecGuildResult.size() : i >= (int)m_vecResult.size()) continue;

		if ( m_pSlot[nSlot] )
		{
			m_pSlot[nSlot]->SetVisibleSingle( TRUE );
            if (m_bGuildMode) m_pSlot[nSlot]->DataSetGuild(&m_vecGuildResult[i]);
            else m_pSlot[nSlot]->DataSet( &m_vecResult[i] );
			nSlot ++;
		}
	}

	if ( m_pTextPage )
	{
		CString strTemp;
		if ( m_bGuildMode )
			strTemp.Format( "%d / %d", nPage, m_nMaxPage );
		else
			strTemp.Format( "%d", nPage );
		m_pTextPage->ClearText();
		m_pTextPage->SetText( strTemp.GetString() );
	}

	if ( m_bGuildMode && m_pTextGuildEmpty )
		m_pTextGuildEmpty->SetVisibleSingle( m_vecGuildResult.empty() ? TRUE : FALSE );
}

void CPartyFinderWindow::SelectSlot( int nSelect )
{
	for ( int i=0; i< PARTY_FINDER_MAX_SLOT; ++ i )
	{
		if ( m_pSlot[i] )
			m_pSlot[i]->SlotSelect( FALSE );
	}

	if ( nSelect >= 0 && nSelect < PARTY_FINDER_MAX_SLOT )
	{
		if ( m_pSlot[nSelect] )
		{
			if ( m_pSlot[nSelect]->IsVisible() )
				m_pSlot[nSelect]->SlotSelect( TRUE );
		}
	}
}

void CPartyFinderWindow::SelectType( DWORD dwIndex )
{
	m_dwSelectedIndex = dwIndex;
}

void CPartyFinderWindow::SearchParty()
{
    if (m_bGuildMode)
    {
        gGuildFinderRows.clear();
        GLMSG::SNET_GUILDFINDER_SEARCH req; NETSEND(&req.nmg);
    }
    else GLGaeaClient::GetInstance().GetCharacter()->PartyFinderSearch( m_dwSelectedIndex );
}

void CPartyFinderWindow::UpdateGuildSearchResult()
{
    if (!m_bGuildMode) return;
    m_vecGuildResult = gGuildFinderRows;
    m_nMaxPage = max(1, ((int)m_vecGuildResult.size() + PARTY_FINDER_MAX_SLOT - 1) / PARTY_FINDER_MAX_SLOT);
    m_nCurrentPage = 1;
    if ( m_pTextGuildCount )
    {
        CString strCnt;
        strCnt.Format("\xBE\xBA\xB7\xD1\xE9\xA7\xCB\xC1\xB4\x20\x25\x75\x20\xA1\xD4\xC5\xB4\xEC", (unsigned)m_vecGuildResult.size());
        m_pTextGuildCount->SetOneLineText(strCnt.GetString(), m_vecGuildResult.empty() ? NS_UITEXTCOLOR::SILVER : NS_UITEXTCOLOR::PALEGREEN);
    }
    ShowSlot(m_nCurrentPage);
}

void CPartyFinderWindow::UpdateSearchResult()
{
	common_vector_free( m_vecResult );
	m_vecResult = GLGaeaClient::GetInstance().m_vecPartyFinderResult;

	m_nMaxPage = 1 + ( (int)m_vecResult.size() / PARTY_FINDER_MAX_SLOT );
	m_nCurrentPage = 1;

	ShowSlot( m_nCurrentPage );
}