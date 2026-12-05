#include "StdAfx.h"

#include "../../Lib_Engine/Core/NSRParam.h"
#include "../../Lib_Engine/Core/NSROption.h"

#include "./SelectChinaAreaPage.h"
#include "./BasicTextButton.h"
#include "./GameTextControl.h"
#include "./UITextControl.h"
#include "../../Lib_Engine/DxCommon/DxFontMan.h"
#include "./ModalWindow.h"
#include "./OuterInterface.h"

#include "./BasicLineBox.h"
#include "./BasicTextBox.h"
#include "../../Lib_Client/DxGlobalStage.h"

#include "../../Lib_Client/MShieldGlobal.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CSelectChinaAreaPage::CSelectChinaAreaPage () 
{
}

CSelectChinaAreaPage::~CSelectChinaAreaPage ()
{
}

void CSelectChinaAreaPage::CreateSubControl ()
{
	CD3DFontPar* pFont9 = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 9, _DEFAULT_FONT_FLAG );

	CBasicLineBox* pBasicLineBox = new CBasicLineBox;
	pBasicLineBox->CreateSub ( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pBasicLineBox->CreateBaseBoxQuestList ( "SELECT_AREA_UP_LINEBOX" );
	RegisterControl ( pBasicLineBox );

	CBasicTextBox* pTextBox = new CBasicTextBox;
	pTextBox->CreateSub ( this, "SELECT_AREA_STATIC" );
	pTextBox->SetFont ( pFont9 );
	pTextBox->AddText ( ID2GAMEEXTEXT("SELECT_AREA_STATIC") );
	RegisterControl ( pTextBox );

	pBasicLineBox = new CBasicLineBox;
	pBasicLineBox->CreateSub ( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pBasicLineBox->CreateBaseBoxQuestList ( "SELECT_AREA_DN_LINEBOX" );
	RegisterControl ( pBasicLineBox );

	CBasicTextButton* pTextButton = new CBasicTextButton;
	pTextButton->CreateSub ( this, "BASIC_TEXT_BUTTON22", UI_FLAG_XSIZE, SELECT_AREA_BUTTON_00 );
	pTextButton->CreateBaseButton ( "SELECT_AREA_BUTTON_01", CBasicTextButton::SIZE22, CBasicButton::CLICK_FLIP, RPARAM::China_Region[0].strName.GetString() );
	pTextButton->SetFlip ( TRUE );
	RegisterControl ( pTextButton );

	pTextButton = new CBasicTextButton;
	pTextButton->CreateSub ( this, "BASIC_TEXT_BUTTON22", UI_FLAG_XSIZE, SELECT_AREA_BUTTON_01 );
	pTextButton->CreateBaseButton ( "SELECT_AREA_BUTTON_02", CBasicTextButton::SIZE22, CBasicButton::CLICK_FLIP, RPARAM::China_Region[1].strName.GetString() );
	pTextButton->SetFlip ( TRUE );
	RegisterControl ( pTextButton );

	pTextButton = new CBasicTextButton;
	pTextButton->CreateSub ( this, "BASIC_TEXT_BUTTON22", UI_FLAG_XSIZE, SELECT_AREA_BUTTON_02 );
	pTextButton->CreateBaseButton ( "SELECT_AREA_BUTTON_03", CBasicTextButton::SIZE22, CBasicButton::CLICK_FLIP, RPARAM::China_Region[2].strName.GetString() );
	pTextButton->SetFlip ( TRUE );
	RegisterControl ( pTextButton );
/*
	pTextButton = new CBasicTextButton;
	pTextButton->CreateSub ( this, "BASIC_TEXT_BUTTON22", UI_FLAG_XSIZE, SELECT_AREA_BUTTON_03 );
	pTextButton->CreateBaseButton ( "SELECT_AREA_BUTTON_04", CBasicTextButton::SIZE22, CBasicButton::CLICK_FLIP, RANPARAM::China_Region[3].strName.GetString() );
	pTextButton->SetFlip ( TRUE );
	RegisterControl ( pTextButton );

	pTextButton = new CBasicTextButton;
	pTextButton->CreateSub ( this, "BASIC_TEXT_BUTTON22", UI_FLAG_XSIZE, SELECT_AREA_BUTTON_04 );
	pTextButton->CreateBaseButton ( "SELECT_AREA_BUTTON_05", CBasicTextButton::SIZE22, CBasicButton::CLICK_FLIP, RANPARAM::China_Region[4].strName.GetString() );
	pTextButton->SetFlip ( TRUE );
	RegisterControl ( pTextButton );

// 중국지역 추가 
	pTextButton = new CBasicTextButton;
	pTextButton->CreateSub ( this, "BASIC_TEXT_BUTTON22", UI_FLAG_XSIZE, SELECT_AREA_BUTTON_05 );
	pTextButton->CreateBaseButton ( "SELECT_AREA_BUTTON_06", CBasicTextButton::SIZE22, CBasicButton::CLICK_FLIP, RANPARAM::China_Region[5].strName.GetString() );
	pTextButton->SetFlip ( TRUE );
	RegisterControl ( pTextButton );
 */
	pTextButton = new CBasicTextButton;
	pTextButton->CreateSub( this, "BASIC_TEXT_BUTTON19", UI_FLAG_XSIZE, SELECT_AREA_QUIT );
	pTextButton->CreateBaseButton( "SELECT_AREA_QUIT", CBasicTextButton::SIZE19, CBasicButton::CLICK_FLIP, (char*)ID2GAMEWORD( "SELECT_SERVER_CONNECTQUIT", 1 ) );
	pTextButton->SetShortcutKey( DIK_ESCAPE );
	RegisterControl( pTextButton );

	CreateControl( "SELECT_AREA_BOTTOM" );
}

void CSelectChinaAreaPage::TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg )
{
	switch ( ControlID )
	{
	case SELECT_AREA_QUIT:
		{
			if ( CHECK_KEYFOCUSED ( dwMsg ) || CHECK_MOUSEIN_LBUPLIKE ( dwMsg ) )
			{
				DoModalOuter ( ID2GAMEINTEXT("CLOSE_GAME"), MODAL_QUESTION, OKCANCEL, OUTER_MODAL_CLOSEGAME );
				SetMessageEx( dwMsg &= ~UIMSG_KEY_FOCUSED ); // Focus 문제로 메세지 삭제
			}
		}
		break;
// 중국지역 추가 
	case SELECT_AREA_BUTTON_00:
	case SELECT_AREA_BUTTON_01:
	case SELECT_AREA_BUTTON_02:
//	case SELECT_AREA_BUTTON_03:
//	case SELECT_AREA_BUTTON_04:
//	case SELECT_AREA_BUTTON_05:
		{
			if ( CHECK_MOUSEIN_LBUPLIKE ( dwMsg ) )
			{
				SetParamChinaRegion( ControlID - SELECT_AREA_BUTTON_00 );
				ConnectLoginServer();

				COuterInterface::GetInstance().ToSelectServerPage( GetWndID() );
			}
		}
		break;
	}
}

