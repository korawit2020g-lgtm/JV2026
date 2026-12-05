#include "StdAfx.h"

#include "../../Lib_Engine/DxCommon/d3dfont.h"
#include "../../Lib_Engine/DxCommon/DxFontMan.h"

#include "../../Lib_Client/G-Logic/GLItemMan.h"
#include "../../Lib_Client/G-Logic/GLCharacter.h"
#include "../../Lib_Client/G-Logic/GLGaeaClient.h"
#include "../../Lib_Client/G-Logic/GLAutoPotion.h"

#include "./InnerInterface.h"
#include "./GameTextControl.h"
#include "./UITextControl.h"

#include "./BasicLineBox.h"
#include "./BasicProgressBar.h"
#include "./BasicTextBox.h"
#include "./BasicButton.h"
#include "./BasicTextButton.h"
#include "./ItemMove.h"
#include "./AutoPotionWindow.h"
#include "../../Lib_Engine/Core/NSRParam.h"


#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CAutoPotionWindow::CAutoPotionWindow(void)
	: m_pHPStatic(NULL)
	, m_pMPStatic(NULL)
	, m_pSPStatic(NULL)
	, m_pHPProgressBar(NULL)
	, m_pMPProgressBar(NULL)
	, m_pSPProgressBar(NULL)
	, m_pHPDummyControl(NULL)
	, m_pMPDummyControl(NULL)
	, m_pSPDummyControl(NULL)
	, m_pHPTextBox(NULL)
	, m_pMPTextBox(NULL)
	, m_pSPTextBox(NULL)
	, m_pApplyButton(NULL)
	, m_pCloseButton(NULL)
    , m_pToggleButton(NULL)
    , m_pStateText(NULL)
	, m_fHPThreshold(0.0f)
	, m_fMPThreshold(0.0f)
	, m_fSPThreshold(0.0f)
{
}

CAutoPotionWindow::~CAutoPotionWindow(void)
{
}

