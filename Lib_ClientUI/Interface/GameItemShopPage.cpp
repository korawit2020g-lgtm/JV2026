#include "stdafx.h"

#include "../../Lib_Engine/DxCommon/DxFontMan.h"
#include "../../Lib_Engine/DxCommon/DxInputDevice.h"

#include "./GameTextControl.h"
#include "./UITextControl.h"

#include "../../Lib_Client/G-Logic/GLGameItemShopClient.h"
#include "../../Lib_Client/G-Logic/GLItem.h"
#include "../../Lib_Client/G-Logic/GLItemMan.h"

#include "./GameItemShopPage.h"

#include "./GameItemShopPageType.h"
#include "./GameItemShopPageItemSlot.h"
#include "./GameItemShopPagePreview.h"

#include "./InnerInterface.h"
#include "./BasicLineBoxEx.h"
#include "./BasicButton.h"
#include "./BasicTextBox.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif


CGameItemShopPage::CGameItemShopPage ()
	: m_wPageType(GAME_ITEM_SHOP_TYPE_NONE)
	, m_wCategory(GAME_ITEM_SHOP_CATEGORY_SPECIAL)
	, m_nCurrentPage(1)
	, m_nMaxPage(1)
	, m_sSelected(false)
	, m_pType(NULL)
	, m_pButtonPrev(NULL)
	, m_pButtonNext(NULL)
	, m_pTextPage(NULL)
	, m_pTextPointInfo(NULL)
	, m_pPreview(NULL)
{
	for ( int i=0; i<GAME_ITEM_SHOP_MAX_ITEM; ++i )
	{
		m_pSlot[i] = NULL;
	}
}

CGameItemShopPage::~CGameItemShopPage ()
{
}

