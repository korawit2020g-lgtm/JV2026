
// EditorItemDlg.cpp : implementation file
//

#include "stdafx.h"
#include "./EditorItem.h"
#include "./EditorItemDlg.h"

#include "../Lib_Engine/Core/NSRPath.h"
#include "../Lib_Engine/Core/NSRLog.h"
#include "../Lib_Engine/Core/NSRParam.h"
#include "../Lib_Engine/Core/NSROption.h"

#include "../Lib_Engine/DxResponseMan.h"
#include "../Lib_Engine/DxCommon/TextureManager.h"
#include "../Lib_Engine/DxCommon/MemoryTexture.h"

#include "../Lib_Client/G-Logic/GLItemMan.h"
#include "../Lib_Client/DxServerInstance.h"
#include "../Lib_Engine/G-Logic/GLOGIC.h"
#include "../Lib_Client/G-Logic/GLStringTable.h"

#include "./SheetWithTab.h"
#include "../Lib_Helper/EtcFunction.h"

#include <boost/filesystem.hpp>
#include <algorithm>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif


// CEditorItemDlg dialog




CEditorItemDlg::CEditorItemDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CEditorItemDlg::IDD, pParent)
	, m_pSheetTab(NULL)
	, m_pPreviewD3D(NULL)
	, m_pPreviewDevice(NULL)
	, m_pCachedSurface(NULL)
	, m_nCachedTexW(0)
	, m_nCachedTexH(0)
	, m_hIconBitmap(NULL)
	, m_bHasIcon(false)
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

void CEditorItemDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CEditorItemDlg, CDialog)
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_WM_CLOSE()
	//}}AFX_MSG_MAP
	ON_BN_CLICKED(ID_LOAD_ITEM, OnBnClickedLoadItem)
	ON_BN_CLICKED(ID_SAVE_ITEM, OnBnClickedSaveItem)
	ON_BN_CLICKED(ID_LOAD_CSV, OnBnClickedLoadCsv)
	ON_BN_CLICKED(ID_SAVE_CSV, OnBnClickedSaveCsv)
	ON_BN_CLICKED(ID_SEARCH, OnBnClickedSearch)
	ON_BN_CLICKED(ID_LOAD_CSV_ROPT, OnBnClickedLoadCsvRopt)
	ON_BN_CLICKED(ID_SAVE_CSV_ROPT, OnBnClickedSaveCsvRopt)
END_MESSAGE_MAP()


// CEditorItemDlg message handlers

BOOL CEditorItemDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	// Set the icon for this dialog.  The framework does this automatically
	//  when the application's main window is not a dialog
	SetIcon(m_hIcon, TRUE);			// Set big icon
	SetIcon(m_hIcon, FALSE);		// Set small icon

	// TODO: Add extra initialization here
	TCHAR szPath[MAX_PATH] = {0};
	GetModuleFileName(::AfxGetInstanceHandle(), szPath, MAX_PATH);
	
	RPATH::SetPath( szPath );
	RLOG::Init();

	RPARAM::Init();
	DxResponseMan::GetInstance().OneTimeSceneInit ( RPATH::getAppPath(), this, ROPTION::strFontType, RPARAM::emLangSet, RPARAM::strGDIFont );
	GLItemMan::GetInstance().OneTimeSceneInit();

	GMTOOL::Create ( RPATH::getAppPath() );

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
	m_pSheetTab->SetActivePage ( PAGE_TREE );

	m_vec.clear();

	CalcPreviewRects();
	InitIconPreviewD3D();

	return TRUE;  // return TRUE  unless you set the focus to a control
}

// If you add a minimize button to your dialog, you will need the code below
//  to draw the icon.  For MFC applications using the document/view model,
//  this is automatically done for you by the framework.

