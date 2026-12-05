#pragma once
#include "./GLGameItemShopMsg.h"
#include <map>
#include <set>
class GLCharAG;
struct SLiveShopDbRequest;
struct SLiveShopDbResult;
// Main Agent thread only. Workers send results through its internal queue.
class GLGameItemShopServer
{
    struct GuidLess { bool operator()(const GUID&a,const GUID&b) const { return memcmp(&a,&b,sizeof(GUID))<0; } };
    struct Session
    {
        DWORD user,character,client;
        GUID generation;
        float onlineSeconds;
        ULONGLONG lastRequest;
        GUID activeOrder;
        DWORD recipientUser,recipientCharacter;
        char recipient[CHR_ID_LENGTH];
        bool busy,gift,uncertain,recovered,giftReady;
        bool firstCommitReady; // One use, only after a successful authoritative quote.
        DWORD recoverWaits;
        GUID awardJob;
        DWORD awardSeconds,awardPoints,awardFailures;
        ULONGLONG awardRetryAt;
        bool awardInFlight;
        Session();
    };
    struct Pending
    {
        DWORD gaea,user,character,client,operation;
        GUID generation;
        DWORD receiptOffset,receiptTotal,receiptCapabilities;bool receiptStarted;
        std::set<GUID,GuidLess> receiptIDs;
        Pending() : gaea(0),user(0),character(0),client(0),operation(0),receiptOffset(0),receiptTotal(0),receiptCapabilities(0),receiptStarted(false) { memset(&generation,0,sizeof(generation)); }
    };
    std::map<DWORD,Session> m_sessions;
    std::map<GUID,Pending,GuidLess> m_pending;
    DWORD m_awardSeconds,m_awardPoints;
    Session& GetSession(GLCharAG*);
    bool Queue(GLCharAG*,Session&,SLiveShopDbRequest&);
    void SendFailure(GLCharAG*,DWORD operation,DWORD result,DWORD request=0,const GUID* order=NULL);
    void SyncWallet(GLCharAG*,DWORD topup,DWORD online);
    void RetryAward(Session&);
public:
    static GLGameItemShopServer& GetInstance();
    GLGameItemShopServer();
    HRESULT MsgProcess(NET_MSG_GENERIC*,DWORD gaeaID);
    HRESULT MsgDBResult(NET_MSG_GENERIC*); // INTERNAL queue only, never C2A
    void OnlineTick(GLCharAG*,float elapsed,bool clientConnected);
    void OnDisconnect(DWORD gaeaID);
    void ConfigureOnlineAwards(DWORD seconds,DWORD points);
    void CleanUp();
};
