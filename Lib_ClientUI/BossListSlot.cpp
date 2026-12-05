#include "StdAfx.h"
#include "BossListSlot.h"
#include "../Lib_Client/G-Logic/BossViewRules.h"

#include "../Lib_ClientUI/Interface/BasicLineBox.h"
#include "../Lib_ClientUI/Interface/BasicTextBox.h"
#include "../Lib_ClientUI/Interface/BasicTextButton.h"
#include "../Lib_ClientUI/Interface/ItemImage.h"

#include "../Lib_ClientUI/Interface/UITextControl.h"
#include "../Lib_ClientUI/Interface/GameTextControl.h"
#include "../Lib_Client/G-Logic/GLGaeaClient.h"
#include "../Lib_ClientUI/Interface/InnerInterface.h"

#include "../Lib_Engine/DxCommon/d3dfont.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CBossListSlot::CBossListSlot ()
	:m_pTextName(NULL)
	, m_pTextBossStatus(NULL)
	, m_fTimer (JuverBossView::UnknownTimer)
    , m_bIsALive(FALSE)
	, m_fUpdateTime (0.0f)
	, m_sMobID (NATIVEID_NULL())
{
}

CBossListSlot::~CBossListSlot ()
{
}

void CBossListSlot::CreateSubControl ()
{
	CD3DFontPar* pFont8 = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 10, _DEFAULT_FONT_FLAG );
	CBasicLineBox* pBasicLineBoxBlackBossSlot = new CBasicLineBox;
	pBasicLineBoxBlackBossSlot->CreateSub ( this, "BASIC_LINE_BOX_BODY_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pBasicLineBoxBlackBossSlot->CreateBaseBoxQuestList ( "BOSS_LIST_NODE_BACK_WHITE" );
	RegisterControl ( pBasicLineBoxBlackBossSlot );

	CBasicLineBox* pBasicLineBoxWhiteResult = new CBasicLineBox;
	pBasicLineBoxWhiteResult->CreateSub ( this, "BASIC_LINE_BOX_BODY_OUTER_BLANK_WHITE", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pBasicLineBoxWhiteResult->CreateBaseBoxOuterBlankWhite( "BOSS_LIST_BOX_QUEST_LIST" );
	RegisterControl ( pBasicLineBoxWhiteResult );

	m_pTextName = new CBasicTextBox;
	m_pTextName->CreateSub ( this, "BOSS_DETAILS_ITEM_LIST_NODE_NAME" );
	m_pTextName->SetFont ( pFont8 );
	m_pTextName->SetTextAlign( TEXT_ALIGN_LEFT );
	m_pTextName->SetVisibleSingle( FALSE );
	RegisterControl ( m_pTextName );

	m_pTextBossStatus = new CBasicTextBox;
	m_pTextBossStatus->CreateSub ( this, "BOSS_DETAILS_ITEM_LIST_NODE_STATUS" );
	m_pTextBossStatus->SetFont ( pFont8 );
	m_pTextBossStatus->SetTextAlign( TEXT_ALIGN_LEFT );
	m_pTextBossStatus->SetVisibleSingle( FALSE );
	RegisterControl ( m_pTextBossStatus );
}

void CBossListSlot::TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg )
{
	CUIGroup::TranslateUIMessage ( ControlID, dwMsg );

	switch ( ControlID )
	{
	};
}

void CBossListSlot::Update( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{
	CUIGroup::Update ( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );
	
	m_fUpdateTime += fElapsedTime;

	
	m_fTimer=JuverBossView::Advance(m_fTimer,fElapsedTime);

	if ( m_fUpdateTime >= 1.0f )
	{
		m_fUpdateTime = 0.0f;
		UpdateInfo();
	}

}

void CBossListSlot::UpdateInfo()
{
    if (!m_pTextBossStatus) return;
    switch (JuverBossView::State(m_bIsALive!=FALSE,m_fTimer))
    {
    case JuverBossView::Alive: m_pTextBossStatus->SetText("\xE0\xA1\xD4\xB4\xE1\xC5\xE9\xC7",NS_UITEXTCOLOR::GREEN_WOW); break;
    case JuverBossView::Conditional: m_pTextBossStatus->SetText("\xB5\xD2\xC1\xE0\xA7\xD7\xE8\xCD\xB9\xE4\xA2",NS_UITEXTCOLOR::ORANGE); break;
    case JuverBossView::Unknown: m_pTextBossStatus->SetText("\xE4\xC1\xE8\xC1\xD5\xA2\xE9\xCD\xC1\xD9\xC5",NS_UITEXTCOLOR::WHITE); break;
    case JuverBossView::AwaitingServer: m_pTextBossStatus->SetText("\xC3\xCD\xC2\xD7\xB9\xC2\xD1\xB9",NS_UITEXTCOLOR::ORANGE); break;
    case JuverBossView::Countdown:
        {
            const double bounded=m_fTimer<4294967295.0?m_fTimer:4294967295.0;
            const DWORD seconds=(DWORD)ceil(bounded);
            CString text; text.Format("%02lu:%02lu:%02lu",seconds/3600,(seconds/60)%60,seconds%60);
            m_pTextBossStatus->SetText(text.GetString(),NS_UITEXTCOLOR::RED);
        }
        break;
    }
}

void CBossListSlot::ItemSet( CString szBossName, float fTimer, BOOL isAlive )
{
	ItemReset();

	m_fTimer = _finite(fTimer)?fTimer:JuverBossView::UnknownTimer;
	m_bIsALive = isAlive;
    UpdateInfo();
	
	if ( m_pTextName )		
	{
		m_pTextName->SetText( szBossName, NS_UITEXTCOLOR::GREEN_WOW );
		m_pTextName->SetVisibleSingle( TRUE );
	}

	if ( m_pTextBossStatus )
	{
		m_pTextBossStatus->SetVisibleSingle( TRUE );
	}
}

void CBossListSlot::ItemReset()
{
	m_fTimer = JuverBossView::UnknownTimer;
	m_bIsALive = FALSE;
	m_sMobID = NATIVEID_NULL();

	if ( m_pTextName )
	{
		m_pTextName->ClearText();
		m_pTextName->SetVisibleSingle( FALSE );
	}
	if ( m_pTextBossStatus )
	{
		m_pTextBossStatus->ClearText();
		m_pTextBossStatus->SetVisibleSingle( FALSE );
	}
}