#include "stdafx.h"
#include "../../Lib_Engine/DxCommon/DxFontMan.h"
#include "../../Lib_Engine/GUInterface/UITextUtil.h"

#include "../../Lib_Client/G-Logic/GLItemDef.h"
#include "../../Lib_Client/G-Logic/GLItemMan.h"
#include "../../Lib_Client/G-Logic/GLGameItemShopClient.h"

#include "./GameTextControl.h"
#include "./UITextControl.h"

#include "./BasicLineBox.h"
#include "./BasicTextBox.h"
#include "./ItemImage.h"
#include "./BasicTextButton.h"
#include "./InnerInterface.h"

#include "./GameItemShopPageItemSlot.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CGameItemShopPageItemSlot::CGameItemShopPageItemSlot ()
	: m_pSelectImage(NULL)
	, m_pTextName(NULL)
	, m_pTextPrice(NULL)
	, m_pTextStock(NULL)
	, m_pItemImage(NULL)
	, m_pBuyButton(NULL)
	, m_pBuyNowButton(NULL)
	, m_pPreviewButton(NULL)
	, m_sData( SGAME_ITEM_SHOP_DATA() )
	, m_fUpdateTime(0.0f)
{
}

CGameItemShopPageItemSlot::~CGameItemShopPageItemSlot ()
{
}