void CEditorItemDlg::OnPaint()
{
	if (IsIconic())
	{
		CPaintDC dc(this); // device context for painting

		SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

		// Center icon in client rectangle
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		// Draw the icon
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
		CPaintDC dc(this);

		// Draw selected item icon preview slot in top bar (left of Search button)
		if ( !m_rcIconSlot.IsRectEmpty() )
		{
			// Outer recessed border
			dc.Draw3dRect( &m_rcIconSlot, RGB(80, 90, 110), RGB(220, 226, 236) );
			CRect rcInner = m_rcIconSlot;
			rcInner.DeflateRect( 1, 1 );
			dc.Draw3dRect( &rcInner, RGB(24, 28, 36), RGB(120, 130, 148) );
			rcInner.DeflateRect( 1, 1 );
			dc.FillSolidRect( &rcInner, RGB(26, 30, 40) );

			if ( m_bHasIcon && m_hIconBitmap )
			{
				CDC memDC;
				if ( memDC.CreateCompatibleDC( &dc ) )
				{
					HBITMAP hOldBmp = (HBITMAP)::SelectObject( memDC.GetSafeHdc(), m_hIconBitmap );
					const int prevMode = dc.SetStretchBltMode( HALFTONE );
					dc.StretchBlt( rcInner.left, rcInner.top, rcInner.Width(), rcInner.Height(),
						&memDC, 0, 0, 35, 35, SRCCOPY );
					dc.SetStretchBltMode( prevMode );
					::SelectObject( memDC.GetSafeHdc(), hOldBmp );
				}
			}
			else
			{
				CFont* pOldFont = dc.SelectObject( GetFont() );
				dc.SetBkMode( TRANSPARENT );
				dc.SetTextColor( RGB(120, 130, 148) );
				dc.DrawText( _T("-"), &rcInner, DT_CENTER | DT_VCENTER | DT_SINGLELINE );
				if ( pOldFont ) dc.SelectObject( pOldFont );
			}
		}

		// Draw item ID/name and icon coordinates beside the slot
		if ( !m_rcIconInfo.IsRectEmpty() && (!m_strPreviewLine1.IsEmpty() || !m_strPreviewLine2.IsEmpty()) )
		{
			CFont* pOldFont = dc.SelectObject( GetFont() );
			dc.SetBkMode( TRANSPARENT );

			CRect rcLine1 = m_rcIconInfo;
			rcLine1.bottom = rcLine1.top + m_rcIconInfo.Height() / 2;
			dc.SetTextColor( RGB(25, 35, 55) );
			dc.DrawText( m_strPreviewLine1, &rcLine1, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS );

			CRect rcLine2 = m_rcIconInfo;
			rcLine2.top = rcLine1.bottom;
			dc.SetTextColor( RGB(85, 95, 115) );
			dc.DrawText( m_strPreviewLine2, &rcLine2, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS );

			if ( pOldFont ) dc.SelectObject( pOldFont );
		}
	}
}

void CEditorItemDlg::CalcPreviewRects()
{
	CRect rcSearch(0, 0, 0, 0);
	CRect rcTool(0, 0, 0, 0);
	CWnd* pSearch = GetDlgItem( ID_SEARCH );
	CWnd* pTool = GetDlgItem( IDC_STATIC_TOOL );
	if ( pSearch )
	{
		pSearch->GetWindowRect( &rcSearch );
		ScreenToClient( &rcSearch );
	}
	if ( pTool )
	{
		pTool->GetWindowRect( &rcTool );
		ScreenToClient( &rcTool );
	}

	const int topBarH = (rcTool.top > 10) ? rcTool.top : 46;
	const int slotSize = (topBarH >= 44) ? 40 : ((topBarH > 12) ? (topBarH - 6) : 36);
	const int slotRight = (rcSearch.left > slotSize + 20) ? (rcSearch.left - 14) : 1200;
	const int slotTop = (topBarH - slotSize) / 2;
	m_rcIconSlot.SetRect( slotRight - slotSize, slotTop, slotRight, slotTop + slotSize );

	const int infoWidth = 360;
	m_rcIconInfo.SetRect( m_rcIconSlot.left - 8 - infoWidth, slotTop, m_rcIconSlot.left - 8, slotTop + slotSize );
}

void CEditorItemDlg::InitIconPreviewD3D()
{
	if ( m_pPreviewDevice ) return;
	m_pPreviewD3D = Direct3DCreate9( D3D_SDK_VERSION );
	if ( !m_pPreviewD3D ) return;

	D3DPRESENT_PARAMETERS d3dpp;
	ZeroMemory( &d3dpp, sizeof(d3dpp) );
	d3dpp.Windowed = TRUE;
	d3dpp.SwapEffect = D3DSWAPEFFECT_DISCARD;
	d3dpp.BackBufferFormat = D3DFMT_UNKNOWN;
	d3dpp.BackBufferWidth = 64;
	d3dpp.BackBufferHeight = 64;
	d3dpp.hDeviceWindow = m_hWnd;

	HRESULT hr = m_pPreviewD3D->CreateDevice( D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, m_hWnd,
		D3DCREATE_SOFTWARE_VERTEXPROCESSING | D3DCREATE_FPU_PRESERVE, &d3dpp, &m_pPreviewDevice );
	if ( FAILED(hr) )
	{
		hr = m_pPreviewD3D->CreateDevice( D3DADAPTER_DEFAULT, D3DDEVTYPE_REF, m_hWnd,
			D3DCREATE_SOFTWARE_VERTEXPROCESSING | D3DCREATE_FPU_PRESERVE, &d3dpp, &m_pPreviewDevice );
	}
	if ( FAILED(hr) )
	{
		SAFE_RELEASE( m_pPreviewD3D );
	}
}

