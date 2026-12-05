// DlgShopItemList.cpp : implementation file
//

#include "stdafx.h"
#include "./GMTool.h"
#include "./DlgShopItemList.h"

#include "../Lib_Helper/EtcFunction.h"
#include "../Lib_Client/G-Logic/GLItemMan.h"
#include "./Logic/GMToolGlobal.h"
#include "./Logic/GMToolOdbcBase.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// CDlgShopItemList dialog

IMPLEMENT_DYNAMIC(CDlgShopItemList, CDialog)

CDlgShopItemList::CDlgShopItemList(CWnd* pParent /*=NULL*/)
	: CDialog(CDlgShopItemList::IDD, pParent)
	, m_dwSELECTED(0)
{
	m_vecData.clear();
	m_vecResult.clear();
}

CDlgShopItemList::~CDlgShopItemList()
{
}

void CDlgShopItemList::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_LIST_SELECT, m_listSELECT );
}


BEGIN_MESSAGE_MAP(CDlgShopItemList, CDialog)
	ON_BN_CLICKED(IDC_BUTTON_SEARCH, OnBnClickedButtonSearch)
	ON_BN_CLICKED(IDOK, OnBnClickedOk)
	ON_BN_CLICKED(IDCANCEL, OnBnClickedCancel)
	ON_LBN_SELCHANGE(IDC_LIST_SELECT, OnLbnSelchangeListSelect)
END_MESSAGE_MAP()


// CDlgShopItemList message handlers
BOOL CDlgShopItemList::OnInitDialog()
{
	CDialog::OnInitDialog();

    if(!ReadData()) {EndDialog(IDCANCEL);return FALSE;}
	SelectionReset();

	SetWin_Combo_Init( this, IDC_COMBO_SEARCH, GMTOOL_GLOBAL::strShopItemSearch, EMSHOPITEM_SEARCH_SIZE );
	SetWin_Text( this, IDC_EDIT_SEARCH, "" );

	SearchData();

	return TRUE;
}

BOOL CDlgShopItemList::ReadData()
{
    m_vecData.clear();m_productData.clear();
    if(CGMToolOdbcBase::GetInstance()->ShopGetProductData(m_productData)!=DB_OK)
    {CDebugSet::MsgBox(GetSafeHwnd(),"\xE2\xCB\xC5\xB4\xC3\xD2\xC2\xA1\xD2\xC3\xCA\xE8\xA7\xA2\xCD\xA7\xE0\xA2\xE9\xD2\xA4\xC5\xD1\xA7\xA8\xD2\xA1\x20\x53\x51\x4C\x20\xE4\xC1\xE8\xCA\xD3\xE0\xC3\xE7\xA8");return FALSE;}
    for(SGMTOOL_SHOP_ITEM_MAP_ITER it=m_productData.begin();it!=m_productData.end();++it)
        m_vecData.push_back(it->second);
    return TRUE;
}

void CDlgShopItemList::ShowData()
{
	m_listSELECT.ResetContent();

	for( int i=0; i<(int)m_vecResult.size(); ++i )
	{
		const SGMTOOL_SHOP_ITEM sDATA = m_vecResult[i];

		CString strNAME;
		strNAME.Format ( "[Prod.:%07d][Cat.:%03d][%03d/%03d] %s", sDATA.dwProductNum, sDATA.wType, sDATA.wItemMain, sDATA.wItemSub, sDATA.szItemName );

		int nIndex = m_listSELECT.AddString ( strNAME );
		m_listSELECT.SetItemData ( nIndex, sDATA.dwProductNum );
	}
}

void CDlgShopItemList::SelectionReset()
{
	m_dwSELECTED = 0;
	SetWin_Text( this, IDC_EDIT_SEL_NAME, "" );
}

