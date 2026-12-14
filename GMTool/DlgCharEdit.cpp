// DlgCharEdit.cpp : implementation file
//

#include "stdafx.h"
#include "./Logic/GMToolGiftInventory.h"
#include "./GMTool.h"
#include "./DlgCharEdit.h"

#include "./CharEditTab.h"
#include "../Lib_Helper/EtcFunction.h"
#include "../Lib_Client/G-Logic/GLCharData.h"
#include "./Logic/GMToolOdbcBase.h"
#include "./Logic/GMToolCharData.h"
#include "./PageChar.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// CDlgCharEdit dialog

IMPLEMENT_DYNAMIC(CDlgCharEdit, CDialog)

CDlgCharEdit::CDlgCharEdit(CWnd* pParent /*=NULL*/)
	: CDialog(CDlgCharEdit::IDD, pParent)
	, m_pParentWnd(NULL)
	, m_nDialogID(-1)
	, m_dwUserID(0)
	, m_dwCharID(0)
	, m_strNAME("")
	, m_pData( NULL )
{
}

CDlgCharEdit::CDlgCharEdit(int nDialogID, DWORD dwUserID, DWORD dwCharID, std::string strNAME, CWnd* pParent /*= NULL*/)
	: CDialog(CDlgCharEdit::IDD, pParent)
	, m_pParentWnd(pParent)
	, m_nDialogID(nDialogID)
	, m_dwUserID(dwUserID)
	, m_dwCharID(dwCharID)
	, m_strNAME(strNAME)
	, m_pData( NULL )
{
}

CDlgCharEdit::~CDlgCharEdit()
{
	SAFE_DELETE( m_pSheetTab );
	SAFE_DELETE( m_pData );
}

void CDlgCharEdit::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
}


BEGIN_MESSAGE_MAP(CDlgCharEdit, CDialog)
	ON_BN_CLICKED(IDOK, OnBnClickedOk)
	ON_BN_CLICKED(IDCANCEL, OnBnClickedCancel)
	ON_BN_CLICKED(IDOK2, OnBnClickedOk2)
END_MESSAGE_MAP()


// CDlgCharEdit message handlers
BOOL CDlgCharEdit::OnInitDialog()
{
	CDialog::OnInitDialog();

	m_pData = new SGMToolCharData();

	int nRETURN = CGMToolOdbcBase::GetInstance()->CharDataGet( m_dwUserID, m_dwCharID, m_pData );
	if ( nRETURN != DB_OK ){
		CDebugSet::MsgBox( GetSafeHwnd(), "Failure to Read Character Data! Info( UserID:%d CharID:%d ChaName:%s )", m_dwUserID, m_dwCharID, m_strNAME.c_str() );
		return TRUE;
	}

	CRect SheetRect;
	CWnd *pWnd;
	pWnd = GetDlgItem ( IDC_STATIC_TOOL );
	pWnd->GetWindowRect ( SheetRect );
	ScreenToClient ( &SheetRect );
	LOGFONT logfont = {0};

	CFont* pFont = GetFont();
	if ( pFont ) pFont->GetLogFont( &logfont );

	m_pSheetTab = new CCharEditTab ( m_pData, SheetRect, logfont, this );
	m_pSheetTab->Create( this, WS_CHILD|WS_VISIBLE|WS_TABSTOP, 0 );
	m_pSheetTab->ModifyStyleEx (0, WS_EX_CONTROLPARENT);
	m_pSheetTab->InitPages();

	SetWin_Num_int( this, IDC_CHAREDIT_EDIT_USERNUM, m_dwUserID );
	SetWin_Num_int( this, IDC_CHAREDIT_EDIT_CHANUM, m_dwCharID );
	SetWin_Text( this, IDC_CHAREDIT_EDIT_CHANAME, m_strNAME.c_str() );
	CString strWindowText;

	strWindowText.Format( "Edit Character:(%d) %s", m_dwCharID, m_strNAME.c_str() );
	SetWindowText( strWindowText.GetString() );

	return TRUE;  
}

void CDlgCharEdit::PostNcDestroy()
{
	CDialog::PostNcDestroy();

	if ( m_pParentWnd ){
		((CPageChar*)m_pParentWnd)->DialogDeleteID(m_nDialogID);
	}

	delete this;
}

void CDlgCharEdit::OnOK()
{
	if(UpdateData(true)){
		DestroyWindow();
	}
}