void CEditorItemDlg::CleanupIconPreviewD3D()
{
	if ( m_hIconBitmap )
	{
		::DeleteObject( m_hIconBitmap );
		m_hIconBitmap = NULL;
	}
	SAFE_RELEASE( m_pCachedSurface );
	SAFE_RELEASE( m_pPreviewDevice );
	SAFE_RELEASE( m_pPreviewD3D );
	m_strCachedTexFile.clear();
	m_nCachedTexW = 0;
	m_nCachedTexH = 0;
	m_bHasIcon = false;
}

bool CEditorItemDlg::EnsureCachedTextureSurface( const char* szTexFile )
{
	if ( !szTexFile || !szTexFile[0] ) return false;
	if ( !m_pPreviewDevice ) InitIconPreviewD3D();
	if ( !m_pPreviewDevice ) return false;

	std::string strKey = szTexFile;
	std::transform( strKey.begin(), strKey.end(), strKey.begin(), [](unsigned char c){ return static_cast<char>(::tolower(c)); } );

	if ( m_pCachedSurface && m_strCachedTexFile == strKey )
		return true;

	SAFE_RELEASE( m_pCachedSurface );
	m_strCachedTexFile.clear();
	m_nCachedTexW = 0;
	m_nCachedTexH = 0;

	TextureManager::TextureContainer finder;
	BOOL bEncrypted = FALSE;
	std::string strFound = finder.GetTextureFilePath( strKey.c_str(), bEncrypted );
	if ( strFound.empty() )
		strFound = finder.GetTextureFilePath( szTexFile, bEncrypted );

	// Fallback direct path checks under TextureManager::GetTexturePath()
	if ( strFound.empty() )
	{
		const char* szBase = TextureManager::GetTexturePath();
		std::string baseDir = (szBase && szBase[0]) ? std::string(szBase) : (std::string(RPATH::getAppPath()) + "\\textures\\");
		if ( !baseDir.empty() && baseDir.back() != '\\' && baseDir.back() != '/' ) baseDir += '\\';

		std::string mtfName = strKey;
		const size_t dot = mtfName.rfind('.');
		if ( dot != std::string::npos ) mtfName = mtfName.substr(0, dot) + ".mtf";
		else mtfName += ".mtf";

		const std::string candidates[] = {
			baseDir + "gui\\" + mtfName,
			baseDir + "item\\" + mtfName,
			baseDir + mtfName,
			baseDir + "gui\\" + szTexFile,
			baseDir + "item\\" + szTexFile,
			baseDir + szTexFile,
		};
		for ( size_t i = 0; i < sizeof(candidates) / sizeof(candidates[0]); ++i )
		{
			if ( ::GetFileAttributesA( candidates[i].c_str() ) != INVALID_FILE_ATTRIBUTES )
			{
				strFound = candidates[i];
				bEncrypted = (candidates[i].size() >= 4 && _stricmp( candidates[i].c_str() + candidates[i].size() - 4, ".mtf" ) == 0) ? TRUE : FALSE;
				break;
			}
		}
	}

	if ( strFound.empty() )
		return false;

	D3DXIMAGE_INFO info;
	ZeroMemory( &info, sizeof(info) );
	HRESULT hr = E_FAIL;

	if ( bEncrypted )
	{
		CMemoryTexture memTex;
		if ( !memTex.LoadFileDec( strFound.c_str() ) || !memTex.GetData() || memTex.GetSize() <= 0 )
			return false;

		hr = D3DXGetImageInfoFromFileInMemory( memTex.GetData(), memTex.GetSize(), &info );
		if ( FAILED(hr) || info.Width == 0 || info.Height == 0 ) return false;

		hr = m_pPreviewDevice->CreateOffscreenPlainSurface( info.Width, info.Height, D3DFMT_A8R8G8B8, D3DPOOL_SYSTEMMEM, &m_pCachedSurface, NULL );
		if ( FAILED(hr) || !m_pCachedSurface ) return false;

		hr = D3DXLoadSurfaceFromFileInMemory( m_pCachedSurface, NULL, NULL, memTex.GetData(), memTex.GetSize(), NULL, D3DX_FILTER_NONE, 0, NULL );
		if ( FAILED(hr) )
		{
			SAFE_RELEASE( m_pCachedSurface );
			return false;
		}
	}
	else
	{
		hr = D3DXGetImageInfoFromFileA( strFound.c_str(), &info );
		if ( FAILED(hr) || info.Width == 0 || info.Height == 0 ) return false;

		hr = m_pPreviewDevice->CreateOffscreenPlainSurface( info.Width, info.Height, D3DFMT_A8R8G8B8, D3DPOOL_SYSTEMMEM, &m_pCachedSurface, NULL );
		if ( FAILED(hr) || !m_pCachedSurface ) return false;

		hr = D3DXLoadSurfaceFromFileA( m_pCachedSurface, NULL, NULL, strFound.c_str(), NULL, D3DX_FILTER_NONE, 0, NULL );
		if ( FAILED(hr) )
		{
			SAFE_RELEASE( m_pCachedSurface );
			return false;
		}
	}

	m_strCachedTexFile = strKey;
	m_nCachedTexW = info.Width;
	m_nCachedTexH = info.Height;
	return true;
}

