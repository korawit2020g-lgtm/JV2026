
// ServerSettingDlg.cpp : implementation file
//

#include "stdafx.h"
#include "./ServerSetting.h"
#include "./ServerSettingDlg.h"

#include "../Lib_Engine/Core/NSRPath.h"
#include "../Lib_Engine/Core/NSRLog.h"
#include "../Lib_Engine/Core/NSRParam.h"

#include "../Lib_Helper/EtcFunction.h"

#include "../Lib_Network/s_CCfg.h"

#include "./ServerSettingTab.h"

#include <boost/filesystem.hpp>

#ifdef _WIN64
#include <shellapi.h>
#pragma comment(lib, "shell32.lib")

// Keep portable Tools builds rooted at the selected Server directory. All
// encryption and machine binding still use the original CCfg/RPCID model.
static BOOL InitializePortableServerPath(const char* modulePath)
{
    std::string root = boost::filesystem::path(modulePath).parent_path().string();
    if (_stricmp(boost::filesystem::path(root).filename().string().c_str(), "Tools") == 0)
        root = boost::filesystem::path(root).parent_path().string();

    int count = 0;
    LPWSTR* arguments = CommandLineToArgvW(GetCommandLineW(), &count);
    if (!arguments) return FALSE;
    BOOL valid = TRUE;
    if (count != 1)
    {
        if (count != 3 || wcscmp(arguments[1], L"--runtime-root") != 0)
            valid = FALSE;
        else
        {
            char selected[MAX_PATH] = {};
            BOOL substituted = FALSE;
            const bool utf8 = GetACP() == CP_UTF8;
            const int length = WideCharToMultiByte(CP_ACP, utf8 ? 0 : WC_NO_BEST_FIT_CHARS,
                arguments[2], -1, selected, MAX_PATH, NULL, utf8 ? NULL : &substituted);
            valid = length > 0 && !substituted;
            if (valid) root = selected;
        }
    }
    LocalFree(arguments);
    char resolved[MAX_PATH] = {};
    const DWORD length = valid ? GetFullPathNameA(root.c_str(), MAX_PATH, resolved, NULL) : 0;
    const DWORD attributes = length && length < MAX_PATH ? GetFileAttributesA(resolved) : INVALID_FILE_ATTRIBUTES;
    if (!length || length >= MAX_PATH || attributes == INVALID_FILE_ATTRIBUTES || !(attributes & FILE_ATTRIBUTE_DIRECTORY))
    {
        AfxMessageBox("Usage: ServerSetting.exe --runtime-root \"<existing Server directory>\"\n"
            "Use a path shorter than MAX_PATH and supported by the Windows ANSI code page.");
        return FALSE;
    }
    const std::string marker = std::string(resolved) + "\\ServerSetting.exe";
    if (marker.length() >= MAX_PATH) return FALSE;
    RPATH::SetPath(marker.c_str(), TRUE);
    return TRUE;
}

// CCfg takes a basename and always prefixes RPATH. Scope that prefix to the
// directory actually chosen in the file dialog, then restore the runtime root.
class ScopedConfigDirectory
{
    std::string original;
public:
    bool valid;
    explicit ScopedConfigDirectory(const char* filePath)
        : original(RPATH::getServerConfigPath()), valid(false)
    {
        const std::string directory = boost::filesystem::path(filePath).parent_path().string() + "\\";
        valid = SUCCEEDED(StringCchCopy(RPATH::m_szServerConfigPath, MAX_PATH, directory.c_str()))
            && strlen(filePath) < MAX_PATH;
    }
    ~ScopedConfigDirectory()
    {
        StringCchCopy(RPATH::m_szServerConfigPath, MAX_PATH, original.c_str());
    }
};
#endif

#ifdef _DEBUG
#define new DEBUG_NEW
#endif


// CServerSettingDlg dialog


CServerSettingDlg::CServerSettingDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CServerSettingDlg::IDD, pParent)
	, m_pTab(NULL)
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);


}

void CServerSettingDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	
}

BEGIN_MESSAGE_MAP(CServerSettingDlg, CDialog)
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	
	ON_BN_CLICKED(IDC_BTN_LOAD, &CServerSettingDlg::OnBnClickedBtnLoad)
	ON_BN_CLICKED(IDC_BTN_SAVE, &CServerSettingDlg::OnBnClickedBtnSave)
	ON_BN_CLICKED(IDC_BTN_IMPORT, &CServerSettingDlg::OnBnClickedBtnImport)
END_MESSAGE_MAP()


// CServerSettingDlg message handlers

BOOL CServerSettingDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	// Set the icon for this dialog.  The framework does this automatically
	//  when the application's main window is not a dialog
	SetIcon(m_hIcon, TRUE);			// Set big icon
	SetIcon(m_hIcon, FALSE);		// Set small icon

	// TODO: Add extra initialization here
	TCHAR szPath[MAX_PATH] = {0};
	GetModuleFileName(::AfxGetInstanceHandle(), szPath, MAX_PATH);

#ifdef _WIN64
    if (!InitializePortableServerPath(szPath))
    {
        EndDialog(IDCANCEL);
        return FALSE;
    }
#else
	RPATH::SetPath( szPath, TRUE );