void CDlgShopItemList::SearchData()
{
	EMSHOPITEM_SEARCH emSearch =  static_cast<EMSHOPITEM_SEARCH> ( GetWin_Combo_Sel( this, IDC_COMBO_SEARCH ) );
	std::string strSEARCH = GetWin_Text( this, IDC_EDIT_SEARCH );

	m_vecResult.clear();

	if ( strSEARCH.size() <= 0 )
	{
		m_vecResult = m_vecData;
	}
	else
	{
		for( int i=0; i<(int)m_vecData.size(); ++i )
		{
			const SGMTOOL_SHOP_ITEM sDATA = m_vecData[i];

			CString strFIND;
			switch( emSearch )
			{
			case EMSHOPITEM_SEARCH_ITEMNAME:
				{
					strFIND.Format( "%s", sDATA.szItemName );
				}break;
			case EMSHOPITEM_SEARCH_PRODUCTNUM:
				{
					strFIND.Format( "%d", sDATA.dwProductNum );
				}break;
			case EMSHOPITEM_SEARCH_CATEGORY:
				{
					strFIND.Format( "%d", sDATA.wType );
				}break;
			case EMSHOPITEM_SEARCH_MID:
				{
					strFIND.Format( "%d", sDATA.wItemMain );
				}break;
			case EMSHOPITEM_SEARCH_SID:
				{
					strFIND.Format( "%d", sDATA.wItemSub );
				}break;
			};

			if ( strFIND.GetLength() <= 0 )	continue;

			std::string strSEARCH1 = strSEARCH.c_str();
			std::string strSEARCH2 = strFIND.GetString();
			for(size_t j=0;j<strSEARCH1.size();++j) if(strSEARCH1[j]>='A' && strSEARCH1[j]<='Z') strSEARCH1[j]+='a'-'A';
			for(size_t j=0;j<strSEARCH2.size();++j) if(strSEARCH2[j]>='A' && strSEARCH2[j]<='Z') strSEARCH2[j]+='a'-'A';

			const std::string::size_type found = strSEARCH2.find(strSEARCH1.c_str());
			if (found!=std::string::npos)
			{
				m_vecResult.push_back( sDATA );
			}
		}
	}

	ShowData();
}

void CDlgShopItemList::OnBnClickedButtonSearch()
{
    if(!ReadData()) {m_listSELECT.ResetContent();SelectionReset();return;}
    SelectionReset();
	SearchData();
}

void CDlgShopItemList::OnBnClickedOk()
{
    if(m_dwSELECTED==0 || m_productData.find(m_dwSELECTED)==m_productData.end())
    {CDebugSet::MsgBox(GetSafeHwnd(),"\xA1\xC3\xD8\xB3\xD2\xE0\xC5\xD7\xCD\xA1\xCA\xD4\xB9\xA4\xE9\xD2\xE0\xA2\xE9\xD2\xA4\xC5\xD1\xA7\xA1\xE8\xCD\xB9");return;}
	CDialog::OnOK();
}

void CDlgShopItemList::OnBnClickedCancel()
{
	// TODO: Add your control notification handler code here
	CDialog::OnCancel();
}

void CDlgShopItemList::OnLbnSelchangeListSelect()
{
	int nSel = m_listSELECT.GetCurSel();
	if ( nSel < 0 ){
		return;
	}

	DWORD dwData = (DWORD) m_listSELECT.GetItemData ( nSel );

	SGMTOOL_SHOP_ITEM_MAP_ITER iterpos = m_productData.find(dwData);
	if ( iterpos != m_productData.end() ){
		const SGMTOOL_SHOP_ITEM sDATA = (*iterpos).second;

		m_dwSELECTED = sDATA.dwProductNum;

		CString strNAME;
		strNAME.Format ( "[Prod.:%07d][Cat.:%03d][%03d/%03d] %s", sDATA.dwProductNum, sDATA.wType, sDATA.wItemMain, sDATA.wItemSub, sDATA.szItemName );
		SetWin_Text( this, IDC_EDIT_SEL_NAME, strNAME.GetString() );
	}else{
		SelectionReset();
	}
}
