#include "StdAfx.h"
#include "./GameItemShopWindow.h"
#include "./GameItemShopFriendPicker.h"
#include "./GameItemShopPage.h"
#include "./GameItemShopPageItemSlot.h"
#include "./GameTextControl.h"
#include "./UITextControl.h"
#include "./BasicLineBoxEx.h"
#include "./MultiModeButton.h"
#include "./BasicTextBox.h"
#include "./BasicTextButton.h"
#include "./InnerInterface.h"
#include "./ItemImage.h"
#include "./ModalWindow.h"
#include "./ModalCallerID.h"
#include "../../Lib_Engine/DxCommon/DxFontMan.h"
#include "./UIEditBox.h"
#include "../../Lib_Client/G-Logic/GLGameItemShopClient.h"
#include "../../Lib_Client/G-Logic/GLGaeaClient.h"
#include "../../Lib_Client/G-Logic/GLItemMan.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CGameItemShopWindow::CGameItemShopWindow()
    :m_nPage(-1),m_bFirstOpen(TRUE),m_catalogRevision(0),m_gift(false),m_showReceipts(false),
     m_waitingGiftQuote(false),m_giftModalOpen(false),m_receiptPage(0),m_friendPicker(NULL),
     m_cartTitle(NULL),m_statusText(NULL),m_confirmText(NULL),m_summaryTitle(NULL),m_cartHint(NULL),
     m_buyButton(NULL),m_confirmButton(NULL),m_giftButton(NULL),m_refreshButton(NULL),m_receiptsButton(NULL),
     m_itemBankButton(NULL),m_searchClearButton(NULL),m_searchEdit(NULL)
{
    for(int i=0;i<GAME_ITEM_SHOP_WINDOW_SIZE;++i){m_pButton[i]=NULL;m_pPage[i]=NULL;}
    for(int i=0;i<10;++i){m_cartButtons[i]=NULL;m_cartSlots[i]=NULL;m_cartImages[i]=NULL;}
    memset(&m_giftOrder,0,sizeof(m_giftOrder));
}
CGameItemShopWindow::~CGameItemShopWindow() {}

