// DlgCharCopy.cpp : implementation file
//

#include "stdafx.h"
#include "./Logic/GMToolGiftInventory.h"
#include "./GMTool.h"
#include "./DlgCharCopy.h"

#include "../Lib_Client/G-Logic/GLCharData.h"
#include "./Logic/GMToolOdbcBase.h"
#include "../Lib_Helper/EtcFunction.h"
#include "./Logic/GMToolGlobal.h"
#include "./Logic/GMToolCharData.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// DlgCharCopy dialog

IMPLEMENT_DYNAMIC(CDlgCharCopy, CDialog)

CDlgCharCopy::CDlgCharCopy(CWnd* pParent /*=NULL*/, 
	DWORD dwCHARID /*= SNATIVEID::ID_NULL*/, 
	DWORD dwUSERID /*= SNATIVEID::ID_NULL */,
	std::string strNAME /*= ""*/)
	: CDialog(CDlgCharCopy::IDD, pParent)
	, m_dwCHARID(SNATIVEID::ID_NULL)
	, m_dwUSERID(SNATIVEID::ID_NULL)
	, m_strNAME("")
	, m_pData(NULL)
{
	m_dwCHARID = dwCHARID;
	m_dwUSERID = dwUSERID;
	m_strNAME = strNAME.c_str();
}

CDlgCharCopy::~CDlgCharCopy()
{
	SAFE_DELETE( m_pData );
}

void CDlgCharCopy::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
}


BEGIN_MESSAGE_MAP(CDlgCharCopy, CDialog)
	ON_BN_CLICKED(IDC_COPY_BUTTON_CHECKUSER, OnBnClickedCopyButtonCheckuser)
	ON_BN_CLICKED(IDC_COPY_BUTTON_CHECKNAME, OnBnClickedCopyButtonCheckname)
	ON_BN_CLICKED(IDC_COPY_BUTTON_COPY, OnBnClickedCopyButtonCopy)
END_MESSAGE_MAP()


// DlgCharCopy message handlers
BOOL CDlgCharCopy::OnInitDialog()
{
	CDialog::OnInitDialog();

	m_pData = new SGMToolCharData;
	
	int nRETURN = CGMToolOdbcBase::GetInstance()->CharDataGet( m_dwUSERID, m_dwCHARID, m_pData );
	if ( nRETURN != DB_OK ){
		SAFE_DELETE( m_pData );
		CDebugSet::MsgBox( GetSafeHwnd(), "Failure to Read Character Data! Info( UserID:%d CharID:%d ChaName:%s )", m_dwUSERID, m_dwCHARID, m_strNAME.c_str() );
		return TRUE;
	}

	SetWin_Num_int( this, IDC_COPY_CHARUSER, m_pData->pCharData2->GetUserID() );
	SetWin_Num_int( this, IDC_COPY_CHARID, m_pData->pCharData2->m_dwCharID );
	SetWin_Text( this, IDC_COPY_CHARNAME, m_pData->pCharData2->m_szName );
	SetWin_Text( this, IDC_COPY_NEWNAME, m_pData->pCharData2->m_szName );

	return TRUE;
}

BOOL CDlgCharCopy::CheckUser()
{
	int nUSER = GetWin_Num_int( this, IDC_COPY_NEWUSER );
	if ( nUSER <= 0 ){
		CDebugSet::MsgBox( GetSafeHwnd(), "Invalid User:%d", nUSER );
		GotoDlgCtrl(GetDlgItem(IDC_COPY_NEWUSER)); 
		return FALSE;
	}

	SGMTOOL_DATA_USER sUser;
	int nReturn = CGMToolOdbcBase::GetInstance()->UserDataGet( nUSER, &sUser );
	if ( nReturn != DB_OK ){
		CDebugSet::MsgBox( GetSafeHwnd(), "Invalid User:%d", nUSER );
		GotoDlgCtrl(GetDlgItem(IDC_COPY_NEWUSER)); 
		return FALSE;
	}

	return TRUE;
}

