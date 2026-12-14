#include "stdafx.h"
#include "PVPWoePage.h"
#include "PVPWoePageBattle.h"
#include "PVPWoePageHistory.h"

#include "../Lib_Engine/DxCommon/D3DFont.h"
#include "GameTextControl.h"
#include "UITextControl.h"

#include "BasicLineBox.h"
#include "BasicTextBox.h"
#include "BasicTextButton.h"

#include "../Lib_Client/G-Logic/GLPVPWoeClient.h"
#include "InnerInterface.h"
#include "../Lib_Client/G-Logic/GLGaeaClient.h"
#include "../Lib_Client/DxGlobalStage.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CPVPWoePage::CPVPWoePage ()
	: m_pTextMapName(NULL)
	, m_pInfoBattle(NULL)
	, m_pInfoHistory(NULL)
	, m_pTextInfoMechanics(NULL)
	, m_pTextInfoTitle(NULL)
	, m_pTextInfoTitle1(NULL)
	, m_pTextInfoMatches(NULL)
	, m_pTextInfoPets(NULL)
	, m_pTextReward(NULL)
	, m_pTextRewardItem(NULL)
	, m_pTextRewardContrib(NULL)
	, m_fUpdateTime(0.0f)
{
}

CPVPWoePage::~CPVPWoePage ()
{
}

void CPVPWoePage::CreateSubControl ()
{
	CD3DFontPar* pFont9 = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 9, _DEFAULT_FONT_SHADOW_FLAG );

	CreateUILineBoxQuestList( "COMPETITION_WOE_PAGE_INFO_LINEBOX_HEAD" );
	CreateUILineBoxQuestList( "COMPETITION_WOE_PAGE_INFO_LINEBOX_HEAD" );
	CreateUILineBoxQuestList( "COMPETITION_WOE_PAGE_INFO_LINEBOX_BODY" );
	CreateUILineBoxQuestList( "COMPETITION_WOE_PAGE_INFO_LINEBOX_MAP" );
	CreateUILineBoxQuestList( "COMPETITION_WOE_PAGE_INFO_LINEBOX_BOTTOM" );

	CreateUILineBoxWhiteNoBody( "COMPETITION_WOE_PAGE_INFO_LINEBOX_HEAD" );
	CreateUILineBoxWhiteNoBody( "COMPETITION_WOE_PAGE_INFO_LINEBOX_BODY" );
	CreateUILineBoxWhiteNoBody( "COMPETITION_WOE_PAGE_INFO_LINEBOX_MAP" );
	CreateUILineBoxWhiteNoBody( "COMPETITION_WOE_PAGE_INFO_LINEBOX_BOTTOM" );

	CreateUIControl( "COMPETITION_WOE_PAGE_INFO_MAP" );

	m_pTextMapName = CreateUITextBox( "COMPETITION_WOE_PAGE_INFO_TITLE", pFont9, TEXT_ALIGN_LEFT| TEXT_ALIGN_CENTER_Y );
	m_pTextMapName->AddText("War of Emperium", NS_UITEXTCOLOR::ORANGE);

	m_pTextInfoMechanics = CreateUITextBox("COMPETITION_WOE_PAGE_INFO_DESC_MECHANICS", pFont9, TEXT_ALIGN_LEFT);
	m_pTextInfoMechanics->SetLocalPos( UIRECT( 16.0f, 32.0f, 337.0f, 16.0f ) );

	m_pTextInfoTitle = CreateUITextBox( "COMPETITION_WOE_PAGE_INFO_DESC_TITLE", pFont9, TEXT_ALIGN_LEFT );
	m_pTextInfoTitle->SetLocalPos( UIRECT( 16.0f, 49.0f, 337.0f, 16.0f ) );
	m_pTextInfoTitle1 = CreateUITextBox("COMPETITION_WOE_PAGE_INFO_DESC_TITLE1", pFont9, TEXT_ALIGN_LEFT);
	m_pTextInfoTitle1->SetLocalPos( UIRECT( 16.0f, 66.0f, 337.0f, 16.0f ) );

	m_pTextInfoMatches = CreateUITextBox("COMPETITION_WOE_PAGE_INFO_DESC_MATCHES", pFont9, TEXT_ALIGN_LEFT);
	m_pTextInfoMatches->SetLocalPos( UIRECT( 16.0f, 83.0f, 337.0f, 16.0f ) );
	m_pTextInfoPets = CreateUITextBox("COMPETITION_WOE_PAGE_INFO_DESC_PETS", pFont9, TEXT_ALIGN_LEFT);
	m_pTextInfoPets->SetLocalPos( UIRECT( 16.0f, 100.0f, 337.0f, 16.0f ) );

	m_pTextReward = CreateUITextBox("COMPETITION_WOE_PAGE_INFO_DESC_REWARD", pFont9, TEXT_ALIGN_LEFT);
	m_pTextReward->SetLocalPos( UIRECT( 16.0f, 124.0f, 337.0f, 16.0f ) );
	m_pTextRewardItem = CreateUITextBox("COMPETITION_WOE_PAGE_INFO_DESC_REWARD_ITEM", pFont9, TEXT_ALIGN_LEFT);
	m_pTextRewardItem->SetLocalPos( UIRECT( 16.0f, 141.0f, 337.0f, 16.0f ) );
	m_pTextRewardContrib = CreateUITextBox("COMPETITION_WOE_PAGE_INFO_DESC_REWARD_CONTRIB", pFont9, TEXT_ALIGN_LEFT);
	m_pTextRewardContrib->SetLocalPos( UIRECT( 16.0f, 158.0f, 337.0f, 16.0f ) );
	
	m_pInfoBattle = new CPVPWoePageBattle;
	m_pInfoBattle->CreateSub( this, "COMPETITION_WOE_PAGE_BATTLE", UI_FLAG_DEFAULT, WOE_PAGE_INFO_BATTLE );
	m_pInfoBattle->CreateSubControl ();
	RegisterControl ( m_pInfoBattle );

	m_pInfoHistory = new CPVPWoePageHistory;
	m_pInfoHistory->CreateSub( this, "COMPETITION_WOE_PAGE_HISTORY", UI_FLAG_DEFAULT, WOE_PAGE_INFO_HISTORY );
	m_pInfoHistory->CreateSubControl ();
	RegisterControl ( m_pInfoHistory );
}