void CGameItemShopWindow::CreateSubControl()
{
    // Three native dark tiles give an opaque reading surface without new textures.
    for(int i=0;i<3;++i)
    {
        CUIControl* back=new CUIControl;back->CreateSub(this,"LIVE_SHOP_BACKGROUND");
        back->SetNoMessage(TRUE);RegisterControl(back);
    }
    for(int i=0;i<GAME_ITEM_SHOP_WINDOW_SIZE;++i)
    {
        const char* anchor=i==0?"GAME_ITEM_SHOP_OBJECT_TAP_0":"GAME_ITEM_SHOP_OBJECT_TAP_1";
        m_pButton[i]=CreateTabButton(anchor,i==0?ID2GAMEEXTEXT("LIVE_SHOP_TH_TOPUP"):ID2GAMEEXTEXT("LIVE_SHOP_TH_ONLINE"),GAME_ITEM_SHOP_WINDOW_BUTTON_0+i);
        m_pPage[i]=new CGameItemShopPage;
        m_pPage[i]->CreateSub(this,"GAME_ITEM_SHOP_PAGE",UI_FLAG_XSIZE|UI_FLAG_YSIZE,GAME_ITEM_SHOP_WINDOW_PAGE_0+i);
        m_pPage[i]->CreateSubControl();
        m_pPage[i]->m_wPageType=i==0?GAME_ITEM_SHOP_TYPE_POINT:GAME_ITEM_SHOP_TYPE_VOTE;
        RegisterControl(m_pPage[i]);
    }
    auto placeCtrl = [](CUIControl* c, const UIRECT& rc, bool alignChildren)
    {
        if (!c) return;
        const UIRECT old = c->GetLocalPos();
        if (alignChildren) c->AlignSubControl(old, rc);
        c->SetLocalPos(rc);
    };

    // Far-right Cart & Checkout panel sits at X=621..863, Y=93..591
    CUIControl* summaryBg = new CUIControl;
    summaryBg->CreateSub(this, "LIVE_SHOP_CART_DIVIDER");
    summaryBg->SetLocalPos(UIRECT(626.0f, 260.0f, 232.0f, 88.0f));
    summaryBg->SetDiffuse(D3DCOLOR_ARGB(235, 28, 30, 38));
    summaryBg->SetNoMessage(TRUE);
    RegisterControl(summaryBg);

    CBasicLineBox* summaryFrame=new CBasicLineBox;
    summaryFrame->CreateSub(this,"BASIC_LINE_BOX_QUEST_LIST",UI_FLAG_XSIZE|UI_FLAG_YSIZE);
    summaryFrame->CreateBaseBoxQuestList("LIVE_SHOP_SUMMARY_FRAME");
    placeCtrl(summaryFrame, UIRECT(626.0f, 260.0f, 232.0f, 88.0f), true);
    summaryFrame->SetNoMessage(TRUE);RegisterControl(summaryFrame);

    {
        CUIControl* rule1 = new CUIControl;
        rule1->CreateSub(this, "LIVE_SHOP_CART_DIVIDER");
        rule1->SetLocalPos(UIRECT(628.0f, 254.0f, 228.0f, 1.0f));
        rule1->SetDiffuse(D3DCOLOR_ARGB(160, 150, 134, 92));
        rule1->SetNoMessage(TRUE);
        RegisterControl(rule1);

        CUIControl* rule2 = new CUIControl;
        rule2->CreateSub(this, "LIVE_SHOP_CART_DIVIDER");
        rule2->SetLocalPos(UIRECT(628.0f, 352.0f, 228.0f, 1.0f));
        rule2->SetDiffuse(D3DCOLOR_ARGB(160, 150, 134, 92));
        rule2->SetNoMessage(TRUE);
        RegisterControl(rule2);
    }

    CUIControl* statusBack=new CUIControl;
    statusBack->CreateSub(this,"LIVE_SHOP_CART_DIVIDER");
    statusBack->SetLocalPos(UIRECT(626.0f, 448.0f, 232.0f, 136.0f));
    statusBack->SetDiffuse(D3DCOLOR_ARGB(235, 14, 16, 22));
    statusBack->SetNoMessage(TRUE);RegisterControl(statusBack);

    CD3DFontPar* font=DxFontMan::GetInstance().LoadDxFont(_DEFAULT_FONT,9,_DEFAULT_FONT_SHADOW_FLAG);
    CD3DFontPar* heading=DxFontMan::GetInstance().LoadDxFont(_DEFAULT_FONT,10,_DEFAULT_FONT_SHADOW_FLAG);
    m_cartTitle=new CBasicTextBox;m_cartTitle->CreateSub(this,"LIVE_SHOP_CART_TITLE");m_cartTitle->SetLocalPos(UIRECT(628.0f, 100.0f, 130.0f, 20.0f));m_cartTitle->SetFont(heading);m_cartTitle->SetNoMessage(TRUE);RegisterControl(m_cartTitle);
    m_summaryTitle=new CBasicTextBox;m_summaryTitle->CreateSub(this,"LIVE_SHOP_SUMMARY_TITLE");m_summaryTitle->SetLocalPos(UIRECT(633.0f, 265.0f, 218.0f, 18.0f));m_summaryTitle->SetFont(heading);m_summaryTitle->SetNoMessage(TRUE);RegisterControl(m_summaryTitle);
    m_confirmText=new CBasicTextBox;m_confirmText->CreateSub(this,"LIVE_SHOP_SUMMARY_TEXT");m_confirmText->SetLocalPos(UIRECT(633.0f, 286.0f, 218.0f, 58.0f));m_confirmText->SetFont(font);m_confirmText->SetNoMessage(TRUE);RegisterControl(m_confirmText);
    m_receiptsButton=CreateLiveButton("LIVE_SHOP_RECEIPTS","\xBB\xC3\xD0\xC7\xD1\xB5\xD4\xC3\xD2\xC2\xA1\xD2\xC3",LIVE_SHOP_RECEIPTS);
    placeCtrl(m_receiptsButton, UIRECT(760.0f, 98.0f, 98.0f, 22.0f), true);

    for(int i=0;i<10;++i)
    {
        char anchor[40]={0};sprintf_s(anchor,"LIVE_SHOP_CART_%02d",i);
        m_cartButtons[i]=CreateLiveButton(anchor,"",LIVE_SHOP_CART_0+i);
        if (i == 8) placeCtrl(m_cartButtons[i], UIRECT(628.0f, 270.0f, 110.0f, 18.0f), true);
        else if (i == 9) placeCtrl(m_cartButtons[i], UIRECT(746.0f, 270.0f, 110.0f, 18.0f), true);
        else placeCtrl(m_cartButtons[i], UIRECT(628.0f, 124.0f + float(i) * 18.0f, 228.0f, 18.0f), true);
        m_cartButtons[i]->SetVisibleSingle(FALSE);

        const int row = i / 5;
        const int col = i % 5;
        sprintf_s(anchor,"LIVE_SHOP_CART_SLOT_%02d",i);
        m_cartSlots[i]=new CUIGroup;m_cartSlots[i]->CreateSub(this,anchor,UI_FLAG_DEFAULT,LIVE_SHOP_CART_SLOT_0+i);
        m_cartSlots[i]->SetLocalPos(UIRECT(628.0f + float(col) * 46.0f, 126.0f + float(row) * 46.0f, 42.0f, 42.0f));
        CUIControl* background=new CUIControl;background->CreateSub(m_cartSlots[i],"LIVE_SHOP_CART_DIVIDER");
        background->SetLocalPos(UIRECT(0,0,42.0f,42.0f));
        background->SetDiffuse(D3DCOLOR_ARGB(235, 28, 34, 46));
        m_cartSlots[i]->RegisterControl(background);
        CBasicLineBox* slotBorder=new CBasicLineBox;slotBorder->CreateSub(m_cartSlots[i],"BASIC_LINE_BOX_OPTION",UI_FLAG_XSIZE|UI_FLAG_YSIZE);
        slotBorder->CreateBaseBoxOption("AUTO_POTION_HP_LINE");
        const UIRECT sbOld=slotBorder->GetLocalPos(), sbNew(0,0,42.0f,42.0f);
        slotBorder->AlignSubControl(sbOld,sbNew);slotBorder->SetLocalPos(sbNew);slotBorder->SetNoMessage(TRUE);
        m_cartSlots[i]->RegisterControl(slotBorder);
        m_cartImages[i]=new CItemImage;m_cartImages[i]->CreateSub(m_cartSlots[i],"LIVE_SHOP_CART_ICON");
        m_cartImages[i]->SetLocalPos(UIRECT(3.0f, 3.0f, 35.0f, 35.0f));
        m_cartImages[i]->CreateSubControl();m_cartImages[i]->CreateTextBoxDownRight();m_cartSlots[i]->RegisterControl(m_cartImages[i]);
        RegisterControl(m_cartSlots[i]);
    }
    m_cartHint=new CBasicTextBox;m_cartHint->CreateSub(this,"LIVE_SHOP_CART_HINT");m_cartHint->SetLocalPos(UIRECT(628.0f, 220.0f, 228.0f, 32.0f));m_cartHint->SetFont(font);m_cartHint->SetNoMessage(TRUE);
    m_cartHint->ClearText();
    m_cartHint->AddText("\xA4\xC5\xD4\xA1\xE4\xCD\xE0\xB7\xE7\xC1\xE0\xBE\xD7\xE8\xCD\xB9\xD3\xCD\xCD\xA1\xA8\xD2\xA1\xB5\xD0\xA1\xC3\xE9\xD2",NS_UITEXTCOLOR::SILVER);
    m_cartHint->AddText("\xCA\xE8\xA7\xA2\xCD\xA7\xA2\xC7\xD1\xAD\xE3\xAA\xE9\xBE\xE9\xCD\xC2\xE0\xB5\xD4\xC1\xE0\xA7\xD4\xB9\xE0\xB7\xE8\xD2\xB9\xD1\xE9\xB9",D3DCOLOR_XRGB(230,201,125));
    RegisterControl(m_cartHint);
    m_buyButton=CreateLiveButton("LIVE_SHOP_SELF","\xAB\xD7\xE9\xCD\xB7\xD1\xE9\xA7\xCB\xC1\xB4\xE3\xCB\xE9\xB5\xD1\xC7\xE0\xCD\xA7",LIVE_SHOP_SELF);
    placeCtrl(m_buyButton, UIRECT(626.0f, 358.0f, 232.0f, 22.0f), true);
    m_giftButton=CreateLiveButton("LIVE_SHOP_GIFT","\xCA\xE8\xA7\xA2\xCD\xA7\xA2\xC7\xD1\xAD\xE3\xCB\xE9\xE0\xBE\xD7\xE8\xCD\xB9",LIVE_SHOP_GIFT);
    placeCtrl(m_giftButton, UIRECT(626.0f, 386.0f, 232.0f, 22.0f), true);
    m_confirmButton=CreateLiveButton("LIVE_SHOP_CONFIRM",ID2GAMEEXTEXT("LIVE_SHOP_TH_RETRY_CONFIRM"),LIVE_SHOP_CONFIRM);
    placeCtrl(m_confirmButton, UIRECT(626.0f, 358.0f, 232.0f, 22.0f), true);
    m_confirmButton->SetVisibleSingle(FALSE);
    CBasicTextButton* clearBtn = CreateLiveButton("LIVE_SHOP_CLEAR",ID2GAMEEXTEXT("LIVE_SHOP_TH_CLEAR"),LIVE_SHOP_CLEAR);
    placeCtrl(clearBtn, UIRECT(626.0f, 416.0f, 113.0f, 22.0f), true);
    m_refreshButton=CreateLiveButton("LIVE_SHOP_REFRESH",ID2GAMEEXTEXT("LIVE_SHOP_TH_REFRESH"),LIVE_SHOP_REFRESH);
    placeCtrl(m_refreshButton, UIRECT(745.0f, 416.0f, 113.0f, 22.0f), true);
    m_statusText=new CBasicTextBox;m_statusText->CreateSub(this,"LIVE_SHOP_STATUS");m_statusText->SetLocalPos(UIRECT(632.0f, 454.0f, 220.0f, 126.0f));m_statusText->SetFont(font);m_statusText->SetNoMessage(TRUE);RegisterControl(m_statusText);

    // Search bar & Open Slot B (Item Bank) button on the top bar (X=218..560, Y=21)
    CBasicTextBox* searchLbl = new CBasicTextBox;
    searchLbl->CreateSub(this, "LIVE_SHOP_CART_TITLE");
    searchLbl->SetLocalPos(UIRECT(216.0f, 24.0f, 46.0f, 18.0f));
    searchLbl->SetFont(font);
    searchLbl->SetText("\xA4\xE9\xB9\xCB\xD2\x3A", D3DCOLOR_XRGB(230,201,125));
    searchLbl->SetNoMessage(TRUE);
    RegisterControl(searchLbl);

    CBasicLineBox* searchBox = new CBasicLineBox;
    searchBox->CreateSub(this, "BASIC_LINE_BOX_EDIT", UI_FLAG_XSIZE | UI_FLAG_YSIZE);
    searchBox->CreateBaseBoxEditBox("LIVE_SHOP_RECIPIENT_BACK");
    {
        const UIRECT sbOld = searchBox->GetLocalPos(), sbNew(262.0f, 21.0f, 168.0f, 21.0f);
        searchBox->AlignSubControl(sbOld, sbNew);
        searchBox->SetLocalPos(sbNew);
        searchBox->SetNoMessage(TRUE);
    }
    RegisterControl(searchBox);

    m_searchEdit = new CUIEditBox;
    m_searchEdit->CreateSub(this, "LIVE_SHOP_RECIPIENT", UI_FLAG_XSIZE | UI_FLAG_YSIZE, LIVE_SHOP_SEARCH_EDIT);
    m_searchEdit->CreateCarrat("LIVE_SHOP_CARET", TRUE, UINT_MAX);
    m_searchEdit->SetLocalPos(UIRECT(266.0f, 23.0f, 160.0f, 18.0f));
    m_searchEdit->SetLimitInput(32);
    m_searchEdit->SetFont(font);
    RegisterControl(m_searchEdit);

    m_searchClearButton = new CBasicTextButton;
    m_searchClearButton->CreateSub(this, "BASIC_TEXT_BUTTON18", UI_FLAG_XSIZE, LIVE_SHOP_SEARCH_CLEAR);
    m_searchClearButton->CreateBaseButton("LIVE_SHOP_CART_00", CBasicTextButton::SIZE18, CBasicButton::CLICK_FLIP, "X");
    {
        const UIRECT rcOld = m_searchClearButton->GetLocalPos(), rcNew(433.0f, 22.0f, 22.0f, 18.0f);
        m_searchClearButton->AlignSubControl(rcOld, rcNew);
        m_searchClearButton->SetLocalPos(rcNew);
    }
    RegisterControl(m_searchClearButton);

    m_itemBankButton = new CBasicTextButton;
    m_itemBankButton->CreateSub(this, "BASIC_TEXT_BUTTON22", UI_FLAG_XSIZE, LIVE_SHOP_ITEMBANK);
    m_itemBankButton->CreateBaseButton("LIVE_SHOP_RECEIPTS", CBasicTextButton::SIZE22, CBasicButton::CLICK_FLIP, "\xE0\xBB\xD4\xB4\xAA\xE8\xCD\xA7\x20\x42");
    {
        const UIRECT rcOld = m_itemBankButton->GetLocalPos(), rcNew(462.0f, 21.0f, 98.0f, 22.0f);
        m_itemBankButton->AlignSubControl(rcOld, rcNew);
        m_itemBankButton->SetLocalPos(rcNew);
    }
    RegisterControl(m_itemBankButton);

    // Last registration draws the recipient window above the complete cart.
    m_friendPicker=new CGameItemShopFriendPicker;
    m_friendPicker->CreateSub(this,"BASIC_WINDOW",UI_FLAG_XSIZE|UI_FLAG_YSIZE,LIVE_SHOP_FRIEND_PICKER);
    m_friendPicker->CreateSubControl();RegisterControl(m_friendPicker);
    OpenPage(GAME_ITEM_SHOP_WINDOW_POINT_SHOP);RefreshCartSlots();RefreshShopText();
}

