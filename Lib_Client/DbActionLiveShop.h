#pragma once
#include "../Lib_Network/s_CDbAction.h"
#include "./G-Logic/GLGameItemShopMsg.h"

enum ELiveShopDbOperation { LIVE_SHOP_DB_CATALOG=1,LIVE_SHOP_DB_QUOTE=2,LIVE_SHOP_DB_COMMIT=3,LIVE_SHOP_DB_AWARD=4,LIVE_SHOP_DB_RECOVER=5,LIVE_SHOP_DB_ADMIN=6 };
struct SLiveShopDbRequest
{
    DWORD operation,client,user,character,recipientUser,recipientCharacter,request;
    GUID job,order,generation;
    DWORD readyFields;
    BOOL gift,recipientOnline;
    char buyerAccount[USR_ID_LENGTH+1],recipient[CHAR_SZNAME];
    DWORD count,awardSeconds,awardPoints;
    SLiveShopCartLine lines[LIVE_SHOP_CART_LIMIT];
    DWORD adminAction,adminIndex,adminMain,adminSub,adminPrice,adminStock,adminCategory,adminShopType;
    char adminName[GAME_ITEM_SHOP_NAME_SIZE];
    SLiveShopDbRequest();
};
// Accepted solely from CAgentServer::InsertMsg's trusted DB path.
struct SLiveShopDbResult
{
    NET_MSG_GENERIC nmg;
    GUID job,order;
    DWORD operation,request,result,topup,online,topupCost,onlineCost,units;
    BOOL gift,first,last;
    char recipient[CHAR_SZNAME];
    DWORD count,capabilities,receiptOffset,receiptTotal;
    SLiveShopReceipt receipts[LIVE_SHOP_RECEIPT_CHUNK];
    SGAME_ITEM_SHOP_DATA items[LIVE_SHOP_CATALOG_CHUNK];
    SLiveShopDbResult();
};
class CLiveShopDbAction : public CDbAction
{
    SLiveShopDbRequest m_request;
public:
    explicit CLiveShopDbAction(const SLiveShopDbRequest&);
    virtual int Execute(CServer*);
};
