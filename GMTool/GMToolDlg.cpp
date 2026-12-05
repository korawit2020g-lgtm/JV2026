
// GMToolDlg.cpp : implementation file
//

#include "stdafx.h"
#include "./GMTool.h"
#include "./GMToolDlg.h"

#include "../Lib_Engine/Core/NSRPath.h"
#include "../Lib_Engine/Core/NSRLog.h"
#include "../Lib_Engine/Core/NSRParam.h"
#include "../Lib_Engine/Core/NSROption.h"

#include "../Lib_Client/G-Logic/UserTypeDefine.h"

#include "../Lib_Engine/G-Logic/GLOGIC.h"
#include "../Lib_Engine/DxResponseMan.h"

#include "../Lib_Client/DxServerInstance.h"
#include "../Lib_Client/G-Logic/GLogicData.h"
#include "../Lib_Client/G-Logic/GLStringTable.h"
#include "../Lib_Engine/Common/Unzipper.h"
#include "../Lib_Engine/Common/SerialMemory.h"
#include "../Lib_Engine/Common/StringMemory.h"

#include "./Logic/GMToolConfig.h"
#include "./Logic/GMToolGlobal.h"
#include "./logic/GMToolPresetItem.h"
#include "./logic/GMToolPresetSkill.h"
#include "./Logic/GMToolLogs.h"
#include "./Logic/GMToolOdbcBase.h"

#include "./DlgConfig.h"
#include "./DlgPresetItem.h"
#include "./DlgPresetSkill.h"
#include "./SheetWithTab.h"

#include "../Lib_Helper/EtcFunction.h"

#include <boost/filesystem.hpp>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif



namespace
{
    bool GMToolCheckRcc(const char* appPath, CString& failure)
    {
        const std::string logicPath=std::string(appPath)+"\\Data\\GLogic\\";
        const std::string serverPath=std::string(appPath)+"\\Data\\GLogicServer\\";
        const std::string archive=logicPath+"GLogic.rcc";
        GMTOOL_LOGS::LogInfo("[GMTOOL_RCC] stage=start app=%s archive=%s server_archive=%sGLogicServer.rcc zip=%d engine_zip=%d pack=%d",
            appPath,archive.c_str(),serverPath.c_str(),GLOGIC::bGLOGIC_ZIPFILE,GLOGIC::bENGLIB_ZIPFILE,GLOGIC::bGLOGIC_PACKFILE);
        if (!GLOGIC::bGLOGIC_ZIPFILE || GLOGIC::bGLOGIC_PACKFILE)
        {
            failure="RCC dictionary mode is not enabled.";
            return false;
        }
        if (!CUnzipper::LOADFILE_RCC(archive))
        {
            failure.Format("Cannot open RCC archive: %s",archive.c_str());
            return false;
        }
        GLOGIC::SetPath(logicPath.c_str());
        GLOGIC::SetServerPath(serverPath.c_str());
        GLOGIC::SetFullPath(FALSE);
        const char* binaryFiles[]={"item.isf","skill.ssf","Crow.mnsf","mapslist.mst"};
        for (unsigned int i=0;i<sizeof(binaryFiles)/sizeof(binaryFiles[0]);++i)
        {
            CSerialMemory data;
            if (!data.OpenFile(archive.c_str(),binaryFiles[i],EMRCRYPT_BYTE_TYPE_NONE,FALSE))
            {
                failure.Format("Cannot read RCC entry: %s [%s]",binaryFiles[i],archive.c_str());
                return false;
            }
            GMTOOL_LOGS::LogInfo("[GMTOOL_RCC] stage=entry file=%s result=ok",binaryFiles[i]);
        }
        const char* textFiles[]={"comment.ini","default.charclass"};
        for (unsigned int i=0;i<sizeof(textFiles)/sizeof(textFiles[0]);++i)
        {
            CStringMemory data;
            if (!data.Open(archive.c_str(),textFiles[i],TRUE,FALSE))
            {
                failure.Format("Cannot read RCC text entry: %s [%s]",textFiles[i],archive.c_str());
                return false;
            }
        }
        const char* tables[]={"ItemStrTable.txt","SkillStrTable.txt","CrowStrTable.txt"};
        const GLStringTable::EMST_TYPE types[]={GLStringTable::ITEM,GLStringTable::SKILL,GLStringTable::CROW};
        GLStringTable::GetInstance().CLEAR();
        for (unsigned int i=0;i<sizeof(tables)/sizeof(tables[0]);++i)
        {
            // Shared LoadData ignores these return values. Check the files here;
            // individual absent names still keep their existing fallback keys.
            if (!GLStringTable::GetInstance().LOADFILE(tables[i],types[i]))
            {
                failure.Format("Cannot load RCC string table: %s [%s]",tables[i],archive.c_str());
                return false;
            }
            GMTOOL_LOGS::LogInfo("[GMTOOL_RCC] stage=string_table file=%s result=ok",tables[i]);
        }
        GMTOOL_LOGS::LogInfo("[GMTOOL_RCC] stage=preflight result=ok");
        return true;
    }

