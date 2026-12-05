// DlgShopItemEdit.cpp : implementation file
//

#include "stdafx.h"
#include "./GMTool.h"
#include "./DlgShopItemEdit.h"

#include "./Logic/GMToolData.h"
#include "../Lib_Helper/EtcFunction.h"
#include "../Lib_Client/G-Logic/GLItemMan.h"
#include "./DlgItem.h"
#include "./Logic/GMToolGlobal.h"

namespace
{
    // Validate before narrowing. atoi/WORD conversions silently accepted
    // negatives, overflow and text suffixes in the old editor.
    bool ShopReadUnsigned(const std::string& text,DWORD maximum,DWORD& value)
    {
        size_t begin=0,end=text.size();
        while(begin<end && (text[begin]==' ' || text[begin]=='\t')) ++begin;
        while(end>begin && (text[end-1]==' ' || text[end-1]=='\t')) --end;
        if(begin==end) return false;
        DWORD parsed=0;
        for(size_t i=begin;i<end;++i)
        {
            const unsigned char ch=(unsigned char)text[i];
            if(ch<'0' || ch>'9') return false;
            const DWORD digit=ch-'0';
            if(parsed>maximum/10 || (parsed==maximum/10 && digit>maximum%10)) return false;
            parsed=parsed*10+digit;
        }
        value=parsed;return true;
    }
    void ShopReplaceChoice(CDialog* dialog,CComboBox& box,int id)
    {
        CWnd* old=dialog->GetDlgItem(id);
        if(!old) return;
        CRect rect;old->GetWindowRect(&rect);dialog->ScreenToClient(&rect);
        old->DestroyWindow();
        CRect size(0,0,120,100);dialog->MapDialogRect(&size);
        CRect drop=rect;drop.right=drop.left+size.Width();drop.bottom=drop.top+size.Height();
        box.Create(WS_CHILD|WS_VISIBLE|WS_TABSTOP|WS_VSCROLL|CBS_DROPDOWNLIST,drop,dialog,id);
        box.SetFont(dialog->GetFont());box.SetDroppedWidth(size.Width()+40);
    }
    void ShopSelectChoice(CComboBox& box,DWORD value)
    {
        box.SetCurSel(-1);
        for(int i=0;i<box.GetCount();++i) if(box.GetItemData(i)==value) {box.SetCurSel(i);return;}
    }
    bool ShopChoice(CComboBox& box,DWORD minimum,DWORD maximum,DWORD& value)
    {
        const int selected=box.GetCurSel();if(selected==CB_ERR) return false;
        const DWORD_PTR data=box.GetItemData(selected);
        if(data<minimum || data>maximum) return false;
        value=(DWORD)data;return true;
    }
    void ShopTranslateLabels(CDialog* dialog)
    {
        const char* english[]={"ProductNum","ItemName","Category","Stock","Money","Currency","Is Sale"};
        const char* local[]={"\xC3\xCB\xD1\xCA\xCA\xD4\xB9\xA4\xE9\xD2","\xAA\xD7\xE8\xCD\xCA\xD4\xB9\xA4\xE9\xD2","\xCB\xC1\xC7\xB4","\xA8\xD3\xB9\xC7\xB9","\xC3\xD2\xA4\xD2","\xBE\xE9\xCD\xC2","\xA1\xD2\xC3\xA2\xD2\xC2"};
        for(CWnd* child=dialog->GetWindow(GW_CHILD);child;child=child->GetNextWindow())
        {
            if(child->GetDlgCtrlID()!=IDC_STATIC) continue;
            CString label;child->GetWindowText(label);
            for(int i=0;i<7;++i) if(label==english[i]) {child->SetWindowText(local[i]);break;}
        }
    }
}

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// CDlgShopItemEdit dialog

IMPLEMENT_DYNAMIC(CDlgShopItemEdit, CDialog)

CDlgShopItemEdit::CDlgShopItemEdit(CWnd* pParent /*=NULL*/, SGMTOOL_SHOP_ITEM* pDATA /*= NULL*/)
	: CDialog(CDlgShopItemEdit::IDD, pParent)
	, m_pData( NULL )
{
	m_pData = pDATA;
}

