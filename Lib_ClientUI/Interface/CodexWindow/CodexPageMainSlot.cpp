#include "StdAfx.h"
#include "CodexPageMainSlot.h"

#include "../Lib_ClientUI/Interface/BasicLineBox.h"
#include "../Lib_ClientUI/Interface/BasicTextBox.h"

#include "../Lib_Engine/DxCommon/DxFontMan.h"
#include "../Lib_ClientUI/Interface/UITextControl.h"
#include "../Lib_ClientUI/Interface/GameTextControl.h"
#include "../BasicLineBox.h"
#include "../Lib_ClientUI/Interface/ItemImage.h"
#include "../Lib_Client/G-Logic/GLItemMan.h"

#include "../Lib_Client/G-Logic/GLCodex.h"
#include "../Lib_Client/G-Logic/GLGaeaClient.h"
#include "../Lib_ClientUI/Interface/InnerInterface.h"

#include "../Lib_ClientUI/Interface/ModalCallerID.h"
#include "../Lib_ClientUI/Interface/ModalWindow.h"


#ifdef _DEBUG
#define new DEBUG_NEW
#endif


CCodexPageMainSlot::CCodexPageMainSlot ()	
	: m_pStatusComplete(NULL)
	, m_pProgressComplete(NULL)
	, m_pTextComplete(NULL)
	, m_pTextTitle(NULL)
	, m_pTextDesc(NULL)
	, m_pTextProgress(NULL)
	, m_pImageBadge(NULL)
	, m_pImagePoint(NULL)
	, m_pTextBadge(NULL)
	, m_pTextPoint(NULL)
	, m_fUpdateTime(0.0f)
	, m_dwCodexID(UINT_MAX)
	
	, m_pItemImage0(NULL)
	, m_pItemImage1(NULL)
	, m_pItemImage2(NULL)
	, m_pItemImage3(NULL)
	, m_pItemImage4(NULL)

	, m_sidItem0(NATIVEID_NULL())
	, m_sidItem1(NATIVEID_NULL())
	, m_sidItem2(NATIVEID_NULL())
	, m_sidItem3(NATIVEID_NULL())
	, m_sidItem4(NATIVEID_NULL())
	
	, bItem0(false)
	, bItem1(false)
	, bItem2(false)
	, bItem3(false)
	, bItem4(false)
	
	, m_wGradeItem0(0)
	, m_wGradeItem1(0)
	, m_wGradeItem2(0)
	, m_wGradeItem3(0)
	, m_wGradeItem4(0)

	//select highlight
	, m_pSelectImage(NULL)
{
	for( int i=0; i<MAX_CODEX_ITEM; ++i )
	{
		m_pItemImageRequire[i] = NULL;
		m_pTextRegistered[i] = NULL;
		m_pImageAvailable[i] = NULL;
	}
}

CCodexPageMainSlot::~CCodexPageMainSlot ()
{
}