void CAutoPotionWindow::CreateSubControl()
{
	CD3DFontPar* pFont = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 9, _DEFAULT_FONT_SHADOW_FLAG );

	CBasicLineBox* pBasicLineBox = new CBasicLineBox;
	pBasicLineBox->CreateSub ( this, "BASIC_LINE_BOX_WHITE", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pBasicLineBox->CreateBaseBoxWhite( "AUTO_POTION_WINDOW_REGION" );
	{
		const UIRECT rOld = pBasicLineBox->GetLocalPos();
		const UIRECT rNew( rOld.left, 24.0f, rOld.sizeX, rOld.sizeY - (24.0f - rOld.top) );
		pBasicLineBox->AlignSubControl( rOld, rNew );
		pBasicLineBox->SetLocalPos( rNew );
	}
	RegisterControl ( pBasicLineBox );

	CUIControl* pUIControl = new CUIControl;
	pUIControl->CreateSub ( this, "AUTO_POTION_WINDOW_REGION_TEXTURE", UI_FLAG_XSIZE | UI_FLAG_YSIZE );	
	pUIControl->SetVisibleSingle ( TRUE );
	RegisterControl ( pUIControl );
	pUIControl->AlignToControl( pBasicLineBox, TRUE );

	pBasicLineBox = new CBasicLineBox;
	pBasicLineBox->CreateSub ( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pBasicLineBox->CreateBaseBoxQuestList( "AUTO_POTION_WINDOW_SETTING" );
	{
		const UIRECT rOld = pBasicLineBox->GetLocalPos();
		const UIRECT rNew( rOld.left, 26.0f, rOld.sizeX, rOld.sizeY - (26.0f - rOld.top) );
		pBasicLineBox->AlignSubControl( rOld, rNew );
		pBasicLineBox->SetLocalPos( rNew );
	}
	RegisterControl ( pBasicLineBox );

	pBasicLineBox = new CBasicLineBox;
	pBasicLineBox->CreateSub ( this, "BASIC_LINE_BOX_OPTION", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pBasicLineBox->CreateBaseBoxOption ( "AUTO_POTION_HP_LINE" );
	RegisterControl ( pBasicLineBox );

	pBasicLineBox = new CBasicLineBox;
	pBasicLineBox->CreateSub ( this, "BASIC_LINE_BOX_OPTION", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pBasicLineBox->CreateBaseBoxOption ( "AUTO_POTION_MP_LINE" );
	RegisterControl ( pBasicLineBox );

	pBasicLineBox = new CBasicLineBox;
	pBasicLineBox->CreateSub ( this, "BASIC_LINE_BOX_OPTION", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pBasicLineBox->CreateBaseBoxOption ( "AUTO_POTION_SP_LINE" );
	RegisterControl ( pBasicLineBox );

	m_pHPStatic = new CBasicTextBox;
	m_pHPStatic->CreateSub ( this, "AUTO_POTION_HP_STATIC" );
	m_pHPStatic->SetFont ( pFont );
	m_pHPStatic->SetTextAlign( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	m_pHPStatic->SetOneLineText ( ID2GAMEWORD ( "AUTO_POTION_WINDOW", 1 ), NS_UITEXTCOLOR::WHITE );
	RegisterControl ( m_pHPStatic );

	m_pHPProgressBar = new CBasicProgressBar;
	m_pHPProgressBar->CreateSub ( this, "AUTO_POTION_HP_PROGRESS" );
	m_pHPProgressBar->CreateOverImage ( "AUTO_POTION_HP_PROGRESS_OVERIMAGE" );
	RegisterControl ( m_pHPProgressBar );

	m_pHPDummyControl = new CUIControl;
	m_pHPDummyControl->CreateSub ( this, "AUTO_POTION_HP_PROGRESS_DUMMY", UI_FLAG_DEFAULT, HP_THRESHOLD_PROGRESS );
	RegisterControl ( m_pHPDummyControl );

	m_pMPStatic = new CBasicTextBox;
	m_pMPStatic->CreateSub ( this, "AUTO_POTION_MP_STATIC" );
	m_pMPStatic->SetFont ( pFont );
	m_pMPStatic->SetTextAlign( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	m_pMPStatic->SetOneLineText ( ID2GAMEWORD ( "AUTO_POTION_WINDOW", 2 ), NS_UITEXTCOLOR::WHITE );
	RegisterControl ( m_pMPStatic );
	
	m_pMPProgressBar = new CBasicProgressBar;
	m_pMPProgressBar->CreateSub ( this, "AUTO_POTION_MP_PROGRESS" );
	m_pMPProgressBar->CreateOverImage ( "AUTO_POTION_MP_PROGRESS_OVERIMAGE" );
	RegisterControl ( m_pMPProgressBar );

	m_pMPDummyControl = new CUIControl;
	m_pMPDummyControl->CreateSub ( this, "AUTO_POTION_MP_PROGRESS_DUMMY", UI_FLAG_DEFAULT, MP_THRESHOLD_PROGRESS );
	RegisterControl ( m_pMPDummyControl );

	m_pSPStatic = new CBasicTextBox;
	m_pSPStatic->CreateSub ( this, "AUTO_POTION_SP_STATIC" );
	m_pSPStatic->SetFont ( pFont );
	m_pSPStatic->SetTextAlign( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	m_pSPStatic->SetOneLineText ( ID2GAMEWORD ( "AUTO_POTION_WINDOW", 3 ), NS_UITEXTCOLOR::WHITE );
	RegisterControl ( m_pSPStatic );
	
	m_pSPProgressBar = new CBasicProgressBar;
	m_pSPProgressBar->CreateSub ( this, "AUTO_POTION_SP_PROGRESS" );
	m_pSPProgressBar->CreateOverImage ( "AUTO_POTION_SP_PROGRESS_OVERIMAGE" );
	RegisterControl ( m_pSPProgressBar );	

	m_pSPDummyControl = new CUIControl;
	m_pSPDummyControl->CreateSub ( this, "AUTO_POTION_SP_PROGRESS_DUMMY", UI_FLAG_DEFAULT, SP_THRESHOLD_PROGRESS );
	RegisterControl ( m_pSPDummyControl );

	m_pHPTextBox = new CBasicTextBox;
	m_pHPTextBox->CreateSub ( this, "AUTO_POTION_HP_VALUE" );
	m_pHPTextBox->SetFont ( pFont );
	m_pHPTextBox->SetTextAlign( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	m_pHPTextBox->SetOneLineText ( "xxx", NS_UITEXTCOLOR::WHITE );
	RegisterControl ( m_pHPTextBox );

	m_pMPTextBox = new CBasicTextBox;
	m_pMPTextBox->CreateSub ( this, "AUTO_POTION_MP_VALUE" );
	m_pMPTextBox->SetFont ( pFont );
	m_pMPTextBox->SetTextAlign( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	m_pMPTextBox->SetOneLineText ( "xxx", NS_UITEXTCOLOR::WHITE );
	RegisterControl ( m_pMPTextBox );

	m_pSPTextBox = new CBasicTextBox;
	m_pSPTextBox->CreateSub ( this, "AUTO_POTION_SP_VALUE" );
	m_pSPTextBox->SetFont ( pFont );
	m_pSPTextBox->SetTextAlign( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	m_pSPTextBox->SetOneLineText ( "xxx", NS_UITEXTCOLOR::WHITE );
	RegisterControl ( m_pSPTextBox );

	m_pApplyButton = new CBasicTextButton;
	m_pApplyButton->CreateSub ( this, "BASIC_TEXT_BUTTON18", UI_FLAG_XSIZE, AUTO_POTION_APPLY_BUTTON );
	m_pApplyButton->CreateBaseButton ( "AUTO_POTION_BUTTON_APPLY", CBasicTextButton::SIZE18, CBasicButton::CLICK_FLIP, "\xBA\xD1\xB9\xB7\xD6\xA1\xA4\xE8\xD2" );
	{
		const UIRECT oldBtn = m_pApplyButton->GetLocalPos(), newBtn(134, 180, 96, 18);
		m_pApplyButton->AlignSubControl(oldBtn, newBtn);
		m_pApplyButton->SetLocalPos(newBtn);
	}
	RegisterControl ( m_pApplyButton );

	m_pToggleButton=new CBasicTextButton;
	m_pToggleButton->CreateSub(this,"BASIC_TEXT_BUTTON18",UI_FLAG_XSIZE,AUTO_POTION_TOGGLE_BUTTON);
	m_pToggleButton->CreateBaseButton("AUTO_POTION_BUTTON_APPLY",CBasicTextButton::SIZE18,
		CBasicButton::CLICK_FLIP,"\xE0\xC3\xD4\xE8\xC1\xBB\xD1\xEA\xC1\xC2\xD2");
	{
		const UIRECT oldButton=m_pToggleButton->GetLocalPos(), newButton(14, 180, 112, 18);
		m_pToggleButton->AlignSubControl(oldButton,newButton);
		m_pToggleButton->SetLocalPos(newButton);
	}
	RegisterControl(m_pToggleButton);

	pBasicLineBox = new CBasicLineBox;
	pBasicLineBox->CreateSub ( this, "BASIC_LINE_BOX_OPTION", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pBasicLineBox->CreateBaseBoxOption ( "AUTO_POTION_HP_LINE" );
	{
		const UIRECT sOld = pBasicLineBox->GetLocalPos(), sNew(14, 144, 302, 26);
		pBasicLineBox->AlignSubControl(sOld, sNew);
		pBasicLineBox->SetLocalPos(sNew);
		pBasicLineBox->SetNoMessage(TRUE);
	}
	RegisterControl ( pBasicLineBox );

	m_pStateText=new CBasicTextBox;
	m_pStateText->CreateSub(this,"AUTO_POTION_HP_STATIC");
	m_pStateText->SetFont(pFont);
	m_pStateText->SetLocalPos(UIRECT(16, 146, 298, 22));
	m_pStateText->SetTextAlign(TEXT_ALIGN_CENTER_X|TEXT_ALIGN_CENTER_Y);
	m_pStateText->SetNoMessage(TRUE);
	RegisterControl(m_pStateText);

	m_pCloseButton = new CBasicTextButton;
	m_pCloseButton->CreateSub ( this, "BASIC_TEXT_BUTTON18", UI_FLAG_XSIZE, AUTO_POTION_CLOSE_BUTTON );
	m_pCloseButton->CreateBaseButton ( "AUTO_POTION_BUTTON_CLOSE", CBasicTextButton::SIZE18, CBasicButton::CLICK_FLIP, "\xBB\xD4\xB4" );
	{
		const UIRECT oldBtn = m_pCloseButton->GetLocalPos(), newBtn(238, 180, 78, 18);
		m_pCloseButton->AlignSubControl(oldBtn, newBtn);
		m_pCloseButton->SetLocalPos(newBtn);
	}
	RegisterControl ( m_pCloseButton );
}

void CAutoPotionWindow::Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{
	CUIWindowEx::Update ( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );
    GLCharacter* character=GLGaeaClient::GetInstance().GetCharacter();
    const bool running=character && character->m_pAutoPotion && character->m_pAutoPotion->m_bActive;
    if (m_pToggleButton) m_pToggleButton->SetOneLineText(running?"\xCB\xC2\xD8\xB4\xBB\xD1\xEA\xC1\xC2\xD2":"\xE0\xC3\xD4\xE8\xC1\xBB\xD1\xEA\xC1\xC2\xD2");
    if (m_pStateText)
    {
        const char* state=!RPARAM::bUseAutoPotion?"\xE0\xAB\xD4\xC3\xEC\xBF\xE0\xC7\xCD\xC3\xEC\xC2\xD1\xA7\xE4\xC1\xE8\xE0\xBB\xD4\xB4\xC3\xD0\xBA\xBA\xBB\xD1\xEA\xC1\xC2\xD2":running?"\xA1\xD3\xC5\xD1\xA7\xBB\xD1\xEA\xC1\xC2\xD2\x20\x7C\x20\xA1\xB4\xCB\xC2\xD8\xB4\xE0\xBE\xD7\xE8\xCD\xBB\xD4\xB4\xC3\xD0\xBA\xBA":"\xCB\xC2\xD8\xB4\xCD\xC2\xD9\xE8\x20\x7C\x20\x30\x25\x20\xA4\xD7\xCD\xE4\xC1\xE8\xE3\xAA\xE9\xC2\xD2\xE3\xB9\xBB\xC3\xD0\xE0\xC0\xB7\xB9\xD1\xE9\xB9";
        m_pStateText->SetOneLineText(state,running?NS_UITEXTCOLOR::PALEGREEN:NS_UITEXTCOLOR::WHITE);
    }



	if ( bFirstControl )
	{
		if ( m_pHPProgressBar && m_pHPProgressBar->IsExclusiveSelfControl() )
		{
			const float fSize = m_pHPProgressBar->GetGlobalPos ().sizeX;
			const float fPos = float(x) - m_pHPProgressBar->GetGlobalPos ().left;
			const float fPercent = fPos / fSize;
			m_pHPProgressBar->SetPercent ( fPercent );
		}

		if ( m_pMPProgressBar && m_pMPProgressBar->IsExclusiveSelfControl() )
		{
			const float fSize = m_pMPProgressBar->GetGlobalPos ().sizeX;
			const float fPos = float(x) - m_pMPProgressBar->GetGlobalPos ().left;
			const float fPercent = fPos / fSize;
			m_pMPProgressBar->SetPercent ( fPercent );
		}

		if ( m_pSPProgressBar && m_pSPProgressBar->IsExclusiveSelfControl() )
		{
			const float fSize = m_pSPProgressBar->GetGlobalPos ().sizeX;
			const float fPos = float(x) - m_pSPProgressBar->GetGlobalPos ().left;
			const float fPercent = fPos / fSize;
			m_pSPProgressBar->SetPercent ( fPercent );
		}
	}

	CString strText;
	if ( m_pHPTextBox )
	{
		m_pHPTextBox->ClearText();
		strText.Format( "%g %%", m_fHPThreshold );
		m_pHPTextBox->AddText( strText.GetString(), NS_UITEXTCOLOR::WHITE );
	}

	if ( m_pMPTextBox )
	{
		m_pMPTextBox->ClearText();
		strText.Format( "%g %%", m_fMPThreshold );
		m_pMPTextBox->AddText( strText.GetString(), NS_UITEXTCOLOR::WHITE );
	}

	if ( m_pSPTextBox )
	{
		m_pSPTextBox->ClearText();
		strText.Format( "%g %%", m_fSPThreshold );
		m_pSPTextBox->AddText( strText.GetString(), NS_UITEXTCOLOR::WHITE );
	}
}

void CAutoPotionWindow::TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg )
{
	switch ( ControlID )
	{
	case HP_THRESHOLD_PROGRESS:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{
				if ( CHECK_LB_DOWN_LIKE ( dwMsg ) )
				{			
					m_pHPProgressBar->SetExclusiveControl();
				}
				else if ( CHECK_LB_UP_LIKE ( dwMsg ) )
				{
					m_pHPProgressBar->ResetExclusiveControl();
				}
			}
			else if ( CHECK_LB_UP_LIKE ( dwMsg ) )
			{
				m_pHPProgressBar->ResetExclusiveControl();
			}

			m_fHPThreshold = floor( m_pHPProgressBar->GetPercent() * 100.0f);
		}
		break;

	case MP_THRESHOLD_PROGRESS:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{
				if ( CHECK_LB_DOWN_LIKE ( dwMsg ) )	
				{			
					m_pMPProgressBar->SetExclusiveControl();
				}
				else if ( CHECK_LB_UP_LIKE ( dwMsg ) )
				{
					m_pMPProgressBar->ResetExclusiveControl();
				}
			}
			else if ( CHECK_LB_UP_LIKE ( dwMsg ) )
			{
				m_pMPProgressBar->ResetExclusiveControl();
			}

			m_fMPThreshold = floor( m_pMPProgressBar->GetPercent() * 100.0f);
		}
		break;

	case SP_THRESHOLD_PROGRESS:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{
				if ( CHECK_LB_DOWN_LIKE ( dwMsg ) )
				{			
					m_pSPProgressBar->SetExclusiveControl();
				}
				else if ( CHECK_LB_UP_LIKE ( dwMsg ) )
				{
					m_pSPProgressBar->ResetExclusiveControl();
				}
			}
			else if ( CHECK_LB_UP_LIKE ( dwMsg ) )
			{
				m_pSPProgressBar->ResetExclusiveControl();
			}

			m_fSPThreshold = floor( m_pSPProgressBar->GetPercent() * 100.0f);
		}
		break;

	case AUTO_POTION_APPLY_BUTTON:
		{
			if ( CHECK_MOUSEIN_LBUPLIKE ( dwMsg ) )
			{
				GLCharacter* character=GLGaeaClient::GetInstance().GetCharacter();
                if (character && character->m_pAutoPotion)
                    character->ReqSetAutoPotion(m_fHPThreshold,m_fMPThreshold,m_fSPThreshold,
                        character->m_pAutoPotion->m_bActive);
			}
		}
		break;

    case AUTO_POTION_TOGGLE_BUTTON:
        if (CHECK_MOUSEIN_LBUPLIKE(dwMsg))
        {
            GLCharacter* character=GLGaeaClient::GetInstance().GetCharacter();
            if (character && character->m_pAutoPotion)
                character->ReqSetAutoPotion(m_fHPThreshold,m_fMPThreshold,m_fSPThreshold,
                    !character->m_pAutoPotion->m_bActive);
        }
        break;

	case AUTO_POTION_CLOSE_BUTTON:
	case ET_CONTROL_BUTTON:
		{
			if ( CHECK_MOUSEIN_LBUPLIKE ( dwMsg ) )
			{
				CInnerInterface::GetInstance().HideGroup ( GetWndID () );
			}
		}
		break;

	case ET_CONTROL_TITLE:
	case ET_CONTROL_TITLE_F:
		{
			if ( (dwMsg & UIMSG_LB_DUP) && CHECK_MOUSE_IN ( dwMsg ) )
			{
				CInnerInterface::GetInstance().SetDefaultPosInterface( GetWndID () );
			}
		}
		break;
	}

	CUIWindowEx::TranslateUIMessage ( ControlID, dwMsg );
}

void CAutoPotionWindow::SetVisibleSingle( BOOL bVisible )
{
	CUIGroup::SetVisibleSingle ( bVisible );

	if( bVisible )
	{
		LoadCurrentOption();
	}
}

void CAutoPotionWindow::LoadCurrentOption ()
{
	GLCharacter* character=GLGaeaClient::GetInstance().GetCharacter();
    if (!character) return;
    GLAutoPotion* pAutoPotion=character->m_pAutoPotion;
	if ( pAutoPotion == NULL )
		return;

	m_fHPThreshold = pAutoPotion->m_fHPThreshold;
	m_fMPThreshold = pAutoPotion->m_fMPThreshold;
	m_fSPThreshold = pAutoPotion->m_fSPThreshold;

	m_pHPProgressBar->SetPercent ( m_fHPThreshold * 0.01f );
	m_pMPProgressBar->SetPercent ( m_fMPThreshold * 0.01f );
	m_pSPProgressBar->SetPercent ( m_fSPThreshold * 0.01f );
}