void CGameItemShopPage::CreateSubControl ()
{
	CD3DFontPar* pFont9 = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 9, _DEFAULT_FONT_SHADOW_FLAG );
	CD3DFontPar* pFontPoint = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 12, _DEFAULT_FONT_SHADOW_FLAG );

	auto makePanel = [&]( const UIRECT& rc, DWORD dwFill, DWORD dwBorder )
	{
		CUIControl* pBg = new CUIControl;
		pBg->CreateSub ( this, "LIVE_SHOP_CART_DIVIDER" );
		pBg->SetLocalPos ( rc );
		pBg->SetDiffuse ( dwFill );
		pBg->SetNoMessage ( TRUE );
		RegisterControl ( pBg );

		const UIRECT edges[4] = {
			UIRECT( rc.left, rc.top, rc.sizeX, 1.0f ),
			UIRECT( rc.left, rc.top + rc.sizeY - 1.0f, rc.sizeX, 1.0f ),
			UIRECT( rc.left, rc.top, 1.0f, rc.sizeY ),
			UIRECT( rc.left + rc.sizeX - 1.0f, rc.top, 1.0f, rc.sizeY )
		};
		for ( int e = 0; e < 4; ++e )
		{
			CUIControl* pEdge = new CUIControl;
			pEdge->CreateSub ( this, "LIVE_SHOP_CART_DIVIDER" );
			pEdge->SetLocalPos ( edges[e] );
			pEdge->SetDiffuse ( dwBorder );
			pEdge->SetNoMessage ( TRUE );
			RegisterControl ( pEdge );
		}
	};

	// Panel 1 (Left): Item Table area (X=4..504, Y=4..550) - Deep dark slate-navy
	makePanel( UIRECT( 4.0f, 4.0f, 500.0f, 546.0f ), D3DCOLOR_ARGB( 240, 14, 19, 28 ), D3DCOLOR_ARGB( 220, 82, 104, 138 ) );

	// Center vertical divider & pagination divider inside Panel 1
	{
		CUIControl* pVDiv = new CUIControl;
		pVDiv->CreateSub ( this, "LIVE_SHOP_CART_DIVIDER" );
		pVDiv->SetLocalPos ( UIRECT( 254.0f, 10.0f, 1.0f, 502.0f ) );
		pVDiv->SetDiffuse ( D3DCOLOR_ARGB( 150, 96, 120, 158 ) );
		pVDiv->SetNoMessage ( TRUE );
		RegisterControl ( pVDiv );

		CUIControl* pPagDiv = new CUIControl;
		pPagDiv->CreateSub ( this, "LIVE_SHOP_CART_DIVIDER" );
		pPagDiv->SetLocalPos ( UIRECT( 10.0f, 515.0f, 488.0f, 1.0f ) );
		pPagDiv->SetDiffuse ( D3DCOLOR_ARGB( 170, 96, 120, 158 ) );
		pPagDiv->SetNoMessage ( TRUE );
		RegisterControl ( pPagDiv );
	}

	// Panel 2 (Middle-Right): Vertical Category Sidebar (X=508..614, Y=4..550) - Distinct dark indigo
	makePanel( UIRECT( 508.0f, 4.0f, 106.0f, 546.0f ), D3DCOLOR_ARGB( 240, 22, 24, 42 ), D3DCOLOR_ARGB( 220, 124, 112, 168 ) );

	// Panel 3 (Far-Right): Wallet Header (X=618..860, Y=4..48) - Distinct warm gold header
	makePanel( UIRECT( 618.0f, 4.0f, 242.0f, 44.0f ), D3DCOLOR_ARGB( 242, 34, 29, 20 ), D3DCOLOR_ARGB( 220, 186, 156, 86 ) );

	// Panel 3 (Far-Right): Cart & Checkout Backdrop (X=618..860, Y=52..550) - Distinct dark charcoal
	makePanel( UIRECT( 618.0f, 52.0f, 242.0f, 498.0f ), D3DCOLOR_ARGB( 240, 20, 20, 26 ), D3DCOLOR_ARGB( 220, 96, 94, 110 ) );

	// Vertical category menu mounted inside Panel 2
	m_pType = new CGameItemShopPageType;
	m_pType->CreateSub ( this, "GAME_ITEM_SHOP_PAGE_CATEGORY_LINE", UI_FLAG_DEFAULT, GAME_ITEM_SHOP_PAGE_TYPE );
	m_pType->SetLocalPos ( UIRECT( 508.0f, 4.0f, 106.0f, 546.0f ) );
	m_pType->CreateSubControl ();
	m_pType->SetVisibleSingle( TRUE );
	RegisterControl ( m_pType );

	std::string str[GAME_ITEM_SHOP_MAX_ITEM] = 
	{
		"GAME_ITEM_SHOP_PAGE_ITEM_00",
		"GAME_ITEM_SHOP_PAGE_ITEM_01",
		"GAME_ITEM_SHOP_PAGE_ITEM_02",
		"GAME_ITEM_SHOP_PAGE_ITEM_03",
		"GAME_ITEM_SHOP_PAGE_ITEM_04",
		"GAME_ITEM_SHOP_PAGE_ITEM_05",
		"GAME_ITEM_SHOP_PAGE_ITEM_06",
		"GAME_ITEM_SHOP_PAGE_ITEM_07",
		"GAME_ITEM_SHOP_PAGE_ITEM_08",
		"GAME_ITEM_SHOP_PAGE_ITEM_09",
		"GAME_ITEM_SHOP_PAGE_ITEM_10",
		"GAME_ITEM_SHOP_PAGE_ITEM_11",
		"GAME_ITEM_SHOP_PAGE_ITEM_12",
		"GAME_ITEM_SHOP_PAGE_ITEM_13",
	};

	for ( int i=0; i<GAME_ITEM_SHOP_MAX_ITEM; ++i )
	{
		const int nRow = i / 2;
		const int nCol = i % 2;
		m_pSlot[i] = new CGameItemShopPageItemSlot;
		m_pSlot[i]->CreateSub ( this, str[i].c_str(), UI_FLAG_DEFAULT, GAME_ITEM_SHOP_ITEM00 + i );
		m_pSlot[i]->SetLocalPos ( UIRECT( nCol == 0 ? 10.0f : 257.0f, 10.0f + float(nRow) * 72.0f, 242.0f, 68.0f ) );
		m_pSlot[i]->CreateSubControl ( i );
		m_pSlot[i]->SetVisibleSingle ( FALSE );
		RegisterControl ( m_pSlot[i] );
	}

	// Pagination centered at bottom of Panel 1 (X=4..504, center=254)
	makePanel( UIRECT( 231.0f, 522.0f, 46.0f, 20.0f ), D3DCOLOR_ARGB( 235, 22, 30, 44 ), D3DCOLOR_ARGB( 200, 108, 128, 162 ) );

	m_pTextPage = new CBasicTextBox;
	m_pTextPage->CreateSub ( this, "GAME_ITEM_SHOP_PAGE_NUM_TEXT" );
	m_pTextPage->SetLocalPos ( UIRECT( 231.0f, 522.0f, 46.0f, 20.0f ) );
	m_pTextPage->SetFont ( pFont9 );
	m_pTextPage->SetTextAlign ( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	m_pTextPage->SetText( "1/1" );
	RegisterControl ( m_pTextPage );

	m_pButtonPrev = new CBasicButton;
	m_pButtonPrev->CreateSub ( this, "GAME_ITEM_SHOP_PRE_PAGE_BUTTON", UI_FLAG_DEFAULT, GAME_ITEM_SHOP_PREV_BUTTON );
	m_pButtonPrev->CreateFlip ( "GAME_ITEM_SHOP_PRE_PAGE_BUTTON_F", CBasicButton::CLICK_FLIP );
	m_pButtonPrev->CreateMouseOver ( "GAME_ITEM_SHOP_PRE_PAGE_BUTTON_OVER" );
	m_pButtonPrev->SetLocalPos ( UIRECT( 207.0f, 524.0f, 19.0f, 15.0f ) );
	RegisterControl ( m_pButtonPrev );

	m_pButtonNext = new CBasicButton;
	m_pButtonNext->CreateSub ( this, "GAME_ITEM_SHOP_NEXT_PAGE_BUTTON", UI_FLAG_DEFAULT, GAME_ITEM_SHOP_NEXT_BUTTON );
	m_pButtonNext->CreateFlip ( "GAME_ITEM_SHOP_NEXT_PAGE_BUTTON_F", CBasicButton::CLICK_FLIP );
	m_pButtonNext->CreateMouseOver ( "GAME_ITEM_SHOP_NEXT_PAGE_BUTTON_OVER" );
	m_pButtonNext->SetLocalPos ( UIRECT( 282.0f, 524.0f, 19.0f, 15.0f ) );
	RegisterControl ( m_pButtonNext );

	m_pTextPointInfo = new CBasicTextBox;
	m_pTextPointInfo->CreateSub ( this, "GAME_ITEM_SHOP_PAGE_POINT_INFO" );
	m_pTextPointInfo->SetLocalPos ( UIRECT( 622.0f, 6.0f, 234.0f, 40.0f ) );
	m_pTextPointInfo->SetFont ( pFontPoint );
	m_pTextPointInfo->SetTextAlign ( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	m_pTextPointInfo->SetText( "0" );
	RegisterControl ( m_pTextPointInfo );
}
void CGameItemShopPage::TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg )
{
	CUIGroup::TranslateUIMessage ( ControlID, dwMsg );

	switch( ControlID )
	{

	case GAME_ITEM_SHOP_ITEM00:
	case GAME_ITEM_SHOP_ITEM01:
	case GAME_ITEM_SHOP_ITEM02:
	case GAME_ITEM_SHOP_ITEM03:
	case GAME_ITEM_SHOP_ITEM04:
	case GAME_ITEM_SHOP_ITEM05:
	case GAME_ITEM_SHOP_ITEM06:
	case GAME_ITEM_SHOP_ITEM07:
	case GAME_ITEM_SHOP_ITEM08:
	case GAME_ITEM_SHOP_ITEM09:
	case GAME_ITEM_SHOP_ITEM10:
	case GAME_ITEM_SHOP_ITEM11:
	case GAME_ITEM_SHOP_ITEM12:
	case GAME_ITEM_SHOP_ITEM13:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{
				int nSelect = ControlID - GAME_ITEM_SHOP_ITEM00;

				if ( m_pSlot[nSelect] && m_pSlot[nSelect]->IsVisible() && m_pSlot[nSelect]->HasItem() )
				{
					SITEMCUSTOM sitemcustom;
					sitemcustom.sNativeID = m_pSlot[nSelect]->m_sData.sItemID;	
					SITEM* pitem_data = GLItemMan::GetInstance().GetItem( sitemcustom.sNativeID );
					if (!pitem_data) return;
					if ( pitem_data && pitem_data->ISPILE() )	sitemcustom.wTurnNum = pitem_data->GETAPPLYNUM();

					// Both the icon and row show item details; purchase/add buttons stay excluded.
					if ( !(UIMSG_GAME_ITEM_SHOP_SLOT_BUTTON & dwMsg) &&
						sitemcustom.sNativeID != NATIVEID_NULL () )
						CInnerInterface::GetInstance().SHOW_ITEM_INFO( sitemcustom, FALSE, FALSE, FALSE, NULL, NULL, NATIVEID_NULL() );

					if ( UIMSG_GAME_ITEM_SHOP_SLOT_BUTTON & dwMsg )
					{
						
					}
					else
					{
						if ( CHECK_LB_UP_LIKE ( dwMsg ) )	
						{
							SelectItem(nSelect);
						}

						/*item preview, Juver, 2017/07/27 */
						if ( DxInputDevice::GetInstance().GetKeyState ( DIK_LMENU  ) & DXKEY_DOWNED )
						{
							if ( dwMsg & UIMSG_LB_UP )
							{
								CInnerInterface::GetInstance().PreviewItem( sitemcustom );
								return;
							}
						}

						/*box contents, Juver, 2017/08/30 */
						if ( DxInputDevice::GetInstance().GetKeyState ( DIK_LMENU  ) & DXKEY_DOWNED )
						{
							if ( dwMsg & UIMSG_RB_UP )
							{
								CInnerInterface::GetInstance().ShowBoxContents( sitemcustom.sNativeID );
								return;
							}
						}

						if ( DxInputDevice::GetInstance().GetKeyState ( DIK_LCONTROL  ) & DXKEY_DOWNED )
						{
							if ( dwMsg & UIMSG_LB_UP )
							{
								CInnerInterface::GetInstance().ReqMaxRVShow( sitemcustom );
								return;
							}
						}

					}
				

				}
			}
		}break;

	case GAME_ITEM_SHOP_PAGE_TYPE:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{
				if ( dwMsg & UIMSG_GAME_ITEM_SHOP_SELECT )
				{
					if ( m_pType )
					{
						m_wCategory = (WORD)m_pType->GetSelect();
						SelectType();
					}
				}
			}
		}break;

	case GAME_ITEM_SHOP_PREV_BUTTON:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{
				if ( CHECK_LB_UP_LIKE ( dwMsg ) )	
				{
					m_nCurrentPage --;
					if ( m_nCurrentPage < 1 )
						m_nCurrentPage = 1;
					ShowItem();
				}
			}
		}break;

	case GAME_ITEM_SHOP_NEXT_BUTTON:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{
				if ( CHECK_LB_UP_LIKE ( dwMsg ) )	
				{
					if ( m_nCurrentPage >= m_nMaxPage )	return;

					m_nCurrentPage ++;
					ShowItem();
				}
			}
		}break;
	};
}