void CEditorItemDlg::BuildIconBitmapFromSurface( WORD wIconX, WORD wIconY )
{
	m_bHasIcon = false;
	if ( m_hIconBitmap )
	{
		::DeleteObject( m_hIconBitmap );
		m_hIconBitmap = NULL;
	}
	if ( !m_pCachedSurface || m_nCachedTexW == 0 || m_nCachedTexH == 0 )
		return;

	const int kIconW = 35;
	const int kIconH = 35;
	const int srcX = static_cast<int>(wIconX) * kIconW;
	const int srcY = static_cast<int>(wIconY) * kIconH;
	if ( srcX >= static_cast<int>(m_nCachedTexW) || srcY >= static_cast<int>(m_nCachedTexH) )
		return;

	D3DLOCKED_RECT locked;
	ZeroMemory( &locked, sizeof(locked) );
	if ( FAILED( m_pCachedSurface->LockRect( &locked, NULL, D3DLOCK_READONLY ) ) )
		return;

	BITMAPINFO bmi;
	ZeroMemory( &bmi, sizeof(bmi) );
	bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
	bmi.bmiHeader.biWidth = kIconW;
	bmi.bmiHeader.biHeight = -kIconH; // top-down DIB
	bmi.bmiHeader.biPlanes = 1;
	bmi.bmiHeader.biBitCount = 32;
	bmi.bmiHeader.biCompression = BI_RGB;

	void* pBits = NULL;
	HDC hdcScreen = ::GetDC( NULL );
	HBITMAP hBmp = ::CreateDIBSection( hdcScreen, &bmi, DIB_RGB_COLORS, &pBits, NULL, 0 );
	::ReleaseDC( NULL, hdcScreen );

	if ( hBmp && pBits )
	{
		DWORD* dstPixels = reinterpret_cast<DWORD*>(pBits);
		const BYTE* srcBase = reinterpret_cast<const BYTE*>(locked.pBits);
		const DWORD bgR = 26, bgG = 30, bgB = 40;

		for ( int y = 0; y < kIconH; ++y )
		{
			const int sy = srcY + y;
			for ( int x = 0; x < kIconW; ++x )
			{
				const int sx = srcX + x;
				DWORD outColor = (bgR << 16) | (bgG << 8) | bgB;
				if ( sx >= 0 && sx < static_cast<int>(m_nCachedTexW) &&
					 sy >= 0 && sy < static_cast<int>(m_nCachedTexH) )
				{
					const DWORD px = *reinterpret_cast<const DWORD*>( srcBase + sy * locked.Pitch + sx * 4 );
					const DWORD a = (px >> 24) & 0xFF;
					const DWORD r = (px >> 16) & 0xFF;
					const DWORD g = (px >> 8) & 0xFF;
					const DWORD b = px & 0xFF;
					const DWORD invA = 255 - a;
					const DWORD rr = (r * a + bgR * invA) / 255;
					const DWORD gg = (g * a + bgG * invA) / 255;
					const DWORD bb = (b * a + bgB * invA) / 255;
					outColor = (rr << 16) | (gg << 8) | bb;
				}
				dstPixels[y * kIconW + x] = outColor;
			}
		}

		m_hIconBitmap = hBmp;
		m_bHasIcon = true;
	}
	else if ( hBmp )
	{
		::DeleteObject( hBmp );
	}

	m_pCachedSurface->UnlockRect();
}

