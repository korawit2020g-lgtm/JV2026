#include "stdafx.h"
#include "./GLGameItemShopClient.h"
#include "./GLGaeaClient.h"
#include "../../Lib_ClientUI/Interface/GameTextControl.h"

namespace
{
    const char* ShopError(DWORD r)
    {
        switch(r) {
        case LIVE_SHOP_INVALID:return ID2GAMEEXTEXT("LIVE_SHOP_TH_ITEM_INVALID");
        case LIVE_SHOP_OFFLINE:return ID2GAMEEXTEXT("LIVE_SHOP_TH_ITEM_OFFLINE");
        case LIVE_SHOP_GIFT_CASH_ONLY:return ID2GAMEEXTEXT("LIVE_SHOP_TH_GIFT_CASH_ONLY");
        case LIVE_SHOP_STOCK:return ID2GAMEEXTEXT("LIVE_SHOP_TH_STOCK");
        case LIVE_SHOP_FUNDS:return ID2GAMEEXTEXT("LIVE_SHOP_TH_FUNDS");
        case LIVE_SHOP_CHANGED:return ID2GAMEEXTEXT("LIVE_SHOP_TH_CHANGED");
        case LIVE_SHOP_EXPIRED:return ID2GAMEEXTEXT("LIVE_SHOP_TH_EXPIRED");
        case LIVE_SHOP_BUSY:return ID2GAMEEXTEXT("LIVE_SHOP_TH_BUSY");
        case LIVE_SHOP_CONFIRM_NAME:return ID2GAMEEXTEXT("LIVE_SHOP_TH_NAME_MISMATCH");
        case LIVE_SHOP_GIFT_PENDING:return ID2GAMEEXTEXT("LIVE_SHOP_TH_GIFT_PENDING");
        case LIVE_SHOP_DISABLED:return ID2GAMEEXTEXT("LIVE_SHOP_TH_DISABLED");
        default:return ID2GAMEEXTEXT("LIVE_SHOP_TH_DB_UNAVAILABLE");
        }
    }
    bool SameOrder(const GUID&a,const GUID&b) { return memcmp(&a,&b,sizeof(a))==0; }
}
GLGameItemShopClient::GLGameItemShopClient(void (*sender)(NET_MSG_GENERIC*)) : m_request(0),m_catalogRequest(0),m_quoteRequest(0),m_revision(0),m_requestAt(0),m_openAt(0),m_quoteUntil(0),m_hasQuote(false),m_commitUncertain(false),m_waitingQuote(false),m_autoCommitSelf(false),m_requestedGift(false),m_directIndex(0),m_sender(sender),m_bRequestOpen(false),m_bRequestPurchase(false),m_dwUserPoint(0),m_dwVotePoint(0),m_successfulGiftRevision(0),m_recoverRequest(0),m_recoverTotal(0),m_recoverCapabilities(0),m_capabilities(0),m_recoverRetries(0),m_recoverAt(0),m_recoverRetryAt(0),m_catalogAfterAt(0),m_waitingRecover(false),m_catalogAfterRecover(false) {}
void GLGameItemShopClient::CleanUp()
{
    m_mapItemShop.clear(); m_incoming.clear(); m_cart.clear(); m_bRequestOpen=false; m_bRequestPurchase=false; m_hasQuote=false; m_commitUncertain=false; m_waitingQuote=false; m_autoCommitSelf=false; m_requestedGift=false;
    m_recoverRequest=m_recoverTotal=m_recoverCapabilities=m_capabilities=m_recoverRetries=0;
    m_recoverAt=m_recoverRetryAt=m_catalogAfterAt=0;m_waitingRecover=m_catalogAfterRecover=false;
    m_receipts.clear();m_receiptIncoming.clear();m_recoveryStatus.Empty();
    m_lastGiftRecipient.Empty();m_giftNotification.Empty();
    m_directIndex=0; m_dwUserPoint=m_dwVotePoint=0; m_quote=GLMSG::SNET_LIVESHOP_QUOTE_FB(); m_status.Empty(); m_lastReceipt.Empty(); ++m_revision;
}
const SGAME_ITEM_SHOP_DATA* GLGameItemShopClient::GetItem(DWORD index) const
{ SGAME_ITEM_SHOP_DATA_MAP_CITER i=m_mapItemShop.find(index); return i==m_mapItemShop.end()?NULL:&i->second; }
void GLGameItemShopClient::Send(NET_MSG_GENERIC*packet) { if(m_sender) m_sender(packet); }
bool GLGameItemShopClient::Editable()
{
    if(m_bRequestPurchase || m_commitUncertain) { m_status=ID2GAMEEXTEXT("LIVE_SHOP_TH_FINISH_CURRENT"); return false; }
    return true;
}
void GLGameItemShopClient::InvalidateQuote()
{ if(!m_bRequestPurchase && !m_commitUncertain) {m_hasQuote=false;m_autoCommitSelf=false;} }
bool GLGameItemShopClient::CancelPendingQuote()
{
    // A transmitted commit may already have debited the account. Preserve that
    // order and the existing idempotent retry path until its result is known.
    if(m_commitUncertain || (m_bRequestPurchase && !m_waitingQuote)) return false;
    m_waitingQuote=false;m_bRequestPurchase=false;m_autoCommitSelf=false;m_requestedGift=false;
    m_hasQuote=false;m_directIndex=0;m_quoteUntil=0;
    m_quote=GLMSG::SNET_LIVESHOP_QUOTE_FB();
    return true;
}
bool GLGameItemShopClient::CancelPendingGiftQuote()
{
    if(GiftQuotePending() || (!m_waitingQuote && m_hasQuote && m_quote.gift && !m_commitUncertain))
        return CancelPendingQuote();
    return false;
}
void GLGameItemShopClient::OpenItemShop()
{
    if(m_bRequestOpen || m_waitingRecover || m_catalogAfterRecover) return;
    m_recoverRetries=0;RequestReceipts(true);
}
void GLGameItemShopClient::SendCatalog()
{
    if(m_bRequestOpen) return;
    GLMSG::SNET_LIVESHOP_OPEN m; m.request=++m_request; m_catalogRequest=m.request; m_bRequestOpen=true; m_openAt=LiveShopClockMilliseconds(); m_incoming.clear();
    m_status=ID2GAMEEXTEXT("LIVE_SHOP_TH_LOADING"); Send(&m.nmg);
}
void GLGameItemShopClient::RequestPurchase(DWORD index)
{
    if(!Editable()) return;
    const SGAME_ITEM_SHOP_DATA*item=GetItem(index); if(!item || !item->wStock) { m_status=ID2GAMEEXTEXT("LIVE_SHOP_TH_ITEM_UNAVAILABLE"); return; }
    DWORD units=0; for(size_t i=0;i<m_cart.size();++i) units+=m_cart[i].quantity;
    if(units>=LIVE_SHOP_CART_LIMIT) { m_status=ID2GAMEEXTEXT("LIVE_SHOP_TH_LIMIT"); return; }
    for(size_t i=0;i<m_cart.size();++i) if(m_cart[i].index==index)
    { ++m_cart[i].quantity; InvalidateQuote(); m_status=ID2GAMEEXTEXT("LIVE_SHOP_TH_ADDED"); return; }
    SLiveShopCartLine l; l.index=index; l.quantity=1; m_cart.push_back(l); InvalidateQuote(); m_status=ID2GAMEEXTEXT("LIVE_SHOP_TH_ADDED");
}
void GLGameItemShopClient::RequestBuyNow(DWORD index)
{
    if(!Editable()) return;
    const SGAME_ITEM_SHOP_DATA*item=GetItem(index);
    if(!item || !item->wStock) { m_status=ID2GAMEEXTEXT("LIVE_SHOP_TH_ITEM_UNAVAILABLE"); return; }
    GLMSG::SNET_LIVESHOP_QUOTE m; m.request=++m_request; m_quoteRequest=m.request;
    m.gift=FALSE; m.count=1; m.lines[0].index=index; m.lines[0].quantity=1;
    m_directIndex=index; m_hasQuote=false; m_waitingQuote=true; m_autoCommitSelf=true; m_requestedGift=false;
    m_bRequestPurchase=true; m_requestAt=LiveShopClockMilliseconds();
    m_status=ID2GAMEEXTEXT("LIVE_SHOP_TH_CHECK_ONE"); Send(&m.nmg);
}
void GLGameItemShopClient::RemoveCartLine(size_t line)
{ if(!Editable() || line>=m_cart.size()) return; m_cart.erase(m_cart.begin()+line); InvalidateQuote(); }
void GLGameItemShopClient::ClearCart() { if(!Editable()) return; m_cart.clear(); InvalidateQuote(); m_status=ID2GAMEEXTEXT("LIVE_SHOP_TH_CLEARED"); }
void GLGameItemShopClient::RequestBuyCart()
{ BeginCartQuote(false,NULL,true); }
void GLGameItemShopClient::RequestQuote(bool gift,const char*recipient)
{ BeginCartQuote(gift,recipient,false); }
void GLGameItemShopClient::BeginCartQuote(bool gift,const char*recipient,bool autoCommitSelf)
{
    if(!Editable()) return;
    if(gift && !GiftReady()){m_status=ID2GAMEEXTEXT("LIVE_SHOP_TH_GIFT_PENDING");return;}
    if(!LiveShopValidCart((DWORD)m_cart.size(),m_cart.empty()?NULL:&m_cart[0])) { m_status=ID2GAMEEXTEXT("LIVE_SHOP_TH_ADD_ITEMS"); return; }
    GLMSG::SNET_LIVESHOP_QUOTE m; m.request=++m_request; m_quoteRequest=m.request; m.gift=gift?TRUE:FALSE;
    if(gift)
    {
        if(!recipient || !*recipient || strlen(recipient)>=sizeof(m.recipient)) { m_status=ID2GAMEEXTEXT("LIVE_SHOP_TH_SELECT_FRIEND"); return; }
        StringCchCopyA(m.recipient,_countof(m.recipient),recipient);
        for(size_t i=0;i<m_cart.size();++i)
        { const SGAME_ITEM_SHOP_DATA*item=GetItem(m_cart[i].index); if(!item || item->wType!=GAME_ITEM_SHOP_TYPE_POINT) { m_status=ID2GAMEEXTEXT("LIVE_SHOP_TH_GIFT_CASH_ONLY"); return; } }
    }
    m_directIndex=0; m.count=(DWORD)m_cart.size(); for(DWORD i=0;i<m.count;++i) m.lines[i]=m_cart[i];
    m_hasQuote=false; m_waitingQuote=true; m_autoCommitSelf=autoCommitSelf && !gift; m_requestedGift=gift; m_bRequestPurchase=true; m_requestAt=LiveShopClockMilliseconds(); m_status=ID2GAMEEXTEXT("LIVE_SHOP_TH_CHECKING"); Send(&m.nmg);
}
void GLGameItemShopClient::ConfirmPurchase()
{
    if(m_bRequestPurchase) return;
    if(!m_hasQuote || (!m_commitUncertain && LiveShopClockMilliseconds()>m_quoteUntil)) { m_hasQuote=false; m_status=ID2GAMEEXTEXT("LIVE_SHOP_TH_NEW_QUOTE"); return; }
    GLMSG::SNET_LIVESHOP_COMMIT m; m.order=m_quote.order; StringCchCopyA(m.confirmedRecipient,_countof(m.confirmedRecipient),m_quote.recipient);
    m_bRequestPurchase=true; m_commitUncertain=true; m_requestAt=LiveShopClockMilliseconds(); m_status=ID2GAMEEXTEXT("LIVE_SHOP_TH_PURCHASING"); Send(&m.nmg);
}
void GLGameItemShopClient::FrameMove(float,float)
{
    ULONGLONG now=LiveShopClockMilliseconds();
    if(m_waitingRecover && now-m_recoverAt>20000)
    {m_recoveryStatus="\xCD\xE8\xD2\xB9\xBB\xC3\xD0\xC7\xD1\xB5\xD4\xE4\xC1\xE8\xCA\xD3\xE0\xC3\xE7\xA8\x20\xC3\xD2\xC2\xA1\xD2\xC3\xB7\xD5\xE8\xC2\xD1\xA7\xBB\xC3\xD0\xC1\xC7\xC5\xBC\xC5\xCD\xD2\xA8\xE0\xCA\xC3\xE7\xA8\xC0\xD2\xC2\xCB\xC5\xD1\xA7\x20\xA1\xC3\xD8\xB3\xD2\xC3\xD5\xE0\xBF\xC3\xAA";FinishRecovery(false);}
    if(!m_waitingRecover && m_recoverRetryAt && now>=m_recoverRetryAt && !m_bRequestPurchase)
    {m_recoverRetryAt=0;RequestReceipts(m_catalogAfterRecover);}
    if(!m_waitingRecover && !m_recoverRetryAt && m_catalogAfterRecover && now>=m_catalogAfterAt)
    {m_catalogAfterRecover=false;SendCatalog();}
    if(m_bRequestOpen && now-m_openAt>20000) { m_bRequestOpen=false; m_incoming.clear(); m_status=ID2GAMEEXTEXT("LIVE_SHOP_TH_CATALOG_TIMEOUT"); }
    if(m_bRequestPurchase && now-m_requestAt>20000)
    {
        m_bRequestPurchase=false; m_waitingQuote=false; m_autoCommitSelf=false; m_requestedGift=false;
        m_status=m_commitUncertain?ID2GAMEEXTEXT("LIVE_SHOP_TH_UNCERTAIN"):ID2GAMEEXTEXT("LIVE_SHOP_TH_QUOTE_TIMEOUT");
    }
    if(m_hasQuote && !m_commitUncertain && now>m_quoteUntil) { m_hasQuote=false; m_autoCommitSelf=false; m_status=ID2GAMEEXTEXT("LIVE_SHOP_TH_QUOTE_EXPIRED"); }
}
HRESULT GLGameItemShopClient::MsgProcess(NET_MSG_GENERIC*nmg)
{
    if(!nmg) return E_FAIL;
    if(nmg->nType==NET_MSG_GCTRL_LIVESHOP_RECEIPTS) return MsgReceipts(nmg);
    if(nmg->nType==NET_MSG_GCTRL_LIVESHOP_CATALOG && nmg->dwSize==sizeof(GLMSG::SNET_LIVESHOP_CATALOG))
    {
        const GLMSG::SNET_LIVESHOP_CATALOG&m=*(GLMSG::SNET_LIVESHOP_CATALOG*)nmg;
        if(!m_bRequestOpen || m.request!=m_catalogRequest || m.count>LIVE_SHOP_CATALOG_CHUNK) return S_FALSE;
        if(m.result!=LIVE_SHOP_OK) { m_bRequestOpen=false; m_status=ShopError(m.result); m_incoming.clear(); return S_FALSE; }
        if(m.first) m_incoming.clear();
        for(DWORD i=0;i<m.count;++i) if(m.items[i].wIndex) m_incoming[m.items[i].wIndex]=m.items[i];
        m_dwUserPoint=m.topup; m_dwVotePoint=m.online;
        if(m.last) { m_mapItemShop.swap(m_incoming); m_incoming.clear(); ++m_revision; m_bRequestOpen=false; m_status=ID2GAMEEXTEXT("LIVE_SHOP_TH_SELECT_ITEMS"); }
        return S_OK;
    }
    if(nmg->nType==NET_MSG_GCTRL_LIVESHOP_QUOTE_FB && nmg->dwSize==sizeof(GLMSG::SNET_LIVESHOP_QUOTE_FB))
    {
        const GLMSG::SNET_LIVESHOP_QUOTE_FB&m=*(GLMSG::SNET_LIVESHOP_QUOTE_FB*)nmg;
        if(!m_waitingQuote || m.request!=m_quoteRequest || !memchr(m.recipient,0,sizeof(m.recipient))) return S_FALSE;
        const bool autoCommitSelf=m_autoCommitSelf;
        const bool requestedGift=m_requestedGift;
        // Consume the explicit user intent before any send, including a sender
        // that synchronously dispatches replies. Duplicate/stale replies cannot
        // trigger a second commit or carry the intent into another gift/order.
        m_autoCommitSelf=false;m_requestedGift=false;m_bRequestPurchase=false;m_waitingQuote=false;
        if(m.result!=LIVE_SHOP_OK) { if(m.result==LIVE_SHOP_GIFT_PENDING)m_capabilities=0; m_hasQuote=false; m_status=ShopError(m.result); return S_FALSE; }
        if(m.gift!=(requestedGift?TRUE:FALSE))
        {m_hasQuote=false;m_status=ShopError(LIVE_SHOP_INVALID);return S_FALSE;}
        if(autoCommitSelf)
        {
            DWORD expectedUnits=m_directIndex?1:0;
            if(!m_directIndex)for(size_t i=0;i<m_cart.size();++i)expectedUnits+=m_cart[i].quantity;
            static const GUID zero={0};
            if(m.gift!=FALSE || !m.expiresSeconds || m.units!=expectedUnits ||
                !expectedUnits || expectedUnits>LIVE_SHOP_CART_LIMIT || SameOrder(m.order,zero))
            {m_hasQuote=false;m_status=ShopError(LIVE_SHOP_INVALID);return S_FALSE;}
        }
        m_quote=m; m_hasQuote=true; m_quoteUntil=LiveShopClockMilliseconds()+m.expiresSeconds*1000ULL; m_dwUserPoint=m.topup; m_dwVotePoint=m.online;
        if(autoCommitSelf) {ConfirmPurchase();return S_OK;}
        m_status.Format(ID2GAMEEXTEXT("LIVE_SHOP_TH_QUOTE_STATUS"),m.recipient,m.topupCost,m.onlineCost,m.units); return S_OK;
    }
    if(nmg->nType==NET_MSG_GCTRL_LIVESHOP_COMMIT_FB && nmg->dwSize==sizeof(GLMSG::SNET_LIVESHOP_COMMIT_FB))
    {
        const GLMSG::SNET_LIVESHOP_COMMIT_FB&m=*(GLMSG::SNET_LIVESHOP_COMMIT_FB*)nmg;
        if(!m_commitUncertain || !SameOrder(m.order,m_quote.order) || !memchr(m.recipient,0,sizeof(m.recipient))) return S_FALSE;
        // Success must describe the same recipient and purchase mode as the
        // accepted quote. Leave a mismatched reply uncertain for safe recovery.
        if(m.result==LIVE_SHOP_OK && (m.gift!=m_quote.gift || strcmp(m.recipient,m_quote.recipient)!=0)) return S_FALSE;
        m_bRequestPurchase=false;
        if(m.result==LIVE_SHOP_STORAGE || m.result==LIVE_SHOP_BUSY) { m_commitUncertain=true; m_status=ID2GAMEEXTEXT("LIVE_SHOP_TH_RETRY_SAME"); return S_FALSE; }
        m_commitUncertain=false;
        if(m.result!=LIVE_SHOP_OK) { m_hasQuote=false; m_status=ShopError(m.result); return S_FALSE; }
        m_dwUserPoint=m.topup; m_dwVotePoint=m.online;
        if(m.gift)
        {
            m_lastGiftRecipient=m.recipient;
            m_giftNotification.Format("\xCA\xE8\xA7\xE3\xCB\xE9\xBC\xD9\xE9\xE0\xC5\xE8\xB9\xAA\xD7\xE8\xCD\x20\x25\x73\x20\xCA\xD3\xE0\xC3\xE7\xA8",m.recipient);
            m_lastReceipt=m_giftNotification;
            if(++m_successfulGiftRevision==0)++m_successfulGiftRevision;
        }
        else m_lastReceipt.Format(ID2GAMEEXTEXT("LIVE_SHOP_TH_RECEIPT"),m.units,m.recipient,m.topupCost,m.onlineCost);
        m_status=m_lastReceipt;
        if(m_hasQuote && m_directIndex)
        {
            SGAME_ITEM_SHOP_DATA_MAP_ITER it=m_mapItemShop.find(m_directIndex);
            if(it!=m_mapItemShop.end() && it->second.wStock) --it->second.wStock;
        }
        else if(m_hasQuote)
        {
            for(size_t i=0;i<m_cart.size();++i)
            { SGAME_ITEM_SHOP_DATA_MAP_ITER it=m_mapItemShop.find(m_cart[i].index); if(it!=m_mapItemShop.end()) it->second.wStock=it->second.wStock>=m_cart[i].quantity?it->second.wStock-m_cart[i].quantity:0; }
            m_cart.clear();
        }
        m_directIndex=0; m_hasQuote=false; ++m_revision; m_recoverRetries=0;m_recoverRetryAt=LiveShopClockMilliseconds()+1000;
        if (!m.gift)
        {
            GLCharacter* pChar = GLGaeaClient::GetInstance().GetCharacter();
            if (pChar) pChar->ReqItemBankInfo();
        }
        return S_OK;
    }
    return E_FAIL;
}