CMultiModeButton* CGameItemShopWindow::CreateTabButton( const char* szButtonBox, const char* szButtonText, UIGUID ControlID )
{
	CMultiModeButton* pButton = new CMultiModeButton;
	pButton->CreateSub ( this, "TAB_BUTTON_WHITE", UI_FLAG_XSIZE, ControlID );
	pButton->CreateImageBaseMulti( "TAB_BUTTON_WHITE_IMAGE", "TAB_BUTTON_WHITE_IMAGE_LEFT", "TAB_BUTTON_WHITE_IMAGE_CENTER", "TAB_BUTTON_WHITE_IMAGE_RIGHT" );
	pButton->CreateImageFlipMulti( "TAB_BUTTON_WHITE_IMAGE", "TAB_BUTTON_WHITE_IMAGE_LEFT_F", "TAB_BUTTON_WHITE_IMAGE_CENTER_F", "TAB_BUTTON_WHITE_IMAGE_RIGHT_F" );
	pButton->CreateTextBox( "TAB_BUTTON_WHITE_IMAGE_TEXTBOX", 9, TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y, _DEFAULT_FONT_FLAG );
	pButton->AlignToControl( szButtonBox );
	pButton->SetOneLineText( szButtonText, NS_UITEXTCOLOR::WHITE );
	pButton->SetTextColor( NS_UITEXTCOLOR::BLACK, NS_UITEXTCOLOR::WHITE, NS_UITEXTCOLOR::WHITE );
	RegisterControl ( pButton );
	return pButton;
}


