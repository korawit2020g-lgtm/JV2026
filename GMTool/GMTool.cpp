
// GMTool.cpp : Defines the class behaviors for the application.
//

#include "stdafx.h"
#include "./GMTool.h"
#include "./GMToolDlg.h"

#include "../Lib_Engine/Utils/MinBugTrap.h"
#include "../Lib_Engine/G-Logic/GLogic.h"
#include "../Lib_Network/s_CSystemInfo.h"

#include "./Logic/GMToolConfig.h"
#include "./Logic/GMToolLogs.h"
#include "./Logic/GMToolOdbcBase.h"
#include "./Logic/GMToolShopData.h"
#include "../Lib_Engine/Common/StringUtils.h"

#include "./DlgConfig.h"
#include "./DlgLogin.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif


// CGMToolApp

BEGIN_MESSAGE_MAP(CGMToolApp, CWinApp)
	ON_COMMAND(ID_HELP, OnHelp)
END_MESSAGE_MAP()


// CGMToolApp construction

CGMToolApp::CGMToolApp()
{
	// TODO: add construction code here,
	// Place all significant initialization in InitInstance
	BUG_TRAP::BugTrapInstall( std::string(_T("GMTool")));
}


// The one and only CGMToolApp object

CGMToolApp theApp;


// CGMToolApp initialization

BOOL CGMToolApp::InitInstance()
{
	// InitCommonControlsEx() is required on Windows XP if an application
	// manifest specifies use of ComCtl32.dll version 6 or later to enable
	// visual styles.  Otherwise, any window creation will fail.
	INITCOMMONCONTROLSEX InitCtrls;
	InitCtrls.dwSize = sizeof(InitCtrls);
	// Set this to include all the common control classes you want to use
	// in your application.
	InitCtrls.dwICC = ICC_WIN95_CLASSES;
	InitCommonControlsEx(&InitCtrls);

	CWinApp::InitInstance();

	// Game dictionaries use RCC by default, including a plain double-click.
	// Keep /use_rcc as a compatible optional argument; never fall back to loose files.
	GLOGIC::bGLOGIC_PACKFILE = FALSE;
	GLOGIC::bGLOGIC_ZIPFILE = TRUE;
	GLOGIC::bENGLIB_ZIPFILE = TRUE;

	CString StrCmdLine = m_lpCmdLine;

	STRUTIL::ClearSeparator ();
	STRUTIL::RegisterSeparator ( "/" );
	STRUTIL::RegisterSeparator ( " " );

	CStringArray strCmdArray;
	STRUTIL::StringSeparate ( StrCmdLine, strCmdArray );

	for ( int i=0; i<strCmdArray.GetCount(); i++ ){
		CString strTemp = strCmdArray.GetAt(i);

		if ( strTemp == "use_rcc" || strTemp == "USE_RCC" ){
			GLOGIC::bGLOGIC_PACKFILE = FALSE;
			GLOGIC::bGLOGIC_ZIPFILE = TRUE;
			GLOGIC::bENGLIB_ZIPFILE = TRUE;
		}
	}

	AfxEnableControlContainer();

	
	// Standard initialization
	// If you are not using these features and wish to reduce the size
	// of your final executable, you should remove from the following
	// the specific initialization routines you do not need
	// Change the registry key under which our settings are stored
	// TODO: You should modify this string to be something appropriate
	// such as the name of your company or organization
	SetRegistryKey(_T("EJCode"));

	SERVER_UTIL::CSystemInfo SysInfo;
	GMTOOL_CONFIG::ConfigPathSet( SysInfo.GetAppPath() );
	GMTOOL_LOGS::LogsPathSet( SysInfo.GetAppPath() );

	//load settings file and create new file if loading fails
	if ( !GMTOOL_CONFIG::SettingsLoad() ){
		CDlgConfig dlg;
		if ( dlg.DoModal() == IDOK ){
			GMTOOL_CONFIG::SettingsSave();
		}else{
			return FALSE;
		}
	}

	//open database
	if ( !CGMToolOdbcBase::GetInstance()->DatabaseOpen() ){
		return FALSE;
	}

	//open login
	CDlgLogin dlgLogin;
	if ( dlgLogin.DoModal() == IDOK ){
	}else{
		CGMToolOdbcBase::GetInstance()->DatabaseClose();
		return FALSE;
	}


	//cache itemshop data
	if (CGMToolOdbcBase::GetInstance()->ShopGetData(GMTOOL_SHOP_DATA::gmtoolSHOPDATA)!=DB_OK)
    {
        CDebugSet::MsgBoxAfx("\xE2\xCB\xC5\xB4\xC3\xE9\xD2\xB9\xA4\xE9\xD2\xE4\xC1\xE8\xCA\xD3\xE0\xC3\xE7\xA8\x20\xA1\xC3\xD8\xB3\xD2\xB5\xD4\xB4\xB5\xD1\xE9\xA7\x20\x53\x51\x4C\x20\xAA\xD8\xB4\x20\x47\x4D\x53\x68\x6F\x70\x20\xE3\xCB\xE9\xB5\xC3\xA7\xC3\xD8\xE8\xB9\x20\xB5\xC3\xC7\xA8\xB0\xD2\xB9\xA2\xE9\xCD\xC1\xD9\xC5\x20\x53\x68\x6F\x70\x20\xE1\xC5\xE9\xC7\xA1\xB4\xA4\xE9\xB9\xCB\xD2\xE0\xBE\xD7\xE8\xCD\xE2\xCB\xC5\xB4\xE3\xCB\xC1\xE8");
    }

	CGMToolDlg dlg;
	m_pMainWnd = &dlg;
	INT_PTR nResponse = dlg.DoModal();
	if (nResponse == IDOK)
	{
		// TODO: Place code here to handle when the dialog is
		//  dismissed with OK
	}
	else if (nResponse == IDCANCEL)
	{
		// TODO: Place code here to handle when the dialog is
		//  dismissed with Cancel
	}

	// Since the dialog has been closed, return FALSE so that we exit the
	//  application, rather than start the application's message pump.
	return FALSE;
}