void GLGameItemShopClient::RequestReceipts(bool openCatalogAfter)
{
    m_catalogAfterRecover=m_catalogAfterRecover||openCatalogAfter;
    if(m_waitingRecover)return;
    if(m_bRequestPurchase){m_recoverRetryAt=LiveShopClockMilliseconds()+1000;return;}
    GLMSG::SNET_LIVESHOP_RECOVER request;if(++m_request==0)++m_request;
    request.request=m_request;m_recoverRequest=m_request;m_recoverTotal=m_recoverCapabilities=m_capabilities=0;
    m_waitingRecover=true;m_recoverAt=LiveShopClockMilliseconds();m_recoverRetryAt=0;m_receiptIncoming.clear();
    m_recoveryStatus="\xA1\xD3\xC5\xD1\xA7\xCD\xE8\xD2\xB9\xBB\xC3\xD0\xC7\xD1\xB5\xD4\xAB\xD7\xE9\xCD\xE1\xC5\xD0\xCA\xE8\xA7\xA2\xCD\xA7\xA2\xC7\xD1\xAD\xC5\xE8\xD2\xCA\xD8\xB4\xA8\xD2\xA1\xE0\xAB\xD4\xC3\xEC\xBF\xE0\xC7\xCD\xC3\xEC";Send(&request.nmg);
}
void GLGameItemShopClient::FinishRecovery(bool success)
{
    m_waitingRecover=false;m_receiptIncoming.clear();
    if(!success)m_capabilities=0;
    m_catalogAfterAt=LiveShopClockMilliseconds()+600;
}
HRESULT GLGameItemShopClient::MsgReceipts(NET_MSG_GENERIC* nmg)
{
    if(!m_waitingRecover)return S_FALSE;
    if(nmg->dwSize!=sizeof(GLMSG::SNET_LIVESHOP_RECEIPTS))
    {m_recoveryStatus="\xC3\xD9\xBB\xE1\xBA\xBA\xBB\xC3\xD0\xC7\xD1\xB5\xD4\xE4\xC1\xE8\xB5\xC3\xA7\xA1\xD1\xBA\xBA\xD4\xC5\xB4\xEC\x20\xA1\xC3\xD8\xB3\xD2\xCD\xD1\xBB\xE0\xB4\xB5\x20\x43\x6C\x69\x65\x6E\x74\x20\xE1\xC5\xD0\x20\x53\x65\x72\x76\x65\x72\x20\xE3\xCB\xE9\xB5\xC3\xA7\xA1\xD1\xB9";FinishRecovery(false);return E_FAIL;}
    const GLMSG::SNET_LIVESHOP_RECEIPTS& reply=*(GLMSG::SNET_LIVESHOP_RECEIPTS*)nmg;
    if(reply.request!=m_recoverRequest)return S_FALSE;
    if(reply.version!=LIVE_SHOP_VERSION || reply.result>LIVE_SHOP_GIFT_PENDING)
    {m_recoveryStatus="\xC3\xD9\xBB\xE1\xBA\xBA\xBB\xC3\xD0\xC7\xD1\xB5\xD4\xE4\xC1\xE8\xB5\xC3\xA7\xA1\xD1\xBA\xBA\xD4\xC5\xB4\xEC\x20\xA1\xC3\xD8\xB3\xD2\xCD\xD1\xBB\xE0\xB4\xB5\x20\x43\x6C\x69\x65\x6E\x74\x20\xE1\xC5\xD0\x20\x53\x65\x72\x76\x65\x72\x20\xE3\xCB\xE9\xB5\xC3\xA7\xA1\xD1\xB9";FinishRecovery(false);return E_FAIL;}
    if(reply.result!=LIVE_SHOP_OK)
    {
        m_recoveryStatus=ShopError(reply.result);FinishRecovery(false);
        if((reply.result==LIVE_SHOP_BUSY || reply.result==LIVE_SHOP_STORAGE) && m_recoverRetries<2)
        {++m_recoverRetries;m_recoverRetryAt=LiveShopClockMilliseconds()+1000;}
        return S_FALSE;
    }
    bool valid=reply.total<=LIVE_SHOP_RECEIPT_LIMIT && reply.count<=LIVE_SHOP_RECEIPT_CHUNK &&
        reply.offset==m_receiptIncoming.size() && reply.offset<=reply.total && reply.count<=reply.total-reply.offset &&
        (reply.total==0?reply.count==0:reply.count!=0);
    if(reply.offset==0){m_recoverTotal=reply.total;m_recoverCapabilities=reply.capabilities&LIVE_SHOP_CAP_GIFT_READY;}
    else valid=valid && reply.total==m_recoverTotal && (reply.capabilities&LIVE_SHOP_CAP_GIFT_READY)==m_recoverCapabilities;
    for(DWORD i=0;valid && i<reply.count;++i)
    {
        valid=LiveShopValidReceipt(reply.receipts[i]);
        for(size_t n=0;valid && n<m_receiptIncoming.size();++n)valid=!SameOrder(reply.receipts[i].order,m_receiptIncoming[n].order);
        for(DWORD n=0;valid && n<i;++n)valid=!SameOrder(reply.receipts[i].order,reply.receipts[n].order);
    }
    if(!valid){m_recoveryStatus="\xA2\xE9\xCD\xC1\xD9\xC5\xBB\xC3\xD0\xC7\xD1\xB5\xD4\xE4\xC1\xE8\xA4\xC3\xBA\xCB\xC3\xD7\xCD\xE4\xC1\xE8\xB6\xD9\xA1\xB5\xE9\xCD\xA7\x20\xA1\xC3\xD8\xB3\xD2\xC3\xD5\xE0\xBF\xC3\xAA";FinishRecovery(false);return E_FAIL;}
    for(DWORD i=0;i<reply.count;++i)m_receiptIncoming.push_back(reply.receipts[i]);
    if(reply.offset+reply.count==reply.total)
    {
        m_receipts.swap(m_receiptIncoming);m_capabilities=m_recoverCapabilities;m_recoverRetries=0;
        m_recoveryStatus.Format("\xBB\xC3\xD0\xC7\xD1\xB5\xD4\xC2\xD7\xB9\xC2\xD1\xB9\xE1\xC5\xE9\xC7\x20\x25\x75\x20\xC3\xD2\xC2\xA1\xD2\xC3\xC5\xE8\xD2\xCA\xD8\xB4\x20\x7C\x20\xC3\xD2\xC2\xA1\xD2\xC3\xB7\xD5\xE8\xC2\xD1\xA7\xBB\xC3\xD0\xC1\xC7\xC5\xBC\xC5\xCD\xD2\xA8\xE0\xCA\xC3\xE7\xA8\xC0\xD2\xC2\xCB\xC5\xD1\xA7",(DWORD)m_receipts.size());
        FinishRecovery(true);
        if(!m_receipts.empty() && !m_hasQuote && !m_commitUncertain && !m_bRequestPurchase)
        {ViewReceipt(0);m_lastReceipt=m_status;}
    }
    return S_OK;
}
void GLGameItemShopClient::ViewReceipt(size_t index)
{
    if(index>=m_receipts.size())return;
    const SLiveShopReceipt& receipt=m_receipts[index];
    m_status.Format("\x25\x73\x20\x25\x73\x20\x7C\x20\x25\x75\x20\xAA\xD4\xE9\xB9\x20\x7C\x20\xE0\xB5\xD4\xC1\xE0\xA7\xD4\xB9\x20\x25\x75\x20\x2F\x20\xCD\xCD\xB9\xE4\xC5\xB9\xEC\x20\x25\x75\x20\x7C\x20\x25\x73\x20\x55\x54\x43",
        receipt.gift?"\xCA\xE8\xA7\xE3\xCB\xE9\xE1\xC5\xE9\xC7\x3A":"\xAB\xD7\xE9\xCD\xCA\xD3\xE0\xC3\xE7\xA8\x3A",receipt.recipient,receipt.units,receipt.topupCost,receipt.onlineCost,receipt.committedUTC);
}
