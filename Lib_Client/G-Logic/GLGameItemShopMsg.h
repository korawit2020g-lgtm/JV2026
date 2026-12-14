#pragma once
#include "../../Lib_Network/s_NetGlobal.h"
#include "./GLGameItemShopDef.h"

// Pointer-free, fixed-width protocol. Account/character identity, price and wallet
// selection are never accepted from the purchasing client.
enum { LIVE_SHOP_VERSION=1, LIVE_SHOP_CART_LIMIT=10, LIVE_SHOP_CATALOG_CHUNK=40, LIVE_SHOP_RECEIPT_CHUNK=8, LIVE_SHOP_RECEIPT_LIMIT=20 };
enum { LIVE_SHOP_CAP_GIFT_READY=1 };
enum ELiveShopResult
{
    LIVE_SHOP_OK=0, LIVE_SHOP_INVALID=1, LIVE_SHOP_STORAGE=2,
    LIVE_SHOP_OFFLINE=3, LIVE_SHOP_GIFT_CASH_ONLY=4, LIVE_SHOP_STOCK=5,
    LIVE_SHOP_FUNDS=6, LIVE_SHOP_CHANGED=7, LIVE_SHOP_EXPIRED=8,
    LIVE_SHOP_BUSY=9, LIVE_SHOP_CONFIRM_NAME=10, LIVE_SHOP_DISABLED=11, LIVE_SHOP_GIFT_PENDING=12
};
struct SLiveShopCartLine
{
    DWORD index, quantity;
    SLiveShopCartLine() : index(0),quantity(0) {}
};
inline bool LiveShopValidCart(DWORD count,const SLiveShopCartLine* lines)
{
    if(!lines || !count || count>LIVE_SHOP_CART_LIMIT) return false;
    DWORD total=0;
    for(DWORD i=0;i<count;++i)
    {
        if(!lines[i].index || !lines[i].quantity || lines[i].quantity>LIVE_SHOP_CART_LIMIT) return false;
        total+=lines[i].quantity;
        if(total>LIVE_SHOP_CART_LIMIT) return false;
        for(DWORD j=0;j<i;++j) if(lines[j].index==lines[i].index) return false;
    }
    return true;
}
inline ULONGLONG LiveShopClockMilliseconds()
{
    LARGE_INTEGER now,frequency;
    if(QueryPerformanceCounter(&now) && QueryPerformanceFrequency(&frequency) && frequency.QuadPart>0)
        return (ULONGLONG)(now.QuadPart/frequency.QuadPart)*1000ULL+(ULONGLONG)(now.QuadPart%frequency.QuadPart)*1000ULL/(ULONGLONG)frequency.QuadPart;
    return GetTickCount();
}
#pragma pack(push,1)
struct SLiveShopReceipt
{
    GUID order;
    DWORD units,topupCost,onlineCost;
    BOOL gift;
    char recipient[CHR_ID_LENGTH],committedUTC[20];
    SLiveShopReceipt():units(0),topupCost(0),onlineCost(0),gift(FALSE)
    {memset(&order,0,sizeof(order));memset(recipient,0,sizeof(recipient));memset(committedUTC,0,sizeof(committedUTC));}
};
namespace GLMSG
{
    struct SNET_LIVESHOP_RECOVER
    {
        NET_MSG_GENERIC nmg;DWORD version,request;
        SNET_LIVESHOP_RECOVER():version(LIVE_SHOP_VERSION),request(0)
        {nmg.dwSize=sizeof(*this);nmg.nType=NET_MSG_GCTRL_LIVESHOP_RECOVER;}
    };
    struct SNET_LIVESHOP_RECEIPTS
    {
        NET_MSG_GENERIC nmg;DWORD version,request,result,capabilities,offset,total,count;
        SLiveShopReceipt receipts[LIVE_SHOP_RECEIPT_CHUNK];
        SNET_LIVESHOP_RECEIPTS():version(LIVE_SHOP_VERSION),request(0),result(LIVE_SHOP_STORAGE),capabilities(0),offset(0),total(0),count(0)
        {nmg.dwSize=sizeof(*this);nmg.nType=NET_MSG_GCTRL_LIVESHOP_RECEIPTS;}
    };
    struct SNET_LIVESHOP_OPEN
    {
        NET_MSG_GENERIC nmg;
        DWORD version,request;
        SNET_LIVESHOP_OPEN() : version(LIVE_SHOP_VERSION),request(0)
        { nmg.dwSize=sizeof(*this); nmg.nType=NET_MSG_GCTRL_LIVESHOP_OPEN; }
    };
    struct SNET_LIVESHOP_QUOTE
    {
        NET_MSG_GENERIC nmg;
        DWORD version,request;
        BOOL gift;
        char recipient[CHR_ID_LENGTH];
        DWORD count;
        SLiveShopCartLine lines[LIVE_SHOP_CART_LIMIT];
        SNET_LIVESHOP_QUOTE() : version(LIVE_SHOP_VERSION),request(0),gift(FALSE),count(0)
        { memset(recipient,0,sizeof(recipient)); nmg.dwSize=sizeof(*this); nmg.nType=NET_MSG_GCTRL_LIVESHOP_QUOTE; }
    };
    struct SNET_LIVESHOP_COMMIT
    {
        NET_MSG_GENERIC nmg;
        DWORD version;
        GUID order;
        char confirmedRecipient[CHR_ID_LENGTH];
        SNET_LIVESHOP_COMMIT() : version(LIVE_SHOP_VERSION)
        { memset(&order,0,sizeof(order)); memset(confirmedRecipient,0,sizeof(confirmedRecipient)); nmg.dwSize=sizeof(*this); nmg.nType=NET_MSG_GCTRL_LIVESHOP_COMMIT; }
    };
    struct SNET_LIVESHOP_CATALOG
    {
        NET_MSG_GENERIC nmg;
        DWORD request,result;
        BOOL first,last;
        DWORD topup,online,count;
        SGAME_ITEM_SHOP_DATA items[LIVE_SHOP_CATALOG_CHUNK];
        SNET_LIVESHOP_CATALOG() : request(0),result(LIVE_SHOP_STORAGE),first(TRUE),last(TRUE),topup(0),online(0),count(0)
        { nmg.dwSize=sizeof(*this); nmg.nType=NET_MSG_GCTRL_LIVESHOP_CATALOG; }
    };
    struct SNET_LIVESHOP_QUOTE_FB
    {
        NET_MSG_GENERIC nmg;
        DWORD request,result;
        GUID order;
        DWORD expiresSeconds,topupCost,onlineCost,topup,online,units;
        BOOL gift;
        char recipient[CHR_ID_LENGTH];
        SNET_LIVESHOP_QUOTE_FB() : request(0),result(LIVE_SHOP_STORAGE),expiresSeconds(0),topupCost(0),onlineCost(0),topup(0),online(0),units(0),gift(FALSE)
        { memset(&order,0,sizeof(order)); memset(recipient,0,sizeof(recipient)); nmg.dwSize=sizeof(*this); nmg.nType=NET_MSG_GCTRL_LIVESHOP_QUOTE_FB; }
    };
    struct SNET_LIVESHOP_COMMIT_FB
    {
        NET_MSG_GENERIC nmg;
        DWORD result;
        GUID order;
        DWORD topupCost,onlineCost,topup,online,units;
        BOOL gift;
        char recipient[CHR_ID_LENGTH];
        SNET_LIVESHOP_COMMIT_FB() : result(LIVE_SHOP_STORAGE),topupCost(0),onlineCost(0),topup(0),online(0),units(0),gift(FALSE)
        { memset(&order,0,sizeof(order)); memset(recipient,0,sizeof(recipient)); nmg.dwSize=sizeof(*this); nmg.nType=NET_MSG_GCTRL_LIVESHOP_COMMIT_FB; }
    };
    enum ELiveShopAdminAction { LIVESHOP_ADMIN_ADD=1, LIVESHOP_ADMIN_EDIT=2, LIVESHOP_ADMIN_DEL=3 };
    struct SNET_LIVESHOP_ADMIN
    {
        NET_MSG_GENERIC nmg;
        DWORD version,action;
        DWORD index,mainID,subID,price,stock,category,shopType;
        char itemName[GAME_ITEM_SHOP_NAME_SIZE];
        SNET_LIVESHOP_ADMIN() : version(LIVE_SHOP_VERSION),action(0),index(0),mainID(0),subID(0),price(0),stock(0),category(0),shopType(1)
        { memset(itemName,0,sizeof(itemName)); nmg.dwSize=sizeof(*this); nmg.nType=NET_MSG_GCTRL_LIVESHOP_ADMIN; }
    };
}
#pragma pack(pop)
inline bool LiveShopValidReceipt(const SLiveShopReceipt& r)
{
    static const GUID zero={0};
    if(memcmp(&r.order,&zero,sizeof(GUID))==0 || !r.units || r.units>LIVE_SHOP_CART_LIMIT ||
       r.topupCost>2147483647UL || r.onlineCost>2147483647UL || (r.gift!=FALSE && r.gift!=TRUE) ||
       (r.gift && r.onlineCost) || !r.recipient[0] || !memchr(r.recipient,0,sizeof(r.recipient)) ||
       r.committedUTC[19]!=0) return false;
    for(int i=0;i<19;++i)
    {
        if(i==4 || i==7){if(r.committedUTC[i]!='-')return false;}
        else if(i==10){if(r.committedUTC[i]!=' ')return false;}
        else if(i==13 || i==16){if(r.committedUTC[i]!=':')return false;}
        else if(r.committedUTC[i]<'0' || r.committedUTC[i]>'9')return false;
    }
    const char* t=r.committedUTC;
    const int month=(t[5]-'0')*10+t[6]-'0',day=(t[8]-'0')*10+t[9]-'0';
    return month>=1 && month<=12 && day>=1 && day<=31 &&
        (t[11]-'0')*10+t[12]-'0'<24 && (t[14]-'0')*10+t[15]-'0'<60 && (t[17]-'0')*10+t[18]-'0'<60;
}
static_assert(sizeof(GLMSG::SNET_LIVESHOP_RECEIPTS)<=NET_DATA_BUFSIZE,"receipts exceed packet limit");
static_assert(sizeof(SGAME_ITEM_SHOP_DATA)==28,"shop catalog wire record must contain seven DWORDs");
static_assert(sizeof(GLMSG::SNET_LIVESHOP_CATALOG)<=NET_DATA_BUFSIZE,"catalog exceeds packet limit");
