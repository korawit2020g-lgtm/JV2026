#pragma once
#include "GLDungeonConfig.h"
#include <map>
#include <set>
struct SCHARDATA2;
class GLLandMan;

// Field owns native map/crow pointers. Agent owns admission, quota and rewards.
// Every command/ack carries a room GUID so reused native SIDs cannot accept stale work.
class GLDungeonField
{
    struct Room
    {
        GUID epoch,token;DWORD dungeon,phase,wave;SNATIVEID base,instance,exitMap;
        DWORD exitGate;D3DXVECTOR3 entryPosition,exitPosition;
        std::vector<JDungeon::Member> members;std::vector<DWORD> crows;
        std::map<DWORD,DWORD> crowWaves;std::map<DWORD,double> waveStarted;double nextWaveAt;
        std::map<DWORD,bool> ready;
        std::map<DWORD,std::pair<DWORD,DWORD> > pendingReady;
        std::set<DWORD> dropping;
        double elapsed,waveElapsed,remaining,reportAt,lastHeartbeat,createdAt;bool spawned,completed,closing;
        Room():dungeon(0),phase(JDungeon::Creating),wave(0),base(false),instance(false),exitMap(false),exitGate(0),entryPosition(0,0,0),exitPosition(0,0,0),nextWaveAt(0),elapsed(0),waveElapsed(0),remaining(0),reportAt(0),lastHeartbeat(0),createdAt(0),spawned(false),completed(false),closing(false)
        {memset(&epoch,0,sizeof(epoch));memset(&token,0,sizeof(token));}
    };
    std::map<DWORD,Room> m_rooms;
    GUID m_epoch,m_pendingEpoch;double m_clock;
    GLDungeonField():m_clock(0){memset(&m_epoch,0,sizeof(m_epoch));memset(&m_pendingEpoch,0,sizeof(m_pendingEpoch));}
    bool Prepare(const GLMSG::SNET_JDUNGEON_COMMAND& command);
    bool MoveMember(Room& room,DWORD character,bool exit);
    bool SpawnWave(Room& room);
    void Report(const Room& room);
    void Ack(const Room& room,DWORD operation,DWORD character,bool success,DWORD result);
    void EpochAck();
    void CloseRoom(Room& room,DWORD reason);
    void Finish(Room& room,bool completed,DWORD reason);
    void Evacuate(Room& room);
    DWORD CountAlive(const Room& room) const;
public:
    static GLDungeonField& Get();
    bool Owns(SNATIVEID map) const;
    bool CanDelete(SNATIVEID map) const;
    bool IsMember(DWORD character,SNATIVEID map) const;
    HRESULT MsgProcess(NET_MSG_GENERIC* message,DWORD client,DWORD gaea);
    void FrameMove(float elapsed);
    void Reset();
    void BeforeDelete(SNATIVEID map);
    void SanitizeSave(SCHARDATA2& data) const;
    bool RequestResetQuota(DWORD character,DWORD dungeon);
};