void CGameItemShopPageItemSlot::CreateSubControl ( int nSlotIndex )
{
	CD3DFontPar* pFont8 = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 8, _DEFAULT_FONT_FLAG );
	CD3DFontPar* pFontName = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 9, _DEFAULT_FONT_SHADOW_FLAG );

	const float kSlotW = 242.0f;
	const float kSlotH = 68.0f;
	const int nRow = nSlotIndex / 2;
	const int nCol = nSlotIndex % 2;

	// Distinct alternating table cell background (using white swatch LIVE_SHOP_CART_DIVIDER tinted to exact RGB)
	CUIControl* pCellBg = new CUIControl;
	pCellBg->CreateSub ( this, "LIVE_SHOP_CART_DIVIDER" );
	pCellBg->SetLocalPos ( UIRECT( 1.0f, 1.0f, kSlotW - 2.0f, kSlotH - 2.0f ) );
	const DWORD dwCellColor = ( (nRow + nCol) % 2 == 0 )
		? D3DCOLOR_ARGB( 235, 22, 32, 48 )   // Deep slate-blue cell
		: D3DCOLOR_ARGB( 235, 34, 40, 52 );  // Lighter steel-charcoal cell
	pCellBg->SetDiffuse ( dwCellColor );
	pCellBg->SetNoMessage ( TRUE );
	RegisterControl ( pCellBg );

	// Subtle top accent strip on header half of card
	CUIControl* pTopShade = new CUIControl;
	pTopShade->CreateSub ( this, "LIVE_SHOP_CART_DIVIDER" );
	pTopShade->SetLocalPos ( UIRECT( 1.0f, 1.0f, kSlotW - 2.0f, 22.0f ) );
	pTopShade->SetDiffuse ( D3DCOLOR_ARGB( 45, 255, 255, 255 ) );
	pTopShade->SetNoMessage ( TRUE );
	RegisterControl ( pTopShade );

	// Crisp 1px table grid borders around every slot
	const DWORD dwBorderColor = D3DCOLOR_ARGB( 220, 96, 118, 152 );
	const UIRECT rcBorders[4] = {
		UIRECT( 0.0f, 0.0f, kSlotW, 1.0f ),              // Top
		UIRECT( 0.0f, kSlotH - 1.0f, kSlotW, 1.0f ),     // Bottom
		UIRECT( 0.0f, 0.0f, 1.0f, kSlotH ),              // Left
		UIRECT( kSlotW - 1.0f, 0.0f, 1.0f, kSlotH )      // Right
	};
	for ( int b = 0; b < 4; ++b )
	{
		CUIControl* pEdge = new CUIControl;
		pEdge->CreateSub ( this, "LIVE_SHOP_CART_DIVIDER" );
		pEdge->SetLocalPos ( rcBorders[b] );
		pEdge->SetDiffuse ( dwBorderColor );
		pEdge->SetNoMessage ( TRUE );
		RegisterControl ( pEdge );
	}

	m_pSelectImage = new CUIControl;
	m_pSelectImage->CreateSub ( this, "LIVE_SHOP_CART_DIVIDER" );
	m_pSelectImage->SetLocalPos ( UIRECT( 1.0f, 1.0f, kSlotW - 2.0f, kSlotH - 2.0f ) );
	m_pSelectImage->SetDiffuse ( D3DCOLOR_ARGB( 85, 230, 195, 90 ) );
	m_pSelectImage->SetNoMessage ( TRUE );
	m_pSelectImage->SetVisibleSingle( FALSE );
	RegisterControl ( m_pSelectImage );

	// Inset frame behind item icon
	CUIControl* pIconBack = new CUIControl;
	pIconBack->CreateSub ( this, "LIVE_SHOP_CART_DIVIDER" );
	pIconBack->SetLocalPos ( UIRECT( 6.0f, 6.0f, 39.0f, 39.0f ) );
	pIconBack->SetDiffuse ( D3DCOLOR_ARGB( 230, 12, 16, 24 ) );
	pIconBack->SetNoMessage ( TRUE );
	RegisterControl ( pIconBack );

	m_pTextName = new CBasicTextBox;
	m_pTextName->CreateSub ( this, "GAME_ITEM_SHOP_ITEM_LIST_NODE_NAME" );
	m_pTextName->SetLocalPos( UIRECT( 50.0f, 5.0f, 188.0f, 17.0f ) );
	m_pTextName->SetFont ( pFontName );
	m_pTextName->SetTextAlign( TEXT_ALIGN_LEFT );
	RegisterControl ( m_pTextName );

	m_pTextPrice = new CBasicTextBox;
	m_pTextPrice->CreateSub ( this, "GAME_ITEM_SHOP_ITEM_LIST_NODE_PRICE" );
	m_pTextPrice->SetLocalPos( UIRECT( 50.0f, 25.0f, 188.0f, 16.0f ) );
	m_pTextPrice->SetFont ( pFont8 );
	m_pTextPrice->SetTextAlign( TEXT_ALIGN_LEFT );
	RegisterControl ( m_pTextPrice );

	m_pTextStock = new CBasicTextBox;
	m_pTextStock->CreateSub ( this, "GAME_ITEM_SHOP_ITEM_LIST_NODE_STOCK" );
	m_pTextStock->SetLocalPos( UIRECT( 7.0f, 48.0f, 84.0f, 15.0f ) );
	m_pTextStock->SetFont ( pFont8 );
	m_pTextStock->SetTextAlign( TEXT_ALIGN_LEFT );
	RegisterControl ( m_pTextStock );

	m_pItemImage = new CItemImage;
	m_pItemImage->CreateSub ( this, "GAME_ITEM_SHOP_ITEM_LIST_NODE_IMAGE", UI_FLAG_DEFAULT, GAME_ITEM_SHOP_SLOT_ITEM_IMAGE );
	m_pItemImage->SetLocalPos( UIRECT( 8.0f, 8.0f, 35.0f, 35.0f ) );
	m_pItemImage->CreateSubControl ();
	RegisterControl ( m_pItemImage );

	m_pPreviewButton = new CBasicTextButton;
	m_pPreviewButton->CreateSub ( this, "BASIC_TEXT_BUTTON18", UI_FLAG_XSIZE, GAME_ITEM_SHOP_SLOT_PREVIEW );
	m_pPreviewButton->CreateBaseButton ( "GAME_ITEM_SHOP_ITEM_LIST_NODE_BUY_BUTTON", CBasicTextButton::SIZE18, CBasicButton::CLICK_FLIP, "\xC5\xCD\xA7" );
	{
		const UIRECT rcOld = m_pPreviewButton->GetLocalPos();
		const UIRECT rcNew( 92.0f, 45.0f, 42.0f, 18.0f );
		m_pPreviewButton->AlignSubControl( rcOld, rcNew );
		m_pPreviewButton->SetLocalPos( rcNew );
	}
	m_pPreviewButton->SetVisibleSingle( FALSE );
	RegisterControl ( m_pPreviewButton );

	m_pBuyButton = new CBasicTextButton;
	m_pBuyButton->CreateSub ( this, "BASIC_TEXT_BUTTON18", UI_FLAG_XSIZE, GAME_ITEM_SHOP_SLOT_BUTTON );
	m_pBuyButton->CreateBaseButton ( "GAME_ITEM_SHOP_ITEM_LIST_NODE_BUY_BUTTON", CBasicTextButton::SIZE18, CBasicButton::CLICK_FLIP, ID2GAMEEXTEXT("LIVE_SHOP_TH_ADD") );
	{
		const UIRECT rcOld = m_pBuyButton->GetLocalPos();
		const UIRECT rcNew( 137.0f, 45.0f, 48.0f, 18.0f );
		m_pBuyButton->AlignSubControl( rcOld, rcNew );
		m_pBuyButton->SetLocalPos( rcNew );
	}
	m_pBuyButton->SetVisibleSingle( FALSE );
	RegisterControl ( m_pBuyButton );

	m_pBuyNowButton = new CBasicTextButton;
	m_pBuyNowButton->CreateSub(this,"BASIC_TEXT_BUTTON18",UI_FLAG_XSIZE,GAME_ITEM_SHOP_SLOT_BUY_NOW);
	m_pBuyNowButton->CreateBaseButton("GAME_ITEM_SHOP_ITEM_LIST_NODE_BUY_NOW",CBasicTextButton::SIZE18,CBasicButton::CLICK_FLIP,ID2GAMEEXTEXT("LIVE_SHOP_TH_BUY"));
	{
		const UIRECT rcOld = m_pBuyNowButton->GetLocalPos();
		const UIRECT rcNew( 188.0f, 45.0f, 48.0f, 18.0f );
		m_pBuyNowButton->AlignSubControl( rcOld, rcNew );
		m_pBuyNowButton->SetLocalPos( rcNew );
	}
	m_pBuyNowButton->SetVisibleSingle(FALSE);
	RegisterControl(m_pBuyNowButton);
}

