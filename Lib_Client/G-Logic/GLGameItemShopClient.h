#pragma once
#include "./GLGameItemShopMsg.h"
void LiveShopSendToAgent(NET_MSG_GENERIC*);
class GLGameItemShopClient
{
    SGAME_ITEM_SHOP_DATA_MAP m_incoming;
    DWORD m_request,m_catalogRequest,m_quoteRequest,m_revision;
    ULONGLONG m_requestAt,m_openAt,m_quoteUntil;
    bool m_hasQuote,m_commitUncertain,m_waitingQuote;
    bool m_autoCommitSelf,m_requestedGift;
    DWORD m_directIndex;
    void (*m_sender)(NET_MSG_GENERIC*);
    void Send(NET_MSG_GENERIC*);
    GLMSG::SNET_LIVESHOP_QUOTE_FB m_quote;
    CString m_status,m_lastReceipt;
    DWORD m_successfulGiftRevision;
    CString m_lastGiftRecipient,m_giftNotification;
    std::vector<SLiveShopCartLine> m_cart;
    bool Editable();
    void BeginCartQuote(bool gift,const char*recipient,bool autoCommitSelf);
    DWORD m_recoverRequest,m_recoverTotal,m_recoverCapabilities,m_capabilities,m_recoverRetries;
    ULONGLONG m_recoverAt,m_recoverRetryAt,m_catalogAfterAt;
    bool m_waitingRecover,m_catalogAfterRecover;
    std::vector<SLiveShopReceipt> m_receipts,m_receiptIncoming;
    CString m_recoveryStatus;
    void SendCatalog();
    void FinishRecovery(bool success);
    HRESULT MsgReceipts(NET_MSG_GENERIC*);
public:
    SGAME_ITEM_SHOP_DATA_MAP m_mapItemShop;
    bool m_bRequestOpen,m_bRequestPurchase;
    DWORD m_dwUserPoint,m_dwVotePoint;
    static GLGameItemShopClient& GetInstance() { static GLGameItemShopClient c; return c; }
    explicit GLGameItemShopClient(void (*sender)(NET_MSG_GENERIC*)=LiveShopSendToAgent);
    void CleanUp();
    const SGAME_ITEM_SHOP_DATA* GetItem(DWORD index) const;
    DWORD GetItemShopSize() const { return (DWORD)m_mapItemShop.size(); }
    DWORD Revision() const { return m_revision; }
    void FrameMove(float time,float elapsed);
    void OpenItemShop();
    void RequestReceipts(bool openCatalogAfter=false);
    void ViewReceipt(size_t index);
    bool GiftReady() const {return (m_capabilities&LIVE_SHOP_CAP_GIFT_READY)!=0;}
    bool Recovering() const {return m_waitingRecover || m_recoverRetryAt!=0;}
    const std::vector<SLiveShopReceipt>& Receipts() const {return m_receipts;}
    const CString& RecoveryStatus() const {return m_recoveryStatus;}
    void RequestPurchase(DWORD index); // add to cart
    void RequestBuyNow(DWORD index); // one-click self purchase; preserves cart
    void RequestBuyCart(); // one-click self purchase of the current cart
    bool CancelPendingQuote(); // abandons only uncommitted work; never cancels an uncertain commit
    bool GiftQuotePending() const { return m_waitingQuote && m_requestedGift; }
    bool CancelPendingGiftQuote(); // cannot discard a newer unrelated self purchase
    void RemoveCartLine(size_t line);
    void ClearCart();
    void InvalidateQuote();
    void RequestQuote(bool gift,const char*recipient);
    void ConfirmPurchase();
    bool HasQuote() const { return m_hasQuote; }
    bool IsUncertain() const { return m_commitUncertain; }
    bool IsBusy() const { return m_bRequestPurchase; }
    const GLMSG::SNET_LIVESHOP_QUOTE_FB& Quote() const { return m_quote; }
    const std::vector<SLiveShopCartLine>& Cart() const { return m_cart; }
    const CString& Status() const { return m_status; }
    const CString& LastReceipt() const { return m_lastReceipt; }
    DWORD SuccessfulGiftRevision() const { return m_successfulGiftRevision; }
    const CString& LastGiftRecipient() const { return m_lastGiftRecipient; }
    const CString& GiftNotification() const { return m_giftNotification; }
    HRESULT MsgProcess(NET_MSG_GENERIC*);
};