CBasicTextButton* CGameItemShopWindow::CreateLiveButton(const char* anchor,const char* text,UIGUID id)
{
    // Native button skins resize horizontally only; select the matching height.
    const bool large=id==LIVE_SHOP_SELF || id==LIVE_SHOP_GIFT || id==LIVE_SHOP_CONFIRM ||
        id==LIVE_SHOP_CLEAR || id==LIVE_SHOP_REFRESH || id==LIVE_SHOP_RECEIPTS;
    CBasicTextButton* button=new CBasicTextButton;
    button->CreateSub(this,large?"BASIC_TEXT_BUTTON22":"BASIC_TEXT_BUTTON18",UI_FLAG_XSIZE,id);
    button->CreateBaseButton(anchor,large?CBasicTextButton::SIZE22:CBasicTextButton::SIZE18,CBasicButton::CLICK_FLIP,text);
    RegisterControl(button);return button;
}
// Refresh before child hit testing so a removed/reloaded product cannot leave
// an old icon or a friend/history row active over the cart.
void CGameItemShopWindow::RefreshCartSlots()
{
    GLGameItemShopClient& shop=GLGameItemShopClient::GetInstance();
    const std::vector<SLiveShopCartLine>& cart=shop.Cart();
    const bool iconMode=!m_showReceipts;
    if(m_cartHint) m_cartHint->SetVisibleSingle(iconMode);
    for(int i=0;i<10;++i)
    {
        if(m_cartButtons[i]) m_cartButtons[i]->SetVisibleSingle(!iconMode);
        if(m_cartSlots[i]) m_cartSlots[i]->SetVisibleSingle(iconMode);
        if(!m_cartImages[i]) continue;
        const SGAME_ITEM_SHOP_DATA* data=(size_t)i<cart.size()?shop.GetItem(cart[i].index):NULL;
        SITEM* item=data?GLItemMan::GetInstance().GetItem(data->sItemID):NULL;
        if(item)
        {
            if(m_cartImages[i]->GetItemID()!=data->sItemID ||
                m_cartImages[i]->GetItem()!=item->sBasicOp.sICONID ||
                m_cartImages[i]->GetItemTextureName()!=item->GetInventoryFile())
            {
                // The native image caches the ID even before a device is ready.
                // Clear that shortcut before retrying an absent/changed texture.
                m_cartImages[i]->ReSetItemProcess();
                m_cartImages[i]->SetItem(item->sBasicOp.sICONID,item->GetInventoryFile(),data->sItemID);
            }
            CString quantity; quantity.Format("%lu",cart[i].quantity);
            m_cartImages[i]->SetTextDownRight(quantity,NS_UITEXTCOLOR::WHITE);
        }
        else
        {
            m_cartImages[i]->ResetItem();
            m_cartImages[i]->SetTextDownRight("",NS_UITEXTCOLOR::WHITE);
            // Retain the cart line for removal even if its catalog entry vanished.
            if((size_t)i<cart.size()) m_cartImages[i]->SetTextDownRight("?",NS_UITEXTCOLOR::ORANGE);
        }
    }
}