void CGameItemShopPageItemSlot::Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{	
	CUIGroup::Update ( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );

	if ( IsVisible() )
	{
		m_fUpdateTime += fElapsedTime;

		//updates only every .5 seconds
		if ( m_fUpdateTime >= 0.5f )
		{
			const SGAME_ITEM_SHOP_DATA* pShopItem = GLGameItemShopClient::GetInstance().GetItem( m_sData.wIndex );
			if ( pShopItem && pShopItem->sItemID==m_sData.sItemID && pShopItem->wStock!=m_sData.wStock )
			{
				m_sData.wStock=pShopItem->wStock;
				if ( m_pTextStock )
				{
					m_pTextStock->ClearText();

					int nIndex = m_pTextStock->AddText( ID2GAMEWORD( "GAME_ITEM_SHOP_WINDOW", 2 ), NS_UITEXTCOLOR::SILVER );
					m_pTextStock->AddString( nIndex, " : ", NS_UITEXTCOLOR::WHITE );
					if ( pShopItem->wStock > 0 )
						m_pTextStock->AddString( nIndex, NS_UITEXTCONTROL::MAKE_MONEY_FORMAT( (LONGLONG)pShopItem->wStock, 3, "," ), NS_UITEXTCOLOR::BRIGHTGREEN );
					else
						m_pTextStock->AddString( nIndex, "\xCB\xC1\xB4", NS_UITEXTCOLOR::RED );
				}
			}

			m_fUpdateTime = 0.0f;
		}
	}
}


void CGameItemShopPageItemSlot::TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg )
{
	CUIGroup::TranslateUIMessage ( ControlID, dwMsg );
	if (!HasItem()) return;

	switch ( ControlID )
	{
	case GAME_ITEM_SHOP_SLOT_ITEM_IMAGE:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{
				AddMessageEx ( UIMSG_GAME_ITEM_SHOP_SLOT_ITEM_IMAGE );
			}
		}break;

	case GAME_ITEM_SHOP_SLOT_PREVIEW:
		if(CHECK_MOUSE_IN(dwMsg)) {
			AddMessageEx(UIMSG_GAME_ITEM_SHOP_SLOT_BUTTON);
			if(CHECK_MOUSEIN_LBUPLIKE(dwMsg)) {
				SITEMCUSTOM sitemcustom;
				sitemcustom.sNativeID = m_sData.sItemID;
				CInnerInterface::GetInstance().PreviewItem(sitemcustom);
			}
		}
		break;

	case GAME_ITEM_SHOP_SLOT_BUY_NOW:
		if(CHECK_MOUSE_IN(dwMsg)) {
			AddMessageEx(UIMSG_GAME_ITEM_SHOP_SLOT_BUTTON);
			if(CHECK_MOUSEIN_LBUPLIKE(dwMsg)) GLGameItemShopClient::GetInstance().RequestBuyNow(m_sData.wIndex);
		}
		break;

	case GAME_ITEM_SHOP_SLOT_BUTTON:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{
				AddMessageEx ( UIMSG_GAME_ITEM_SHOP_SLOT_BUTTON );

				if ( CHECK_LB_UP_LIKE ( dwMsg ) )	
				{
					GLGameItemShopClient::GetInstance().RequestPurchase( m_sData.wIndex );
				}
			}
		}break;
	};
}