void CEditorItemDlg::ClearPreviewItem()
{
	m_bHasIcon = false;
	if ( m_hIconBitmap )
	{
		::DeleteObject( m_hIconBitmap );
		m_hIconBitmap = NULL;
	}
	m_strPreviewLine1.Empty();
	m_strPreviewLine2.Empty();

	if ( ::IsWindow( m_hWnd ) )
	{
		CRect rcDirty;
		rcDirty.UnionRect( &m_rcIconSlot, &m_rcIconInfo );
		InvalidateRect( &rcDirty, TRUE );
	}
}

void CEditorItemDlg::SetPreviewItem( SITEM* pItem )
{
	if ( !pItem )
	{
		ClearPreviewItem();
		return;
	}

	m_strPreviewLine1.Format( _T("[%04u/%04u] %s"),
		pItem->sBasicOp.sNativeID.wMainID,
		pItem->sBasicOp.sNativeID.wSubID,
		pItem->GetName() );

	const std::string& texFile = pItem->sBasicOp.strInventoryFile;
	if ( !texFile.empty() )
	{
		m_strPreviewLine2.Format( _T("%s  (%u, %u)"),
			texFile.c_str(),
			pItem->sBasicOp.sICONID.wMainID,
			pItem->sBasicOp.sICONID.wSubID );

		if ( EnsureCachedTextureSurface( texFile.c_str() ) )
			BuildIconBitmapFromSurface( pItem->sBasicOp.sICONID.wMainID, pItem->sBasicOp.sICONID.wSubID );
		else
			m_bHasIcon = false;
	}
	else
	{
		m_strPreviewLine2 = _T("(No Icon)");
		m_bHasIcon = false;
	}

	if ( ::IsWindow( m_hWnd ) )
	{
		CRect rcDirty;
		rcDirty.UnionRect( &m_rcIconSlot, &m_rcIconInfo );
		InvalidateRect( &rcDirty, TRUE );
	}
}

// The system calls this function to obtain the cursor to display while the user drags
//  the minimized window.
HCURSOR CEditorItemDlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}

void CEditorItemDlg::PostNcDestroy()
{
	CleanupIconPreviewD3D();
	SAFE_DELETE ( m_pSheetTab );
	GLItemMan::GetInstance().FinalCleanup ();
	DxResponseMan::GetInstance().FinalCleanup ();
	GMTOOL::CleanUp ();
	CDialog::PostNcDestroy();
}

bool CEditorItemDlg::DataLoad()
{
	CString szFilter = "Item Setting File (*.isf)|*.isf|";
	CFileDialog dlg( TRUE, ".isf", GLOGIC::GetPath(), OFN_HIDEREADONLY|OFN_OVERWRITEPROMPT, szFilter, this);

	dlg.m_ofn.lpstrInitialDir = GLOGIC::GetPath ();
	if ( dlg.DoModal() == IDOK )
	{
		HRESULT hr = GLItemMan::GetInstance().LoadFile ( dlg.GetFileName().GetString(), TRUE, TRUE );
		if ( FAILED ( hr ) )
		{
			MessageBox ( "Failure to load Item Setting File." );
		}

		GLStringTable::GetInstance().CLEAR( GLStringTable::ITEM );
		if( !GLStringTable::GetInstance().LOADFILE( GLItemMan::GetInstance()._STRINGTABLE, GLStringTable::ITEM ) )
		{
			MessageBox ( "Failure to load Item String Table." );
		}

		m_vec.clear();
		ClearPreviewItem();

		if ( m_pSheetTab )
			m_pSheetTab->ActivePageTree( TRUE );
	}
	return true;
}