void CGameItemShopPage::Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{
	CUIGroup::Update ( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );

	if ( m_pTextPointInfo )
	{
		m_pTextPointInfo->ClearText();

		DWORD dwPoint = 0;

		if ( m_wPageType == GAME_ITEM_SHOP_TYPE_POINT )
			dwPoint = GLGameItemShopClient::GetInstance().m_dwUserPoint;
		else if ( m_wPageType == GAME_ITEM_SHOP_TYPE_VOTE )
			dwPoint = GLGameItemShopClient::GetInstance().m_dwVotePoint;

		int nIndex = m_pTextPointInfo->AddText( m_wPageType==GAME_ITEM_SHOP_TYPE_POINT ? ID2GAMEEXTEXT("LIVE_SHOP_TH_TOPUP") : ID2GAMEEXTEXT("LIVE_SHOP_TH_ONLINE"), m_wPageType==GAME_ITEM_SHOP_TYPE_POINT?D3DCOLOR_XRGB(230,201,125):D3DCOLOR_XRGB(108,202,218) );
		m_pTextPointInfo->AddString( nIndex, " : ", NS_UITEXTCOLOR::WHITE );
		m_pTextPointInfo->AddString( nIndex, NS_UITEXTCONTROL::MAKE_MONEY_FORMAT( (LONGLONG)dwPoint, 3, "," ), NS_UITEXTCOLOR::YELLOW );
	}
	
}