CDlgShopItemEdit::~CDlgShopItemEdit()
{
}

void CDlgShopItemEdit::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
}


BEGIN_MESSAGE_MAP(CDlgShopItemEdit, CDialog)
	ON_BN_CLICKED(IDC_SHOPITEM_BUTTON_EDIT_ITEM, OnBnClickedShopitemButtonEditItem)
	ON_BN_CLICKED(IDC_SHOPITEM_BUTTON_USE_DEFAULT, OnBnClickedShopitemButtonUseDefault)
	ON_BN_CLICKED(IDOK, OnBnClickedOk)
	ON_BN_CLICKED(IDCANCEL, OnBnClickedCancel)
	ON_EN_CHANGE(IDC_SHOPITEM_EDIT_ITEM_MID, OnEnChangeShopitemEditItemMid)
	ON_EN_CHANGE(IDC_SHOPITEM_EDIT_ITEM_SID, OnEnChangeShopitemEditItemSid)
END_MESSAGE_MAP()


// CDlgShopItemEdit message handlers
BOOL CDlgShopItemEdit::OnInitDialog()
{
	CDialog::OnInitDialog();

    CreateChoices();
	DataShow();

	return TRUE;
}

void CDlgShopItemEdit::CreateChoices()
{
    ShopReplaceChoice(this,m_categoryChoice,IDC_SHOPITEM_EDIT_ITEM_CATEGORY);
    ShopReplaceChoice(this,m_currencyChoice,IDC_SHOPITEM_EDIT_ITEM_CURRENCY);
    ShopReplaceChoice(this,m_saleChoice,IDC_SHOPITEM_EDIT_ITEM_ISSALE);
    const char* categories[]={"\x30\x3A\x20\xBE\xD4\xE0\xC8\xC9","\x31\x3A\x20\xA2\xCD\xA7\xE3\xAA\xE9","\x32\x3A\x20\xAA\xD8\xB4\xE1\xC5\xD0\xCD\xD2\xC7\xD8\xB8","\x33\x3A\x20\xE0\xA4\xC3\xD7\xE8\xCD\xA7\xBB\xC3\xD0\xB4\xD1\xBA","\x34\x3A\x20\xCA\xD1\xB5\xC7\xEC\xE0\xC5\xD5\xE9\xC2\xA7","\x35\x3A\x20\xBE\xD2\xCB\xB9\xD0"};
    for(int i=0;i<6;++i) {int n=m_categoryChoice.AddString(categories[i]);m_categoryChoice.SetItemData(n,i);}
    int n=m_currencyChoice.AddString("\x31\x3A\x20\xBE\xE9\xCD\xC2\xE0\xB5\xD4\xC1\xE0\xA7\xD4\xB9");m_currencyChoice.SetItemData(n,1);
    n=m_currencyChoice.AddString("\x32\x3A\x20\xBE\xE9\xCD\xC2\xCD\xCD\xB9\xE4\xC5\xB9\xEC");m_currencyChoice.SetItemData(n,2);
    n=m_saleChoice.AddString("\xBB\xD4\xB4\xA2\xD2\xC2");m_saleChoice.SetItemData(n,0);
    n=m_saleChoice.AddString("\xE0\xBB\xD4\xB4\xA2\xD2\xC2");m_saleChoice.SetItemData(n,1);
    ShopTranslateLabels(this);
    SetWindowText(m_pData && m_pData->dwCatalogID?"\xC3\xE9\xD2\xB9\xA4\xE9\xD2\x3A\x20\xE1\xA1\xE9\xE4\xA2\xCA\xD4\xB9\xA4\xE9\xD2":"\xC3\xE9\xD2\xB9\xA4\xE9\xD2\x3A\x20\xE0\xBE\xD4\xE8\xC1\xCA\xD4\xB9\xA4\xE9\xD2");
    SetDlgItemText(IDOK,"\xBA\xD1\xB9\xB7\xD6\xA1");SetDlgItemText(IDCANCEL,"\xC2\xA1\xE0\xC5\xD4\xA1");
    SetDlgItemText(IDC_SHOPITEM_BUTTON_EDIT_ITEM,"\xE0\xC5\xD7\xCD\xA1");
    SetDlgItemText(IDC_SHOPITEM_BUTTON_USE_DEFAULT,"\xAA\xD7\xE8\xCD\xE0\xB4\xD4\xC1");
    CRect help(180,45,282,145);MapDialogRect(&help);
    m_shopHelp.Create("\xE0\xC5\xD7\xCD\xA1\xCB\xC1\xC7\xB4\x20\xBE\xE9\xCD\xC2\x20\xE1\xC5\xD0\xA1\xD2\xC3\xA2\xD2\xC2\r\n\r\n\xCA\xD4\xB9\xA4\xE9\xD2\xE0\xB4\xD4\xC1\xE0\xBB\xC5\xD5\xE8\xC2\xB9\xAA\xB9\xD4\xB4\xE4\xCD\xE0\xB7\xE7\xC1\xE4\xC1\xE8\xE4\xB4\xE9\r\n\xCB\xD2\xA1\xB5\xE9\xCD\xA7\xA1\xD2\xC3\xE0\xBB\xC5\xD5\xE8\xC2\xB9\x20\xE3\xCB\xE9\xE0\xBE\xD4\xE8\xC1\xC3\xD2\xC2\xA1\xD2\xC3\xE3\xCB\xC1\xE8\r\n\r\n\xBB\xD4\xB4\xA2\xD2\xC2\xC2\xD1\xA7\xE0\xA1\xE7\xBA\xA2\xCD\xA7\xA4\xE9\xD2\xA7\xC3\xD1\xBA\xE1\xC5\xD0\xBB\xC3\xD0\xC7\xD1\xB5\xD4\xE0\xB4\xD4\xC1",WS_CHILD|WS_VISIBLE|SS_LEFT,help,this);
    m_shopHelp.SetFont(GetFont());
    CEdit* name=(CEdit*)GetDlgItem(IDC_SHOPITEM_EDIT_ITEM_NAME);if(name) name->LimitText(64);
    const BOOL newItem=!m_pData || !m_pData->dwCatalogID;
    GetDlgItem(IDC_SHOPITEM_EDIT_ITEM_MID)->EnableWindow(newItem);
    GetDlgItem(IDC_SHOPITEM_EDIT_ITEM_SID)->EnableWindow(newItem);
    GetDlgItem(IDC_SHOPITEM_BUTTON_EDIT_ITEM)->EnableWindow(newItem);
}