void CGameItemShopWindow::CancelGiftPurchase()
{
    GLGameItemShopClient& shop=GLGameItemShopClient::GetInstance();
    if(m_waitingGiftQuote)
        shop.CancelPendingGiftQuote();
    else if(m_giftModalOpen && shop.HasQuote() && shop.Quote().gift &&
        !memcmp(&shop.Quote().order,&m_giftOrder,sizeof(GUID)) &&
        m_giftRecipient==shop.Quote().recipient)
        shop.CancelPendingGiftQuote();
    m_waitingGiftQuote=false; m_giftModalOpen=false;
    CInnerInterface& ui=CInnerInterface::GetInstance();
    CModalWindow* modal=ui.GetModalWindow();
    if(modal && ui.IsVisibleGroup(MODAL_WINDOW) && modal->GetCallerID()==MODAL_LIVESHOP_GIFT_CONFIRM)
        ui.HideGroup(MODAL_WINDOW);
}


void CGameItemShopWindow::OpenFriendPicker()
{
    GLGameItemShopClient& shop=GLGameItemShopClient::GetInstance();
    if(!m_friendPicker || !shop.GiftReady() || shop.IsBusy() || shop.IsUncertain())return;
    if(shop.Cart().empty()){shop.RequestQuote(true,"");return;}
    CancelGiftPurchase();shop.InvalidateQuote();m_showReceipts=false;m_gift=false;m_selectedRecipient.Empty();
    m_friendPicker->Open();RefreshCartSlots();RefreshShopText();
}
void CGameItemShopWindow::ConsumeFriendPicker()
{
    if(!m_friendPicker)return;
    CString selected;const CGameItemShopFriendPicker::Event event=m_friendPicker->ConsumeEvent(selected);
    if(event==CGameItemShopFriendPicker::EVENT_SELECTED)
    {
        CancelGiftPurchase();m_gift=true;m_selectedRecipient=selected;BeginGiftPurchase();
    }
    else if(event==CGameItemShopFriendPicker::EVENT_CANCELLED)
    {CancelGiftPurchase();m_gift=false;m_selectedRecipient.Empty();}
}
void CGameItemShopWindow::BeginGiftPurchase()
{
    GLGameItemShopClient& shop=GLGameItemShopClient::GetInstance();
    if(m_showReceipts || (m_friendPicker && m_friendPicker->IsVisible()) || shop.IsBusy() || shop.IsUncertain())return;
    CancelGiftPurchase();shop.CancelPendingQuote();shop.RequestQuote(true,m_selectedRecipient);
    m_waitingGiftQuote=shop.IsBusy() || (shop.HasQuote() && shop.Quote().gift);
}
void CGameItemShopWindow::UpdateGiftConfirmation()
{
    GLGameItemShopClient& shop=GLGameItemShopClient::GetInstance();
    CInnerInterface& ui=CInnerInterface::GetInstance();
    CModalWindow* modal=ui.GetModalWindow();
    if(m_giftModalOpen)
    {
        if(!shop.HasQuote() || !shop.Quote().gift ||
            memcmp(&shop.Quote().order,&m_giftOrder,sizeof(GUID)) ||
            !modal || !ui.IsVisibleGroup(MODAL_WINDOW) || modal->GetCallerID()!=MODAL_LIVESHOP_GIFT_CONFIRM)
            CancelGiftPurchase();
        return;
    }
    if(!m_waitingGiftQuote || shop.IsBusy()) return;
    if(!shop.HasQuote() || !shop.Quote().gift || shop.IsUncertain()) {m_waitingGiftQuote=false;return;}
    // Do not replace an unrelated trade/party/system confirmation.
    if(!modal || ui.IsVisibleGroup(MODAL_WINDOW)) return;
    const GLMSG::SNET_LIVESHOP_QUOTE_FB& quote=shop.Quote();
    m_giftOrder=quote.order; m_giftRecipient=quote.recipient;
    m_waitingGiftQuote=false; m_giftModalOpen=true;
    CString text;
    text.Format("\xC2\xD7\xB9\xC2\xD1\xB9\xCA\xE8\xA7\xA2\xCD\xA7\xA2\xC7\xD1\xAD\xE3\xCB\xE9\xBC\xD9\xE9\xE0\xC5\xE8\xB9\xAA\xD7\xE8\xCD\x0A\x25\x73\x0A\xA8\xD3\xB9\xC7\xB9\x20\x25\x75\x20\xAA\xD4\xE9\xB9\x20\xE3\xAA\xE9\xBE\xE9\xCD\xC2\xE0\xB5\xD4\xC1\xE0\xA7\xD4\xB9\x20\x25\x75\x0A\xA1\xB4\xC2\xD7\xB9\xC2\xD1\xB9\xE0\xBE\xD7\xE8\xCD\xCA\xE8\xA7\x20\xCB\xC3\xD7\xCD\xC2\xA1\xE0\xC5\xD4\xA1",quote.recipient,quote.units,quote.topupCost);
    DoModal(text,MODAL_QUESTION,OKCANCEL,MODAL_LIVESHOP_GIFT_CONFIRM);
}

