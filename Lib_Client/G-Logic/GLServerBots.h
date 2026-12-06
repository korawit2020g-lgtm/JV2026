#pragma once

#include <map>
#include <string>
#include <vector>
#include "./GLCharData.h"

class GLChar;

// All methods run on the existing Field game thread. Network/DB threads enqueue
// their requests through the normal game-message dispatcher.
class GLServerBots
{
public:
    enum { MAX_BOTS = 100, SYNTHETIC_CHARACTER_BASE = 0xd0000000u,
        DETACHED_CLIENT_BASE = 0xe0000000u };
    enum Mode { STANDING = 0, HUNTING = 1, EVENT_PVP = 2 };
    static GLServerBots& GetInstance();
    static bool IsSyntheticCharacterID(DWORD id);
    static bool IsDetachedClientID(DWORD id);

    bool ExecuteAdminCommand(GLChar* gm, const char* text, std::string& reply);
    bool ArmOffline(GLChar* actor, bool hunting, DWORD request, std::string& error);
    bool ConfirmOfflineArm(GLChar* actor, BYTE mode, DWORD request);
    bool CancelOffline(GLChar* actor, DWORD request = 0);
    bool OnClientDisconnected(GLChar* actor);
    GLChar* FindOffline(DWORD userID, DWORD characterID);
    bool IsOffline(DWORD gaeaID) const;
    bool IsSyntheticGaea(DWORD gaeaID) const;
    void OnActorRemoved(GLChar* actor);
    void FrameMove(float elapsed);
    void Reset();
    size_t BotCount() const;

private:
    struct Actor
    {
        DWORD gaeaID, characterID, userID, request;
        ULONGLONG armedAt;
        bool synthetic, offlineArmed, detached, hunting;
        Actor() : gaeaID(GAEAID_NULL), characterID(0), userID(0),
            request(0), armedAt(0), synthetic(false), offlineArmed(false), detached(false), hunting(false) {}
    };
    struct Preset
    {
        SNATIVEID map;
        D3DXVECTOR3 position;
        bool hasPoint;
        unsigned partySize;
        unsigned guildRank, team;
        Mode mode;
        std::string guild;
        std::map<unsigned, SNATIVEID> equipment;
        std::map<DWORD, WORD> skills;
        bool cloneStats;
        SCHARSTATS stats;
        Preset() : map(NATIVEID_NULL()), position(0,0,0), hasPoint(false),
            partySize(1), guildRank(0), team(0), mode(STANDING), cloneStats(false) {}
    };
    std::map<DWORD, Actor> m_actors;
    std::map<DWORD, Preset> m_presets;
    std::vector<DWORD> m_ownedGuilds;
    DWORD m_nameSequence;
    GLServerBots();
    bool Spawn(GLChar* gm, Preset& preset, unsigned count, unsigned classIndex,
        unsigned level, unsigned school, std::string& reply);
    bool MakeParties(const std::vector<DWORD>& actors, unsigned partySize, std::string& error);
    bool MakeGuild(const std::vector<DWORD>& actors, const std::string& name, unsigned rank, std::string& error);
    void SetMode(GLChar* actor, Mode mode);
};