    void GMToolRccError(const CString& reason)
    {
        GMTOOL_LOGS::LogInfo("[GMTOOL_RCC] stage=startup result=failed reason=%s",reason.GetString());
        CString message;
        message.Format("\xE4\xC1\xE8\xCA\xD2\xC1\xD2\xC3\xB6\xE2\xCB\xC5\xB4\xA2\xE9\xCD\xC1\xD9\xC5\xE0\xA1\xC1\xA8\xD2\xA1\xE4\xBF\xC5\xEC RCC \xE4\xB4\xE9\n\n%s\n\n\xC7\xD2\xA7 GMTool.exe \xE4\xC7\xE9\xA2\xE9\xD2\xA7\xE2\xBF\xC5\xE0\xB4\xCD\xC3\xEC Data \xA2\xCD\xA7\xE0\xA1\xC1\xAA\xD8\xB4\xE0\xB4\xD5\xC2\xC7\xA1\xD1\xB9 \xE1\xC5\xE9\xC7\xE0\xBB\xD4\xB4\xE3\xCB\xC1\xE8\n\xE4\xBF\xC5\xEC\xBA\xD1\xB9\xB7\xD6\xA1: %s\\log_\xBB\xD5_\xE0\xB4\xD7\xCD\xB9_\xC7\xD1\xB9.txt",reason.GetString(),GMTOOL_LOGS::LogsPathGet());
        AfxMessageBox(message,MB_OK|MB_ICONERROR);
    }
}

// CGMToolDlg dialog

CGMToolDlg::CGMToolDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CGMToolDlg::IDD, pParent)
{
	m_pSheetTab = NULL;
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

void CGMToolDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CGMToolDlg, CDialog)
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_WM_CLOSE()
	ON_BN_CLICKED(IDC_MAINPAGE_BUTTON_SETTING, OnBnClickedMainpageButtonSetting)
END_MESSAGE_MAP()


// CGMToolDlg message handlers

BOOL CGMToolDlg::OnInitDialog()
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

	RPARAM::Init ();

	CGMToolPresetItem::GetInstance().SetPath( RPATH::getAppPath() );
	CGMToolPresetItem::GetInstance().PresetLoad();

	CGMToolPresetSkill::GetInstance().SetPath( RPATH::getAppPath() );
	CGMToolPresetSkill::GetInstance().PresetLoad();

	DxResponseMan::GetInstance().OneTimeSceneInit ( RPATH::getAppPath(), this, ROPTION::strFontType, RPARAM::emLangSet, RPARAM::strGDIFont );
    CString rccFailure;
    if (!GMToolCheckRcc(RPATH::getAppPath(),rccFailure))
    {
        GMToolRccError(rccFailure);
        EndDialog(IDCANCEL);
        return FALSE;
    }
    const HRESULT dataResult=GMTOOL::Create(RPATH::getAppPath());
    GMTOOL_LOGS::LogInfo("[GMTOOL_RCC] stage=load result=0x%08lX",static_cast<unsigned long>(dataResult));
    if (FAILED(dataResult))
    {
        rccFailure.Format("Game data load failed: 0x%08lX",static_cast<unsigned long>(dataResult));
        GMToolRccError(rccFailure);
        EndDialog(IDCANCEL);
        return FALSE;
    }
    const HRESULT mapResult=GMTOOL_GLOBAL::gmtoolMapList.LoadMapsListFile("mapslist.mst");
    if (FAILED(mapResult))
    {
        GMToolRccError("Cannot load mapslist.mst from GLogic.rcc.");
        EndDialog(IDCANCEL);
        return FALSE;
    }
    GMTOOL_LOGS::LogInfo("[GMTOOL_RCC] stage=startup result=ready");

	CString strWELCOME;
	strWELCOME.Format( "Welcome [%s]:(%d)%s", 
		COMMENT::USER_TYPE[ NSUSER_TYPE::UserTypeToUserTypeIndex((NSUSER_TYPE::EMUSER_TYPE)GMTOOL_CONFIG::m_wLoginType)].c_str(), 
		GMTOOL_CONFIG::m_dwLoginID, 
		GMTOOL_CONFIG::m_szLoginUser );
	SetWin_Text( this, IDC_EDIT_GM_INFO, strWELCOME.GetString() );

	SetWin_Combo_Init( this, IDC_MAINPAGE_COMBO_SETTING, GMTOOL_GLOBAL::strMainPageSettingsType, MAINPAGE_SETTINGS_TYPE_SIZE );


	CRect SheetRect;
	CWnd *pWnd;
	pWnd = GetDlgItem ( IDC_GMTOOL_MAIN_STATIC );
	pWnd->GetWindowRect ( SheetRect );
	ScreenToClient ( &SheetRect );
	LOGFONT logfont = {0};

	CFont* pFont = GetFont();
	if ( pFont ) pFont->GetLogFont( &logfont );

	m_pSheetTab = new CsheetWithTab ( SheetRect, logfont, this );
	m_pSheetTab->Create( this, WS_CHILD|WS_VISIBLE|WS_TABSTOP, 0 );
	m_pSheetTab->ModifyStyleEx (0, WS_EX_CONTROLPARENT);
	m_pSheetTab->InitPages();


	return TRUE;  // return TRUE  unless you set the focus to a control
}