void CGameItemShopWindow::OnGiftModal(bool confirmed)
{
    if(!m_giftModalOpen) return;
    m_giftModalOpen=false;
    GLGameItemShopClient& shop=GLGameItemShopClient::GetInstance();
    const bool same=shop.HasQuote() && shop.Quote().gift &&
        !memcmp(&shop.Quote().order,&m_giftOrder,sizeof(GUID)) &&
        m_giftRecipient==shop.Quote().recipient;
    if(!same) return;
    if(!confirmed) {shop.CancelPendingQuote();return;}
    if(!IsVisible() || shop.IsBusy() || shop.IsUncertain()) return;
    shop.ConfirmPurchase();
}


void CGameItemShopWindow::RefreshShopText()
{
    GLGameItemShopClient& shop=GLGameItemShopClient::GetInstance();
    const bool editable=!shop.IsBusy()&&!shop.IsUncertain();
    if(m_giftButton){m_giftButton->ClearText();m_giftButton->AddText(shop.GiftReady()?"\xCA\xE8\xA7\xA2\xCD\xA7\xA2\xC7\xD1\xAD\xE3\xCB\xE9\xE0\xBE\xD7\xE8\xCD\xB9":ID2GAMEEXTEXT("LIVE_SHOP_TH_GIFT_PENDING_BUTTON"),shop.GiftReady()&&editable?NS_UITEXTCOLOR::WHITE:NS_UITEXTCOLOR::DARKGRAY);m_giftButton->SetVisibleSingle(!m_showReceipts&&!shop.IsUncertain());}
    if(m_buyButton){m_buyButton->ClearText();m_buyButton->AddText("\xAB\xD7\xE9\xCD\xB7\xD1\xE9\xA7\xCB\xC1\xB4\xE3\xCB\xE9\xB5\xD1\xC7\xE0\xCD\xA7",editable&&!shop.Cart().empty()?D3DCOLOR_XRGB(242,218,151):NS_UITEXTCOLOR::DARKGRAY);m_buyButton->SetVisibleSingle(!m_showReceipts&&!shop.IsUncertain());}
    if(m_confirmButton)m_confirmButton->SetVisibleSingle(!m_showReceipts&&shop.IsUncertain()&&!shop.IsBusy());
    if(m_receiptsButton)m_receiptsButton->SetOneLineText(m_showReceipts?"\xA1\xC5\xD1\xBA\xB5\xD0\xA1\xC3\xE9\xD2":"\xBB\xC3\xD0\xC7\xD1\xB5\xD4\xC3\xD2\xC2\xA1\xD2\xC3");
    CString text;DWORD units=0;ULONGLONG cash=0,online=0;bool complete=true;
    const std::vector<SLiveShopCartLine>& cart=shop.Cart();
    for(size_t i=0;i<cart.size();++i)
    {
        units+=cart[i].quantity;const SGAME_ITEM_SHOP_DATA* data=shop.GetItem(cart[i].index);
        if(!data){complete=false;continue;}
        const ULONGLONG cost=static_cast<ULONGLONG>(data->wPrice)*cart[i].quantity;
        if(data->wType==GAME_ITEM_SHOP_TYPE_POINT)cash+=cost;
        else if(data->wType==GAME_ITEM_SHOP_TYPE_VOTE)online+=cost;
        else complete=false;
    }
    const std::vector<SLiveShopReceipt>& receipts=shop.Receipts();
    const size_t maxPage=receipts.empty()?0:(receipts.size()-1)/8;if(m_receiptPage>maxPage)m_receiptPage=maxPage;
    if(m_showReceipts)text.Format("\xBB\xC3\xD0\xC7\xD1\xB5\xD4\x20\x25\x75\x20\xC3\xD2\xC2\xA1\xD2\xC3",(DWORD)receipts.size());
    else text.Format("\xB5\xD0\xA1\xC3\xE9\xD2\x3A\x20\x25\x6C\x75\x20\x2F\x20\x31\x30\x20\xAA\xD4\xE9\xB9",units);
    if(m_cartTitle)m_cartTitle->SetText(text);
    for(int i=0;i<10;++i)if(m_cartButtons[i]&&m_showReceipts)
    {
        const size_t index=m_receiptPage*8+static_cast<size_t>(i);
        if(i==8)text=ID2GAMEEXTEXT("LIVE_SHOP_TH_PREV");
        else if(i==9)text=ID2GAMEEXTEXT("LIVE_SHOP_TH_NEXT");
        else if(index<receipts.size())text.Format("%s %s | %u \xAA\xD4\xE9\xB9",receipts[index].gift?"\xCA\xE8\xA7\x3A":"\xAB\xD7\xE9\xCD\x3A",receipts[index].recipient,receipts[index].units);
        else text="";
        m_cartButtons[i]->SetOneLineText(text);
    }
    if(m_showReceipts)
    {
        if(m_summaryTitle)m_summaryTitle->SetText("\xC3\xD2\xC2\xC5\xD0\xE0\xCD\xD5\xC2\xB4\xC3\xD2\xC2\xA1\xD2\xC3",D3DCOLOR_XRGB(230,201,125));
        if(m_confirmText)m_confirmText->SetText(shop.Status());
    }
    else
    {
        text="\xCA\xC3\xD8\xBB\xB5\xD0\xA1\xC3\xE9\xD2";if(m_gift&&!m_selectedRecipient.IsEmpty())text.Format("\xBC\xD9\xE9\xC3\xD1\xBA\x3A\x20\x25\x73",m_selectedRecipient.GetString());
        if(m_summaryTitle)m_summaryTitle->SetText(text,D3DCOLOR_XRGB(230,201,125));
        if(m_confirmText)
        {
            m_confirmText->ClearText();text.Format("\xA8\xD3\xB9\xC7\xB9\xCA\xD4\xB9\xA4\xE9\xD2\x3A\x20\x25\x6C\x75\x20\xAA\xD4\xE9\xB9",units);m_confirmText->AddText(text,NS_UITEXTCOLOR::WHITE);
            if(complete)
            {
                int row=m_confirmText->AddText(ID2GAMEEXTEXT("LIVE_SHOP_TH_TOPUP"),D3DCOLOR_XRGB(230,201,125));
                m_confirmText->AddString(row," : ",NS_UITEXTCOLOR::WHITE);m_confirmText->AddString(row,NS_UITEXTCONTROL::MAKE_MONEY_FORMAT(static_cast<LONGLONG>(cash),3,","),NS_UITEXTCOLOR::WHITE);
                row=m_confirmText->AddText(ID2GAMEEXTEXT("LIVE_SHOP_TH_ONLINE"),D3DCOLOR_XRGB(108,202,218));
                m_confirmText->AddString(row," : ",NS_UITEXTCOLOR::WHITE);m_confirmText->AddString(row,NS_UITEXTCONTROL::MAKE_MONEY_FORMAT(static_cast<LONGLONG>(online),3,","),NS_UITEXTCOLOR::WHITE);
            }
            else m_confirmText->AddText(ID2GAMEEXTEXT("LIVE_SHOP_TH_UNAVAILABLE_PRODUCT"),NS_UITEXTCOLOR::DARKGRAY);
        }
    }
    if(m_statusText)
    {
        text=m_showReceipts?shop.RecoveryStatus():shop.Status();
        if(!m_showReceipts&&!shop.IsBusy()&&!shop.IsUncertain()&&!shop.LastReceipt().IsEmpty()&&text==shop.LastReceipt())
            text="\xC3\xD2\xC2\xA1\xD2\xC3\xC5\xE8\xD2\xCA\xD8\xB4\xCA\xD3\xE0\xC3\xE7\xA8\x0A\xB4\xD9\xC3\xD2\xC2\xC5\xD0\xE0\xCD\xD5\xC2\xB4\xE4\xB4\xE9\xB7\xD5\xE8\xBB\xC3\xD0\xC7\xD1\xB5\xD4\xC3\xD2\xC2\xA1\xD2\xC3";
        m_statusText->SetText(text);
    }
}
void CGameItemShopWindow::Update(int x,int y,BYTE LB,BYTE MB,BYTE RB,int scroll,float elapsed,BOOL first)
{
    GLGameItemShopClient& shop=GLGameItemShopClient::GetInstance();
    shop.FrameMove(0,elapsed);
    if(m_catalogRevision!=shop.Revision()){m_catalogRevision=shop.Revision();ReloadShop();}
    RefreshCartSlots();RefreshShopText();
    if(m_friendPicker&&m_friendPicker->IsVisible())
    {
        // Refresh the parent hover state, but never update underlying buy/cart
        // controls while the recipient window owns this input frame.
        CUIControl::Update(x,y,LB,MB,RB,scroll,elapsed,first);
        m_friendPicker->Update(x,y,LB,MB,RB,scroll,elapsed,first);
        ConsumeFriendPicker();UpdateGiftConfirmation();RefreshCartSlots();RefreshShopText();return;
    }
    CUIWindowEx::Update(x,y,LB,MB,RB,scroll,elapsed,first);
    if (m_searchEdit)
    {
        CString cur = m_searchEdit->GetEditString();
        if (cur != m_lastSearch)
        {
            m_lastSearch = cur;
            for (int i = 0; i < GAME_ITEM_SHOP_WINDOW_SIZE; ++i)
                if (m_pPage[i]) m_pPage[i]->SetSearchFilter(m_lastSearch.GetString());
        }
    }
    ConsumeFriendPicker();UpdateGiftConfirmation();RefreshCartSlots();RefreshShopText();
}
void CGameItemShopWindow::TranslateUIMessage(UIGUID id,DWORD message)
{
    if(m_friendPicker&&m_friendPicker->IsVisible())return;
    CUIWindowEx::TranslateUIMessage(id,message);
    if (id == LIVE_SHOP_SEARCH_EDIT)
    {
        if (CHECK_MOUSEIN_LBUPLIKE(message) && m_searchEdit)
            m_searchEdit->BeginEdit();
        return;
    }
    GLGameItemShopClient& shop=GLGameItemShopClient::GetInstance();
    if(id>=LIVE_SHOP_CART_SLOT_0&&id<LIVE_SHOP_CART_SLOT_0+10)
    {
        if(m_showReceipts)return;const size_t line=id-LIVE_SHOP_CART_SLOT_0;
        const std::vector<SLiveShopCartLine>& cart=shop.Cart();if(line>=cart.size())return;
        const SGAME_ITEM_SHOP_DATA* data=shop.GetItem(cart[line].index);SITEM* item=data?GLItemMan::GetInstance().GetItem(data->sItemID):NULL;
        if(CHECK_MOUSE_IN(message)&&item){SITEMCUSTOM custom;custom.sNativeID=data->sItemID;if(item->ISPILE())custom.wTurnNum=item->GETAPPLYNUM();CInnerInterface::GetInstance().SHOW_ITEM_INFO(custom,FALSE,FALSE,FALSE,NULL,NULL,NATIVEID_NULL());}
        if(CHECK_MOUSEIN_LBUPLIKE(message)){shop.RemoveCartLine(line);RefreshCartSlots();}
        return;
    }
    if(id>=LIVE_SHOP_CART_0&&id<LIVE_SHOP_CART_0+10)
    {
        if(!m_showReceipts||!CHECK_MOUSEIN_LBUPLIKE(message))return;const size_t row=id-LIVE_SHOP_CART_0;
        if(row==8){if(m_receiptPage)--m_receiptPage;}
        else if(row==9){if((m_receiptPage+1)*8<shop.Receipts().size())++m_receiptPage;}
        else shop.ViewReceipt(m_receiptPage*8+row);return;
    }
    if(CHECK_MOUSEIN_LBUPLIKE(message))switch(id)
    {
    case LIVE_SHOP_RECEIPTS:if(shop.IsBusy()||shop.IsUncertain())return;CancelGiftPurchase();m_showReceipts=!m_showReceipts;m_gift=false;m_selectedRecipient.Empty();m_receiptPage=0;if(m_showReceipts)shop.RequestReceipts();return;
    case LIVE_SHOP_SELF:if(!m_showReceipts&&!shop.IsUncertain()&&!shop.IsBusy()){CancelGiftPurchase();m_gift=false;m_selectedRecipient.Empty();shop.RequestBuyCart();}return;
    case LIVE_SHOP_GIFT:if(!m_showReceipts)OpenFriendPicker();return;
    case LIVE_SHOP_CONFIRM:if(!m_showReceipts&&shop.IsUncertain())shop.ConfirmPurchase();return;
    case LIVE_SHOP_CLEAR:if(!m_showReceipts){CancelGiftPurchase();m_gift=false;m_selectedRecipient.Empty();shop.ClearCart();}return;
    case LIVE_SHOP_REFRESH:if(m_showReceipts)shop.RequestReceipts();else shop.OpenItemShop();return;
    case LIVE_SHOP_SEARCH_CLEAR:
        if (m_searchEdit) { m_searchEdit->ClearEdit(); m_searchEdit->EndEdit(); }
        m_lastSearch.Empty();
        for (int i = 0; i < GAME_ITEM_SHOP_WINDOW_SIZE; ++i)
            if (m_pPage[i]) m_pPage[i]->SetSearchFilter("");
        return;
    case LIVE_SHOP_ITEMBANK:
        {
            GLCharacter* pChar = GLGaeaClient::GetInstance().GetCharacter();
            if (pChar) pChar->ReqItemBankInfo();
            CInnerInterface::GetInstance().SetItemBankWindowOpen();
        }
        return;
    case LIVE_SHOP_QUOTE:case LIVE_SHOP_RECIPIENT:return;
    case GAME_ITEM_SHOP_WINDOW_BUTTON_0:case GAME_ITEM_SHOP_WINDOW_BUTTON_1:OpenPage(id-GAME_ITEM_SHOP_WINDOW_BUTTON_0);return;
    }
    if((id==ET_CONTROL_TITLE||id==ET_CONTROL_TITLE_F)&&(message&UIMSG_LB_DUP)&&CHECK_MOUSE_IN(message))
        CInnerInterface::GetInstance().SetDefaultPosInterface(GetWndID());
}
void CGameItemShopWindow::SetVisibleSingle(BOOL visible)
{
    CUIWindowEx::SetVisibleSingle(visible);
    if(!visible){if(m_searchEdit)m_searchEdit->EndEdit();if(m_friendPicker)m_friendPicker->Close();CancelGiftPurchase();}
    if(visible)GLGameItemShopClient::GetInstance().OpenItemShop();
    if(visible&&m_bFirstOpen){for(int i=0;i<GAME_ITEM_SHOP_WINDOW_SIZE;++i)if(m_pPage[i])m_pPage[i]->DefaultPreview();m_bFirstOpen=FALSE;}
}
void CGameItemShopWindow::ReloadShop()
{
	for ( int i=0; i<GAME_ITEM_SHOP_WINDOW_SIZE; ++i )
	{
		if ( m_pPage[i] )
			m_pPage[i]->ReloadShop();
	}
}

void CGameItemShopWindow::OpenPage( int nPage )
{
	if ( nPage == m_nPage )					
		return;

	if ( nPage >= GAME_ITEM_SHOP_WINDOW_SIZE )
		return;

	for ( int i=0; i<GAME_ITEM_SHOP_WINDOW_SIZE; ++i )
	{
		if ( m_pButton[i] )
			m_pButton[i]->DoImageFlip( FALSE );

		if ( m_pPage[i] )
			m_pPage[i]->SetVisibleSingle( FALSE );
	}

	m_nPage = nPage;

	if ( m_pButton[m_nPage] )
		m_pButton[m_nPage]->DoImageFlip( TRUE );


	if ( m_pPage[m_nPage] )
		m_pPage[m_nPage]->SetVisibleSingle( TRUE );


}
