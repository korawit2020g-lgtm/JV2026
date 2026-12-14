#pragma once
#include "./UIWindowEx.h"
#include "../../Lib_Client/G-Logic/GLGameItemShopDef.h"
class CBasicTextButton;
class CBasicTextBox;
class CMultiModeButton;
class CGameItemShopPage;
class CGameItemShopFriendPicker;
class CItemImage;
class CUIEditBox;

class CGameItemShopWindow : public CUIWindowEx
{
public:
    enum
    {
        GAME_ITEM_SHOP_WINDOW_BUTTON_0=ET_CONTROL_NEXT,
        GAME_ITEM_SHOP_WINDOW_BUTTON_1,
        GAME_ITEM_SHOP_WINDOW_PAGE_0,
        GAME_ITEM_SHOP_WINDOW_PAGE_1,
        LIVE_SHOP_SELF,LIVE_SHOP_GIFT,LIVE_SHOP_QUOTE,LIVE_SHOP_CONFIRM,LIVE_SHOP_CLEAR,LIVE_SHOP_REFRESH,LIVE_SHOP_RECIPIENT,LIVE_SHOP_RECEIPTS,
        LIVE_SHOP_SEARCH_EDIT,LIVE_SHOP_SEARCH_CLEAR,LIVE_SHOP_ITEMBANK,
        LIVE_SHOP_CART_0=ET_CONTROL_NEXT+40,
        LIVE_SHOP_CART_SLOT_0=ET_CONTROL_NEXT+60,
        LIVE_SHOP_FRIEND_PICKER=ET_CONTROL_NEXT+80
    };
    enum {GAME_ITEM_SHOP_WINDOW_POINT_SHOP=0,GAME_ITEM_SHOP_WINDOW_VOTE_SHOP=1,GAME_ITEM_SHOP_WINDOW_SIZE=2};
    CGameItemShopWindow();
    virtual ~CGameItemShopWindow();
    void CreateSubControl();
    CMultiModeButton* CreateTabButton(const char*,const char*,UIGUID);
    CBasicTextButton* CreateLiveButton(const char*,const char*,UIGUID);
    void RefreshCartSlots();
    void RefreshShopText();
    void OpenFriendPicker();
    void ConsumeFriendPicker();
    void BeginGiftPurchase();
    void CancelGiftPurchase();
    void UpdateGiftConfirmation();
    void OnGiftModal(bool confirmed);
    virtual void Update(int,int,BYTE,BYTE,BYTE,int,float,BOOL);
    virtual void TranslateUIMessage(UIGUID,DWORD);
    virtual void SetVisibleSingle(BOOL);
    void ReloadShop();
    void OpenPage(int);

    CMultiModeButton* m_pButton[GAME_ITEM_SHOP_WINDOW_SIZE];
    CGameItemShopPage* m_pPage[GAME_ITEM_SHOP_WINDOW_SIZE];
    int m_nPage;
    BOOL m_bFirstOpen;
    DWORD m_catalogRevision;
    bool m_gift,m_showReceipts,m_waitingGiftQuote,m_giftModalOpen;
    GUID m_giftOrder;
    CString m_giftRecipient,m_selectedRecipient;
    size_t m_receiptPage;
    CGameItemShopFriendPicker* m_friendPicker;
    CBasicTextBox *m_cartTitle,*m_statusText,*m_confirmText,*m_summaryTitle,*m_cartHint;
    CBasicTextButton* m_cartButtons[10];
    CUIGroup* m_cartSlots[10];
    CItemImage* m_cartImages[10];
    CBasicTextButton *m_buyButton,*m_confirmButton,*m_giftButton,*m_refreshButton,*m_receiptsButton,*m_itemBankButton,*m_searchClearButton;
    CUIEditBox* m_searchEdit;
    CString m_lastSearch;
};