#endif
	RLOG::Init();

	RPARAM::Init();

	CRect SheetRect;
	CWnd *pWnd;
	pWnd = GetDlgItem ( IDC_STATIC_TOOL );
	pWnd->GetWindowRect ( SheetRect );
	ScreenToClient ( &SheetRect );
	LOGFONT logfont = {0};

	CFont* pFont = GetFont();
	if ( pFont ) pFont->GetLogFont( &logfont );

	SAFE_DELETE ( m_pTab );
	m_pTab = new CServerSettingTab (SheetRect, logfont, this );
	m_pTab->Create( this, WS_CHILD|WS_VISIBLE|WS_TABSTOP, 0 );
	m_pTab->ModifyStyleEx (0, WS_EX_CONTROLPARENT);
	m_pTab->InitPages();

	return TRUE;  // return TRUE  unless you set the focus to a control
}

// If you add a minimize button to your dialog, you will need the code below
//  to draw the icon.  For MFC applications using the document/view model,
//  this is automatically done for you by the framework.

void CServerSettingDlg::OnPaint()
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
		CDialog::OnPaint();
	}
}

// The system calls this function to obtain the cursor to display while the user drags
//  the minimized window.
HCURSOR CServerSettingDlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}

void CServerSettingDlg::PostNcDestroy()
{
	SAFE_DELETE ( m_pTab );

	CDialog::PostNcDestroy();
}

void CServerSettingDlg::OnBnClickedBtnLoad()
{
//#ifndef _DEBUG
//	CDebugSet::MsgBox( GetSafeHwnd(), "active build type does not allow editing, contact developer" );
//#else
	CString szFilter = "scfg|*.scfg|";
	CFileDialog dlg ( TRUE,".scfg", RPATH::getServerConfigPath(), OFN_HIDEREADONLY|OFN_OVERWRITEPROMPT, szFilter, this );
	dlg.m_ofn.lpstrInitialDir = RPATH::getServerConfigPath();
	if ( dlg.DoModal() != IDOK )	return;

	CCfg::ReleaseInstance();

	std::string filename = dlg.GetFileName().GetString();
#ifdef _WIN64
    ScopedConfigDirectory selectedDirectory(dlg.GetPathName().GetString());
    BOOL loaded = selectedDirectory.valid && CCfg::GetInstance()->Load_File_Tool(filename.c_str());
#else
	BOOL loaded = CCfg::GetInstance()->Load_File_Tool( filename.c_str() );
#endif
	if ( !loaded )
	{
		CDebugSet::MsgBox( GetSafeHwnd(), "Server CFG load failed :%s", dlg.GetPathName().GetString() );
		return;
	}

	SetWin_Text( this, IDC_EDIT_FILENAME, dlg.GetPathName().GetString() );

	if ( m_pTab )
		m_pTab->ShowData();

//#endif
}

void CServerSettingDlg::OnBnClickedBtnSave()
{
//#ifndef _DEBUG
//	CDebugSet::MsgBox( GetSafeHwnd(), "active build type does not allow editing, contact developer" );
//#else
	CString szFilter = "scfg|*.scfg|";
	CString strFile = RPATH::getServerConfigPath();
	strFile += CCfg::GetInstance()->GetFileName();
	CFileDialog dlg ( false,".scfg", strFile.GetString(), OFN_HIDEREADONLY|OFN_OVERWRITEPROMPT, szFilter, this );
	dlg.m_ofn.lpstrInitialDir = RPATH::getServerConfigPath();
	if ( dlg.DoModal() == IDOK )
	{
		std::string filename = dlg.GetFileName().GetString();
#ifdef _WIN64
        ScopedConfigDirectory selectedDirectory(dlg.GetPathName().GetString());
        const BOOL pagesSaved = m_pTab && m_pTab->m_PageBasic.SaveData()
            && m_pTab->m_PageDatabase.SaveData() && m_pTab->m_PageServer1.SaveData();
        BOOL saved = selectedDirectory.valid && pagesSaved && CCfg::GetInstance()->Save_File(filename.c_str());
#else
		BOOL saved = CCfg::GetInstance()->Save_File( filename.c_str() );
#endif
		if ( !saved )
		{
			CDebugSet::MsgBox( GetSafeHwnd(), "Server CFG save failed :%s", dlg.GetPathName().GetString() );
			return;
		}


		SetWin_Text( this, IDC_EDIT_FILENAME, dlg.GetPathName().GetString() );
	}
//#endif
}

void CServerSettingDlg::OnBnClickedBtnImport()
{
//#ifndef _DEBUG
//	CDebugSet::MsgBox( GetSafeHwnd(), "active build type does not allow editing, contact developer" );
//#else
	CString szFilter = "(*.cfg)|*.cfg|(*.ini)|*.ini|";
	CFileDialog dlg ( TRUE,".cfg", RPATH::getServerConfigPath(), OFN_HIDEREADONLY|OFN_OVERWRITEPROMPT, szFilter, this );
	dlg.m_ofn.lpstrInitialDir = RPATH::getServerConfigPath();
	if ( dlg.DoModal() != IDOK )	return;

	CCfg::ReleaseInstance();

	std::string filepath = dlg.GetPathName().GetString();
	int ret = CCfg::GetInstance()->Import( filepath.c_str() );
	if ( ret != 0 )
	{
		CDebugSet::MsgBox( GetSafeHwnd(), "Import failed :%s", filepath.c_str() );
		return;
	}

	boost::filesystem::path p = filepath;
	p.replace_extension( ".scfg" );
	StringCchCopy(  CCfg::GetInstance()->m_szFileName, MAX_PATH, p.filename().string().c_str() );

	if ( m_pTab )
		m_pTab->ShowData();
//#endif
}
