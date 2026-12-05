#pragma once
#include "GLDungeonProtocol.h"
#include <vector>
#include <string>

namespace JDungeon
{
    struct Spawn
    {
        SNATIVEID crow;DWORD count;D3DXVECTOR3 offset;
        Spawn():crow(false),count(0),offset(0,0,0){}
    };
    struct Wave
    {
        DWORD delay,timeLimit;float spread;std::vector<Spawn> spawns;
        Wave():delay(5),timeLimit(300),spread(10.f){}
    };
    struct Definition
    {
        DWORD id,minLevel,memberLimit,minMembers,dailyLimit,duration,exitDelay,rewardPoints;
        SNATIVEID baseMap,exitMap;DWORD entryGate,exitGate;bool afterClear;
        char name[64];std::vector<Wave> waves;
        Definition():id(0),minLevel(1),memberLimit(MaxMembers),minMembers(1),dailyLimit(3),duration(1800),exitDelay(30),rewardPoints(10),baseMap(false),exitMap(false),entryGate(0),exitGate(0),afterClear(true)
        { memset(name,0,sizeof(name)); }
    };
    class Config
    {
        bool m_attempted,m_loaded;DWORD m_fingerprint;std::vector<Definition> m_definitions;std::string m_serverKey;
    public:
        Config():m_attempted(false),m_loaded(false),m_fingerprint(0),m_serverKey("juver-agent0"){}
        static Config& Get();
        bool Load();
        bool Loaded() const { return m_loaded; }
        DWORD Fingerprint() const { return m_fingerprint; }
        const std::string& ServerKey() const { return m_serverKey; }
        const std::vector<Definition>& All() const { return m_definitions; }
        const Definition* Find(DWORD id) const;
    };
}
