// EditorBar.cpp : implementation file
//

#include "stdafx.h"
#include "./EditorSkinPiece.h"
#include "./EditorBar.h"
#include "./SheetWithTab.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// CEditorBar dialog

IMPLEMENT_DYNAMIC(CEditorBar, CDialogBar)

CEditorBar::CEditorBar()
	: m_pSheetTab( NULL )
{

}

CEditorBar::~CEditorBar()
{
	SAFE_DELETE ( m_pSheetTab );
}

void CEditorBar::DoDataExchange(CDataExchange* pDX)
{
	CDialogBar::DoDataExchange(pDX);
}


BEGIN_MESSAGE_MAP(CEditorBar, CDialogBar)
	ON_MESSAGE(WM_INITDIALOG, OnInitDialog )
END_MESSAGE_MAP()


// CEditorBar message handlers
LRESULT CEditorBar::OnInitDialog ( WPARAM wParam, LPARAM lParam)
{
	LRESULT bRet = HandleInitDialog(wParam, lParam);

	if (!UpdateData(FALSE))
	{
		TRACE0("Warning: UpdateData failed during dialog init.\n");
	}

	CRect SheetRect;
	CWnd *pWnd;
	pWnd = GetDlgItem ( IDC_STATIC_TOOL );
	pWnd->GetWindowRect ( SheetRect );
	ScreenToClient ( &SheetRect );
	LOGFONT logfont = {0};

	CFont* pFont = GetFont();
	if ( pFont ) pFont->GetLogFont( &logfont );

	m_pSheetTab = new CsheetWithTab ( SheetRect, logfont, this );
	m_pSheetTab->Create( this, WS_CHILD|WS_VISIBLE|WS_TABSTOP, 0 );
	m_pSheetTab->ModifyStyleEx (0, WS_EX_CONTROLPARENT);
	m_pSheetTab->InitPages();

	return bRet;
}

