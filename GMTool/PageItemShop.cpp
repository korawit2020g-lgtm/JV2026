// PageItemShop.cpp : implementation file
//

#include "stdafx.h"
#include "./GMTool.h"
#include "./PageItemShop.h"

#include "./SheetWithTab.h"
#include "./Logic/GMToolGlobal.h"
#include "./Logic/GMToolShopData.h"
#include "../Lib_Helper/EtcFunction.h"
#include "../Lib_Helper/HLibDataConvert.h"
#include "./DlgItem.h"
#include "./DlgShopItemEdit.h"
#include "../Lib_Client/G-Logic/GLItemMan.h"
#include "./Logic/GMToolOdbcBase.h"

namespace
{
    const char* ShopCategoryName(WORD category)
    {
        static const char* labels[]={"\xBE\xD4\xE0\xC8\xC9","\xA2\xCD\xA7\xE3\xAA\xE9","\xAA\xD8\xB4\x2F\xCD\xD2\xC7\xD8\xB8","\xBB\xC3\xD0\xB4\xD1\xBA","\xCA\xD1\xB5\xC7\xEC\xE0\xC5\xD5\xE9\xC2\xA7","\xBE\xD2\xCB\xB9\xD0"};
        return category<6?labels[category]:"?";
    }
}

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// CPageItemShop dialog

IMPLEMENT_DYNAMIC(CPageItemShop, CPropertyPage)

CPageItemShop::CPageItemShop(LOGFONT logfont)
	: CPropertyPage(CPageItemShop::IDD)
	, m_pFont ( NULL )
{
	m_bDlgInit = FALSE;
	m_pFont = new CFont();
	m_pFont->CreateFontIndirect(&logfont);

	m_vecResult.clear();
}

CPageItemShop::~CPageItemShop()
{
	m_vecResult.clear();

	SAFE_DELETE ( m_pFont );
}

void CPageItemShop::DoDataExchange(CDataExchange* pDX)
{
	CPropertyPage::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_LIST_ITEMSHOP, m_List);
}

BEGIN_MESSAGE_MAP(CPageItemShop, CPropertyPage)
	ON_BN_CLICKED(IDC_ITEMSHOP_PAGE_BUTTON_SEARCH, OnBnClickedItemshopPageButtonSearch)
	ON_BN_CLICKED(IDC_ITEMSHOP_PAGE_BUTTON_ADD, OnBnClickedItemshopPageButtonAdd)
	ON_BN_CLICKED(IDC_ITEMSHOP_PAGE_BUTTON_EDIT, OnBnClickedItemshopPageButtonEdit)
	ON_BN_CLICKED(IDC_ITEMSHOP_PAGE_BUTTON_DELETE, OnBnClickedItemshopPageButtonDelete)
	ON_NOTIFY(NM_DBLCLK, IDC_LIST_ITEMSHOP, OnNMDblclkListItemshop)
END_MESSAGE_MAP()

// CPageItemShop message handlers
BOOL CPageItemShop::OnInitDialog()
{
	CPropertyPage::OnInitDialog();
	m_pSheetTab->ChangeDialogFont( this, m_pFont, CDF_TOPLEFT );
	m_bDlgInit = TRUE;

	RECT rectCtrl;
	m_List.SetExtendedStyle ( m_List.GetExtendedStyle() | LVS_EX_FULLROWSELECT );
	m_List.GetClientRect ( &rectCtrl );
	m_List.InsertColumn( 0, "", LVCFMT_LEFT, ( 3* ( rectCtrl.right - rectCtrl.left ) ) / 100 );
	m_List.InsertColumn( 1, "\xC3\xCB\xD1\xCA\xCA\xD4\xB9\xA4\xE9\xD2", LVCFMT_LEFT, ( 12* ( rectCtrl.right - rectCtrl.left ) ) / 100 );
	m_List.InsertColumn( 2, "\xE4\xCD\xE0\xB7\xE7\xC1", LVCFMT_LEFT, ( 32* ( rectCtrl.right - rectCtrl.left ) ) / 100 );
	m_List.InsertColumn( 3, "\xA8\xD3\xB9\xC7\xB9", LVCFMT_LEFT, ( 10* ( rectCtrl.right - rectCtrl.left ) ) / 100 );
	m_List.InsertColumn( 4, "\xC3\xD2\xA4\xD2", LVCFMT_LEFT, ( 10* ( rectCtrl.right - rectCtrl.left ) ) / 100 );
	m_List.InsertColumn( 5, "\xCB\xC1\xC7\xB4", LVCFMT_LEFT, ( 10* ( rectCtrl.right - rectCtrl.left ) ) / 100 );
	m_List.InsertColumn( 6, "\xBB\xC3\xD0\xE0\xC0\xB7\xBE\xE9\xCD\xC2", LVCFMT_LEFT, ( 14* ( rectCtrl.right - rectCtrl.left ) ) / 100 );
	m_List.InsertColumn( 7, "\xA1\xD2\xC3\xA2\xD2\xC2", LVCFMT_LEFT, ( 9* ( rectCtrl.right - rectCtrl.left ) ) / 100 );

	SetWin_Combo_Init( this, IDC_ITEMSHOP_PAGE_COMBO_SEARCH, GMTOOL_GLOBAL::strShopItemSearch2, EMSHOPITEM2_SEARCH_SIZE );
	SetWin_Text( this, IDC_ITEMSHOP_PAGE_EDIT_SEARCH, "" );
	
    SetDlgItemText(IDC_ITEMSHOP_PAGE_BUTTON_ADD,"\xE0\xBE\xD4\xE8\xC1");
    SetDlgItemText(IDC_ITEMSHOP_PAGE_BUTTON_EDIT,"\xE1\xA1\xE9\xE4\xA2");
    SetDlgItemText(IDC_ITEMSHOP_PAGE_BUTTON_DELETE,"\xBB\xD4\xB4\xA2\xD2\xC2");
    SetDlgItemText(IDC_ITEMSHOP_PAGE_BUTTON_SEARCH,"\xA4\xE9\xB9\xCB\xD2");
    if(RefreshShopData()) ShowAllItems();

    return TRUE;  
}