void CGameItemShopPage::ReloadShop()
{
	if ( m_pType )
	{
		m_pType->DefaultSelect();
		m_wCategory = (WORD)m_pType->GetSelect();
	}

	SelectType();
}

void CGameItemShopPage::DefaultPreview()
{
	if ( m_pPreview )
		m_pPreview->DefaultPreview();
}

void CGameItemShopPage::SetSearchFilter( const char* szFilter )
{
	std::string next = szFilter ? szFilter : "";
	while ( !next.empty() && (next[0] == ' ' || next[0] == '\t') ) next.erase( next.begin() );
	while ( !next.empty() && (next[next.size() - 1] == ' ' || next[next.size() - 1] == '\t') ) next.erase( next.end() - 1 );
	if ( m_strSearchFilter == next ) return;
	m_strSearchFilter = next;
	SelectType();
}

void CGameItemShopPage::SelectType()
{
	m_vecShop.clear();
	
	const SGAME_ITEM_SHOP_DATA_MAP& mapShop = GLGameItemShopClient::GetInstance().m_mapItemShop;
	SGAME_ITEM_SHOP_DATA_MAP_CITER it_b = mapShop.begin();
	SGAME_ITEM_SHOP_DATA_MAP_CITER it_e = mapShop.end();

	for ( ; it_b != it_e; ++it_b )
	{
		const SGAME_ITEM_SHOP_DATA& sData = (*it_b).second;

		if ( sData.wType != m_wPageType )
			continue;

		if ( !m_strSearchFilter.empty() )
		{
			std::string needleLower = m_strSearchFilter;
			for ( size_t i = 0; i < needleLower.size(); ++i )
				needleLower[i] = static_cast<char>(tolower(static_cast<unsigned char>(needleLower[i])));

			SITEM* pItem = GLItemMan::GetInstance().GetItem( sData.sItemID );
			std::string nameLower = (pItem && pItem->GetName()) ? pItem->GetName() : "";
			for ( size_t i = 0; i < nameLower.size(); ++i )
				nameLower[i] = static_cast<char>(tolower(static_cast<unsigned char>(nameLower[i])));

			char idBuf[32] = {0};
			sprintf_s( idBuf, "%u,%u", (unsigned)sData.sItemID.wMainID, (unsigned)sData.sItemID.wSubID );
			char idSpBuf[32] = {0};
			sprintf_s( idSpBuf, "%u %u", (unsigned)sData.sItemID.wMainID, (unsigned)sData.sItemID.wSubID );

			if ( nameLower.find( needleLower ) == std::string::npos &&
				 std::string(idBuf).find( needleLower ) == std::string::npos &&
				 std::string(idSpBuf).find( needleLower ) == std::string::npos )
				continue;
		}
		else if ( sData.wCategory != m_wCategory )
			continue;

		m_vecShop.push_back( sData );
	}

	m_nCurrentPage = 1;
	m_nMaxPage = (std::max)(1,((int)m_vecShop.size()+GAME_ITEM_SHOP_MAX_ITEM-1)/GAME_ITEM_SHOP_MAX_ITEM);

	ShowItem();
}

