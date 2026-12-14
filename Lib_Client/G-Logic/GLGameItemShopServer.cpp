#include "stdafx.h"
#include "./GLGameItemShopServer.h"
#include "./GLAgentServer.h"
#include "./GLItemMan.h"
#include "./GLAgentOfflineState.h"
#include "./GLShopPresence.h"
#include "./UserTypeDefine.h"
#include "../DbActionLiveShop.h"
#include "../../Lib_Engine/Core/NSRParam.h"
#include <objbase.h>

namespace
{
    bool NonzeroGuid(const GUID&g) { static const GUID zero={0}; return memcmp(&g,&zero,sizeof(g))!=0; }
    bool SameGuid(const GUID&a,const GUID&b) { return memcmp(&a,&b,sizeof(a))==0; }
    bool ValidCommitIdentity(const GLMSG::SNET_LIVESHOP_COMMIT&c,const GUID&activeOrder,const char*expectedName,bool&receiptOnly)
    {
        receiptOnly=!SameGuid(c.order,activeOrder);
        if(c.version!=LIVE_SHOP_VERSION || !NonzeroGuid(c.order) || !memchr(c.confirmedRecipient,0,sizeof(c.confirmedRecipient)) || !c.confirmedRecipient[0]) return false;
        return receiptOnly || (expectedName && strcmp(c.confirmedRecipient,expectedName)==0);
    }
    bool LiveCharacter(GLCharAG*p)
    {
        return p && p->m_dwUserID && p->m_dwUserID<=INT_MAX && p->m_dwCharID && p->m_dwCharID<=INT_MAX &&
            !p->m_bOffVend && !GLAgentOfflineState::IsRetainedGaea(p->m_dwGaeaID) &&
            GLAgentServer::GetInstance().GetChar(p->m_dwGaeaID)==p;
    }
    bool OnlineGiftRecipient(GLCharAG* buyer,GLCharAG* recipient,DWORD character,DWORD user,const char* name)
    {
        if(!buyer || !LiveCharacter(recipient) || recipient->m_dwCharID!=character ||
            (user && recipient->m_dwUserID!=user) || recipient->m_dwUserID==buyer->m_dwUserID ||
            !name || !*name || !memchr(recipient->m_szName,0,sizeof(recipient->m_szName)) ||
            strcmp(recipient->m_szName,name)!=0) return false;
        DxMsgServer* transport=GLAgentServer::GetInstance().GetMsgServer();
        return transport && transport->IsSlotOnline(recipient->m_dwClientID);
    }
    bool OnlineAwardCharacter(GLCharAG* character, bool clientConnected)
    {
        if (!character || !character->m_dwUserID || character->m_dwUserID > INT_MAX ||
            !character->m_dwCharID || character->m_dwCharID > INT_MAX || character->m_bOffVend ||
            GLAgentServer::GetInstance().GetChar(character->m_dwGaeaID) != character)
            return false;

        GLAgentOfflineState::State state;
        if (!GLAgentOfflineState::Get(character->m_dwGaeaID, state))
            return clientConnected;

        return state.gaea == character->m_dwGaeaID && state.client == character->m_dwClientID &&
            state.user == character->m_dwUserID && state.character == character->m_dwCharID &&
            state.request != 0 && (state.mode == 1 || state.mode == 2) &&
            (state.disconnected || clientConnected);
    }

}
GLGameItemShopServer::Session::Session() : user(0),character(0),client(0),onlineSeconds(0),lastRequest(0),recipientUser(0),recipientCharacter(0),busy(false),gift(false),uncertain(false),recovered(false),giftReady(false),firstCommitReady(false),recoverWaits(0),awardSeconds(0),awardPoints(0),awardFailures(0),awardRetryAt(0),awardInFlight(false)
{ memset(&generation,0,sizeof(generation)); memset(&activeOrder,0,sizeof(activeOrder)); memset(&awardJob,0,sizeof(awardJob)); memset(recipient,0,sizeof(recipient)); }
GLGameItemShopServer::GLGameItemShopServer() : m_awardSeconds(60),m_awardPoints(1) {}
GLGameItemShopServer& GLGameItemShopServer::GetInstance() { static GLGameItemShopServer s; return s; }
void GLGameItemShopServer::CleanUp() { m_sessions.clear(); m_pending.clear(); }
void GLGameItemShopServer::OnDisconnect(DWORD gaeaID)
{
    m_sessions.erase(gaeaID);
    for(std::map<GUID,Pending,GuidLess>::iterator i=m_pending.begin();i!=m_pending.end();)
        if(i->second.gaea==gaeaID) i=m_pending.erase(i); else ++i;
}
void GLGameItemShopServer::ConfigureOnlineAwards(DWORD seconds,DWORD points)
{
    if(seconds>=30 && seconds<=3600 && points>=1 && points<=100) { m_awardSeconds=seconds; m_awardPoints=points; }
}
GLGameItemShopServer::Session& GLGameItemShopServer::GetSession(GLCharAG*p)
{
    Session&s=m_sessions[p->m_dwGaeaID];
    if(s.user!=p->m_dwUserID || s.character!=p->m_dwCharID || s.client!=p->m_dwClientID)
    {
        s=Session(); s.user=p->m_dwUserID; s.character=p->m_dwCharID; s.client=p->m_dwClientID;
        if(FAILED(CoCreateGuid(&s.generation))) memset(&s.generation,0,sizeof(s.generation));
    }
    return s;
}
bool GLGameItemShopServer::Queue(GLCharAG*p,Session&s,SLiveShopDbRequest&r)
{
    GLDBMan*db=GLAgentServer::GetInstance().GetDBMan();
    if (!db || !NonzeroGuid(s.generation) || m_pending.size() >= 10000) return false;
    if (r.operation == LIVE_SHOP_DB_AWARD)
    {
        if (!NonzeroGuid(r.job) || m_pending.find(r.job) != m_pending.end()) return false;
    }
    else if (FAILED(CoCreateGuid(&r.job))) return false;
    r.generation=s.generation;r.readyFields=GLShopPresence::FieldsReady()?1:0;
    r.user=p->m_dwUserID; r.character=p->m_dwCharID; r.client=p->m_dwClientID;
    StringCchCopyA(r.buyerAccount,_countof(r.buyerAccount),p->m_szUserName);
    Pending pending; pending.gaea=p->m_dwGaeaID; pending.user=r.user; pending.character=r.character; pending.client=r.client; pending.operation=r.operation; pending.generation=s.generation;
    CLiveShopDbAction*job=NULL;
    try
    {
        job = new CLiveShopDbAction(r);
        if (!m_pending.insert(std::make_pair(r.job, pending)).second)
        { delete job; return false; }
    }
    catch(...) { delete job; return false; }
    if(r.operation!=LIVE_SHOP_DB_AWARD) s.busy=true;
    if(r.operation==LIVE_SHOP_DB_COMMIT) s.uncertain=true;
    db->AddJob(job); return true;
}
void GLGameItemShopServer::SyncWallet(GLCharAG*p,DWORD topup,DWORD online)
{
    p->m_dwPPoints=topup; p->m_dwVPoints=online;
    GLMSG::SNETPC_RETRIEVE_POINTS_FB msg; msg.emFB=EMREQ_RETRIEVE_POINTS_OK; msg.PPoints=topup; msg.VPoints=online;
    GLAgentServer::GetInstance().SENDTOFIELD(p->m_dwClientID,&msg);
    if (!GLAgentOfflineState::IsDisconnectedClient(p->m_dwClientID))
        GLAgentServer::GetInstance().SENDTOCLIENT(p->m_dwClientID,&msg);
}
void GLGameItemShopServer::SendFailure(GLCharAG*p,DWORD operation,DWORD result,DWORD request,const GUID*order)
{
    if(operation==LIVE_SHOP_DB_RECOVER)
    { GLMSG::SNET_LIVESHOP_RECEIPTS m;m.request=request;m.result=result;GLAgentServer::GetInstance().SENDTOCLIENT(p->m_dwClientID,&m); }
    else if(operation==LIVE_SHOP_DB_CATALOG)
    { GLMSG::SNET_LIVESHOP_CATALOG m; m.request=request; m.result=result; GLAgentServer::GetInstance().SENDTOCLIENT(p->m_dwClientID,&m); }
    else if(operation==LIVE_SHOP_DB_QUOTE)
    { GLMSG::SNET_LIVESHOP_QUOTE_FB m; m.request=request; m.result=result; GLAgentServer::GetInstance().SENDTOCLIENT(p->m_dwClientID,&m); }
    else
    { GLMSG::SNET_LIVESHOP_COMMIT_FB m; if(order) m.order=*order; m.result=result; GLAgentServer::GetInstance().SENDTOCLIENT(p->m_dwClientID,&m); }
}
HRESULT GLGameItemShopServer::MsgProcess(NET_MSG_GENERIC*nmg,DWORD gaeaID)
{
    if(!nmg) return E_FAIL;
    GLCharAG*p=GLAgentServer::GetInstance().GetChar(gaeaID);
    if(!LiveCharacter(p)) return E_FAIL;
    DWORD op=0,request=0; const GUID*order=NULL;
    if(nmg->nType==NET_MSG_GCTRL_LIVESHOP_RECOVER && nmg->dwSize==sizeof(GLMSG::SNET_LIVESHOP_RECOVER))
    { op=LIVE_SHOP_DB_RECOVER;request=((GLMSG::SNET_LIVESHOP_RECOVER*)nmg)->request; }
    else if(nmg->nType==NET_MSG_GCTRL_LIVESHOP_OPEN && nmg->dwSize==sizeof(GLMSG::SNET_LIVESHOP_OPEN))
    { op=LIVE_SHOP_DB_CATALOG; request=((GLMSG::SNET_LIVESHOP_OPEN*)nmg)->request; }
    else if(nmg->nType==NET_MSG_GCTRL_LIVESHOP_QUOTE && nmg->dwSize==sizeof(GLMSG::SNET_LIVESHOP_QUOTE))
    { op=LIVE_SHOP_DB_QUOTE; request=((GLMSG::SNET_LIVESHOP_QUOTE*)nmg)->request; }
    else if(nmg->nType==NET_MSG_GCTRL_LIVESHOP_COMMIT && nmg->dwSize==sizeof(GLMSG::SNET_LIVESHOP_COMMIT))
    { op=LIVE_SHOP_DB_COMMIT; order=&((GLMSG::SNET_LIVESHOP_COMMIT*)nmg)->order; }
    else if(nmg->nType==NET_MSG_GCTRL_LIVESHOP_ADMIN && nmg->dwSize==sizeof(GLMSG::SNET_LIVESHOP_ADMIN))
    { op=LIVE_SHOP_DB_ADMIN; }
    else return E_FAIL;
    if(!RPARAM::bGameItemShop) { SendFailure(p,op,LIVE_SHOP_DISABLED,request,order); return E_FAIL; }
    Session&s=GetSession(p);
    ULONGLONG now=LiveShopClockMilliseconds();
    bool firstCommit=false;
    if(op==LIVE_SHOP_DB_COMMIT && s.firstCommitReady && !s.uncertain)
    {
        bool receiptOnly=false;
        const GLMSG::SNET_LIVESHOP_COMMIT& commit=*(GLMSG::SNET_LIVESHOP_COMMIT*)nmg;
        firstCommit=ValidCommitIdentity(commit,s.activeOrder,s.recipient,receiptOnly) && !receiptOnly;
    }
    if(s.busy || (!firstCommit && s.lastRequest && now-s.lastRequest<500))
    { SendFailure(p,op,LIVE_SHOP_BUSY,request,order); return S_FALSE; }
    // A ready quote authorizes only its first exact commit through the request
    // cooldown. Consume before queueing so a queue failure cannot enable spam.
    if(firstCommit) s.firstCommitReady=false;
    s.lastRequest=now;
    SLiveShopDbRequest r; r.operation=op; r.request=request; bool receiptOnly=false;
    if(op==LIVE_SHOP_DB_RECOVER)
    {
        if(((GLMSG::SNET_LIVESHOP_RECOVER*)nmg)->version!=LIVE_SHOP_VERSION)return E_FAIL;
        if(!GLShopPresence::FieldsReady()&&s.recoverWaits++<2){GLShopPresence::AgentTick(5);SendFailure(p,op,LIVE_SHOP_BUSY,request);return S_FALSE;}
        s.recovered=false;s.giftReady=false;
    }
    else if(op==LIVE_SHOP_DB_CATALOG)
    { if(((GLMSG::SNET_LIVESHOP_OPEN*)nmg)->version!=LIVE_SHOP_VERSION) return E_FAIL; }
    else if(op==LIVE_SHOP_DB_ADMIN)
    {
        if(p->m_dwUserLvl < NSUSER_TYPE::USER_TYPE_MASTER) return E_FAIL;
        const GLMSG::SNET_LIVESHOP_ADMIN& adm = *(GLMSG::SNET_LIVESHOP_ADMIN*)nmg;
        if(adm.version!=LIVE_SHOP_VERSION || adm.action<GLMSG::LIVESHOP_ADMIN_ADD || adm.action>GLMSG::LIVESHOP_ADMIN_DEL)
            return E_FAIL;
        if(adm.action==GLMSG::LIVESHOP_ADMIN_ADD)
        {
            if(adm.mainID>=65535 || adm.subID>=65535 || adm.category>=GAME_ITEM_SHOP_CATEGORY_SIZE || (adm.shopType!=1 && adm.shopType!=2))
                return E_FAIL;
            if(!GLItemMan::GetInstance().GetItem(SNATIVEID((WORD)adm.mainID,(WORD)adm.subID)))
                return E_FAIL;
        }
        r.adminAction = adm.action;
        r.adminIndex = adm.index;
        r.adminMain = adm.mainID;
        r.adminSub = adm.subID;
        r.adminPrice = adm.price;
        r.adminStock = adm.stock;
        r.adminCategory = adm.category;
        r.adminShopType = adm.shopType;
        StringCchCopyA(r.adminName, _countof(r.adminName), adm.itemName);
    }
    else if(op==LIVE_SHOP_DB_QUOTE)
    {
        if(s.uncertain) { SendFailure(p,op,LIVE_SHOP_BUSY,request); return E_FAIL; }
        const GLMSG::SNET_LIVESHOP_QUOTE&q=*(GLMSG::SNET_LIVESHOP_QUOTE*)nmg;
        if(q.version!=LIVE_SHOP_VERSION || (q.gift!=FALSE && q.gift!=TRUE) || !LiveShopValidCart(q.count,q.lines) || !memchr(q.recipient,0,sizeof(q.recipient)))
        { SendFailure(p,op,LIVE_SHOP_INVALID,request); return E_FAIL; }
        if(q.gift&&(!s.recovered||!s.giftReady||!GLShopPresence::FieldsReady()))
        {SendFailure(p,op,LIVE_SHOP_GIFT_PENDING,request);return S_FALSE;}
        DWORD recipientUserSnapshot=0;
        if(q.gift)
        {
            GLCHARAG_DATA::MAPFRIEND::iterator f=p->m_mapFriend.find(q.recipient);
            if(f==p->m_mapFriend.end() || !f->second.IsVALID() || f->second.nCharID<=0 ||
                !memchr(f->second.szCharName,0,sizeof(f->second.szCharName)) ||
                strcmp(f->second.szCharName,q.recipient)!=0)
            { SendFailure(p,op,LIVE_SHOP_OFFLINE,request); return E_FAIL; }
            GLCharAG* recipient=GLAgentServer::GetInstance().GetCharID((DWORD)f->second.nCharID);
            if(!OnlineGiftRecipient(p,recipient,(DWORD)f->second.nCharID,0,f->second.szCharName))
            { SendFailure(p,op,LIVE_SHOP_OFFLINE,request); return E_FAIL; }
            // SQL resolves the account from this trusted friend character ID.
            // Retain the live user snapshot separately to fence identity changes.
            r.recipientUser=0; r.recipientCharacter=(DWORD)f->second.nCharID;
            recipientUserSnapshot=recipient->m_dwUserID;
            StringCchCopyA(r.recipient,_countof(r.recipient),f->second.szCharName);
        }
        else
        {
            r.recipientUser=p->m_dwUserID; r.recipientCharacter=p->m_dwCharID;
            StringCchCopyA(r.recipient,_countof(r.recipient),p->m_szName);
        }
        if(FAILED(CoCreateGuid(&r.order))) { SendFailure(p,op,LIVE_SHOP_STORAGE,request); return E_FAIL; }
        r.gift=q.gift; r.count=q.count;
        for(DWORD i=0;i<q.count;++i) r.lines[i]=q.lines[i];
        // Save identity before queueing, but do not expose the order until the DB
        // validates the authoritative catalog and returns the canonical name.
        s.recipientUser=r.gift?recipientUserSnapshot:r.recipientUser; s.recipientCharacter=r.recipientCharacter;
        StringCchCopyA(s.recipient,_countof(s.recipient),r.recipient); s.gift=r.gift!=FALSE;
        s.firstCommitReady=false;
    }
    else
    {
        const GLMSG::SNET_LIVESHOP_COMMIT&c=*(GLMSG::SNET_LIVESHOP_COMMIT*)nmg;
        if(!ValidCommitIdentity(c,s.activeOrder,s.recipient,receiptOnly))
        { SendFailure(p,op,LIVE_SHOP_CONFIRM_NAME,0,order); return E_FAIL; }
        r.order=c.order;
        StringCchCopyA(r.recipient,_countof(r.recipient),c.confirmedRecipient);
        if(!receiptOnly)
        {
            r.gift=s.gift?TRUE:FALSE; r.recipientUser=s.recipientUser; r.recipientCharacter=s.recipientCharacter;
            GLCharAG*recipient=GLAgentServer::GetInstance().GetCharID(s.recipientCharacter);
            if(s.gift)
            {
                GLCHARAG_DATA::MAPFRIEND::iterator f=p->m_mapFriend.find(s.recipient);
                // This is a trusted eligibility bit, never a client claim.
                // SQL rechecks the online recipient, friendship and account.
                r.recipientOnline=(f!=p->m_mapFriend.end() && f->second.IsVALID() &&
                    f->second.nCharID==(int)s.recipientCharacter &&
                    memchr(f->second.szCharName,0,sizeof(f->second.szCharName)) &&
                    strcmp(f->second.szCharName,s.recipient)==0 &&
                    OnlineGiftRecipient(p,recipient,s.recipientCharacter,s.recipientUser,s.recipient));
            }
            else r.recipientOnline=LiveCharacter(recipient) && recipient->m_dwUserID==s.recipientUser && strcmp(recipient->m_szName,s.recipient)==0;
        }
        // After disconnect/restart an owned GUID may be replayed solely to read
        // its durable receipt. A pending order MUST remain unable to debit.
        else r.recipientOnline=FALSE;
        // Even when currently offline, let the DB return an existing committed
        // receipt. It rejects an uncommitted order unless this trusted bit is 1.
    }
    if(!Queue(p,s,r)) { SendFailure(p,op,LIVE_SHOP_STORAGE,request,order); return E_FAIL; }
    if(op==LIVE_SHOP_DB_COMMIT && receiptOnly)
    {
        s.activeOrder=r.order; s.recipientUser=0; s.recipientCharacter=0; s.gift=false;
        StringCchCopyA(s.recipient,_countof(s.recipient),r.recipient);
    }
    return S_OK;
}
HRESULT GLGameItemShopServer::MsgDBResult(NET_MSG_GENERIC*nmg)
{
    if(!nmg || nmg->nType!=NET_MSG_GCTRL_LIVESHOP_DB_RESULT || nmg->dwSize!=sizeof(SLiveShopDbResult)) return E_FAIL;
    const SLiveShopDbResult&r=*(SLiveShopDbResult*)nmg;
    std::map<GUID,Pending,GuidLess>::iterator it=m_pending.find(r.job);
    if(it==m_pending.end() || it->second.operation!=r.operation || r.count>LIVE_SHOP_CATALOG_CHUNK || !memchr(r.recipient,0,sizeof(r.recipient))) return E_FAIL;
    Pending pending=it->second;
    GLCharAG*p=GLAgentServer::GetInstance().GetChar(pending.gaea);
    std::map<DWORD,Session>::iterator si=m_sessions.find(pending.gaea);
    DxMsgServer* transport = GLAgentServer::GetInstance().GetMsgServer();
    const bool connected = p && transport && transport->IsSlotOnline(p->m_dwClientID);
    const bool award = r.operation == LIVE_SHOP_DB_AWARD;
    const bool validCharacter = award ? OnlineAwardCharacter(p, connected) : LiveCharacter(p);
    if (!validCharacter || si == m_sessions.end() || p->m_dwUserID != pending.user ||
        p->m_dwCharID != pending.character || p->m_dwClientID != pending.client ||
        !SameGuid(si->second.generation, pending.generation))
    { m_pending.erase(it); return S_FALSE; }
    Session& s = si->second;
    if(r.operation==LIVE_SHOP_DB_RECOVER)
    {
        Pending& stream=it->second;
        bool valid=(r.first==FALSE||r.first==TRUE)&&(r.last==FALSE||r.last==TRUE)&&r.count<=LIVE_SHOP_RECEIPT_CHUNK&&r.receiptTotal<=LIVE_SHOP_RECEIPT_LIMIT&&
            r.receiptOffset<=r.receiptTotal&&r.count<=r.receiptTotal-r.receiptOffset&&(r.capabilities&~LIVE_SHOP_CAP_GIFT_READY)==0;
        if(r.result!=LIVE_SHOP_OK)valid=valid&&r.first&&r.last&&!r.count&&!r.receiptOffset&&!r.receiptTotal&&!r.capabilities;
        else
        {
            valid=valid&&r.first==(r.receiptOffset==0)&&r.last==(r.receiptOffset+r.count==r.receiptTotal)&&
                ((r.receiptTotal==0&&!r.count)||(r.count>0))&&r.receiptOffset==stream.receiptOffset;
            if(r.first)valid=valid&&!stream.receiptStarted;
            else valid=valid&&stream.receiptStarted&&r.receiptTotal==stream.receiptTotal&&r.capabilities==stream.receiptCapabilities;
            std::set<GUID,GuidLess> seen=stream.receiptIDs;
            for(DWORD n=0;n<r.count&&valid;++n)valid=LiveShopValidReceipt(r.receipts[n])&&seen.insert(r.receipts[n].order).second;
            if(valid){stream.receiptStarted=true;stream.receiptOffset+=r.count;stream.receiptTotal=r.receiptTotal;stream.receiptCapabilities=r.capabilities;stream.receiptIDs.swap(seen);}
        }
        if(!valid){s.busy=false;s.giftReady=s.recovered=false;m_pending.erase(it);SendFailure(p,LIVE_SHOP_DB_RECOVER,LIVE_SHOP_STORAGE,r.request);return E_FAIL;}
    }
    if (award)
    {
        if (!r.last || !s.awardInFlight || !SameGuid(s.awardJob, r.job)) return E_FAIL;
        m_pending.erase(it);
        s.awardInFlight = false;
        if (r.result == LIVE_SHOP_OK)
        {
            s.onlineSeconds = (std::max)(0.0f, s.onlineSeconds - static_cast<float>(s.awardSeconds));
            memset(&s.awardJob, 0, sizeof(s.awardJob));
            s.awardSeconds = s.awardPoints = s.awardFailures = 0;
            s.awardRetryAt = 0;
        }
        else
            RetryAward(s);
        if (r.result != LIVE_SHOP_STORAGE) SyncWallet(p, r.topup, r.online);
        return S_OK;
    }
    if (r.last) { s.busy = false; m_pending.erase(it); }
    if (r.operation == LIVE_SHOP_DB_ADMIN)
    {
        NET_CHAT_CTRL_FB NetChatFB;
        NetChatFB.emType = CHAT_TYPE_GLOBAL;
        StringCchCopyA(NetChatFB.szName, _countof(NetChatFB.szName), "ItemShopGM");
        if (r.result == LIVE_SHOP_OK)
        {
            StringCchPrintfA(NetChatFB.szChatMsg, _countof(NetChatFB.szChatMsg),
                "[ItemShop GM] OK (Action=%lu, Index=%lu) - Press Refresh or /shop reload", r.topupCost, r.units);
        }
        else
        {
            StringCchPrintfA(NetChatFB.szChatMsg, _countof(NetChatFB.szChatMsg),
                "[ItemShop GM] FAILED (Action=%lu) - Check _liveshop_audit.txt / Setup-ItemShop-AllInOne.sql", r.topupCost);
        }
        GLAgentServer::GetInstance().SENDTOCLIENT(p->m_dwClientID, &NetChatFB);
        return S_OK;
    }
    if (r.result != LIVE_SHOP_STORAGE) SyncWallet(p, r.topup, r.online);
    if(r.operation==LIVE_SHOP_DB_RECOVER)
    {
        if(r.count>LIVE_SHOP_RECEIPT_CHUNK||r.receiptTotal>LIVE_SHOP_RECEIPT_LIMIT||r.receiptOffset>r.receiptTotal||r.receiptOffset+r.count>r.receiptTotal)return E_FAIL;
        GLMSG::SNET_LIVESHOP_RECEIPTS m;m.request=r.request;m.result=r.result;m.capabilities=r.capabilities;m.offset=r.receiptOffset;m.total=r.receiptTotal;m.count=r.count;
        for(DWORD n=0;n<r.count;++n)m.receipts[n]=r.receipts[n];
        if(r.last){s.recovered=r.result==LIVE_SHOP_OK;s.giftReady=s.recovered&&(r.capabilities&LIVE_SHOP_CAP_GIFT_READY)!=0;}
        GLAgentServer::GetInstance().SENDTOCLIENT(p->m_dwClientID,&m);
    }
    else if(r.operation==LIVE_SHOP_DB_CATALOG)
    {
        GLMSG::SNET_LIVESHOP_CATALOG m; m.request=r.request; m.result=r.result; m.first=r.first; m.last=r.last; m.topup=r.topup; m.online=r.online; m.count=0;
        for(DWORD i=0;i<r.count;++i)
            if(GLItemMan::GetInstance().GetItem(r.items[i].sItemID)) m.items[m.count++]=r.items[i];
        GLAgentServer::GetInstance().SENDTOCLIENT(p->m_dwClientID,&m);
    }
    else if(r.operation==LIVE_SHOP_DB_QUOTE)
    {
        GLMSG::SNET_LIVESHOP_QUOTE_FB m; m.request=r.request; m.result=r.result; m.order=r.order; m.expiresSeconds=120;
        if(m.result==LIVE_SHOP_OK)
        {
            if(!r.count || r.count>LIVE_SHOP_CART_LIMIT) m.result=LIVE_SHOP_INVALID;
            for(DWORD i=0;i<r.count && m.result==LIVE_SHOP_OK;++i)
                if(!GLItemMan::GetInstance().GetItem(r.items[i].sItemID)) m.result=LIVE_SHOP_INVALID;
        }
        m.topupCost=r.topupCost; m.onlineCost=r.onlineCost; m.topup=r.topup; m.online=r.online; m.units=r.units; m.gift=r.gift;
        StringCchCopyA(m.recipient,_countof(m.recipient),r.recipient);
        s.firstCommitReady=false;
        if(m.result==LIVE_SHOP_OK)
        {
            s.activeOrder=r.order; StringCchCopyA(s.recipient,_countof(s.recipient),r.recipient);
            s.firstCommitReady=NonzeroGuid(r.order) && r.recipient[0]!=0;
        }
        GLAgentServer::GetInstance().SENDTOCLIENT(p->m_dwClientID,&m);
    }
    else if(r.operation==LIVE_SHOP_DB_COMMIT)
    {
        if(r.result!=LIVE_SHOP_STORAGE && r.result!=LIVE_SHOP_BUSY) s.uncertain=false;
        if(r.result==LIVE_SHOP_OK)
        {
            s.activeOrder=r.order; s.gift=r.gift!=FALSE;
            StringCchCopyA(s.recipient,_countof(s.recipient),r.recipient);
            if(r.gift && s.recipientCharacter)
            {
                GLCharAG* pRecip = GLAgentServer::GetInstance().GetCharID(s.recipientCharacter);
                if(LiveCharacter(pRecip))
                {
                    NET_CHAT_CTRL_FB NetChatFB;
                    NetChatFB.emType = CHAT_TYPE_GLOBAL;
                    StringCchCopyA(NetChatFB.szName, _countof(NetChatFB.szName), "ItemShop");
                    StringCchPrintfA(NetChatFB.szChatMsg, _countof(NetChatFB.szChatMsg),
                        "\x5B\x49\x74\x65\x6D\x53\x68\x6F\x70\x5D\x20\xA4\xD8\xB3\xE4\xB4\xE9\xC3\xD1\xBA\xA2\xCD\xA7\xA2\xC7\xD1\xAD\xA8\xD2\xA1\x20\x25\x73\x20\x28\x25\x6C\x75\x20\xAA\xD4\xE9\xB9\x29\x20\xA1\xC3\xD8\xB3\xD2\xE0\xBB\xD4\xB4\xAA\xE8\xCD\xA7\x20\x42\x20\xE0\xBE\xD7\xE8\xCD\xC3\xD1\xBA\xA2\xCD\xA7",
                        p->m_szName, r.units);
                    GLAgentServer::GetInstance().SENDTOCLIENT(pRecip->m_dwClientID, &NetChatFB);
                }
            }
        }
        GLMSG::SNET_LIVESHOP_COMMIT_FB m; m.result=r.result; m.order=r.order; m.topupCost=r.topupCost; m.onlineCost=r.onlineCost;
        m.topup=r.topup; m.online=r.online; m.units=r.units; m.gift=r.gift; StringCchCopyA(m.recipient,_countof(m.recipient),r.recipient);
        GLAgentServer::GetInstance().SENDTOCLIENT(p->m_dwClientID,&m);
    }
    return S_OK;
}
void GLGameItemShopServer::RetryAward(Session& session)
{
    session.awardInFlight = false;
    session.awardFailures = (std::min)(session.awardFailures + 1, DWORD(6));
    const ULONGLONG delay = 1000ULL << (session.awardFailures - 1);
    session.awardRetryAt = LiveShopClockMilliseconds() + delay;
}

void GLGameItemShopServer::OnlineTick(GLCharAG* character, float elapsed, bool clientConnected)
{
    if (!OnlineAwardCharacter(character, clientConnected) || !RPARAM::bGameItemShop ||
        !(elapsed > 0.0f) || elapsed > 5.0f)
        return;

    Session& session = GetSession(character);
    session.onlineSeconds += elapsed;
    if (session.awardInFlight || LiveShopClockMilliseconds() < session.awardRetryAt)
        return;

    if (!NonzeroGuid(session.awardJob))
    {
        if (session.onlineSeconds < static_cast<float>(m_awardSeconds))
            return;
        GUID job = {0};
        if (FAILED(CoCreateGuid(&job)))
        {
            RetryAward(session);
            return;
        }
        session.awardJob = job;
        session.awardSeconds = m_awardSeconds;
        session.awardPoints = m_awardPoints;
    }

    SLiveShopDbRequest request;
    request.operation = LIVE_SHOP_DB_AWARD;
    request.job = session.awardJob;
    request.awardSeconds = session.awardSeconds;
    request.awardPoints = session.awardPoints;
    if (Queue(character, session, request))
        session.awardInFlight = true;
    else
        RetryAward(session);
}