void CSelectChinaAreaPage::SetParamChinaRegion( INT nIndex )
{
	if( 0 > nIndex || nIndex >= RPARAM::MAX_CHINA_REGION )
	{
		GASSERT( 0 && "CSelectChinaAreaPage::SetParamChinaRegion()" );
		return ;
	}

	ROPTION::nChinaRegion = nIndex;

	RPARAM::sLoginAddress[0].strLoginIP = RPARAM::China_Region[nIndex].LoginAddress.GetString();

	for( int i=0 ; ; ++i )
	{
		if(RPARAM::China_Region[nIndex].HttpAddressTable[i].IsEmpty() )
			break;

		StringCchCopy(RPARAM::HttpAddressTable[i], RANPARAM_STRING_NUM_128, RPARAM::China_Region[nIndex].HttpAddressTable[i].GetString() );
	}

	RPARAM::strNewsURL = RPARAM::China_Region[nIndex].strNewsURL;
}

void CSelectChinaAreaPage::ConnectLoginServer()
{
#ifdef USE_MSHIELD
	DxGlobalStage::GetInstance().MShieldResetInfo();
#endif

	/*login port, Juver, 2017/11/16 */
	if ( DxGlobalStage::GetInstance().GetNetClient()->ConnectLoginServer(RPARAM::sLoginAddress) <= NET_ERROR )
	{
		DxGlobalStage::GetInstance().CloseGame ();
	}
	else
	{
		DxGlobalStage::GetInstance().GetNetClient()->SndVersion ();
		DxGlobalStage::GetInstance().GetNetClient()->SndReqServerInfo ();
	}
}