void CDlgShopItemEdit::DataShow()
{
    if(!m_pData) return;
    if(m_pData->dwCatalogID) SetWin_Num_uint(this,IDC_SHOPITEM_EDIT_PRODUCTNUM,m_pData->dwProductNum);
    else SetWin_Text(this,IDC_SHOPITEM_EDIT_PRODUCTNUM,"\xCD\xD1\xB5\xE2\xB9\xC1\xD1\xB5\xD4");
    SetWin_Num_uint(this,IDC_SHOPITEM_EDIT_ITEM_MID,m_pData->wItemMain);
    SetWin_Num_uint(this,IDC_SHOPITEM_EDIT_ITEM_SID,m_pData->wItemSub);
    SetWin_Text(this,IDC_SHOPITEM_EDIT_ITEM_NAME,m_pData->szItemName);
    SetWin_Num_uint(this,IDC_SHOPITEM_EDIT_ITEM_STOCK,m_pData->wItemStock);
    SetWin_Num_uint(this,IDC_SHOPITEM_EDIT_ITEM_MONEY,m_pData->dwPrice);
    ShopSelectChoice(m_categoryChoice,m_pData->wType);
    ShopSelectChoice(m_currencyChoice,m_pData->wCurrency);
    ShopSelectChoice(m_saleChoice,m_pData->wIsSale);
}