void CGameItemShopPageItemSlot::ItemSet( const SGAME_ITEM_SHOP_DATA* pShopItem )
{
	ItemReset();

	if ( !pShopItem || pShopItem->wIndex==GAME_ITEM_SHOP_INDEX_NULL || pShopItem->sItemID==NATIVEID_NULL() ) return;

	SITEM* pITEM = GLItemMan::GetInstance().GetItem( pShopItem->sItemID );
	if ( pITEM )
	{
		if ( m_pTextName )		
		{
			const unsigned level=static_cast<unsigned>(pITEM->sBasicOp.emLevel);
			const DWORD color=level<LEVEL_NSIZE?COMMENT::ITEMCOLOR[level]:NS_UITEXTCOLOR::WHITE;
			m_pTextName->SetText( pITEM->GetName(), color );
		}

		if ( m_pTextPrice )		
		{
			const DWORD dwLabelColor = (pShopItem->wType == GAME_ITEM_SHOP_TYPE_POINT) ? D3DCOLOR_XRGB(230,201,125) : D3DCOLOR_XRGB(108,202,218);
			int nIndex = m_pTextPrice->AddText( pShopItem->wType==GAME_ITEM_SHOP_TYPE_POINT ? ID2GAMEEXTEXT("LIVE_SHOP_TH_TOPUP") : ID2GAMEEXTEXT("LIVE_SHOP_TH_ONLINE"), dwLabelColor );
			m_pTextPrice->AddString( nIndex, " : ", NS_UITEXTCOLOR::WHITE );
			m_pTextPrice->AddString( nIndex, NS_UITEXTCONTROL::MAKE_MONEY_FORMAT( (LONGLONG)pShopItem->wPrice, 3, "," ), NS_UITEXTCOLOR::YELLOW );
		}

		if ( m_pTextStock )		
		{
			int nIndex = m_pTextStock->AddText( ID2GAMEWORD( "GAME_ITEM_SHOP_WINDOW", 2 ), NS_UITEXTCOLOR::SILVER );
			m_pTextStock->AddString( nIndex, " : ", NS_UITEXTCOLOR::WHITE );
			if ( pShopItem->wStock > 0 )
				m_pTextStock->AddString( nIndex, NS_UITEXTCONTROL::MAKE_MONEY_FORMAT( (LONGLONG)pShopItem->wStock, 3, "," ), NS_UITEXTCOLOR::BRIGHTGREEN );
			else
				m_pTextStock->AddString( nIndex, "\xCB\xC1\xB4", NS_UITEXTCOLOR::RED );
		}

		// Use the same icon ID, inventory texture and native item identity as the inventory.
		if (m_pItemImage)
		{
			const char* texture=pITEM->GetInventoryFile();
			if (texture && *texture)
				m_pItemImage->SetItem(pITEM->sBasicOp.sICONID,texture,pShopItem->sItemID);
		}

		m_sData = *pShopItem;
		if(m_pPreviewButton) m_pPreviewButton->SetVisibleSingle(CInnerInterface::GetInstance().PreviewItemCheckSimple(pShopItem->sItemID) ? TRUE : FALSE);
		if(m_pBuyButton) m_pBuyButton->SetVisibleSingle(TRUE);
		if(m_pBuyNowButton) m_pBuyNowButton->SetVisibleSingle(TRUE);
	}
}

void CGameItemShopPageItemSlot::ItemReset()
{
	if ( m_pTextName )	m_pTextName->ClearText();
	if ( m_pTextPrice )	m_pTextPrice->ClearText();
	if ( m_pTextStock )	m_pTextStock->ClearText();
	if (m_pItemImage)
	{
		// Also clear native identity when an icon was assigned before device creation.
		m_pItemImage->ReSetItemProcess();
		m_pItemImage->ResetItem();
	}
	if ( m_pSelectImage )	m_pSelectImage->SetVisibleSingle( FALSE );
	if ( m_pPreviewButton )	m_pPreviewButton->SetVisibleSingle( FALSE );
	if ( m_pBuyButton )		m_pBuyButton->SetVisibleSingle( FALSE );
	if ( m_pBuyNowButton )  m_pBuyNowButton->SetVisibleSingle(FALSE);

	m_sData = SGAME_ITEM_SHOP_DATA();
}

void CGameItemShopPageItemSlot::ItemSelect( BOOL bSelect )
{
	if ( m_pSelectImage )
		m_pSelectImage->SetVisibleSingle( bSelect && HasItem() );

	if ( m_pPreviewButton )
		m_pPreviewButton->SetVisibleSingle( HasItem() && CInnerInterface::GetInstance().PreviewItemCheckSimple(m_sData.sItemID) );
	if ( m_pBuyButton )		
		m_pBuyButton->SetVisibleSingle( HasItem() );
	if (m_pBuyNowButton) m_pBuyNowButton->SetVisibleSingle(HasItem());
}