CBasicTextBox* CPVPWoePage::CreateUITextBox( const char* szControl, CD3DFontPar* pFont, int nTextAlign )
{
	CBasicTextBox* pTextBox = new CBasicTextBox;
	pTextBox->CreateSub ( this, szControl );
	pTextBox->SetFont ( pFont );
	pTextBox->SetTextAlign ( nTextAlign );
	RegisterControl ( pTextBox );
	return pTextBox;
}

CBasicLineBox* CPVPWoePage::CreateUILineBoxQuestList( char* szBaseControl )
{
	CBasicLineBox* pLineBox = new CBasicLineBox;
	pLineBox->CreateSub ( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pLineBox->CreateBaseBoxQuestList ( szBaseControl );
	RegisterControl ( pLineBox );
	return pLineBox;
}

CBasicLineBox* CPVPWoePage::CreateUILineBoxWhiteNoBody( char* szBaseControl )
{
	CBasicLineBox* pLineBox = new CBasicLineBox;
	pLineBox->CreateSub ( this, "BASIC_LINE_BOX_WHITE", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pLineBox->CreateBaseBoxWhiteBlankBody ( szBaseControl );
	RegisterControl ( pLineBox );

	return pLineBox;
}

CUIControl* CPVPWoePage::CreateUIControl( const char* szControl )
{
	CUIControl* pControl = new CUIControl;
	pControl->CreateSub ( this, szControl, UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pControl->SetVisibleSingle( TRUE );
	RegisterControl ( pControl );
	return pControl;
}

void CPVPWoePage::TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg )
{
	CUIGroup::TranslateUIMessage ( ControlID, dwMsg );
}

void CPVPWoePage::Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{
	CUIGroup::Update ( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );

	m_fUpdateTime += fElapsedTime;
	if ( m_fUpdateTime >= 0.5f )
	{
		UpdateInfo();
		m_fUpdateTime = 0.0f;
	}
}

void CPVPWoePage::UpdateInfo()
{
	CString strCombine;

	if (m_pTextInfoMechanics)
	{
		m_pTextInfoMechanics->ClearText();
		m_pTextInfoMechanics->AddText("\x3C\xE0\xBB\xE9\xD2\xCB\xC1\xD2\xC2\x3E", NS_UITEXTCOLOR::GREENYELLOW);
	}
	if ( m_pTextInfoTitle )
	{
		m_pTextInfoTitle->ClearText();
		m_pTextInfoTitle->AddText("\x2A\x20\xB7\xD3\xC5\xD2\xC2\xE1\xC5\xD0\xC2\xD6\xB4\xA4\xC3\xCD\xA7\xA4\xC3\xD4\xCA\xB5\xD1\xC5\x20\x45\x6D\x70\x65\x72\x69\x75\x6D\x20\xE3\xCB\xE9\xCA\xD3\xE0\xC3\xE7\xA8", NS_UITEXTCOLOR::WHITE);
	}
	if (m_pTextInfoTitle1)
	{
		m_pTextInfoTitle1->ClearText();
		m_pTextInfoTitle1->AddText("\x2A\x20\xA1\xD2\xC3\xE1\xA2\xE8\xA7\xA2\xD1\xB9\x20\x3A\x20\xA1\xD4\xC5\xB4\xEC\x20\x76\x73\x20\xA1\xD4\xC5\xB4\xEC\x20\x28\xB5\xE9\xCD\xA7\xC1\xD5\xA1\xD4\xC5\xB4\xEC\xE0\xBE\xD7\xE8\xCD\xC5\xA7\xB7\xD0\xE0\xBA\xD5\xC2\xB9\x29", NS_UITEXTCOLOR::WHITE);
	}
	if (m_pTextInfoMatches)
	{
		m_pTextInfoMatches->ClearText();
		WORD wPlayerLimit = GLPVPWoeClient::GetInstance().m_wPlayerLimit;
		strCombine.Format("\x2A\x20\xBC\xD9\xE9\xE0\xC5\xE8\xB9\x20\x3A\x20\xCA\xD9\xA7\xCA\xD8\xB4\x20\x25\x75\x20\xA4\xB9\xB5\xE8\xCD\xA1\xD4\xC5\xB4\xEC", wPlayerLimit);
		m_pTextInfoMatches->AddText(strCombine.GetString(), NS_UITEXTCOLOR::WHITE);
	}
	if (m_pTextInfoPets)
	{
		m_pTextInfoPets->ClearText();
		WORD wLevelReq = GLPVPWoeClient::GetInstance().m_wLevelReq;
		strCombine.Format("\x2A\x20\xE0\xC5\xE0\xC7\xC5\x20\x3A\x20\xE0\xC5\xE0\xC7\xC5\x20\x25\x75\x20\xA2\xD6\xE9\xB9\xE4\xBB", wLevelReq);
		m_pTextInfoPets->AddText(strCombine.GetString(), NS_UITEXTCOLOR::WHITE);
	}
	
	if ( m_pTextReward )
	{
		m_pTextReward->ClearText();
		m_pTextReward->AddText("\x3C\xC3\xD2\xA7\xC7\xD1\xC5\x3E", NS_UITEXTCOLOR::GREENYELLOW);
	}
	if (m_pTextRewardItem)
	{
		m_pTextRewardItem->ClearText();
		m_pTextRewardItem->AddText("\x2D\x20\xBC\xD9\xE9\xAA\xB9\xD0\x20\x3A\x20\xC3\xD2\xA7\xC7\xD1\xC5\xE4\xCD\xE0\xB7\xE7\xC1\x2C\x20\xE1\xB5\xE9\xC1\xBA\xC3\xD4\xA8\xD2\xA4\x20\xE1\xC5\xD0\xCA\xD4\xB7\xB8\xD4\xEC\xA4\xC3\xCD\xA7\xBB\xC3\xD2\xCA\xD2\xB7", NS_UITEXTCOLOR::GREENYELLOW);
	}
	if (m_pTextRewardContrib)
	{
		m_pTextRewardContrib->ClearText();
		m_pTextRewardContrib->AddText("\x2D\x20\xBC\xD9\xE9\xE0\xA2\xE9\xD2\xC3\xE8\xC7\xC1\x20\x3A\x20\xE1\xB5\xE9\xC1\xBA\xC3\xD4\xA8\xD2\xA4", NS_UITEXTCOLOR::WHITE);
	}
}
void CPVPWoePage::SetCompetitionJoin( bool bEnable )
{
	if ( m_pInfoBattle )
		m_pInfoBattle->SetCompetitionJoin( bEnable );
}