BOOL CDlgCharEdit::DataSave()
{
	if ( !m_pData ){
		return FALSE;
	}

	if ( m_pSheetTab ){
		if ( !m_pSheetTab->SaveInfo() )
			return FALSE;
	}

	BOOL bONLINE = FALSE;
	CGMToolOdbcBase::GetInstance()->CharOnlineCheck( m_pData->pCharData2->m_dwCharID, bONLINE );

	if ( bONLINE )
	{
		int nChoice = ::MessageBoxW( GetSafeHwnd(),
			L"\u0e15\u0e31\u0e27\u0e25\u0e30\u0e04\u0e23\u0e19\u0e35\u0e49\u0e22\u0e31\u0e07\u0e41\u0e2a\u0e14\u0e07\u0e2a\u0e16\u0e32\u0e19\u0e30\u0e2d\u0e2d\u0e19\u0e44\u0e25\u0e19\u0e4c\u0e43\u0e19\u0e10\u0e32\u0e19\u0e02\u0e49\u0e2d\u0e21\u0e39\u0e25 (ChaOnline = 1)\n\n\u0e2b\u0e32\u0e01\u0e1c\u0e39\u0e49\u0e40\u0e25\u0e48\u0e19\u0e2d\u0e2d\u0e01\u0e08\u0e32\u0e01\u0e40\u0e01\u0e21\u0e41\u0e25\u0e49\u0e27 \u0e01\u0e14 'Yes' \u0e40\u0e1e\u0e37\u0e48\u0e2d\u0e40\u0e04\u0e25\u0e35\u0e22\u0e23\u0e4c\u0e40\u0e0b\u0e2a\u0e0a\u0e31\u0e19\u0e04\u0e49\u0e32\u0e07\u0e41\u0e25\u0e30\u0e1a\u0e31\u0e19\u0e17\u0e36\u0e01\u0e02\u0e49\u0e2d\u0e21\u0e39\u0e25\u0e17\u0e31\u0e19\u0e17\u0e35\n(\u0e2b\u0e32\u0e01\u0e1c\u0e39\u0e49\u0e40\u0e25\u0e48\u0e19\u0e22\u0e31\u0e07\u0e2d\u0e22\u0e39\u0e48\u0e43\u0e19\u0e40\u0e01\u0e21 \u0e01\u0e23\u0e38\u0e13\u0e32\u0e01\u0e14 'No' \u0e41\u0e25\u0e49\u0e27\u0e43\u0e2b\u0e49\u0e1c\u0e39\u0e49\u0e40\u0e25\u0e48\u0e19\u0e2d\u0e2d\u0e01\u0e40\u0e01\u0e21\u0e01\u0e48\u0e2d\u0e19)",
			L"GMTool", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2 );
		if ( nChoice != IDYES )
			return FALSE;

		CGMToolOdbcBase::GetInstance()->CharClearStuckSession( m_dwUserID, m_dwCharID );
		CGMToolOdbcBase::GetInstance()->CharGetInventoryRevision( m_dwUserID, m_dwCharID, m_pData->pCharData2->m_dwInventoryRevision );
	}

	int nRETURN = CGMToolOdbcBase::GetInstance()->CharDataSave( m_pData );
	if ( nRETURN == GMTOOL_CHAR_ONLINE || nRETURN == GMTOOL_SESSION_STUCK )
	{
		int nChoice = ::MessageBoxW( GetSafeHwnd(),
			L"\u0e1e\u0e1a\u0e27\u0e48\u0e32\u0e15\u0e31\u0e27\u0e25\u0e30\u0e04\u0e23\u0e19\u0e35\u0e49\u0e21\u0e35\u0e40\u0e0b\u0e2a\u0e0a\u0e31\u0e19\u0e04\u0e49\u0e32\u0e07\u0e43\u0e19\u0e10\u0e32\u0e19\u0e02\u0e49\u0e2d\u0e21\u0e39\u0e25 (LiveShopPresence / ChaOnline)\n\n\u0e2b\u0e32\u0e01\u0e1c\u0e39\u0e49\u0e40\u0e25\u0e48\u0e19\u0e2d\u0e2d\u0e01\u0e08\u0e32\u0e01\u0e40\u0e01\u0e21\u0e41\u0e25\u0e49\u0e27 \u0e01\u0e14 'Yes' \u0e40\u0e1e\u0e37\u0e48\u0e2d\u0e40\u0e04\u0e25\u0e35\u0e22\u0e23\u0e4c\u0e40\u0e0b\u0e2a\u0e0a\u0e31\u0e19\u0e04\u0e49\u0e32\u0e07\u0e41\u0e25\u0e30\u0e1a\u0e31\u0e19\u0e17\u0e36\u0e01\u0e02\u0e49\u0e2d\u0e21\u0e39\u0e25\u0e17\u0e31\u0e19\u0e17\u0e35\n(\u0e2b\u0e32\u0e01\u0e1c\u0e39\u0e49\u0e40\u0e25\u0e48\u0e19\u0e22\u0e31\u0e07\u0e2d\u0e22\u0e39\u0e48\u0e43\u0e19\u0e40\u0e01\u0e21 \u0e01\u0e23\u0e38\u0e13\u0e32\u0e01\u0e14 'No' \u0e41\u0e25\u0e49\u0e27\u0e43\u0e2b\u0e49\u0e1c\u0e39\u0e49\u0e40\u0e25\u0e48\u0e19\u0e2d\u0e2d\u0e01\u0e40\u0e01\u0e21\u0e01\u0e48\u0e2d\u0e19)",
			L"GMTool", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2 );
		if ( nChoice != IDYES )
			return FALSE;

		CGMToolOdbcBase::GetInstance()->CharClearStuckSession( m_dwUserID, m_dwCharID );
		CGMToolOdbcBase::GetInstance()->CharGetInventoryRevision( m_dwUserID, m_dwCharID, m_pData->pCharData2->m_dwInventoryRevision );
		nRETURN = CGMToolOdbcBase::GetInstance()->CharDataSave( m_pData );
	}
	else if ( nRETURN == GMTOOL_INVENTORY_STALE )
	{
		int nChoice = ::MessageBoxW( GetSafeHwnd(),
			L"\u0e02\u0e49\u0e2d\u0e21\u0e39\u0e25\u0e01\u0e23\u0e30\u0e40\u0e1b\u0e4b\u0e32 (InventoryRevision) \u0e40\u0e1b\u0e25\u0e35\u0e48\u0e22\u0e19\u0e41\u0e1b\u0e25\u0e07\u0e2b\u0e25\u0e31\u0e07\u0e08\u0e32\u0e01\u0e40\u0e1b\u0e34\u0e14\u0e2b\u0e19\u0e49\u0e32\u0e15\u0e48\u0e32\u0e07\u0e41\u0e01\u0e49\u0e44\u0e02 (\u0e15\u0e31\u0e27\u0e25\u0e30\u0e04\u0e23\u0e2d\u0e2d\u0e1f\u0e44\u0e25\u0e19\u0e4c\u0e2d\u0e22\u0e39\u0e48)\n\n\u0e15\u0e49\u0e2d\u0e07\u0e01\u0e32\u0e23\u0e0b\u0e34\u0e07\u0e04\u0e4c Revision \u0e25\u0e48\u0e32\u0e2a\u0e38\u0e14\u0e41\u0e25\u0e30\u0e1a\u0e31\u0e19\u0e17\u0e36\u0e01\u0e02\u0e49\u0e2d\u0e21\u0e39\u0e25\u0e17\u0e35\u0e48\u0e41\u0e01\u0e49\u0e44\u0e02\u0e15\u0e2d\u0e19\u0e19\u0e35\u0e49\u0e2b\u0e23\u0e37\u0e2d\u0e44\u0e21\u0e48?",
			L"GMTool", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2 );
		if ( nChoice != IDYES )
			return FALSE;

		CGMToolOdbcBase::GetInstance()->CharGetInventoryRevision( m_dwUserID, m_dwCharID, m_pData->pCharData2->m_dwInventoryRevision );
		nRETURN = CGMToolOdbcBase::GetInstance()->CharDataSave( m_pData );
	}

	if ( nRETURN == GMTOOL_INVENTORY_STALE || nRETURN == GMTOOL_CHAR_ONLINE || nRETURN == GMTOOL_SESSION_STUCK )
	{
		::MessageBoxW( GetSafeHwnd(),
			L"\u0e1a\u0e31\u0e19\u0e17\u0e36\u0e01\u0e44\u0e21\u0e48\u0e44\u0e14\u0e49: \u0e15\u0e31\u0e27\u0e25\u0e30\u0e04\u0e23\u0e22\u0e31\u0e07\u0e2d\u0e2d\u0e19\u0e44\u0e25\u0e19\u0e4c \u0e21\u0e35\u0e40\u0e0b\u0e2a\u0e0a\u0e31\u0e19\u0e04\u0e49\u0e32\u0e07 \u0e2b\u0e23\u0e37\u0e2d\u0e02\u0e49\u0e2d\u0e21\u0e39\u0e25\u0e01\u0e23\u0e30\u0e40\u0e1b\u0e4b\u0e32\u0e40\u0e1b\u0e25\u0e35\u0e48\u0e22\u0e19\u0e41\u0e25\u0e49\u0e27 \u0e01\u0e23\u0e38\u0e13\u0e32\u0e01\u0e14 Set Offline \u0e41\u0e25\u0e49\u0e27\u0e25\u0e2d\u0e07\u0e43\u0e2b\u0e21\u0e48\u0e2d\u0e35\u0e01\u0e04\u0e23\u0e31\u0e49\u0e07",
			L"GMTool", MB_OK | MB_ICONWARNING );
		return FALSE;
	}
	if( nRETURN != DB_OK ){
		CDebugSet::MsgBox( GetSafeHwnd(), "Failure to Save Character Data! Info( User:%d Char:%d Name:%s )", m_dwUserID, m_dwCharID, m_strNAME.c_str() );
		return FALSE;
	}

	return TRUE;
}

void CDlgCharEdit::OnCancel()
{
	DestroyWindow();
}

void CDlgCharEdit::OnBnClickedOk()
{
	if ( DataSave()){
		OnOK();
	}
}

void CDlgCharEdit::OnBnClickedCancel()
{
	OnCancel();
}

void CDlgCharEdit::OnBnClickedOk2()
{
	if ( DataSave()){
		CDebugSet::MsgBox( GetSafeHwnd(), "Save Done!" );
	}
}