BOOL CDlgShopItemEdit::DataSave()
{
    if(!m_pData) return FALSE;
    DWORD mid=0,sid=0,stock=0,price=0,category=0,currency=0,sale=0;
    if(!ShopReadUnsigned(GetWin_Text(this,IDC_SHOPITEM_EDIT_ITEM_MID).GetString(),65534,mid) ||
       !ShopReadUnsigned(GetWin_Text(this,IDC_SHOPITEM_EDIT_ITEM_SID).GetString(),65534,sid))
    {CDebugSet::MsgBox(GetSafeHwnd(),"\xC3\xCB\xD1\xCA\xE4\xCD\xE0\xB7\xE7\xC1\xB5\xE9\xCD\xA7\xE0\xBB\xE7\xB9\xA8\xD3\xB9\xC7\xB9\xE0\xB5\xE7\xC1\x20\x30\x20\xB6\xD6\xA7\x20\x36\x35\x35\x33\x34");return FALSE;}
    if(m_pData->dwCatalogID && (mid!=m_pData->wItemMain || sid!=m_pData->wItemSub))
    {CDebugSet::MsgBox(GetSafeHwnd(),"\xCA\xD4\xB9\xA4\xE9\xD2\xE0\xB4\xD4\xC1\xE0\xBB\xC5\xD5\xE8\xC2\xB9\xAA\xB9\xD4\xB4\xE4\xC1\xE8\xE4\xB4\xE9\x20\xE3\xCB\xE9\xE0\xBE\xD4\xE8\xC1\xC3\xD2\xC2\xA1\xD2\xC3\xE3\xCB\xC1\xE8");return FALSE;}
    if(!GLItemMan::GetInstance().GetItem((WORD)mid,(WORD)sid))
    {CDebugSet::MsgBox(GetSafeHwnd(),"\xE4\xC1\xE8\xBE\xBA\xE4\xCD\xE0\xB7\xE7\xC1\xB9\xD5\xE9\xE3\xB9\xA2\xE9\xCD\xC1\xD9\xC5\xE0\xA1\xC1");return FALSE;}
    if(!ShopReadUnsigned(GetWin_Text(this,IDC_SHOPITEM_EDIT_ITEM_STOCK).GetString(),0x7fffffff,stock) ||
       !ShopReadUnsigned(GetWin_Text(this,IDC_SHOPITEM_EDIT_ITEM_MONEY).GetString(),0x7fffffff,price))
    {CDebugSet::MsgBox(GetSafeHwnd(),"\xA8\xD3\xB9\xC7\xB9\xE1\xC5\xD0\xC3\xD2\xA4\xD2\xB5\xE9\xCD\xA7\xE0\xBB\xE7\xB9\xA8\xD3\xB9\xC7\xB9\xE0\xB5\xE7\xC1\x20\x30\x20\xB6\xD6\xA7\x20\x32\x31\x34\x37\x34\x38\x33\x36\x34\x37");return FALSE;}
    if(!ShopChoice(m_categoryChoice,0,5,category) || !ShopChoice(m_currencyChoice,1,2,currency) ||
       !ShopChoice(m_saleChoice,0,1,sale))
    {CDebugSet::MsgBox(GetSafeHwnd(),"\xA1\xC3\xD8\xB3\xD2\xE0\xC5\xD7\xCD\xA1\xCB\xC1\xC7\xB4\x20\xBB\xC3\xD0\xE0\xC0\xB7\xBE\xE9\xCD\xC2\x20\xE1\xC5\xD0\xCA\xB6\xD2\xB9\xD0\xA2\xD2\xC2");return FALSE;}
    const std::string name=GetWin_Text(this,IDC_SHOPITEM_EDIT_ITEM_NAME).GetString();
    if(name.empty() || name.size()>64 || name.find_first_not_of(" \t\r\n")==std::string::npos)
    {CDebugSet::MsgBox(GetSafeHwnd(),"\xAA\xD7\xE8\xCD\xCA\xD4\xB9\xA4\xE9\xD2\xB5\xE9\xCD\xA7\xE4\xC1\xE8\xC7\xE8\xD2\xA7\xE1\xC5\xD0\xC2\xD2\xC7\xE4\xC1\xE8\xE0\xA1\xD4\xB9\x20\x36\x34\x20\xE4\xBA\xB5\xEC");return FALSE;}
    SGMTOOL_SHOP_ITEM next=*m_pData;
    StringCchCopy(next.szItemName,SHOP_ITEMNAME_LENGTH,name.c_str());
    next.wItemMain=(WORD)mid;next.wItemSub=(WORD)sid;next.wItemStock=stock;next.dwPrice=price;
    next.wType=(WORD)category;next.wCurrency=(WORD)currency;next.wIsSale=(WORD)sale;
    *m_pData=next;
    return TRUE;
}