void CCodexPageMainSlot::CreateSubControl ()
{
	CD3DFontPar* pFont = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 9, _DEFAULT_FONT_SHADOW_FLAG );
	CD3DFontPar* pFont2 = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 12, _DEFAULT_FONT_SHADOW_FLAG );

	CBasicLineBox* pLineBox = new CBasicLineBox;
	pLineBox->CreateSub ( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pLineBox->CreateBaseBoxQuestList ( "RAN_SPEC_CODEX_SLOT_ARRIVAL_BACK" );
	RegisterControl ( pLineBox );
	
	pLineBox = new CBasicLineBox;
	pLineBox->CreateSub ( this, "BASIC_LINE_BOX_WHITE", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pLineBox->CreateBaseBoxWhiteBlankBody ( "RAN_SPEC_CODEX_SLOT_ARRIVAL_BACK" );
	RegisterControl ( pLineBox );

	/*pLineBox = new CBasicLineBox;
	pLineBox->CreateSub ( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pLineBox->CreateBaseBoxQuestList ( "RAN_SPEC_CODEX_SLOT_PRESENT_BACK" );
	RegisterControl ( pLineBox );

	pLineBox = new CBasicLineBox;
	pLineBox->CreateSub ( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pLineBox->CreateBaseBoxQuestList ( "RAN_SPEC_CODEX_SLOT_REWARD_BACK" );
	RegisterControl ( pLineBox );

	pLineBox = new CBasicLineBox;
	pLineBox->CreateSub ( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pLineBox->CreateBaseBoxQuestList ( "RAN_SPEC_CODEX_SLOT_REWARD_BACK_INNER1" );
	RegisterControl ( pLineBox );

	pLineBox = new CBasicLineBox;
	pLineBox->CreateSub ( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pLineBox->CreateBaseBoxQuestList ( "RAN_SPEC_CODEX_SLOT_REWARD_BACK_INNER2" );
	RegisterControl ( pLineBox );

	CUIControl* pControl = new CUIControl;
	pControl->CreateSub ( this, "RAN_SPEC_CODEX_SLOT_PRESENT_BACK_TOP",  UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	RegisterControl ( pControl );

	pControl = new CUIControl;
	pControl->CreateSub ( this, "RAN_SPEC_CODEX_SLOT_REWARD_BACK_TOP",  UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	RegisterControl ( pControl );

	pControl = new CUIControl;
	pControl->CreateSub ( this, "RAN_SPEC_CODEX_SLOT_ALL",  UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	RegisterControl ( pControl );*/

	/*m_pStatusComplete = new CUIControl;
	m_pStatusComplete->CreateSub ( this, "RAN_SPEC_CODEX_SLOT_ARRIVAL",  UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	m_pStatusComplete->SetVisibleSingle( FALSE );
	RegisterControl ( m_pStatusComplete );

	m_pProgressComplete = new CUIControl;
	m_pProgressComplete->CreateSub ( this, "RAN_SPEC_CODEX_SLOT_COMP_IMAGE",  UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	m_pProgressComplete->SetVisibleSingle( FALSE );
	RegisterControl ( m_pProgressComplete );*/

	/*m_pImageBadge = new CUIControl;
	m_pImageBadge->CreateSub ( this, "RAN_SPEC_CODEX_SLOT_REWARD_TITLE_IMAGE",  UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	m_pImageBadge->SetVisibleSingle( FALSE );
	RegisterControl ( m_pImageBadge );

	m_pImagePoint = new CUIControl;
	m_pImagePoint->CreateSub ( this, "RAN_SPEC_CODEX_SLOT_REWARD_POINT_IMAGE",  UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	m_pImagePoint->SetVisibleSingle( FALSE );
	RegisterControl ( m_pImagePoint );

	m_pTextComplete = new CBasicTextBox;
	m_pTextComplete->CreateSub ( this, "RAN_SPEC_CODEX_SLOT_COMP_TEXT" );
	m_pTextComplete->SetFont ( pFont );
	m_pTextComplete->SetTextAlign ( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	m_pTextComplete->SetText( "--" , NS_UITEXTCOLOR::WHITE );
	m_pTextComplete->SetVisibleSingle( FALSE );
	RegisterControl ( m_pTextComplete );*/

	m_pTextTitle = new CBasicTextBox;
	m_pTextTitle->CreateSub ( this, "RAN_SPEC_CODEX_SLOT_TITLE_TEXT" );
	m_pTextTitle->SetFont ( pFont2 );
	m_pTextTitle->SetTextAlign ( TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y );
	m_pTextTitle->SetText( "--" , NS_UITEXTCOLOR::WHITE );
	RegisterControl ( m_pTextTitle );

	m_pTextDesc = new CBasicTextBox;
	m_pTextDesc->CreateSub ( this, "RAN_SPEC_CODEX_SLOT_DESC_TEXT" );
	m_pTextDesc->SetFont ( pFont );
	m_pTextDesc->SetTextAlign ( TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y );
	m_pTextDesc->SetText( "--" , NS_UITEXTCOLOR::WHITE );
	RegisterControl ( m_pTextDesc );

	m_pTextProgress = new CBasicTextBox;
	m_pTextProgress->CreateSub ( this, "RAN_SPEC_CODEX_SLOT_PROGRESS_TEXT" );
	m_pTextProgress->SetFont ( pFont );
	m_pTextProgress->SetTextAlign ( TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y );
	m_pTextProgress->SetText( "--" , NS_UITEXTCOLOR::WHITE );
	RegisterControl ( m_pTextProgress );

	/*m_pTextBadge = new CBasicTextBox;
	m_pTextBadge->CreateSub ( this, "RAN_SPEC_CODEX_SLOT_REWARD_TITLE_TEXT" );
	m_pTextBadge->SetFont ( pFont );
	m_pTextBadge->SetTextAlign ( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	m_pTextBadge->SetText( "--" , NS_UITEXTCOLOR::WHITE );
	m_pTextBadge->SetVisibleSingle( FALSE );
	RegisterControl ( m_pTextBadge );

	m_pTextPoint = new CBasicTextBox;
	m_pTextPoint->CreateSub ( this, "RAN_SPEC_CODEX_SLOT_REWARD_POINT_TEXT" );
	m_pTextPoint->SetFont ( pFont );
	m_pTextPoint->SetTextAlign ( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	m_pTextPoint->SetText( "--" , NS_UITEXTCOLOR::WHITE );
	m_pTextPoint->SetVisibleSingle( FALSE );
	RegisterControl ( m_pTextPoint );*/
	
	/*m_pItemImage0 = CreateItemImage0();
	m_pItemImage1 = CreateItemImage1();
	m_pItemImage2 = CreateItemImage2();
	m_pItemImage3 = CreateItemImage3();
	m_pItemImage4 = CreateItemImage4();*/
	
	m_pItemImage0 = new CItemImage;
	m_pItemImage0->CreateSub ( this, "CODEX_SLOT_IMAGE_00", UI_FLAG_DEFAULT, ITEM_SLOT_IMAGE0 );
	m_pItemImage0->CreateSubControl ();
	m_pItemImage0->SetUseRender ( TRUE );
	m_pItemImage0->CreateTextBoxDownRight();
    RegisterControl ( m_pItemImage0 );

	m_pItemImage1 = new CItemImage;
	m_pItemImage1->CreateSub ( this, "CODEX_SLOT_IMAGE_01", UI_FLAG_DEFAULT, ITEM_SLOT_IMAGE1 );
	m_pItemImage1->CreateSubControl ();
	m_pItemImage1->SetUseRender ( TRUE );
	m_pItemImage1->CreateTextBoxDownRight();
    RegisterControl ( m_pItemImage1 );
	
	m_pItemImage2 = new CItemImage;
	m_pItemImage2->CreateSub ( this, "CODEX_SLOT_IMAGE_02", UI_FLAG_DEFAULT, ITEM_SLOT_IMAGE2 );
	m_pItemImage2->CreateSubControl ();
	m_pItemImage2->SetUseRender ( TRUE );
	m_pItemImage2->CreateTextBoxDownRight();
    RegisterControl ( m_pItemImage2 );
	
	m_pItemImage3 = new CItemImage;
	m_pItemImage3->CreateSub ( this, "CODEX_SLOT_IMAGE_03", UI_FLAG_DEFAULT, ITEM_SLOT_IMAGE3 );
	m_pItemImage3->CreateSubControl ();
	m_pItemImage3->SetUseRender ( TRUE );
	m_pItemImage3->CreateTextBoxDownRight();
    RegisterControl ( m_pItemImage3 );
	
	m_pItemImage4 = new CItemImage;
	m_pItemImage4->CreateSub ( this, "CODEX_SLOT_IMAGE_04", UI_FLAG_DEFAULT, ITEM_SLOT_IMAGE4 );
	m_pItemImage4->CreateSubControl ();
	m_pItemImage4->SetUseRender ( TRUE );
	m_pItemImage4->CreateTextBoxDownRight();
    RegisterControl ( m_pItemImage4 );
	
	
	char* stritem_req[MAX_CODEX_ITEM] = 
	{
		"CODEX_SLOT_IMAGE_00",
		"CODEX_SLOT_IMAGE_01",
		"CODEX_SLOT_IMAGE_02",
		"CODEX_SLOT_IMAGE_03",
		"CODEX_SLOT_IMAGE_04",
	};
	
	
	for( int i=0; i<MAX_CODEX_ITEM; ++i )
	{
		m_pItemImageRequire[i] = new CBasicLineBox;
		m_pItemImageRequire[i]->CreateSub ( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pItemImageRequire[i]->CreateBaseBoxQuestList ( stritem_req[i] );
		m_pItemImageRequire[i]->SetVisibleSingle(TRUE);
		RegisterControl ( m_pItemImageRequire[i] );
	}
	
	char* stritem_req2[MAX_CODEX_ITEM] = 
	{
		"CODEX_SLOT_IMAGE_000",
		"CODEX_SLOT_IMAGE_010",
		"CODEX_SLOT_IMAGE_020",
		"CODEX_SLOT_IMAGE_030",
		"CODEX_SLOT_IMAGE_040",
	};
	for( int i=0; i<MAX_CODEX_ITEM; ++i )
	{
		m_pTextRegistered[i] = new CBasicTextBox;
		m_pTextRegistered[i]->CreateSub ( this, stritem_req2[i] );//"RAN_SPEC_CODEX_SLOT_REWARD_TITLE_TEXT" );
		m_pTextRegistered[i]->SetFont ( pFont );
		m_pTextRegistered[i]->SetTextAlign ( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
		m_pTextRegistered[i]->SetText( "" , NS_UITEXTCOLOR::PALEGREEN );
		m_pTextRegistered[i]->SetVisibleSingle( FALSE );
		RegisterControl ( m_pTextRegistered[i] );
	}
	
	char* stritem_req3[MAX_CODEX_ITEM] = 
	{
		"CODEX_AVAILABLE_IMAGE_000",
		"CODEX_AVAILABLE_IMAGE_010",
		"CODEX_AVAILABLE_IMAGE_020",
		"CODEX_AVAILABLE_IMAGE_030",
		"CODEX_AVAILABLE_IMAGE_040",
	};
	for( int i=0; i<MAX_CODEX_ITEM; ++i )
	{
		m_pImageAvailable[i] = new CBasicTextBox;
		m_pImageAvailable[i]->CreateSub ( this, stritem_req3[i] );//"RAN_SPEC_CODEX_SLOT_REWARD_TITLE_TEXT" );
		m_pImageAvailable[i]->SetFont ( pFont );
		m_pImageAvailable[i]->SetTextAlign ( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
		m_pImageAvailable[i]->SetText( "" , NS_UITEXTCOLOR::PALEGREEN );
		m_pImageAvailable[i]->SetVisibleSingle( FALSE );
		RegisterControl ( m_pImageAvailable[i] );
	}



	//Select Highlight

	m_pSelectImage = new CUIControl;
	m_pSelectImage->CreateSub ( this, "CODEX_LIST_NODE_SELECT", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	m_pSelectImage->SetVisibleSingle( FALSE );
	RegisterControl ( m_pSelectImage );
}

void CCodexPageMainSlot::TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg )
{
	CUIGroup::TranslateUIMessage ( ControlID, dwMsg );

	auto handleSlot = [&](const SNATIVEID& sidItem, bool bAlreadyDone, WORD wGrade, WORD wQty)
	{
		if ( !CHECK_MOUSE_IN( dwMsg ) ) return;
		if ( sidItem == NATIVEID_NULL() ) return;

		SITEM* pitem_data = GLItemMan::GetInstance().GetItem( sidItem );
		if ( !pitem_data ) return;

		const WORD wReqQty = (wQty == 0) ? 1 : wQty;

		SITEMCUSTOM sitemcustom;
		sitemcustom.sNativeID = sidItem;
		if ( pitem_data->ISPILE() )
			sitemcustom.wTurnNum = wReqQty;
		else
			sitemcustom.wTurnNum = 1;

		sitemcustom.cDAMAGE = 0;
		sitemcustom.cDEFENSE = 0;

		switch ( pitem_data->sSuitOp.emSuit )
		{
		case SUIT_HEADGEAR:
		case SUIT_UPPER:
		case SUIT_LOWER:
		case SUIT_HAND:
		case SUIT_FOOT:
			sitemcustom.cDEFENSE = static_cast<BYTE>( wGrade );
			break;
		case SUIT_HANDHELD:
			sitemcustom.cDAMAGE = static_cast<BYTE>( wGrade );
			break;
		}

		CInnerInterface::GetInstance().SHOW_ITEM_INFO( sitemcustom, FALSE, FALSE, FALSE, NULL, NULL, NATIVEID_NULL(), FALSE, 0 );

		if ( DxInputDevice::GetInstance().GetKeyState ( DIK_LMENU ) & DXKEY_DOWNED )
		{
			if ( dwMsg & UIMSG_LB_UP )
			{
				CInnerInterface::GetInstance().PreviewItem( sitemcustom );
				return;
			}
			if ( dwMsg & UIMSG_RB_UP )
			{
				CInnerInterface::GetInstance().ShowBoxContents( sitemcustom.sNativeID );
				return;
			}
		}

		if ( dwMsg & UIMSG_LB_UP )
		{
			if ( bAlreadyDone )
			{
				CInnerInterface::GetInstance().PrintMsgTextDlg ( NS_UITEXTCOLOR::DISABLE, "\xC5\xA7\xB7\xD0\xE0\xBA\xD5\xC2\xB9\xE4\xCD\xE0\xB7\xE7\xC1\xAA\xE8\xCD\xA7\xB9\xD5\xE9\xE0\xC3\xD5\xC2\xBA\xC3\xE9\xCD\xC2\xE1\xC5\xE9\xC7" );
				return;
			}

			CString strCombine;
			if ( wGrade > 0 )
				strCombine.Format( "\xC2\xD7\xB9\xC2\xD1\xB9\xC5\xA7\xB7\xD0\xE0\xBA\xD5\xC2\xB9\x20\x5B\x25\x73\x20\x2B\x25\x75\x5D\x20\xA8\xD3\xB9\xC7\xB9\x20\x25\x75\x20\xAA\xD4\xE9\xB9\x20\xC5\xA7\xE3\xB9\x20\x43\x6F\x64\x65\x78\x3F", pitem_data->GetName(), wGrade, wReqQty );
			else
				strCombine.Format( "\xC2\xD7\xB9\xC2\xD1\xB9\xC5\xA7\xB7\xD0\xE0\xBA\xD5\xC2\xB9\x20\x5B\x25\x73\x5D\x20\xA8\xD3\xB9\xC7\xB9\x20\x25\x75\x20\xAA\xD4\xE9\xB9\x20\xC5\xA7\xE3\xB9\x20\x43\x6F\x64\x65\x78\x3F", pitem_data->GetName(), wReqQty );

			SetCodexModalData ( sidItem, m_dwCodexID, wGrade, wReqQty );
			DoModal ( strCombine, MODAL_QUESTION, YESNO, MODAL_REGISTER_CODEX );
		}
	};

	switch ( ControlID )
	{
	case ITEM_SLOT_IMAGE0: handleSlot( m_sidItem0, bItem0, m_wGradeItem0, m_wQuantity0 ); break;
	case ITEM_SLOT_IMAGE1: handleSlot( m_sidItem1, bItem1, m_wGradeItem1, m_wQuantity1 ); break;
	case ITEM_SLOT_IMAGE2: handleSlot( m_sidItem2, bItem2, m_wGradeItem2, m_wQuantity2 ); break;
	case ITEM_SLOT_IMAGE3: handleSlot( m_sidItem3, bItem3, m_wGradeItem3, m_wQuantity3 ); break;
	case ITEM_SLOT_IMAGE4: handleSlot( m_sidItem4, bItem4, m_wGradeItem4, m_wQuantity4 ); break;
	}
}

void CCodexPageMainSlot::Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{
	CUIGroup::Update ( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );

	m_fUpdateTime += fElapsedTime;
	if ( m_fUpdateTime >= 0.2f )
	{
		m_fUpdateTime = 0.0f;
		UpdateInfo();
	}
}

void CCodexPageMainSlot::ResetData()
{
	m_fUpdateTime = 0.0f;
	m_dwCodexID = UINT_MAX;

	//if ( m_pStatusComplete )	m_pStatusComplete->SetVisibleSingle( FALSE );
	//if ( m_pProgressComplete )	m_pProgressComplete->SetVisibleSingle( FALSE );
	//if ( m_pImageBadge )		m_pImageBadge->SetVisibleSingle( FALSE );
	//if ( m_pImagePoint )		m_pImagePoint->SetVisibleSingle( FALSE );

	//if ( m_pTextComplete )		m_pTextComplete->ClearText();
	if ( m_pTextTitle )			m_pTextTitle->ClearText();
	if ( m_pTextDesc )			m_pTextDesc->ClearText();
	if ( m_pTextProgress )		m_pTextProgress->ClearText();
	//if ( m_pTextBadge )			m_pTextBadge->ClearText();
	//if ( m_pTextPoint )			m_pTextPoint->ClearText();
	/* ADD THIS */
    if(m_pItemImage0)
        m_pItemImage0->SetTextDownRight("", NS_UITEXTCOLOR::GOLD);

    if (m_pItemImage1)
        m_pItemImage1->SetTextDownRight("", NS_UITEXTCOLOR::GOLD);

    if (m_pItemImage2)
        m_pItemImage2->SetTextDownRight("", NS_UITEXTCOLOR::GOLD);

    if (m_pItemImage3)
        m_pItemImage3->SetTextDownRight("", NS_UITEXTCOLOR::GOLD);

    if (m_pItemImage4)
        m_pItemImage4->SetTextDownRight("", NS_UITEXTCOLOR::GOLD);
}

void CCodexPageMainSlot::SetData( DWORD dwID )
{
	ResetData();

	m_dwCodexID = dwID;

	UpdateInfo();
}

void CCodexPageMainSlot::UpdateInfo()
{
	/*if ( m_pStatusComplete )	m_pStatusComplete->SetVisibleSingle( FALSE );
	if ( m_pProgressComplete )	m_pProgressComplete->SetVisibleSingle( FALSE );
	if ( m_pImageBadge )		m_pImageBadge->SetVisibleSingle( FALSE );
	if ( m_pImagePoint )		m_pImagePoint->SetVisibleSingle( FALSE );

	if ( m_pTextComplete )		m_pTextComplete->ClearText();*/
	if ( m_pTextTitle )			m_pTextTitle->ClearText();
	if ( m_pTextDesc )			m_pTextDesc->ClearText();
	if ( m_pTextProgress )		m_pTextProgress->ClearText();
	//if ( m_pTextBadge )			m_pTextBadge->ClearText();
	//if ( m_pTextPoint )			m_pTextPoint->ClearText();

	CString strTemp;
	
	GLCharacter* pCharacter = GLGaeaClient::GetInstance().GetCharacter();
	if ( !pCharacter )	return;
	GLInventory& ref_Inventory = pCharacter->m_cInventory;

	SCODEX_FILE_DATA* pcodex_data = GLCodex::GetInstance().GetCodex( m_dwCodexID );
	if ( pcodex_data )
	{
		auto updateItemSlot = [&](int idx, CItemImage* pImg, SNATIVEID& outSid, WORD& outGrade, WORD& outQty, const SNATIVEID& rawSid, WORD rawGrade, WORD rawQty)
		{
			outSid = NATIVEID_NULL();
			outGrade = 0;
			outQty = 0;
			if ( pImg ) pImg->SetTextDownRight( "", NS_UITEXTCOLOR::GOLD );

			SITEM* pItemData = GLItemMan::GetInstance().GetItem( rawSid );
			if ( pItemData && pImg )
			{
				const WORD wReqQty = (rawQty == 0) ? 1 : rawQty;
				outSid = rawSid;
				outGrade = rawGrade;
				outQty = wReqQty;

				pImg->SetSkill( pItemData->sBasicOp.sICONID, pItemData->GetInventoryFile() );
				pImg->SetVisibleSingle( TRUE );

				if ( rawGrade > 0 )
				{
					CString strNum;
					strNum.Format( "+%u", rawGrade );
					pImg->SetTextDownRight( strNum.GetString(), NS_UITEXTCOLOR::GOLD );
				}
				else if ( wReqQty > 1 )
				{
					CString strNum;
					strNum.Format( "%u", wReqQty );
					pImg->SetTextDownRight( strNum.GetString(), NS_UITEXTCOLOR::GOLD );
				}

				SINVENITEM* pinven_item = ref_Inventory.FindItem( rawSid, rawGrade, wReqQty );
				if ( pinven_item )
				{
					m_pItemImageRequire[idx]->SetVisibleSingle( FALSE );
					m_pImageAvailable[idx]->SetVisibleSingle( TRUE );
				}
				else
				{
					m_pItemImageRequire[idx]->SetVisibleSingle( TRUE );
					m_pImageAvailable[idx]->SetVisibleSingle( FALSE );
				}
			}
			else
			{
				if ( pImg ) pImg->SetVisibleSingle( FALSE );
				m_pItemImageRequire[idx]->SetVisibleSingle( FALSE );
				m_pImageAvailable[idx]->SetVisibleSingle( FALSE );
			}
		};

		updateItemSlot( 0, m_pItemImage0, m_sidItem0, m_wGradeItem0, m_wQuantity0, pcodex_data->sidMobKill, pcodex_data->wItemGrade1, pcodex_data->wProgressMobKill );
		updateItemSlot( 1, m_pItemImage1, m_sidItem1, m_wGradeItem1, m_wQuantity1, pcodex_data->sidMapKill, pcodex_data->wItemGrade2, pcodex_data->wProgressMapKill );
		updateItemSlot( 2, m_pItemImage2, m_sidItem2, m_wGradeItem2, m_wQuantity2, pcodex_data->sidMapReach, pcodex_data->wItemGrade3, pcodex_data->wProgressMapReach );
		updateItemSlot( 3, m_pItemImage3, m_sidItem3, m_wGradeItem3, m_wQuantity3, pcodex_data->sidItemGet, pcodex_data->wItemGrade4, pcodex_data->wProgressItemGet );
		updateItemSlot( 4, m_pItemImage4, m_sidItem4, m_wGradeItem4, m_wQuantity4, pcodex_data->sidItemUse, pcodex_data->wItemGrade5, pcodex_data->wProgressItemUse );
		
		
		if ( m_pTextTitle )
		{
			strTemp.Format( "%s", pcodex_data->strCodexTitle.c_str() );
			m_pTextTitle->AddText( strTemp.GetString(), NS_UITEXTCOLOR::ORANGE );
		}

		if ( m_pTextDesc )			
		{
			strTemp.Format( "%s +%u", COMMENT::CODEX_MID[pcodex_data->emType].c_str(), pcodex_data->dwRewardPoint );
			//m_pTextDesc->AddText( pcodex_data->strDescription.c_str(), NS_UITEXTCOLOR::WHITE );
			m_pTextDesc->AddText( strTemp.GetString(), NS_UITEXTCOLOR::WHITE );
			
			//pcodex_data->dwData.emType;
		}

		if ( pcodex_data->bRewardBadge && pcodex_data->strBadgeString.size() )
		{
			if ( m_pImageBadge )		m_pImageBadge->SetVisibleSingle( FALSE );
			if ( m_pTextBadge )			m_pTextBadge->AddText( pcodex_data->strBadgeString.c_str(), NS_UITEXTCOLOR::WHITE );
		}

		/*if ( pcodex_data->dwRewardPoint )
		{
			strTemp.Format( "%u", pcodex_data->dwRewardPoint );
			if ( m_pImagePoint )		m_pImagePoint->SetVisibleSingle( FALSE );
			if ( m_pTextPoint )			m_pTextPoint->AddText( strTemp.GetString(), NS_UITEXTCOLOR::GOLD );
		}*/


		SCODEX_CHAR_DATA* pchar_codex_data_done = GLGaeaClient::GetInstance().GetCharacter()->GetCodexDone( m_dwCodexID );
		if ( pchar_codex_data_done )
		{
			//if ( m_pStatusComplete )	m_pStatusComplete->SetVisibleSingle( TRUE );
			//if ( m_pProgressComplete )	m_pProgressComplete->SetVisibleSingle( TRUE );

			if ( m_pTextProgress )		m_pTextProgress->AddText( ID2GAMEWORD( "RAN_SPEC_CODEX_PROGRESS_TEXT", 1 ), NS_UITEXTCOLOR::GREENYELLOW );
			
			if ( pchar_codex_data_done->dwProgressItemDone1 == 1 )
			{
				m_pTextRegistered[0]->SetVisibleSingle( TRUE );
				m_pItemImage0->SetVisibleSingle( TRUE );
				m_pItemImageRequire[0]->SetVisibleSingle(TRUE);
				m_pImageAvailable[0]->SetVisibleSingle(FALSE);
				bItem0 = true;
			}
			else
			{
				m_pTextRegistered[0]->SetVisibleSingle( FALSE );
				bItem0 = false;
			}
			if ( pchar_codex_data_done->dwProgressItemDone2 == 1 )
			{
				m_pTextRegistered[1]->SetVisibleSingle( TRUE );
				m_pItemImage1->SetVisibleSingle( TRUE );
				m_pItemImageRequire[1]->SetVisibleSingle(TRUE);
				m_pImageAvailable[1]->SetVisibleSingle(FALSE);
				bItem1 = true;
			}
			else
			{
				m_pTextRegistered[1]->SetVisibleSingle( FALSE );
				bItem1 = false;
			}
			if ( pchar_codex_data_done->dwProgressItemDone3 == 1 )
			{
				m_pTextRegistered[2]->SetVisibleSingle( TRUE );
				m_pItemImage2->SetVisibleSingle( TRUE );
				m_pItemImageRequire[2]->SetVisibleSingle(TRUE);
				m_pImageAvailable[2]->SetVisibleSingle(FALSE);
				bItem2 = true;
			}
			else
			{
				m_pTextRegistered[2]->SetVisibleSingle( FALSE );
				bItem2 = false;
			}
			if ( pchar_codex_data_done->dwProgressItemDone4 == 1 )
			{
				m_pTextRegistered[3]->SetVisibleSingle( TRUE );
				m_pItemImage3->SetVisibleSingle( TRUE );
				m_pItemImageRequire[3]->SetVisibleSingle(TRUE);
				m_pImageAvailable[3]->SetVisibleSingle(FALSE);
				bItem3 = true;
			}
			else
			{
				m_pTextRegistered[3]->SetVisibleSingle( FALSE );
				bItem3 = false;
			}
			if ( pchar_codex_data_done->dwProgressItemDone5 == 1 )
			{
				m_pTextRegistered[4]->SetVisibleSingle( TRUE );
				m_pItemImage4->SetVisibleSingle( TRUE );
				m_pItemImageRequire[4]->SetVisibleSingle(TRUE);
				m_pImageAvailable[4]->SetVisibleSingle(FALSE);
				bItem4 = true;
			}
			else
			{
				m_pTextRegistered[4]->SetVisibleSingle( FALSE );
				bItem4 = false;
			}

			return;
		}

		SCODEX_CHAR_DATA* pchar_codex_data_prog = GLGaeaClient::GetInstance().GetCharacter()->GetCodexProg( m_dwCodexID );
		if ( pchar_codex_data_prog )
		{
			strTemp.Format( "\xA4\xC7\xD2\xC1\xA4\xD7\xBA\xCB\xB9\xE9\xD2\x20\x25\x75\x2F\x25\x75", pchar_codex_data_prog->dwProgressNow, pchar_codex_data_prog->dwProgressMax );
			if ( m_pTextProgress )		m_pTextProgress->AddText( strTemp.GetString(), NS_UITEXTCOLOR::PALEGREEN );
			
			if ( pchar_codex_data_prog->dwProgressItemDone1 == 1 )
			{
				m_pTextRegistered[0]->SetVisibleSingle( TRUE );
				m_pItemImage0->SetVisibleSingle( TRUE );
				m_pItemImageRequire[0]->SetVisibleSingle(TRUE);
				m_pImageAvailable[0]->SetVisibleSingle(FALSE);
				bItem0 = true;
			}
			else
			{
				m_pTextRegistered[0]->SetVisibleSingle( FALSE );
				bItem0 = false;
			}
			if ( pchar_codex_data_prog->dwProgressItemDone2 == 1 )
			{
				m_pTextRegistered[1]->SetVisibleSingle( TRUE );
				m_pItemImage1->SetVisibleSingle( TRUE );
				m_pItemImageRequire[1]->SetVisibleSingle(TRUE);
				m_pImageAvailable[1]->SetVisibleSingle(FALSE);
				bItem1 = true;
			}
			else
			{
				m_pTextRegistered[1]->SetVisibleSingle( FALSE );
				bItem1 = false;
			}
			if ( pchar_codex_data_prog->dwProgressItemDone3 == 1 )
			{
				m_pTextRegistered[2]->SetVisibleSingle( TRUE );
				m_pItemImage2->SetVisibleSingle( TRUE );
				m_pItemImageRequire[2]->SetVisibleSingle(TRUE);
				m_pImageAvailable[2]->SetVisibleSingle(FALSE);
				bItem2 = true;
			}
			else
			{
				m_pTextRegistered[2]->SetVisibleSingle( FALSE );
				bItem2 = false;
			}
			if ( pchar_codex_data_prog->dwProgressItemDone4 == 1 )
			{
				m_pTextRegistered[3]->SetVisibleSingle( TRUE );
				m_pItemImage3->SetVisibleSingle( TRUE );
				m_pItemImageRequire[3]->SetVisibleSingle(TRUE);
				m_pImageAvailable[3]->SetVisibleSingle(FALSE);
				bItem3 = true;
			}
			else
			{
				m_pTextRegistered[3]->SetVisibleSingle( FALSE );
				bItem3 = false;
			}
			if ( pchar_codex_data_prog->dwProgressItemDone5 == 1 )
			{
				m_pTextRegistered[4]->SetVisibleSingle( TRUE );
				m_pItemImage4->SetVisibleSingle( TRUE );
				m_pItemImageRequire[4]->SetVisibleSingle(TRUE);
				m_pImageAvailable[4]->SetVisibleSingle(FALSE);
				bItem4 = true;
			}
			else
			{
				m_pTextRegistered[4]->SetVisibleSingle( FALSE );
				bItem4 = false;
			}
		}
	}
}
void CCodexPageMainSlot::SetOverVisible()
{
	m_pSelectImage->SetVisibleSingle( TRUE );
}
void CCodexPageMainSlot::SetOverVisibleOFF()
{
	m_pSelectImage->SetVisibleSingle( FALSE );
}
/*CItemImage* CCodexPageMainSlot::CreateItemImage0 ()
{
	CItemImage* pItemImage = new CItemImage;
	pItemImage->CreateSub ( this, "CODEX_SLOT_IMAGE", UI_FLAG_DEFAULT, ITEM_SLOT_IMAGE );
	pItemImage->CreateSubControl ();
	pItemImage->SetUseRender ( TRUE );
    RegisterControl ( pItemImage );
	return pItemImage;
}*/