void CGameItemShopPage::ShowItem()
{
	for ( int i=0; i< GAME_ITEM_SHOP_MAX_ITEM; ++ i )
	{
		if (!m_pSlot[i]) continue;
		m_pSlot[i]->ItemReset();
		m_pSlot[i]->SetVisibleSingle( FALSE );
	}

	SelectItem( GAME_ITEM_SHOP_MAX_ITEM );

	int nPage = m_nCurrentPage;

	if ( nPage < 1 )	return;

	int nEnd = nPage * GAME_ITEM_SHOP_MAX_ITEM;
	int nStart = nEnd - GAME_ITEM_SHOP_MAX_ITEM;
	int nSlot = 0;

	for ( int i=nStart; i<nEnd; ++i )
	{
		if ( i >= m_vecShop.size() )	continue;

		if ( m_pSlot[nSlot] )
		{
			m_pSlot[nSlot]->ItemSet( &m_vecShop[i] );
			m_pSlot[nSlot]->SetVisibleSingle( m_pSlot[nSlot]->HasItem() );
			nSlot ++;
		}
	}

	if ( m_pTextPage )
	{
		CString strTemp;
		strTemp.Format( "%d/%d", nPage, m_nMaxPage );
		m_pTextPage->ClearText();
		m_pTextPage->SetText( strTemp.GetString() );
	}
}

void CGameItemShopPage::SelectItem( int nSelect )
{
	for ( int i=0; i< GAME_ITEM_SHOP_MAX_ITEM; ++ i )
	{
		if ( m_pSlot[i] )
			m_pSlot[i]->ItemSelect( FALSE );
	}

	m_sSelected=NATIVEID_NULL();
	if ( nSelect >= 0 && nSelect < GAME_ITEM_SHOP_MAX_ITEM )
	{
		if ( m_pSlot[nSelect] && m_pSlot[nSelect]->HasItem() && m_pSlot[nSelect]->IsVisible() )
		{
			if ( m_pSlot[nSelect]->IsVisible() )
				m_pSlot[nSelect]->ItemSelect( TRUE );

			m_sSelected = m_pSlot[nSelect]->m_sData.sItemID;
		}
	}
	else
	{
		m_sSelected = NATIVEID_NULL();
	}

	if (m_pPreview) m_pPreview->DataShow(m_sSelected);
}