void CDlgShopItemEdit::OnBnClickedShopitemButtonEditItem()
{
    if(m_pData && m_pData->dwCatalogID) return;
	CDlgItem dlg( this );
	if ( dlg.DoModal() != IDOK ){
		return;
	}

	SNATIVEID sidITEM = dlg.m_SELECTED;
	SITEM* pITEM = GLItemMan::GetInstance().GetItem ( sidITEM );
	if ( !pITEM ) {
		CDebugSet::MsgBox( GetSafeHwnd(), "Invalid Item! ( %d %d )", 
			sidITEM.wMainID,
			sidITEM.wSubID );
		return;
	}

	SetWin_Num_int( this, IDC_SHOPITEM_EDIT_ITEM_MID, sidITEM.wMainID );
	SetWin_Num_int( this, IDC_SHOPITEM_EDIT_ITEM_SID, sidITEM.wSubID );
}

void CDlgShopItemEdit::OnBnClickedShopitemButtonUseDefault()
{
    DWORD mid=0,sid=0;
    if(!ShopReadUnsigned(GetWin_Text(this,IDC_SHOPITEM_EDIT_ITEM_MID).GetString(),65534,mid) ||
       !ShopReadUnsigned(GetWin_Text(this,IDC_SHOPITEM_EDIT_ITEM_SID).GetString(),65534,sid)) return;
    SITEM* item=GLItemMan::GetInstance().GetItem((WORD)mid,(WORD)sid);
    if(item) SetWin_Text(this,IDC_SHOPITEM_EDIT_ITEM_NAME,item->GetName());
}

void CDlgShopItemEdit::OnBnClickedOk()
{
	if ( DataSave() ){
		CDialog::OnOK();
	}
}

void CDlgShopItemEdit::OnBnClickedCancel()
{
	CDialog::OnCancel();
}

void CDlgShopItemEdit::OnEnChangeShopitemEditItemMid()
{
    DWORD mid=0,sid=0;
    if(!ShopReadUnsigned(GetWin_Text(this,IDC_SHOPITEM_EDIT_ITEM_MID).GetString(),65534,mid) ||
       !ShopReadUnsigned(GetWin_Text(this,IDC_SHOPITEM_EDIT_ITEM_SID).GetString(),65534,sid))
    {SetWin_Text(this,IDC_SHOPITEM_EDIT_ITEMNAME,"");return;}
	GMTOOL_GLOBAL::DataCheckItem( this, 
		IDC_SHOPITEM_EDIT_ITEM_MID,
		IDC_SHOPITEM_EDIT_ITEM_SID,
		IDC_SHOPITEM_EDIT_ITEMNAME );
}

void CDlgShopItemEdit::OnEnChangeShopitemEditItemSid()
{
    DWORD mid=0,sid=0;
    if(!ShopReadUnsigned(GetWin_Text(this,IDC_SHOPITEM_EDIT_ITEM_MID).GetString(),65534,mid) ||
       !ShopReadUnsigned(GetWin_Text(this,IDC_SHOPITEM_EDIT_ITEM_SID).GetString(),65534,sid))
    {SetWin_Text(this,IDC_SHOPITEM_EDIT_ITEMNAME,"");return;}
	GMTOOL_GLOBAL::DataCheckItem( this, 
		IDC_SHOPITEM_EDIT_ITEM_MID,
		IDC_SHOPITEM_EDIT_ITEM_SID,
		IDC_SHOPITEM_EDIT_ITEMNAME );
}