void CGMToolDlg::PostNcDestroy()
{
	SAFE_DELETE ( m_pSheetTab );

	CGMToolOdbcBase::GetInstance()->DatabaseClose();
	CGMToolOdbcBase::GetInstance()->ReleaseInstance();

	DxResponseMan::GetInstance().FinalCleanup ();
	GMTOOL::CleanUp ();

	CDialog::PostNcDestroy();
}

// If you add a minimize button to your dialog, you will need the code below
//  to draw the icon.  For MFC applications using the document/view model,
//  this is automatically done for you by the framework.

void CGMToolDlg::OnPaint()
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
HCURSOR CGMToolDlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}



void CGMToolDlg::OnBnClickedMainpageButtonSetting()
{
	NSUSER_TYPE::EMUSER_TYPE_INDEX emUserTypeIndex = NSUSER_TYPE::UserTypeToUserTypeIndex( (NSUSER_TYPE::EMUSER_TYPE)GMTOOL_CONFIG::m_wLoginType );
	std::string strUserType = COMMENT::USER_TYPE[emUserTypeIndex].c_str();

	if ( emUserTypeIndex != NSUSER_TYPE::USER_TYPE_INDEX_MASTER )
	{
		CDebugSet::MsgBoxAfx( "Only %s is allowed to open settings page!", strUserType.c_str() );
		return;
	}

	MAINPAGE_SETTINGS_TYPE emType = static_cast<MAINPAGE_SETTINGS_TYPE> ( GetWin_Combo_Sel( this, IDC_MAINPAGE_COMBO_SETTING ));
	switch ( emType )
	{
	case MAINPAGE_SETTINGS_TYPE_TOOL:
		{
			CDlgConfig dlg;
			if ( dlg.DoModal() == IDOK ){
				GMTOOL_CONFIG::SettingsSave();
				GMTOOL_LOGS::LogInfo( "Config Saved" );
			}
		}break;

	case MAINPAGE_SETTINGS_TYPE_ITEMPRESET:
		{
			CDlgPresetItem dlg;
			if ( dlg.DoModal() == IDOK ){
				CGMToolPresetItem::GetInstance().PresetSave();
				GMTOOL_LOGS::LogInfo( "Preset Item Saved" );
			}
		}break;

	case MAINPAGE_SETTINGS_TYPE_SKILLPRESET:
		{
			CDlgPresetSkill dlg;
			if ( dlg.DoModal() == IDOK ){
				CGMToolPresetSkill::GetInstance().PresetSave();
				GMTOOL_LOGS::LogInfo( "Preset Skill Saved" );
			}
		}break;
	};
}

void CGMToolDlg::OnClose()
{
	if( m_pSheetTab ){
		if ( !m_pSheetTab->IsDialogAllFree() ){
			CDebugSet::MsgBox( GetSafeHwnd(), "Close all dialog first!" );
			return;
		}
	}

	if( CDebugSet::MsgBoxYesNo( GetSafeHwnd(), "Exit Tool?") != IDYES ){
		return;
	}
	
	CDialog::OnClose();
}