BOOL CPageItemShop::RefreshShopData()
{
    SGMTOOL_SHOP_ITEM_MAP fresh;
    if(CGMToolOdbcBase::GetInstance()->ShopGetData(fresh)!=DB_OK)
    {
        GMTOOL_SHOP_DATA::gmtoolSHOPDATA.clear();m_vecResult.clear();m_List.DeleteAllItems();
        CDebugSet::MsgBox(GetSafeHwnd(),"\xE2\xCB\xC5\xB4\xC3\xE9\xD2\xB9\xA4\xE9\xD2\xA8\xD2\xA1\x20\x53\x51\x4C\x20\xE4\xC1\xE8\xCA\xD3\xE0\xC3\xE7\xA8\x20\xA1\xC3\xD8\xB3\xD2\xB5\xC3\xC7\xA8\xB0\xD2\xB9\x20\x52\x61\x6E\x53\x68\x6F\x70\x20\xE1\xC5\xD0\xB5\xD4\xB4\xB5\xD1\xE9\xA7\x20\x53\x51\x4C\x20\xCA\xD3\xCB\xC3\xD1\xBA\x20\x47\x4D\x54\x6F\x6F\x6C\x20\xC3\xD8\xE8\xB9\xE3\xCB\xC1\xE8");
        return FALSE;
    }
    GMTOOL_SHOP_DATA::gmtoolSHOPDATA.swap(fresh);return TRUE;
}

BOOL CPageItemShop::OnSetActive()
{
    if(m_bDlgInit && RefreshShopData()) ShowAllItems();
    return CPropertyPage::OnSetActive();
}

void CPageItemShop::SelectCatalog(DWORD catalogID)
{
    for(int i=0;i<m_List.GetItemCount();++i) if((DWORD)m_List.GetItemData(i)==catalogID)
    {
        m_List.EnsureVisible(i,TRUE);m_List.SetItemState(i,LVIS_SELECTED,LVIS_SELECTED);
        GotoDlgCtrl(GetDlgItem(m_List.GetDlgCtrlID()));break;
    }
}

void CPageItemShop::ShowAllItems()
{
	m_vecResult.clear();
	
	for( SGMTOOL_SHOP_ITEM_MAP_ITER iteritem = GMTOOL_SHOP_DATA::gmtoolSHOPDATA.begin();
		iteritem != GMTOOL_SHOP_DATA::gmtoolSHOPDATA.end();
		++ iteritem )
	{
		const SGMTOOL_SHOP_ITEM sDATA = (*iteritem).second;
		m_vecResult.push_back( sDATA );
	}

	ShowResults();
}

void CPageItemShop::ShowResults()
{
	m_List.DeleteAllItems();

	m_List.SetRedraw( FALSE );

	for( int i=0; i<(int)m_vecResult.size(); ++i )
	{
		const SGMTOOL_SHOP_ITEM sDATA = m_vecResult[i];

		m_List.InsertItem( i, "" );
		m_List.SetItemText( i, 1, _HLIB::cstring_dword( sDATA.dwProductNum ).GetString() );
		m_List.SetItemText( i, 2, _HLIB::cstringformat( "[%03d/%03d] %s", sDATA.wItemMain, sDATA.wItemSub, sDATA.szItemName ) );
		m_List.SetItemText( i, 3, _HLIB::cstring_dword( sDATA.wItemStock ).GetString() );
		m_List.SetItemText( i, 4, _HLIB::cstring_dword( sDATA.dwPrice ).GetString() );
		m_List.SetItemText(i,5,ShopCategoryName(sDATA.wType));
		m_List.SetItemText(i,6,sDATA.wCurrency==1?"\xBE\xE9\xCD\xC2\xE0\xB5\xD4\xC1\xE0\xA7\xD4\xB9":sDATA.wCurrency==2?"\xBE\xE9\xCD\xC2\xCD\xCD\xB9\xE4\xC5\xB9\xEC":"?");
		m_List.SetItemText(i,7,sDATA.wIsSale?"\xE0\xBB\xD4\xB4\xA2\xD2\xC2":"\xBB\xD4\xB4\xA2\xD2\xC2");
		m_List.SetItemData(i,sDATA.dwCatalogID);
	}

	m_List.SetRedraw( TRUE );
}

