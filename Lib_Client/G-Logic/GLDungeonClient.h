#pragma once
#include "GLDungeonProtocol.h"
class GLDungeonClient
{
    GLMSG::SNET_JDUNGEON_STATE m_state;
    DWORD m_request,m_entryRequest;
    GUID m_readyRoom;
    SNATIVEID m_readyMap;
    double m_retry,m_remaining,m_requestAge,m_botPause;
    bool m_haveState,m_waiting,m_badProtocol,m_timedOut;
    bool m_entryPending,m_entryAcknowledged,m_readySent;
    GLDungeonClient();
    void ClearReady();
    void PauseAutoBot();
public:
    static GLDungeonClient& Get();
    const GLMSG::SNET_JDUNGEON_STATE& State() const{return m_state;}
    void Send(DWORD dungeon,DWORD action);
    void MsgProcess(NET_MSG_GENERIC* message);
    void FrameMove(float elapsed);
    void Reset();
    bool HasState() const{return m_haveState;}
    bool Waiting() const{return m_waiting;}
    bool BadProtocol() const{return m_badProtocol;}
    bool TimedOut() const{return m_timedOut;}
    DWORD RemainingSeconds() const;
};