bool CEditorItemDlg::DataSave()
{
	for ( int MID = 0; MID < GLItemMan::MAX_MID; MID++ )
	{
		for ( int SID = 0; SID < GLItemMan::MAX_SID; SID++ )
		{
			SITEM* pItem = GLItemMan::GetInstance().GetItem ( MID, SID );
			if ( pItem )
			{
				//pile num check
				if ( pItem->sDrugOp.wPileNum > 9999 )
				{
					CDebugSet::MsgBox( GetSafeHwnd(), "warning item:[%u/%u]%s pile num: %u more than 9999", MID, SID, pItem->GetName(), pItem->sDrugOp.wPileNum );
				}
			}
		}
	}

	CString szFilter = "Item Setting File (*.isf)|*.isf|";
	CFileDialog dlg( FALSE, ".isf", GLOGIC::GetPath(), OFN_HIDEREADONLY|OFN_OVERWRITEPROMPT, szFilter, this);

	dlg.m_ofn.lpstrInitialDir = GLOGIC::GetPath ();
	if ( dlg.DoModal() == IDOK )
	{
		HRESULT hr;
		hr = GLItemMan::GetInstance().SaveFile ( dlg.GetFileName().GetString() );
		if ( FAILED ( hr ) )
		{
			MessageBox ( "Failure to Save File" );
			return false;
		}

		if ( !GLStringTable::GetInstance().SAVEFILE( GLStringTable::ITEM ) )
		{
			MessageBox ( "Failure to Save File" );
			return false;
		}

		return true;
	}

	return false;
}

void CEditorItemDlg::OnClose()
{
	if ( GLItemMan::GetInstance().IsModify() )
	{
		int nret = MessageBox ( "Press the 'YES' Button to Save.", "Caution", MB_YESNOCANCEL );
		switch ( nret )
		{
		case IDYES:
			if ( !DataSave () )	return;
			break;

		case IDNO:
			break;

		case IDCANCEL:
			return;
		};
	}

	CDialog::OnClose();
}

void CEditorItemDlg::OnBnClickedLoadItem()
{
	DataLoad();
}

void CEditorItemDlg::OnBnClickedSaveItem()
{
	DataSave();
}

void CEditorItemDlg::OnBnClickedLoadCsv()
{
	if( GLItemMan::GetInstance().LoadCsvFile( this ) == S_OK )
	{
		m_vec.clear();
		ClearPreviewItem();

		if ( m_pSheetTab )
			m_pSheetTab->ActivePageTree( TRUE );

		GLStringTable::GetInstance().CLEAR( GLStringTable::ITEM );
		GLStringTable::GetInstance().LOADFILE( GLItemMan::GetInstance()._STRINGTABLE, GLStringTable::ITEM );
		MessageBox( _T("CSV Load Success"), _T("Success"), MB_OK );
	}
}

void CEditorItemDlg::OnBnClickedSaveCsv()
{
	if( GLItemMan::GetInstance().SaveCsvFile( this ) == S_OK )
		MessageBox( _T("CSV Save Success"), _T("Success"), MB_OK );
}

void CEditorItemDlg::OnBnClickedSearch()
{
	if ( m_pSheetTab )
	{
		m_SearchDlg.SetContainer( &m_vec );
		if ( m_SearchDlg.DoModal() == IDOK )
		{
			if ( m_pSheetTab )
			{
				if ( m_pSheetTab->GetActivePage () != &m_pSheetTab->m_PageTree )
				{
					m_pSheetTab->m_PageEdit1.ItemClear();
					m_pSheetTab->m_PageEdit2.ItemClear();
					m_pSheetTab->m_PageEdit3.ItemClear();
					m_pSheetTab->ActivePageTree( TRUE );
				}

				m_pSheetTab->m_PageTree.SelectTree( m_SearchDlg.m_sID.wMainID, m_SearchDlg.m_sID.wSubID );
			}
		}
	}
}

void CEditorItemDlg::OnBnClickedLoadCsvRopt()
{
	if( GLItemMan::GetInstance().LoadRandomOptCsvFile( this ) == S_OK )
	{
		MessageBox( _T("CSV RandomOpt Load Success"), _T("Success"), MB_OK );
	}
}

void CEditorItemDlg::OnBnClickedSaveCsvRopt()
{
	if( GLItemMan::GetInstance().SaveRandomOptCsvFile( this ) == S_OK )
		MessageBox( _T("CSV RandomOpt Save Success"), _T("Success"), MB_OK );
}