void CPageItemShop::OnBnClickedItemshopPageButtonSearch()
{
    if(!RefreshShopData()) return;
	EMSHOPITEM2_SEARCH emSEARCH = static_cast<EMSHOPITEM2_SEARCH>( GetWin_Combo_Sel( this, IDC_ITEMSHOP_PAGE_COMBO_SEARCH ) );
	std::string strSEARCH = GetWin_Text( this, IDC_ITEMSHOP_PAGE_EDIT_SEARCH );

	m_vecResult.clear();

	if ( strSEARCH.size() <= 0 )
	{
		ShowAllItems();
		return;
	}
	else
	{
		for( SGMTOOL_SHOP_ITEM_MAP_ITER iteritem = GMTOOL_SHOP_DATA::gmtoolSHOPDATA.begin();
			iteritem != GMTOOL_SHOP_DATA::gmtoolSHOPDATA.end();
			++ iteritem )
		{
			const SGMTOOL_SHOP_ITEM sDATA = (*iteritem).second;
			
			CString strFIND;
			switch( emSEARCH )
			{
			case EMSHOPITEM2_SEARCH_ITEMNAME:
				{
					strFIND.Format( "%s", sDATA.szItemName );
				}break;
			case EMSHOPITEM2_SEARCH_PRODUCTNUM:
				{
					strFIND.Format( "%d", sDATA.dwProductNum );
				}break;
			case EMSHOPITEM2_SEARCH_CATEGORY:
				{
					strFIND.Format( "%d", sDATA.wType );
				}break;
			case EMSHOPITEM2_SEARCH_MID:
				{
					strFIND.Format( "%d", sDATA.wItemMain );
				}break;
			case EMSHOPITEM2_SEARCH_SID:
				{
					strFIND.Format( "%d", sDATA.wItemSub );
				}break;
			case EMSHOPITEM2_SEARCH_STOCK:
				{
					strFIND.Format( "%d", sDATA.wItemStock );
				}break;
			case EMSHOPITEM2_SEARCH_PRICE:
				{
					strFIND.Format( "%d", sDATA.dwPrice );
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

		ShowResults();
	}
}

void CPageItemShop::OnBnClickedItemshopPageButtonAdd()
{
    CDlgItem picker(this);if(picker.DoModal()!=IDOK) return;
    SITEM* item=GLItemMan::GetInstance().GetItem(picker.m_SELECTED);
    if(!item) return;
    SGMTOOL_SHOP_ITEM draft;
    draft.wItemMain=item->sBasicOp.sNativeID.wMainID;draft.wItemSub=item->sBasicOp.sNativeID.wSubID;
    StringCchCopy(draft.szItemName,SHOP_ITEMNAME_LENGTH,item->GetName());
    CDlgShopItemEdit editor(this,&draft);if(editor.DoModal()!=IDOK) return;
    if(CGMToolOdbcBase::GetInstance()->ShopItemNew(&draft)!=DB_OK)
    {CDebugSet::MsgBox(GetSafeHwnd(),"\xE0\xBE\xD4\xE8\xC1\xCA\xD4\xB9\xA4\xE9\xD2\xE4\xC1\xE8\xCA\xD3\xE0\xC3\xE7\xA8\xCB\xC3\xD7\xCD\xC2\xD1\xA7\xE4\xC1\xE8\xE4\xB4\xE9\xC3\xD1\xBA\xA1\xD2\xC3\xC2\xD7\xB9\xC2\xD1\xB9\x20\xA1\xC3\xD8\xB3\xD2\xA4\xE9\xB9\xCB\xD2\xC3\xD2\xC2\xA1\xD2\xC3\xC5\xE8\xD2\xCA\xD8\xB4\xA1\xE8\xCD\xB9\xE0\xBE\xD4\xE8\xC1\xAB\xE9\xD3");return;}
    if(RefreshShopData()) {ShowAllItems();SelectCatalog(draft.dwCatalogID);}
}

void CPageItemShop::EditItem()
{
    const int selected=m_List.GetNextItem(-1,LVNI_ALL|LVNI_SELECTED);if(selected<0) return;
    const DWORD catalogID=(DWORD)m_List.GetItemData(selected);
    if(!RefreshShopData()) return;
    const SGMTOOL_SHOP_ITEM* current=GMTOOL_SHOP_DATA::FindShopItem(catalogID);
    if(!current) {ShowAllItems();return;}
    SGMTOOL_SHOP_ITEM draft=*current;
    CDlgShopItemEdit editor(this,&draft);if(editor.DoModal()!=IDOK) return;
    if(CGMToolOdbcBase::GetInstance()->ShopItemUpdate(&draft)!=DB_OK)
    {
        CDebugSet::MsgBox(GetSafeHwnd(),"\xBA\xD1\xB9\xB7\xD6\xA1\xE4\xC1\xE8\xCA\xD3\xE0\xC3\xE7\xA8\x20\xCD\xD2\xA8\xC1\xD5\xA1\xD2\xC3\xAB\xD7\xE9\xCD\xCB\xC3\xD7\xCD\xE1\xA1\xE9\xCA\xD4\xB9\xA4\xE9\xD2\xC3\xD0\xCB\xC7\xE8\xD2\xA7\xE0\xBB\xD4\xB4\xCB\xB9\xE9\xD2\xB5\xE8\xD2\xA7\x20\xA1\xC3\xD8\xB3\xD2\xE2\xCB\xC5\xB4\xE3\xCB\xC1\xE8\xE1\xC5\xE9\xC7\xC5\xCD\xA7\xCD\xD5\xA1\xA4\xC3\xD1\xE9\xA7");
        if(RefreshShopData()) {ShowAllItems();SelectCatalog(catalogID);}
        return;
    }
    if(RefreshShopData()) {ShowAllItems();SelectCatalog(catalogID);}
}

void CPageItemShop::OnBnClickedItemshopPageButtonEdit()
{
	EditItem();
}

void CPageItemShop::OnBnClickedItemshopPageButtonDelete()
{
    const int selected=m_List.GetNextItem(-1,LVNI_ALL|LVNI_SELECTED);
    if(selected<0) {CDebugSet::MsgBox(GetSafeHwnd(),"\xA1\xC3\xD8\xB3\xD2\xE0\xC5\xD7\xCD\xA1\xCA\xD4\xB9\xA4\xE9\xD2");return;}
    const DWORD catalogID=(DWORD)m_List.GetItemData(selected);
    if(!RefreshShopData()) return;
    const SGMTOOL_SHOP_ITEM* current=GMTOOL_SHOP_DATA::FindShopItem(catalogID);
    if(!current) {ShowAllItems();return;}
    SGMTOOL_SHOP_ITEM draft=*current;
    if(CDebugSet::MsgBoxYesNo(GetSafeHwnd(),"\xBB\xD4\xB4\xA2\xD2\xC2\xCA\xD4\xB9\xA4\xE9\xD2\x20\x5B\x25\x75\x5D\x20\x25\x73\x20\x3F\r\n\xA2\xCD\xA7\xB7\xD5\xE8\xAB\xD7\xE9\xCD\xE1\xC5\xE9\xC7\xE1\xC5\xD0\xA2\xCD\xA7\xA4\xE9\xD2\xA7\xC3\xD1\xBA\xC2\xD1\xA7\xA4\xA7\xCD\xC2\xD9\xE8\r\n\xE0\xBB\xD4\xB4\xA2\xD2\xC2\xCD\xD5\xA1\xA4\xC3\xD1\xE9\xA7\xE4\xB4\xE9\xA8\xD2\xA1\xBB\xD8\xE8\xC1\xE1\xA1\xE9\xE4\xA2",draft.dwProductNum,draft.szItemName)!=IDYES) return;
    if(CGMToolOdbcBase::GetInstance()->ShopItemDelete(&draft)!=DB_OK)
    {CDebugSet::MsgBox(GetSafeHwnd(),"\xBB\xD4\xB4\xA2\xD2\xC2\xE4\xC1\xE8\xCA\xD3\xE0\xC3\xE7\xA8\x20\xA1\xC3\xD8\xB3\xD2\xE2\xCB\xC5\xB4\xC3\xD2\xC2\xA1\xD2\xC3\xE3\xCB\xC1\xE8\xE1\xC5\xE9\xC7\xC5\xCD\xA7\xCD\xD5\xA1\xA4\xC3\xD1\xE9\xA7");return;}
    if(RefreshShopData()) {ShowAllItems();SelectCatalog(catalogID);}
}

void CPageItemShop::OnNMDblclkListItemshop(NMHDR *pNMHDR, LRESULT *pResult)
{
	LPNMITEMACTIVATE pNMItemActivate = reinterpret_cast<LPNMITEMACTIVATE>(pNMHDR);
	*pResult = 0;

	EditItem();
}