BOOL CDlgCharCopy::CheckName()
{
	std::string strName = GetWin_Text( this, IDC_COPY_NEWNAME );

	if ( strName.size() < MIN_CHAR_ID || strName.size() > MAX_CHAR_ID ){
		CDebugSet::MsgBox( GetSafeHwnd(), "CharName can only have %d to %d characters", MIN_CHAR_ID, MAX_CHAR_ID );
		GotoDlgCtrl(GetDlgItem(IDC_COPY_NEWNAME)); 
		return FALSE;
	}

	if ( GMTOOL_GLOBAL::IsBadString( strName.c_str() ) ){
		CDebugSet::MsgBox( GetSafeHwnd(), "CharName contains invalid characters!" );
		GotoDlgCtrl(GetDlgItem(IDC_COPY_NEWNAME)); 
		return FALSE;
	}

	BOOL bExist = FALSE;
	int nChaNum = 0;
	int nReturn = CGMToolOdbcBase::GetInstance()->CharNameCheck( strName.c_str(), bExist, nChaNum );
	if ( nReturn == DB_ERROR ){
		CDebugSet::MsgBox( GetSafeHwnd(), "Unable to check database for existing name! Report this bug!" );
		return FALSE;
	}

	if( bExist )
	{
		CDebugSet::MsgBox( GetSafeHwnd(), "Name:%s already user by CharID:%d", strName.c_str(), nChaNum );
		GotoDlgCtrl(GetDlgItem(IDC_COPY_NEWNAME)); 
		return FALSE;
	}

	return TRUE;
}

void CDlgCharCopy::OnBnClickedCopyButtonCheckuser()
{
	if ( CheckUser() ){
		CDebugSet::MsgBox( GetSafeHwnd(), "User Valid" );
	}
}

void CDlgCharCopy::OnBnClickedCopyButtonCheckname()
{
	if ( CheckName() ){
		CDebugSet::MsgBox( GetSafeHwnd(), "Name valid" );
	}
}

void CDlgCharCopy::OnBnClickedCopyButtonCopy()
{
	if ( !m_pData )	return;
	if ( !CheckUser() ) return;
	if ( !CheckName() ) return;

	int nUSER = GetWin_Num_int( this, IDC_COPY_NEWUSER );
	std::string strName = GetWin_Text( this, IDC_COPY_NEWNAME );

	StringCchCopy( m_pData->pCharData2->m_szName, CHAR_SZNAME, strName.c_str() );
	StringCchCopy( m_pData->pCharData2->m_szNick, CHAR_SZNAME, "" );
	m_pData->pCharData2->m_dwGuild = CLUB_NULL;

	SMAPNODE* pNode = GMTOOL_GLOBAL::gmtoolMapList.FindMapNode( m_pData->pCharData2->m_sStartMapID );
	if ( !pNode )
	{
		m_pData->pCharData2->m_sStartMapID = GLCONST_CHAR::nidSTARTMAP[m_pData->pCharData2->m_wSchool];
		m_pData->pCharData2->m_dwStartGate = GLCONST_CHAR::dwSTARTGATE[m_pData->pCharData2->m_wSchool];
		m_pData->pCharData2->m_vStartPos   = D3DXVECTOR3(0.0f,0.0f,0.0f);
	}

	int nReturn = CGMToolOdbcBase::GetInstance()->CharDataCopy( nUSER, m_pData );
	if ( nReturn == GMTOOL_INVENTORY_STALE || nReturn == GMTOOL_CHAR_ONLINE || nReturn == GMTOOL_SESSION_STUCK )
	{
		::MessageBoxW( GetSafeHwnd(),
			L"\u0e1a\u0e31\u0e19\u0e17\u0e36\u0e01\u0e44\u0e21\u0e48\u0e44\u0e14\u0e49: \u0e15\u0e31\u0e27\u0e25\u0e30\u0e04\u0e23\u0e22\u0e31\u0e07\u0e2d\u0e2d\u0e19\u0e44\u0e25\u0e19\u0e4c \u0e21\u0e35\u0e40\u0e0b\u0e2a\u0e0a\u0e31\u0e19\u0e04\u0e49\u0e32\u0e07 \u0e2b\u0e23\u0e37\u0e2d\u0e02\u0e49\u0e2d\u0e21\u0e39\u0e25\u0e01\u0e23\u0e30\u0e40\u0e1b\u0e4b\u0e32\u0e40\u0e1b\u0e25\u0e35\u0e48\u0e22\u0e19\u0e41\u0e25\u0e49\u0e27 \u0e01\u0e23\u0e38\u0e13\u0e32\u0e01\u0e14 Set Offline \u0e41\u0e25\u0e49\u0e27\u0e25\u0e2d\u0e07\u0e43\u0e2b\u0e21\u0e48\u0e2d\u0e35\u0e01\u0e04\u0e23\u0e31\u0e49\u0e07",
			L"GMTool", MB_OK | MB_ICONWARNING );
		return;
	}
	if ( nReturn != DB_OK ){
		CDebugSet::MsgBox( GetSafeHwnd(), "Copy Failed!" );
		return;
	}

	CDebugSet::MsgBox( GetSafeHwnd(), "Copy Done" );
}
