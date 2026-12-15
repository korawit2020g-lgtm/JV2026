#include "stdafx.h"
#include "./GLServerBots.h"
#include "../../Lib_Engine/DxCommon/GLThaiLog.h"
#include "./GLDungeonField.h"
#include "./GLGaeaServer.h"
#include "./GLAutoPilotS.h"
#include "./GLAutoQuestS.h"
#include "./GLAutoQuestIndex.h"
#include "./GLSkill.h"
#include "./GLItemMan.h"
#include "./UserTypeDefine.h"
#include "./GLServerBotEvents.h"
#include "./GLServerBotMsg.h"
#include "./GLFieldOfflineState.h"
#include "./GLAutoPilotClock.h"
#include "./GLBotCombatDriver.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <memory>
#include <sstream>

namespace
{
    bool Number(const std::string& value, unsigned low, unsigned high, unsigned& result)
    {
        if (value.empty() || value.find_first_not_of("0123456789") != std::string::npos) return false;
        char* end = NULL;
        const unsigned long n = strtoul(value.c_str(), &end, 10);
        if (!end || *end || n < low || n > high) return false;
        result = static_cast<unsigned>(n);
        return true;
    }
    bool Coordinate(const std::string& value, float& result)
    {
        char* end = NULL;
        const double n = strtod(value.c_str(), &end);
        if (value.empty() || !end || *end || !std::isfinite(n) || fabs(n)>10000000.0) return false;
        result = static_cast<float>(n);
        return true;
    }
    GLChar* FindActor(DWORD gaea, DWORD character)
    {
        GLChar* actor = GLGaeaServer::GetInstance().GetChar(gaea);
        return actor && actor->m_dwCharID == character ? actor : NULL;
    }
    void GenerateUniqueClubMark(unsigned seed, DWORD outMark[EMCLUB_MARK_SX * EMCLUB_MARK_SY])
    {
        static const DWORD kBg[16] = {
            0xFF8B0000, 0xFF0B3D91, 0xFF006400, 0xFF4B0082,
            0xFFB85D00, 0xFF006064, 0xFF880E4F, 0xFF1B1B2F,
            0xFF2E4053, 0xFF7B241C, 0xFF145A32, 0xFF512E5F,
            0xFF7E5109, 0xFF154360, 0xFF4A235A, 0xFF641E16
        };
        static const DWORD kFg[16] = {
            0xFFFFD700, 0xFF00E5FF, 0xFF76FF03, 0xFFFF80AB,
            0xFFFFFFFF, 0xFFFFEA00, 0xFF69F0AE, 0xFFFFAB40,
            0xFF40C4FF, 0xFFFFD180, 0xFFB388FF, 0xFF80D8FF,
            0xFFFFF59D, 0xFFA7FFEB, 0xFFFF8A80, 0xFFCCFF90
        };
        const DWORD bg = kBg[seed % 16];
        const DWORD fg = kFg[(seed * 5 + (seed / 16)) % 16];
        const DWORD border = 0xFFE0E0E0;
        const unsigned pat = seed % 8;
        for (int y = 0; y < EMCLUB_MARK_SY; ++y)
        {
            for (int x = 0; x < EMCLUB_MARK_SX; ++x)
            {
                DWORD col = bg;
                if (x == 0 || y == 0 || x == EMCLUB_MARK_SX - 1 || y == EMCLUB_MARK_SY - 1)
                {
                    col = border;
                }
                else
                {
                    const int dx = abs(x * 2 - (EMCLUB_MARK_SX - 1));
                    const int dy = abs(y * 2 - (EMCLUB_MARK_SY - 1));
                    bool draw = false;
                    if (pat == 0) draw = (dx <= 2 || dy <= 1); // Cross
                    else if (pat == 1) draw = (dx + dy <= 8); // Diamond
                    else if (pat == 2) draw = (abs(dx - dy) <= 2); // X-Blade
                    else if (pat == 3) draw = (y == 3 || y == 7 || (y >= 3 && y <= 7 && (x == 4 || x == 11))); // Crest
                    else if (pat == 4) draw = (dx + dy >= 6 && dx + dy <= 10); // Hollow Shield
                    else if (pat == 5) draw = (y >= 4 && ((x == 3 || x == 7 || x == 8 || x == 12) || y == 8)); // Crown
                    else if (pat == 6) draw = ((x + y) % 3 == 0); // Diagonal Stripes
                    else draw = (dx <= 4 && dy <= 3 && (dx == 4 || dy == 3 || (dx <= 1 && dy <= 1))); // Bullseye
                    if (draw) col = fg;
                }
                outMark[y * EMCLUB_MARK_SX + x] = col;
            }
        }
    }
    void MirrorGuild(const GLCLUB& guild, bool active)
    {
        GLMSG::SNET_FAKEAI_GUILD_STATE message;
        message.guildID=guild.m_dwID; message.masterCharID=guild.m_dwMasterID;
        message.rank=guild.m_dwRank; message.markVersion=guild.m_dwMarkVER;
        StringCchCopy(message.name,CHAR_SZNAME,guild.m_szName);
        StringCchCopy(message.masterName,CHAR_SZNAME,guild.m_szMasterName);
        memcpy(message.aryMark, guild.m_aryMark, sizeof(message.aryMark));
        message.active=active?1:0;
        GLGaeaServer::GetInstance().SENDTOAGENT(&message);
    }
}

GLServerBots::GLServerBots() : m_nameSequence(0), m_groupSequence(0) {}
GLServerBots& GLServerBots::GetInstance() { static GLServerBots value; return value; }
bool GLServerBots::IsSyntheticCharacterID(DWORD id) { return (id & 0xf0000000u)==SYNTHETIC_CHARACTER_BASE; }
bool GLServerBots::IsDetachedClientID(DWORD id) { return (id & 0xf0000000u)==DETACHED_CLIENT_BASE; }
size_t GLServerBots::BotCount() const
{
    size_t count=0;
    for (std::map<DWORD,Actor>::const_iterator i=m_actors.begin();i!=m_actors.end();++i)
        if (i->second.synthetic) ++count;
    return count;
}
bool GLServerBots::IsSyntheticGaea(DWORD gaea) const
{
    GLChar* actor=GLGaeaServer::GetInstance().GetChar(gaea);
    return actor && IsSyntheticCharacterID(actor->m_dwCharID);
}
bool GLServerBots::IsDuelBot(DWORD gaea) const
{
    std::map<DWORD,Actor>::const_iterator it=m_actors.find(gaea);
    return it!=m_actors.end() && it->second.synthetic && it->second.brain.behavior==BOT_BEHAVIOR_DUEL;
}
bool GLServerBots::IsOffline(DWORD gaea) const
{
    GLFieldOfflineState::State state;
    if (GLFieldOfflineState::GetRegistry().Get(gaea, state) && state.disconnected &&
        FindActor(gaea,state.character)!=NULL)
        return true;
    std::map<DWORD,Actor>::const_iterator i=m_actors.find(gaea);
    return i!=m_actors.end() && i->second.detached && !i->second.synthetic &&
        FindActor(gaea,i->second.characterID)!=NULL;
}
GLChar* GLServerBots::FindOffline(DWORD user, DWORD character)
{
    for (std::map<DWORD,Actor>::iterator i=m_actors.begin();i!=m_actors.end();++i)
        if (!i->second.synthetic && i->second.detached && i->second.userID==user &&
            (!character || i->second.characterID==character)) return FindActor(i->first,i->second.characterID);
    return NULL;
}
bool GLServerBots::ArmOffline(GLChar* actor, bool hunting, DWORD request, std::string& error)
{
    if(actor&&GLDungeonField::Get().Owns(actor->m_sMapID)){error="\xA1\xC3\xD8\xB3\xD2\xCD\xCD\xA1\xA8\xD2\xA1\xB4\xD1\xB9\xE0\xA8\xD5\xE9\xC2\xB9\xA1\xE8\xCD\xB9\xE3\xAA\xE9\xE2\xCB\xC1\xB4\xCD\xCD\xBF\xE4\xC5\xB9\xEC";return false;}
    if (!request || !actor || !actor->GetUserID() || IsSyntheticCharacterID(actor->m_dwCharID) || !actor->IsValidBody() ||
        !actor->m_pLandMan || actor->m_sPMarket.IsOpen()) { error="\xE4\xC1\xE8\xCA\xD2\xC1\xD2\xC3\xB6\xE3\xAA\xE9\xE2\xCB\xC1\xB4\xCD\xCD\xBF\xE4\xC5\xB9\xEC\xE4\xB4\xE9\xE3\xB9\xCA\xB6\xD2\xB9\xD0\xBB\xD1\xA8\xA8\xD8\xBA\xD1\xB9\x20\x28\xB5\xC3\xC7\xA8\xCA\xCD\xBA\xA1\xD2\xC3\xB5\xD1\xE9\xA7\xC3\xE9\xD2\xB9\x2F\xAA\xD5\xC7\xD4\xB5\x29"; return false; }
    if (!GLAutoQuestIndex::IsNormalPlayableMap(actor->m_pLandMan)) { error="\xE1\xC1\xBE\xA1\xD4\xA8\xA1\xC3\xC3\xC1\x2F\x50\x56\x50\x20\xB9\xD5\xE9\xE4\xC1\xE8\xCD\xB9\xD8\xAD\xD2\xB5\xE3\xCB\xE9\xE3\xAA\xE9\xE2\xCB\xC1\xB4\xCD\xCD\xBF\xE4\xC5\xB9\xEC"; return false; }
    if (!actor->m_pAutoPilot || (hunting && !actor->m_pAutoPilot->CanContinueOfflineHunt() && !actor->m_pAutoPilot->EnsureQuotaForOfflineAutoQuest()))
    { error="\xA1\xC3\xD8\xB3\xD2\xE0\xBB\xD4\xB4\xBA\xCD\xB7\xCB\xC3\xD7\xCD\xC1\xD5\xA4\xD4\xC7\xCD\xCD\xE2\xB5\xE9\xE0\xA4\xC7\xCA\xE1\xC5\xD0\xC2\xD1\xA7\xC1\xD5\xE2\xA4\xC7\xB5\xE9\xD2\xE0\xC7\xC5\xD2\xBA\xCD\xB7\xA4\xA7\xE0\xCB\xC5\xD7\xCD"; return false; }
    if (m_actors.find(actor->m_dwGaeaID) != m_actors.end())
    { error="\xC1\xD5\xA4\xD3\xA2\xCD\xE2\xCB\xC1\xB4\xCD\xCD\xBF\xE4\xC5\xB9\xEC\xA4\xE9\xD2\xA7\xCD\xC2\xD9\xE8\x20\xA1\xC3\xD8\xB3\xD2\xA1\xB4\xC2\xA1\xE0\xC5\xD4\xA1\xA1\xE8\xCD\xB9"; return false; }
    Actor state;
    state.request=request; state.armedAt=GLAutoBotClock::Milliseconds();
    state.gaeaID=actor->m_dwGaeaID; state.characterID=actor->m_dwCharID; state.userID=actor->GetUserID();
    state.offlineArmed=false; state.hunting=hunting;
    m_actors[state.gaeaID]=state;
    GLMSG::SNET_OFFLINE_AGENT_STATE update;
    update.dwGaeaID=actor->m_dwGaeaID; update.dwUserID=actor->GetUserID(); update.dwCharID=actor->m_dwCharID;
    update.mode=hunting?1:2; update.request=request;
    GLGaeaServer::GetInstance().SENDTOAGENT(actor->m_dwClientID,&update);
    error=hunting?"\xE0\xB5\xC3\xD5\xC2\xC1\xE0\xA2\xE9\xD2\xCA\xD9\xE8\xE2\xCB\xC1\xB4\xBA\xCD\xB7\xCD\xCD\xBF\xE4\xC5\xB9\xEC\xE1\xC5\xE9\xC7\x20\x28\xC3\xD1\xB9\xBA\xCD\xB7\x2F\xCD\xCD\xE2\xB5\xE9\xE0\xA4\xC7\xCA\xB5\xE8\xCD\xCD\xD1\xB5\xE2\xB9\xC1\xD1\xB5\xD4\x29":"\xE0\xB5\xC3\xD5\xC2\xC1\xE0\xA2\xE9\xD2\xCA\xD9\xE8\xE2\xCB\xC1\xB4\x20\x41\x46\x4B\x20\xCD\xCD\xBF\xE4\xC5\xB9\xEC\xE1\xC5\xE9\xC7\x20\x28\xE0\xA1\xE7\xBA\xE0\xC7\xC5\xD2\x2F\xE1\xB5\xE9\xC1\xCD\xCD\xB9\xE4\xC5\xB9\xEC\xCA\xD9\xA7\xCA\xD8\xB4\x20\x31\x32\x20\xAA\xC1\x2E\x29";
    return true;
}
bool GLServerBots::ConfirmOfflineArm(GLChar* actor, BYTE mode, DWORD request)
{
    if (!actor || (mode != 1 && mode != 2)) return false;
    auto found=m_actors.find(actor->m_dwGaeaID);
    if (found==m_actors.end() || found->second.synthetic ||
        found->second.characterID!=actor->m_dwCharID || found->second.userID!=actor->GetUserID() ||
        found->second.request!=request || found->second.hunting!=(mode==1)) return false;
    if (found->second.offlineArmed) return true;
    if (found->second.detached || GLAutoBotClock::Milliseconds()-found->second.armedAt>=15000) return false;
    if (mode==1 && (!actor->m_pAutoPilot || !actor->m_pAutoPilot->CanContinueOfflineHunt())) return false;

    GLFieldOfflineState::State state;
    state.gaea=actor->m_dwGaeaID; state.client=actor->m_dwClientID;
    state.user=actor->GetUserID(); state.character=actor->m_dwCharID;
    state.request=request; state.mode=mode;
    if (!GLFieldOfflineState::GetRegistry().Confirm(state)) return false;
    found->second.offlineArmed=true;
    if (mode==2) actor->m_pAutoPilot->StopForOfflineAFK();
    return true;
}
bool GLServerBots::CancelOffline(GLChar* actor, DWORD request)
{
    if (!actor || IsSyntheticCharacterID(actor->m_dwCharID)) return false;
    std::map<DWORD,Actor>::iterator i=m_actors.find(actor->m_dwGaeaID);
    if (i==m_actors.end() || i->second.characterID!=actor->m_dwCharID) return true;
    if (request && request!=i->second.request) return false;
    GLFieldOfflineState::GetRegistry().Clear(actor->m_dwGaeaID,actor->GetUserID(),actor->m_dwCharID,i->second.request);
    GLMSG::SNET_OFFLINE_AGENT_STATE update;
    update.dwGaeaID=actor->m_dwGaeaID; update.dwUserID=actor->GetUserID(); update.dwCharID=actor->m_dwCharID;
    update.request=i->second.request;
    GLGaeaServer::GetInstance().SENDTOAGENT(actor->m_dwClientID,&update);
    if (actor->m_pAutoPilot) actor->m_pAutoPilot->SetOfflineHunt(false);
    m_actors.erase(i);
    return true;
}
bool GLServerBots::OnClientDisconnected(GLChar* actor)
{
    if (!actor) return false;
    std::map<DWORD,Actor>::iterator i=m_actors.find(actor->m_dwGaeaID);
    if (i==m_actors.end() || i->second.characterID!=actor->m_dwCharID ||
        !i->second.offlineArmed || i->second.synthetic) return false;
    if (i->second.detached) return true;
    if (!GLFieldOfflineState::GetRegistry().Retain(actor->m_dwGaeaID,actor->m_dwClientID,
        actor->GetUserID(),actor->m_dwCharID)) return false;
    if (!GLGaeaServer::GetInstance().DetachOfflinePC(actor)) return false;
    i->second.detached=true;
    i->second.detachedAt=GLAutoBotClock::Milliseconds();
    CDebugSet::ToFileWithTime("_offline_mode.txt", "[OFFLINE-DETACH] char=%s(%u) mode=%s autoQuest=%d map=(%u,%u)", actor->m_szName, actor->m_dwCharID, i->second.hunting ? "HUNT" : "AFK", (actor->m_pAutoQuest && actor->m_pAutoQuest->IsActive()) ? 1 : 0, actor->m_sMapID.wMainID, actor->m_sMapID.wSubID);
    GLThaiLog::LogOfflineMode("DETACH", actor->m_dwCharID, actor->m_szName, i->second.hunting, (actor->m_pAutoQuest && actor->m_pAutoQuest->IsActive()), actor->m_sMapID.wMainID, actor->m_sMapID.wSubID, actor->m_llPlayTime, actor->m_llPlayPoint);
    if (i->second.hunting && actor->m_pAutoPilot->CanContinueOfflineHunt()) actor->m_pAutoPilot->SetOfflineHunt(true);
    else
    {
        i->second.hunting=false;
        actor->m_pAutoPilot->StopForOfflineAFK();
        actor->ResetAction();
        GLMSG::SNETPC_GOTO stop;
        stop.vCurPos=actor->GetPosition(); stop.vTarPos=actor->GetPosition(); stop.dwActState=0;
        actor->ServerBotAction(reinterpret_cast<NET_MSG_GENERIC*>(&stop));
    }
    return true;
}
void GLServerBots::SetMode(GLChar* actor, Mode mode)
{
    if (!actor || !actor->m_pAutoPilot || !IsSyntheticCharacterID(actor->m_dwCharID)) return;
    actor->m_pAutoPilot->SetServerControlled(mode!=STANDING,mode==EVENT_PVP,100.0f);
    if (mode==STANDING)
    {
        actor->ResetAction();
        GLMSG::SNETPC_GOTO stop; stop.vCurPos=actor->GetPosition(); stop.vTarPos=actor->GetPosition(); stop.dwActState=0;
        actor->ServerBotAction(reinterpret_cast<NET_MSG_GENERIC*>(&stop));
    }
}
void GLServerBots::OnActorRemoved(GLChar* actor)
{
    if (!actor) return;
    GLBotCombatDriver::Forget(actor->m_dwGaeaID);
    if (!IsSyntheticCharacterID(actor->m_dwCharID)) CancelOffline(actor);
    std::map<DWORD,Actor>::iterator found=m_actors.find(actor->m_dwGaeaID);
    DWORD removedGroupID = 0;
    if (found!=m_actors.end() && found->second.characterID==actor->m_dwCharID)
    {
        removedGroupID = found->second.brain.groupID;
        m_actors.erase(found);
    }
    if (removedGroupID)
    {
        std::map<DWORD,Group>::iterator gi = m_groups.find(removedGroupID);
        if (gi != m_groups.end())
        {
            std::vector<DWORD>& mem = gi->second.members;
            mem.erase(std::remove(mem.begin(), mem.end(), actor->m_dwGaeaID), mem.end());
            if (mem.empty()) m_groups.erase(gi);
        }
    }
    if (!IsSyntheticCharacterID(actor->m_dwCharID)) return;
    GLGaeaServer& server=GLGaeaServer::GetInstance();
    GLPARTY_FIELD* party=server.GetParty(actor->m_dwPartyID);
    if (party)
    {
        const DWORD id=actor->m_dwPartyID;
        // These parties contain server-owned bots only. Dissolve through the
        // real manager and clear each live member's combat membership.
        for (GLPARTY_FIELD::MEMBER_ITER i=party->m_cMEMBER.begin();i!=party->m_cMEMBER.end();++i)
        { GLChar* member=server.GetChar(i->first); if (member) member->ReSetPartyID(); }
        server.GetPartyMan().DelParty(id);
    }
    GLCLUB* guild=server.GetClubMan().GetClub(actor->m_dwGuild);
    if (guild && IsSyntheticCharacterID(guild->m_dwID))
    {
        guild->DelMember(actor->m_dwCharID);
        if (guild->m_mapMembers.empty())
        { MirrorGuild(*guild,false); server.GetClubMan().DelClub(guild->m_dwID); }
    }
}
void GLServerBots::FrameMove(float elapsed)
{
    if (!std::isfinite(elapsed) || elapsed<0) return;
    for (std::map<DWORD,Actor>::iterator i=m_actors.begin();i!=m_actors.end();)
    {
        if (!FindActor(i->first,i->second.characterID))
        {
            GLFieldOfflineState::GetRegistry().Clear(i->first,i->second.userID,i->second.characterID,i->second.request);
            i=m_actors.erase(i);
            continue;
        }
        GLChar* actor=FindActor(i->first,i->second.characterID);
        GLFieldOfflineState::State retained;
        const bool closing=GLFieldOfflineState::GetRegistry().Get(i->first,retained) && retained.disconnected;
        if (!i->second.synthetic && !i->second.detached && !closing &&
            GLAutoBotClock::Milliseconds()-i->second.armedAt>=15000)
        {
            const DWORD request=i->second.request;
            ++i;
            CancelOffline(actor,request);
            continue;
        }
        if (i->second.detached && i->second.hunting && !actor->m_pAutoPilot->CanContinueOfflineHunt())
        {
            i->second.hunting=false;
            actor->m_pAutoPilot->StopForOfflineAFK();
            i->second.detachedAt=GLAutoBotClock::Milliseconds();
            // Remain as standing AFK (up to 12h cap) after the hunting quota expires.
            actor->ResetAction();
            CDebugSet::ToFileWithTime("_offline_mode.txt", "[OFFLINE-HUNT-TO-AFK] char=%s(%u) quota ended -> standing AFK", actor->m_szName, actor->m_dwCharID);
            GLThaiLog::LogOfflineMode("HUNT_TO_AFK", actor->m_dwCharID, actor->m_szName, false, false, actor->m_sMapID.wMainID, actor->m_sMapID.wSubID, actor->m_llPlayTime, actor->m_llPlayPoint);
        }
        if (i->second.detached && !i->second.hunting && i->second.detachedAt > 0 &&
            (GLAutoBotClock::Milliseconds() - i->second.detachedAt) >= 43200000ULL)
        {
            const DWORD reqId = i->second.request;
            const DWORD gaeaDrop = actor->m_dwGaeaID;
            CDebugSet::ToFileWithTime("_offline_mode.txt", "[OFFLINE-AFK-EXPIRE] char=%s(%u) 12h cap reached -> saving & logout (PlayTime=%lld PlayPoint=%lld)", actor->m_szName, actor->m_dwCharID, actor->m_llPlayTime, actor->m_llPlayPoint);
            GLThaiLog::LogOfflineMode("EXPIRE", actor->m_dwCharID, actor->m_szName, false, false, actor->m_sMapID.wMainID, actor->m_sMapID.wSubID, actor->m_llPlayTime, actor->m_llPlayPoint);
            ++i;
            CancelOffline(actor, reqId);
            GLGaeaServer::GetInstance().ReserveDropOutPC(gaeaDrop);
            continue;
        }
        if (i->second.synthetic)
        {
            GLServerBotBrain::Tick(actor, i->second.brain, elapsed);
        }
        ++i;
    }
}
void GLServerBots::Reset()
{
    GLGaeaServer& server = GLGaeaServer::GetInstance();
    for (size_t i = 0; i < m_ownedGuilds.size(); ++i)
    {
        GLCLUB* guild = server.GetClubMan().GetClub(m_ownedGuilds[i]);
        if (guild)
        {
            MirrorGuild(*guild, false);
            server.GetClubMan().DelClub(m_ownedGuilds[i]);
        }
    }
    GLFieldOfflineState::GetRegistry().Reset();
    m_actors.clear();
    m_presets.clear();
    m_groups.clear();
    m_ownedGuilds.clear();
}

bool GLServerBots::MakeParties(const std::vector<DWORD>& actors, unsigned size, std::string& error)
{
    if (size<1 || size>MAXPARTY) { error="Party size must be 1..8."; return false; }
    if (size==1) return true;
    GLGaeaServer& server=GLGaeaServer::GetInstance();
    for (size_t offset=0; offset<actors.size(); offset+=size)
    {
        GLChar* leader=server.GetChar(actors[offset]);
        if (!leader || leader->m_dwPartyID!=PARTY_NULL || server.GetParty(leader->m_dwGaeaID))
        { error="A selected bot already belongs to a party."; return false; }
        GLMSG::SNET_PARTY_FNEW message;
        message.SETINFO(leader->m_dwGaeaID,leader->m_dwGaeaID);
        for (size_t n=offset; n<actors.size() && n<offset+size; ++n)
        {
            GLChar* member=server.GetChar(actors[n]);
            if (!member || !IsSyntheticCharacterID(member->m_dwCharID) || member->m_dwPartyID!=PARTY_NULL)
            { error="Only ungrouped server bots may be grouped."; return false; }
            GLPARTY_FNET info(member->m_dwGaeaID,member->m_szName,member->m_emClass,member->m_wSchool,member->m_sMapID);
            message.ADDMEMBER(info);
        }
        if (FAILED(server.GetPartyMan().MsgProcess(reinterpret_cast<NET_MSG_GENERIC*>(&message),leader->m_dwClientID,leader->m_dwGaeaID)))
        { error="The native party manager rejected the bot party."; return false; }
        GLPARTY_FIELD* party=server.GetParty(leader->m_dwGaeaID);
        if (!party || party->GETNUMBER()!=message.dwPartyNum)
        { error="Native party membership did not match the requested group."; return false; }
    }
    return true;
}
bool GLServerBots::MakeGuild(const std::vector<DWORD>& actors, const std::string& name, unsigned rank, std::string& error)
{
    if (actors.empty() || name.empty()) return true;
    if (name.size()>10 || name.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_")!=std::string::npos)
    { error="Bot guild name must contain letters, digits or underscore."; return false; }
    if (rank>=GLCONST_CHAR::dwMAX_CLUBRANK || rank>=MAX_CLUBRANK ||
        actors.size()>GLCONST_CHAR::sCLUBRANK[rank].m_dwMember)
    { error="Bot count exceeds the configured native guild-rank membership limit."; return false; }
    GLGaeaServer& server=GLGaeaServer::GetInstance();
    if (server.GetClubMan().FindClub(name)!=CLUB_NULL) { error="That guild name already exists."; return false; }
    GLChar* leader=server.GetChar(actors.front());
    if (!leader) return false;
    static unsigned s_emblemSeq = 0;
    static DWORD s_bootMarkBase = (static_cast<DWORD>(time(NULL)) & 0x00FFFFFFU) | 1U;
    GLCLUB club;
    club.m_dwID=leader->m_dwCharID;
    club.m_dwMasterID=leader->m_dwCharID;
    club.m_dwRank=rank;
    club.m_dwMarkVER=s_bootMarkBase + (++s_emblemSeq);
    GenerateUniqueClubMark(s_emblemSeq, club.m_aryMark);
    StringCchCopy(club.m_szName,CHAR_SZNAME,name.c_str());
    StringCchCopy(club.m_szMasterName,CHAR_SZNAME,leader->m_szName);
    for (size_t n=0;n<actors.size();++n)
    {
        GLChar* actor=server.GetChar(actors[n]);
        if (!actor || !IsSyntheticCharacterID(actor->m_dwCharID) || !club.AddMember(actor->m_dwCharID,actor->m_szName,0))
        { error="Native guild membership rejected a bot."; return false; }
    }
    server.GetClubMan().AddClub(club);
    GLCLUB* installed=server.GetClubMan().GetClub(club.m_dwID);
    if (!installed) { error="Native guild registration failed."; return false; }
    for (size_t n=0;n<actors.size();++n)
    {
        GLChar* actor=server.GetChar(actors[n]);
        actor->m_dwGuild=installed->m_dwID;
        StringCchCopy(actor->m_szNick, CHAR_SZNAME, installed->m_szName);
        installed->SetMemberState(actor->m_dwCharID,true,server.GetServerChannel(),actor->m_sMapID);
    }
    m_ownedGuilds.push_back(club.m_dwID);
    MirrorGuild(*installed,true);
    return true;
}

bool GLServerBots::Spawn(GLChar* gm, Preset& preset, unsigned count, unsigned classIndex,
    unsigned level, unsigned school, std::string& reply)
{
    if (!count || count>MAX_BOTS || BotCount()+count>MAX_BOTS || classIndex>=GLCI_NUM_8CLASS ||
        !level || level>GLCONST_CHAR::wMAX_LEVEL || school>=GLCONST_CHAR::wSCHOOLNUM ||
        !GLCONST_CHAR::VAID_CHAR_DATA2(static_cast<WORD>(school),static_cast<EMCHARINDEX>(classIndex)))
    { reply="Invalid bot count/class/level/school, or global 100-bot capacity reached."; return false; }
    GLGaeaServer& server=GLGaeaServer::GetInstance();
    SNATIVEID map=preset.hasPoint?preset.map:gm->m_sMapID;
    const D3DXVECTOR3 position=preset.hasPoint?preset.position:gm->GetPosition();
    if (!server.GetByMapID(map)) { reply="Spawn map is not loaded on this Field server."; return false; }
    std::vector<DWORD> spawned;
    for (std::map<DWORD,WORD>::const_iterator i=preset.skills.begin();i!=preset.skills.end();++i)
    {
        SNATIVEID id; id.dwID=i->first; PGLSKILL skill=GLSkillMan::GetInstance().GetData(id);
        if (!skill || !(skill->m_sLEARN.dwCLASS & CharIndexToClass(static_cast<EMCHARINDEX>(classIndex))))
        { reply="Configured skill does not support this bot class."; return false; }
    }
    for (unsigned n=0;n<count;++n)
    {
        std::unique_ptr<SCHARDATA2> data(new SCHARDATA2);
        data->Assign(GLCONST_CHAR::GET_CHAR_DATA2(static_cast<WORD>(school),static_cast<EMCHARINDEX>(classIndex)));
        data->m_emClass=CharIndexToClass(static_cast<EMCHARINDEX>(classIndex));
        data->m_wSchool=static_cast<WORD>(school); data->m_wLevel=static_cast<WORD>(level);
        data->m_wSex=static_cast<WORD>(CharIndexToSex(static_cast<EMCHARINDEX>(classIndex)));
        if (preset.cloneStats) data->m_sStats = preset.stats;
        data->m_dwServerID=gm->m_dwServerID;
        data->m_dwGuild=CLUB_NULL; data->m_dwUserLvl=NSUSER_TYPE::USER_TYPE_COMMON;
        data->m_wCaptureTheFlagTeam=static_cast<WORD>(preset.team);
        data->m_sStartMapID=map; data->m_dwStartGate=UINT_MAX;
        _snprintf_s(data->m_szName,CHAR_SZNAME,_TRUNCATE,"BOT_%02X_%02X_%08u",
            server.GetServerChannel(),server.GetFieldSvrID(),++m_nameSequence);
        StringCchCopy(data->m_szUID,USR_ID_LENGTH+1,data->m_szName);
        for (std::map<unsigned,SNATIVEID>::const_iterator i=preset.equipment.begin();i!=preset.equipment.end();++i)
        { data->m_PutOnItems[i->first]=SITEMCUSTOM(); data->m_PutOnItems[i->first].sNativeID=i->second; }
        for (std::map<DWORD,WORD>::const_iterator i=preset.skills.begin();i!=preset.skills.end();++i)
        {
            SNATIVEID id; id.dwID=i->first;
            data->m_ExpSkills[id.dwID]=SCHARSKILL(id,i->second,NATIVEID_NULL(),0);
        }
        if (!preset.equipment.empty())
        {
            std::unique_ptr<GLCHARLOGIC_SERVER> validator(new GLCHARLOGIC_SERVER);
            validator->SCHARDATA2::Assign(*data); validator->INIT_DATA(TRUE,TRUE);
            bool valid=true;
            for (std::map<unsigned,SNATIVEID>::const_iterator i=preset.equipment.begin();i!=preset.equipment.end();++i)
                if (!validator->CHECKSLOT_ITEM(i->second,static_cast<EMSLOT>(i->first)) ||
                    !validator->SIMPLE_CHECK_ITEM(i->second,true)) { valid=false; break; }
            if (!valid) { reply="Configured equipment fails native class/level/slot requirements."; break; }
        }
        D3DXVECTOR3 spawnPos = position;
        if (count > 1)
        {
            const float angle = (6.2831853f * static_cast<float>(n)) / static_cast<float>(count);
            spawnPos.x += cosf(angle) * 18.0f;
            spawnPos.z += sinf(angle) * 18.0f;
        }
        GLChar* actor=server.CreateServerBot(data.get(),map,spawnPos);
        if (!actor) { reply="Native CreatePC failed; check server initialization/map logs."; break; }
        Actor state; state.gaeaID=actor->m_dwGaeaID; state.characterID=actor->m_dwCharID;
        state.userID=actor->GetUserID(); state.synthetic=true;
        m_actors[state.gaeaID]=state;
        SetMode(actor,preset.mode);
        spawned.push_back(state.gaeaID);
    }
    if (spawned.size()!=count)
    {
        for (size_t n=0;n<spawned.size();++n) server.ReserveDropOutPC(spawned[n]);
        if (reply.empty()) reply="Spawn stopped; partial bot group scheduled for removal.";
        return false;
    }
    if (!MakeParties(spawned,preset.partySize,reply) || !MakeGuild(spawned,preset.guild,preset.guildRank,reply))
    {
        for (size_t n=0;n<spawned.size();++n) server.ReserveDropOutPC(spawned[n]);
        return false;
    }
    std::ostringstream answer; answer<<"Spawned "<<spawned.size()<<" native server characters; active bots "<<BotCount()<<"/"<<GLServerBotConfig::GetInstance().maxBots<<".";
    reply=answer.str(); return true;
}

bool GLServerBots::SpawnMode(GLChar* gm, EBotBehavior behavior, unsigned count,
    const std::string& levelBand, const std::string& classChoice, std::string& reply,
    const SNATIVEID* overrideMap, const D3DXVECTOR3* overridePos)
{
    GLServerBotConfig& cfg = GLServerBotConfig::GetInstance();
    cfg.EnsureLoaded();
    if (!gm || !gm->m_pLandMan) { reply = "GM must be on a valid map."; return false; }
    const unsigned effectiveMax = (std::min)(cfg.maxBots, static_cast<unsigned>(MAX_BOTS));
    if (!count || BotCount() + count > effectiveMax)
    {
        std::ostringstream err;
        err << "Bot limit reached (" << BotCount() << "/" << effectiveMax << ").";
        reply = err.str();
        return false;
    }

    GLGaeaServer& server = GLGaeaServer::GetInstance();
    const SNATIVEID map = overrideMap ? *overrideMap : gm->m_sMapID;
    const D3DXVECTOR3 center = overridePos ? *overridePos : gm->GetPosition();
    GLLandMan* targetLand = server.GetByMapID(map);
    if (!targetLand || targetLand->IsInstantMap()) { reply = "Target map is not loaded or is an instant map."; return false; }

    const char* warEventName = NULL;
    if (behavior == BOT_BEHAVIOR_WAR)
    {
        if (targetLand->m_bPVPTyrannyMap) warEventName = "tyranny";
        else if (targetLand->m_bPVPSchoolWarsMap) warEventName = "schoolwars";
        else if (targetLand->m_bPVPCaptureTheFlagMap) warEventName = "ctf";
        else if (targetLand->m_bPVPWoeMap) warEventName = "woe";
        else if (targetLand->m_bPVPClubDeathMatchBattleMap) warEventName = "clubdm";
        else if (targetLand->m_bPVPPBGBattleMap) warEventName = "pbg";
        else
        {
            reply = "Stand on an active War map (Tyranny/SchoolWars/CTF/WoE/ClubDM/PBG) before using War mode.";
            return false;
        }
    }

    // Collect all active character names on this Field server to prevent duplicates
    std::set<std::string> usedNames;
    for (DWORD id = 0; id < server.GetMaxClient(); ++id)
    {
        GLChar* ch = server.GetChar(id);
        if (ch && ch->m_szName[0]) usedNames.insert(ch->m_szName);
    }

    const DWORD groupID = ++m_groupSequence;
    std::vector<DWORD> spawned;
    const unsigned maxLv = GLCONST_CHAR::wMAX_LEVEL ? static_cast<unsigned>(GLCONST_CHAR::wMAX_LEVEL) : 200u;

    for (unsigned n = 0; n < count; ++n)
    {
        WORD school = static_cast<WORD>(rand() % (GLCONST_CHAR::wSCHOOLNUM ? GLCONST_CHAR::wSCHOOLNUM : 3));
        if (behavior == BOT_BEHAVIOR_DUEL) school = static_cast<WORD>(n % 2);
        else if (behavior == BOT_BEHAVIOR_WAR && GLCONST_CHAR::wSCHOOLNUM) school = static_cast<WORD>(n % GLCONST_CHAR::wSCHOOLNUM);

        unsigned cls = static_cast<unsigned>(CharClassToIndex(gm->m_emClass));
        if (classChoice == "gm")
        {
            cls = static_cast<unsigned>(CharClassToIndex(gm->m_emClass));
        }
        else if (classChoice != "random" && !classChoice.empty())
        {
            unsigned parsed = 0;
            if (Number(classChoice, 0, GLCI_NUM_8CLASS - 1, parsed)) cls = parsed;
        }
        else
        {
            std::vector<unsigned> validClasses;
            for (unsigned c = 0; c < GLCI_NUM_8CLASS; ++c)
            {
                // Disable Extreme (4,5) and Assassin (12,13) in AI
                if (c == GLCI_EXTREME_M || c == GLCI_EXTREME_W || c == GLCI_ASSASSIN_M || c == GLCI_ASSASSIN_W) continue;
                if (GLCONST_CHAR::VAID_CHAR_DATA2(school, static_cast<EMCHARINDEX>(c)))
                    validClasses.push_back(c);
            }
            if (!validClasses.empty()) cls = validClasses[static_cast<size_t>(rand()) % validClasses.size()];
        }
        if (cls == GLCI_EXTREME_M || cls == GLCI_EXTREME_W || cls == GLCI_ASSASSIN_M || cls == GLCI_ASSASSIN_W)
            cls = GLCI_BRAWLER_M;
        if (!GLCONST_CHAR::VAID_CHAR_DATA2(school, static_cast<EMCHARINDEX>(cls)))
        {
            school = gm->m_wSchool;
            cls = static_cast<unsigned>(CharClassToIndex(gm->m_emClass));
            if (cls == GLCI_EXTREME_M || cls == GLCI_EXTREME_W || cls == GLCI_ASSASSIN_M || cls == GLCI_ASSASSIN_W)
                cls = GLCI_BRAWLER_M;
        }

        unsigned level = gm->m_wLevel ? static_cast<unsigned>(gm->m_wLevel) : 50u;
        if (levelBand == "gm" || levelBand.empty())
        {
            const unsigned lo = level > 5 ? level - 5 : 1;
            const unsigned hi = (std::min)(maxLv, level + 5);
            level = lo + (hi > lo ? (static_cast<unsigned>(rand()) % (hi - lo + 1)) : 0);
        }
        else if (levelBand == "1-50")
            level = 1 + (static_cast<unsigned>(rand()) % (std::min)(50u, maxLv));
        else if (levelBand == "51-150")
            level = (std::min)(maxLv, 51u + (static_cast<unsigned>(rand()) % 100u));
        else if (levelBand == "151+")
        {
            const unsigned lo = (std::min)(151u, maxLv);
            const unsigned hi = (std::min)(260u, maxLv);
            level = lo + (hi > lo ? (static_cast<unsigned>(rand()) % (hi - lo + 1)) : 0);
        }
        else
        {
            unsigned explicitLv = 0;
            if (Number(levelBand, 1, maxLv, explicitLv)) level = explicitLv;
        }

        std::unique_ptr<SCHARDATA2> data(new SCHARDATA2);
        data->Assign(GLCONST_CHAR::GET_CHAR_DATA2(school, static_cast<EMCHARINDEX>(cls)));
        const EMCHARCLASS charClass = CharIndexToClass(static_cast<EMCHARINDEX>(cls));
        data->m_emClass = charClass;
        data->m_wSchool = school;
        data->m_wLevel = static_cast<WORD>(level);
        data->m_wSex = static_cast<WORD>(CharIndexToSex(static_cast<EMCHARINDEX>(cls)));
        data->m_dwServerID = gm->m_dwServerID;
        data->m_dwGuild = CLUB_NULL;
        data->m_dwUserLvl = NSUSER_TYPE::USER_TYPE_COMMON;
        data->m_wCaptureTheFlagTeam = (behavior == BOT_BEHAVIOR_WAR && warEventName && strcmp(warEventName, "ctf") == 0)
            ? static_cast<WORD>(n % 2)
            : static_cast<WORD>(CAPTURE_THE_FLAG_TEAM_SIZE);
        data->m_sStartMapID = map;
        data->m_dwStartGate = UINT_MAX;

        // Scale stats with level so preset gear & combat work naturally
        const WORD statBonus = static_cast<WORD>((std::min)(level * 3u, 900u));
        data->m_sStats.wPow += statBonus;
        data->m_sStats.wStr += statBonus;
        data->m_sStats.wSpi += statBonus;
        data->m_sStats.wDex += statBonus;
        data->m_sStats.wInt += statBonus;
        data->m_sStats.wSta += statBonus;

        // Unique realistic name from bot_names.txt
        const std::string botName = cfg.PickUniqueName(usedNames);
        usedNames.insert(botName);
        StringCchCopy(data->m_szName, CHAR_SZNAME, botName.c_str());
        StringCchCopy(data->m_szUID, USR_ID_LENGTH + 1, botName.c_str());

        // Equipment from bot_presets.ini (validated for class + real .cps wearing file)
        const EMCHARINDEX emClsIdx = static_cast<EMCHARINDEX>(cls);
        const SBotEquipSet* equipSet = cfg.PickEquipSet(cls, level);
        if (equipSet)
        {
            for (std::map<unsigned, SNATIVEID>::const_iterator it = equipSet->items.begin(); it != equipSet->items.end(); ++it)
            {
                SITEM* pIt = (it->first < SLOT_NSIZE_S_2) ? GLItemMan::GetInstance().GetItem(it->second) : NULL;
                if (pIt && pIt->sBasicOp.emItemType == ITEM_SUIT &&
                    (pIt->sBasicOp.dwReqCharClass & charClass) &&
                    pIt->GetWearingFileR(emClsIdx) && pIt->GetWearingFileR(emClsIdx)[0] != '\0')
                {
                    data->m_PutOnItems[it->first] = SITEMCUSTOM();
                    data->m_PutOnItems[it->first].sNativeID = it->second;
                }
            }
        }
        else if (classChoice == "gm")
        {
            data->m_sStats = gm->m_sStats;
            for (unsigned slot = 0; slot < SLOT_NSIZE_S_2; ++slot)
            {
                const SNATIVEID id = gm->m_PutOnItems[slot].sNativeID;
                if (id != NATIVEID_NULL() && GLItemMan::GetInstance().GetItem(id))
                {
                    data->m_PutOnItems[slot] = SITEMCUSTOM();
                    data->m_PutOnItems[slot].sNativeID = id;
                }
            }
        }

        // Auto-equip real class armor & weapon with valid .cps wearing file from GLItemMan
        {
            static const struct { EMSLOT slot; EMSUIT suit; } kAutoSlots[] = {
                { SLOT_RHAND, SUIT_HANDHELD },
                { SLOT_UPPER, SUIT_UPPER },
                { SLOT_LOWER, SUIT_LOWER },
                { SLOT_HAND,  SUIT_HAND },
                { SLOT_FOOT,  SUIT_FOOT }
            };
            static std::map<DWORD, std::vector<SNATIVEID>> s_gearCache;
            for (size_t si = 0; si < _countof(kAutoSlots); ++si)
            {
                const unsigned slot = static_cast<unsigned>(kAutoSlots[si].slot);
                if (data->m_PutOnItems[slot].sNativeID != NATIVEID_NULL()) continue;
                const DWORD cacheKey = (cls << 8) | slot;
                std::vector<SNATIVEID>& pool = s_gearCache[cacheKey];
                if (pool.empty())
                {
                    for (WORD mid = 0; mid < GLItemMan::MAX_MID; ++mid)
                    {
                        for (WORD sid = 0; sid < GLItemMan::MAX_SID; ++sid)
                        {
                            SITEM* pIt = GLItemMan::GetInstance().GetItem(mid, sid);
                            if (!pIt || pIt->sBasicOp.emItemType != ITEM_SUIT) continue;
                            if (pIt->sSuitOp.emSuit != kAutoSlots[si].suit) continue;
                            if (!(pIt->sBasicOp.dwReqCharClass & charClass)) continue;
                            if (pIt->sBasicOp.IsDISGUISE()) continue;
                            const char* wearFile = pIt->GetWearingFileR(emClsIdx);
                            if (!wearFile || !wearFile[0]) continue;
                            if (pIt->sBasicOp.wReqLevelDW > 260) continue;
                            pool.push_back(SNATIVEID(mid, sid));
                        }
                    }
                }
                if (!pool.empty())
                {
                    std::vector<SNATIVEID> eligible;
                    const WORD minPref = level > 30 ? static_cast<WORD>(level / 2) : 0;
                    for (size_t k = 0; k < pool.size(); ++k)
                    {
                        SITEM* pIt = GLItemMan::GetInstance().GetItem(pool[k]);
                        if (pIt && pIt->sBasicOp.wReqLevelDW <= level && pIt->sBasicOp.wReqLevelDW >= minPref)
                            eligible.push_back(pool[k]);
                    }
                    if (eligible.empty())
                    {
                        for (size_t k = 0; k < pool.size(); ++k)
                        {
                            SITEM* pIt = GLItemMan::GetInstance().GetItem(pool[k]);
                            if (pIt && pIt->sBasicOp.wReqLevelDW <= level)
                                eligible.push_back(pool[k]);
                        }
                    }
                    const SNATIVEID chosenId = !eligible.empty()
                        ? eligible[static_cast<size_t>(rand()) % eligible.size()]
                        : pool[static_cast<size_t>(rand()) % pool.size()];
                    data->m_PutOnItems[slot] = SITEMCUSTOM();
                    data->m_PutOnItems[slot].sNativeID = chosenId;
                }
            }
        }

        // Auto-learn class skills eligible at this level (up to 12 skills)
        unsigned learnedCount = 0;
        for (WORD mid = 0; mid < EMSKILLCLASS_NSIZE && learnedCount < 12; ++mid)
        {
            for (WORD sid = 0; sid < GLSkillMan::MAX_CLASSSKILL && learnedCount < 12; ++sid)
            {
                PGLSKILL sk = GLSkillMan::GetInstance().GetData(mid, sid);
                if (!sk || !(sk->m_sLEARN.dwCLASS & charClass)) continue;
                if (sk->m_sLEARN.sLVL_STEP[0].dwLEVEL > level) continue;
                const WORD skLv = sk->m_sBASIC.dwMAXLEVEL > 1 ? static_cast<WORD>((std::min)(sk->m_sBASIC.dwMAXLEVEL - 1, static_cast<DWORD>(3))) : 0;
                const SNATIVEID skId(mid, sid);
                data->m_ExpSkills[skId.dwID] = SCHARSKILL(skId, skLv, NATIVEID_NULL(), 0);
                ++learnedCount;
            }
        }

        // Spawn within SpawnRadius (default 30m) around GM (fallback to GM pos if offset off-navmesh)
        const float minR = (behavior == BOT_BEHAVIOR_VENDOR) ? 4.0f : 3.0f;
        D3DXVECTOR3 spawnPos = GLServerBotBrain::RandomOffsetPos(center, minR, cfg.spawnRadius);
        data->m_vStartPos = spawnPos;

        GLChar* actor = server.CreateServerBot(data.get(), map, spawnPos);
        if (!actor)
        {
            spawnPos = center;
            data->m_vStartPos = spawnPos;
            actor = server.CreateServerBot(data.get(), map, spawnPos);
        }
        if (!actor)
        {
            CDebugSet::ToFileWithTime("_bot_audit.txt", "[BOT] SpawnMode FAIL at map=%u/%u pos=(%.1f,%.1f,%.1f) - rolling back %u bots", map.wMainID, map.wSubID, center.x, center.y, center.z, static_cast<unsigned>(spawned.size()));
            for (size_t k = 0; k < spawned.size(); ++k)
                server.ReserveDropOutPC(spawned[k]);
            spawned.clear();
            reply = "CreateServerBot failed; rolled back partial spawn (check _bot_audit.txt).";
            return false;
        }

        Actor state;
        state.gaeaID = actor->m_dwGaeaID;
        state.characterID = actor->m_dwCharID;
        state.userID = actor->GetUserID();
        state.synthetic = true;
        state.brain.behavior = behavior;
        state.brain.homeMap = map;
        state.brain.home = spawnPos;
        state.brain.groupID = groupID;
        state.brain.ownerGMGaeaID = gm->m_dwGaeaID;
        state.brain.duelSide = static_cast<WORD>(n % 2);
        state.brain.idleTimer = GLServerBotBrain::RandRange(1.0f, 5.0f);
        m_actors[state.gaeaID] = state;

        GLServerBotBrain::ApplyCombatMode(actor, state.brain);

        // Open real private market shop if VENDOR mode
        if (behavior == BOT_BEHAVIOR_VENDOR)
        {
            const std::string title = cfg.shopTitles.empty()
                ? "Bot Shop"
                : cfg.shopTitles[static_cast<size_t>(rand()) % cfg.shopTitles.size()];
            actor->m_sPMarket.SetTITLE(title);
            unsigned regCount = 0;
            for (size_t si = 0; si < cfg.shopItems.size() && regCount < 12; ++si)
            {
                const SBotShopEntry& se = cfg.shopItems[si];
                SITEM* pItem = GLItemMan::GetInstance().GetItem(se.itemID);
                if (!pItem) continue;
                SITEMCUSTOM sc(se.itemID);
                sc.cGenType = EMGEN_SHOP;
                const WORD pileMax = pItem->ISPILE() ? (pItem->sDrugOp.wPileNum ? pItem->sDrugOp.wPileNum : 1) : 1;
                sc.wTurnNum = pItem->ISPILE()
                    ? (se.stock > 0 ? static_cast<WORD>((std::min)(se.stock, static_cast<unsigned>(pileMax))) : pileMax)
                    : 1;
                WORD px = 0, py = 0;
                if (actor->m_cInventory.FindInsrtable(pItem->sBasicOp.wInvenSizeX, pItem->sBasicOp.wInvenSizeY, px, py) &&
                    actor->m_cInventory.InsertItem(sc, px, py))
                {
                    SINVENITEM* pInv = actor->m_cInventory.GetItem(px, py);
                    if (pInv && actor->m_sPMarket.RegItem(*pInv, se.price, sc.wTurnNum, SNATIVEID(false), false))
                        ++regCount;
                }
            }
            if (actor->m_sPMarket.DoMarketOpen())
            {
                GLMSG::SNETPC_PMARKET_OPEN_BRD brd;
                brd.dwGaeaID = actor->m_dwGaeaID;
                StringCchCopy(brd.szPMarketTitle, CHAT_MSG_SIZE + 1, title.c_str());
                actor->SendMsgViewAround(reinterpret_cast<NET_MSG_GENERIC*>(&brd));
                CDebugSet::ToFileWithTime("_bot_audit.txt", "[BOT_SHOP] Opened shop '%s' on '%s' with %u items", title.c_str(), actor->m_szName, regCount);
            }
        }

        spawned.push_back(state.gaeaID);
    }

    if (spawned.empty())
    {
        if (reply.empty()) reply = "No bots were spawned.";
        return false;
    }

    if (behavior == BOT_BEHAVIOR_PARTY && spawned.size() >= 2)
    {
        std::string partyErr;
        MakeParties(spawned, 4, partyErr);
    }

    if (behavior == BOT_BEHAVIOR_DUEL && spawned.size() >= 2)
    {
        for (size_t i = 0; i < spawned.size(); ++i)
        {
            GLChar* a = server.GetChar(spawned[i]);
            if (!a) continue;
            const WORD sideA = m_actors[spawned[i]].brain.duelSide;
            for (size_t j = 0; j < spawned.size(); ++j)
            {
                if (i == j || m_actors[spawned[j]].brain.duelSide == sideA) continue;
                GLChar* b = server.GetChar(spawned[j]);
                if (b) a->ADD_PLAYHOSTILE(b->m_dwCharID, FALSE);
            }
        }
    }

    const unsigned maxGuildRank = (GLCONST_CHAR::dwMAX_CLUBRANK && MAX_CLUBRANK)
        ? static_cast<unsigned>((std::min)(GLCONST_CHAR::dwMAX_CLUBRANK, static_cast<DWORD>(MAX_CLUBRANK)) - 1)
        : 0u;
    const unsigned maxGuildMembers = (maxGuildRank < MAX_CLUBRANK && GLCONST_CHAR::sCLUBRANK[maxGuildRank].m_dwMember)
        ? static_cast<unsigned>(GLCONST_CHAR::sCLUBRANK[maxGuildRank].m_dwMember)
        : 20u;

    static const char* kGuildNames[] = {
        "DragonTH", "PhoenixTH", "ShadowX", "Valkyrie",
        "RedLotus", "BlueWolf", "CyberTH", "KingSiam",
        "IronFist", "NightOwl", "StormTH", "DarkSoul",
        "TitanX", "SiamWar", "BloodMoon", "FrostTH"
    };
    static unsigned s_guildNameSeq = 0;
    auto createDistributedGuilds = [&](const std::vector<DWORD>& list, unsigned perGuild) {
        if (list.empty()) return;
        const unsigned chunkSize = (std::max)(1u, (std::min)(perGuild, maxGuildMembers));
        for (size_t off = 0; off < list.size(); off += chunkSize)
        {
            const size_t end = (std::min)(list.size(), off + chunkSize);
            std::vector<DWORD> chunk(list.begin() + off, list.begin() + end);
            std::string gName;
            for (unsigned tries = 0; tries < 32; ++tries)
            {
                const unsigned idx = ++s_guildNameSeq;
                char buf[16] = {0};
                if (idx <= _countof(kGuildNames))
                    _snprintf_s(buf, sizeof(buf), _TRUNCATE, "%s", kGuildNames[(idx - 1) % _countof(kGuildNames)]);
                else
                    _snprintf_s(buf, sizeof(buf), _TRUNCATE, "%.7s%u", kGuildNames[(idx - 1) % _countof(kGuildNames)], idx);
                if (server.GetClubMan().FindClub(buf) == CLUB_NULL) { gName = buf; break; }
            }
            if (gName.empty()) continue;
            std::string gErr;
            if (MakeGuild(chunk, gName, maxGuildRank, gErr))
                CDebugSet::ToFileWithTime("_bot_audit.txt", "[BOT_GUILD] Created guild '%s' rank=%u members=%u", gName.c_str(), maxGuildRank, static_cast<unsigned>(chunk.size()));
            else
                CDebugSet::ToFileWithTime("_bot_audit.txt", "[BOT_GUILD] Failed guild '%s': %s", gName.c_str(), gErr.c_str());
        }
    };

    if (behavior == BOT_BEHAVIOR_GUILD && !spawned.empty())
    {
        // Split into multiple guilds (4 bots per guild) for guild events
        createDistributedGuilds(spawned, 4u);
    }

    unsigned warEnrolled = 0;
    std::string warErr;
    if (behavior == BOT_BEHAVIOR_WAR && warEventName)
    {
        if (strcmp(warEventName, "pbg") == 0 && spawned.size() >= 2)
        {
            std::string pErr;
            MakeParties(spawned, 4, pErr);
        }
        else if ((strcmp(warEventName, "woe") == 0 || strcmp(warEventName, "clubdm") == 0 || strcmp(warEventName, "tyranny") == 0) && spawned.size() >= 2)
        {
            // Distribute into multiple guilds (4-5 bots per guild)
            createDistributedGuilds(spawned, 5u);
        }
        for (size_t i = 0; i < spawned.size(); ++i)
        {
            GLChar* actor = server.GetChar(spawned[i]);
            if (actor && GLServerBotEvents::Join(actor, warEventName, warErr)) ++warEnrolled;
        }
        CDebugSet::ToFileWithTime("_bot_audit.txt", "[BOT_WAR] Event=%s enrolled=%u/%u err=%s",
            warEventName, warEnrolled, static_cast<unsigned>(spawned.size()), warErr.c_str());
    }

    Group grp;
    grp.id = groupID;
    grp.behavior = behavior;
    grp.map = map;
    grp.home = center;
    grp.levelBand = levelBand;
    grp.classChoice = classChoice;
    grp.members = spawned;
    m_groups[groupID] = grp;

    std::ostringstream ok;
    ok << "Group #" << groupID << " (" << GLServerBotBrain::BehaviorName(behavior) << ") spawned "
       << spawned.size() << " bots near GM";
    if (behavior == BOT_BEHAVIOR_WAR && warEventName)
        ok << " [" << warEventName << " enrolled " << warEnrolled << "/" << spawned.size() << "]";
    ok << "; total " << BotCount() << "/" << cfg.maxBots << ".";
    reply = ok.str();
    return true;
}

static bool ValidSceneName(const std::string& name)
{
    if (name.empty() || name.size() > 24) return false;
    return name.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_-") == std::string::npos;
}

bool GLServerBots::SaveScene(const std::string& name, std::string& reply)
{
    if (!ValidSceneName(name)) { reply = "Invalid scene name (letters, digits, _ or -, max 24)."; return false; }
    if (m_groups.empty()) { reply = "No active bot groups to save."; return false; }
    const std::string dir = GLServerBotConfig::GetInstance().BaseDir() + "bot_scenes";
    ::CreateDirectoryA(dir.c_str(), NULL);
    const std::string path = dir + "\\" + name + ".ini";
    std::ofstream out(path.c_str(), std::ios::trunc);
    if (!out.is_open()) { reply = "Failed to write scene file."; return false; }
    unsigned saved = 0;
    for (std::map<DWORD, Group>::const_iterator it = m_groups.begin(); it != m_groups.end(); ++it)
    {
        const Group& g = it->second;
        if (g.members.empty()) continue;
        out << GLServerBotBrain::BehaviorName(g.behavior) << " "
            << g.members.size() << " "
            << g.map.wMainID << " " << g.map.wSubID << " "
            << g.home.x << " " << g.home.y << " " << g.home.z << " "
            << (g.levelBand.empty() ? "gm" : g.levelBand) << " "
            << (g.classChoice.empty() ? "random" : g.classChoice) << "\n";
        ++saved;
    }
    std::ostringstream s;
    s << "Saved scene '" << name << "' (" << saved << " groups).";
    reply = s.str();
    return true;
}

bool GLServerBots::LoadScene(GLChar* gm, const std::string& name, std::string& reply)
{
    if (!ValidSceneName(name)) { reply = "Invalid scene name."; return false; }
    const std::string path = GLServerBotConfig::GetInstance().BaseDir() + "bot_scenes\\" + name + ".ini";
    std::ifstream in(path.c_str());
    if (!in.is_open()) { reply = "Scene file not found."; return false; }
    std::string line;
    unsigned loadedGroups = 0;
    while (std::getline(in, line))
    {
        std::istringstream ss(line);
        std::string behName, lvBand, clsChoice;
        unsigned count = 0, mapM = 0, mapS = 0;
        D3DXVECTOR3 pos(0, 0, 0);
        if (!(ss >> behName >> count >> mapM >> mapS >> pos.x >> pos.y >> pos.z)) continue;
        if (!(ss >> lvBand)) lvBand = "gm";
        if (!(ss >> clsChoice)) clsChoice = "random";
        EBotBehavior beh = BOT_BEHAVIOR_NONE;
        if (behName == "town") beh = BOT_BEHAVIOR_TOWN;
        else if (behName == "level") beh = BOT_BEHAVIOR_LEVELING;
        else if (behName == "party") beh = BOT_BEHAVIOR_PARTY;
        else if (behName == "vendor") beh = BOT_BEHAVIOR_VENDOR;
        else if (behName == "follow") beh = BOT_BEHAVIOR_FOLLOW_GM;
        else if (behName == "duel") beh = BOT_BEHAVIOR_DUEL;
        else if (behName == "war") beh = BOT_BEHAVIOR_WAR;
        else if (behName == "guild") beh = BOT_BEHAVIOR_GUILD;
        if (beh == BOT_BEHAVIOR_NONE) continue;
        SNATIVEID mapId(static_cast<WORD>(mapM), static_cast<WORD>(mapS));
        std::string subReply;
        if (SpawnMode(gm, beh, count, lvBand, clsChoice, subReply, &mapId, &pos)) ++loadedGroups;
    }
    if (!loadedGroups) { reply = "No groups loaded from scene (check map/limit)."; return false; }
    std::ostringstream s;
    s << "Loaded scene '" << name << "' (" << loadedGroups << " groups); total " << BotCount() << "/" << GLServerBotConfig::GetInstance().maxBots << ".";
    reply = s.str();
    return true;
}

bool GLServerBots::ListScenes(std::string& reply)
{
    const std::string pattern = GLServerBotConfig::GetInstance().BaseDir() + "bot_scenes\\*.ini";
    WIN32_FIND_DATAA fd;
    HANDLE h = ::FindFirstFileA(pattern.c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) { reply = "SCENES:NONE"; return true; }
    std::ostringstream s;
    s << "SCENES:";
    bool first = true;
    do
    {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        std::string fn(fd.cFileName);
        if (fn.size() > 4) fn.resize(fn.size() - 4);
        if (!first) s << "|";
        first = false;
        s << fn;
    } while (::FindNextFileA(h, &fd));
    ::FindClose(h);
    if (first) { reply = "SCENES:NONE"; return true; }
    reply = s.str();
    return true;
}

bool GLServerBots::ExecuteAdminCommand(GLChar* gm, const char* text, std::string& reply)
{
    if (!text || strnlen_s(text,257)>256) { reply="Bot command is too long."; return false; }
    if (!gm || IsSyntheticCharacterID(gm->m_dwCharID) || gm->m_dwUserLvl != NSUSER_TYPE::USER_TYPE_MASTER)
    { reply="Fake AI requires GM level 30."; return false; }
    CDebugSet::ToFileWithTime("_bot_audit.txt", "[BOT] CMD from GM '%s' map=%u/%u pos=(%.1f,%.1f,%.1f): %s",
        gm->m_szName, gm->m_sMapID.wMainID, gm->m_sMapID.wSubID,
        gm->GetPosition().x, gm->GetPosition().y, gm->GetPosition().z, text);
    CONSOLEMSG_WRITE("[BOT] GM '%s' -> %s", gm->m_szName, text);
    std::istringstream input(text); std::vector<std::string> args; std::string word;
    while (input>>word) { if (args.size()==16) { reply="Too many command arguments."; return false; } args.push_back(word); }
    if (args.empty()) return false;
    if (args[0]=="bot" || args[0]=="/bot" || args[0]=="fakeai") args.erase(args.begin());
    if (args.empty() || args[0]=="help")
    { reply="bot spawn <1..100> <class0..15> <level> <school>; point here|<map> <sub> <x> <y> <z>; party <1..8>; guild <name|off> [rank]; team <0|1>; attackpoint here|<x> <y> <z>; item <slot> <main> <sub>; skill <main> <sub> <level0based>; hunt|pvp|stand; event <name>; clear; status"; return true; }
    Preset& preset=m_presets[gm->m_dwCharID];
    unsigned a=0,b=0,c=0,d=0;
    D3DXVECTOR3 point(0,0,0);
    GLServerBotConfig::GetInstance().EnsureLoaded();
    if (args[0]=="status" && args.size()==1)
    { std::ostringstream s; s<<"Native bots "<<BotCount()<<"/"<<GLServerBotConfig::GetInstance().maxBots<<"; groups "<<m_groups.size()<<"; party size "<<preset.partySize<<"; mode "<<preset.mode; reply=s.str(); return true; }
    if (args[0]=="reload" && args.size()==1)
    {
        GLServerBotConfig::GetInstance().Reload();
        std::ostringstream s;
        s<<"Reloaded bot config: names="<<GLServerBotConfig::GetInstance().names.size()
         <<", presets="<<GLServerBotConfig::GetInstance().presets.size()
         <<", shop="<<GLServerBotConfig::GetInstance().shopItems.size()
         <<", maxBots="<<GLServerBotConfig::GetInstance().maxBots<<".";
        reply=s.str(); return true;
    }
    if (args[0]=="groups" && args.size()==1)
    {
        if (m_groups.empty()) { reply="GROUPS:NONE"; return true; }
        std::ostringstream s;
        s<<"GROUPS:";
        bool first=true;
        for (std::map<DWORD,Group>::const_iterator it=m_groups.begin(); it!=m_groups.end(); ++it)
        {
            if (!first) s<<"|";
            first=false;
            s<<it->second.id<<","<<GLServerBotBrain::BehaviorName(it->second.behavior)<<","
             <<it->second.members.size()<<","<<it->second.map.wMainID<<"/"<<it->second.map.wSubID;
        }
        reply=s.str(); return true;
    }
    if (args[0]=="remove" && args.size()==2 && Number(args[1],1,999999,a))
    {
        std::map<DWORD,Group>::iterator it=m_groups.find(a);
        if (it==m_groups.end()) { reply="Group ID not found."; return false; }
        const std::vector<DWORD> members=it->second.members;
        for (size_t i=0;i<members.size();++i) GLGaeaServer::GetInstance().ReserveDropOutPC(members[i]);
        m_groups.erase(it);
        std::ostringstream s; s<<"Removed group #"<<a<<" ("<<members.size()<<" bots).";
        reply=s.str(); return true;
    }
    if (args[0]=="scene" && args.size()>=2)
    {
        if (args[1]=="list" && args.size()==2) return ListScenes(reply);
        if (args[1]=="save" && args.size()==3) return SaveScene(args[2], reply);
        if (args[1]=="load" && args.size()==3) return LoadScene(gm, args[2], reply);
        reply="Usage: bot scene save <name> | load <name> | list"; return false;
    }
    if (args[0]=="mode" && args.size()>=3 && args.size()<=5 && Number(args[2],1,500,a))
    {
        EBotBehavior beh = BOT_BEHAVIOR_NONE;
        if (args[1]=="town") beh=BOT_BEHAVIOR_TOWN;
        else if (args[1]=="level" || args[1]=="hunt") beh=BOT_BEHAVIOR_LEVELING;
        else if (args[1]=="party") beh=BOT_BEHAVIOR_PARTY;
        else if (args[1]=="vendor" || args[1]=="shop") beh=BOT_BEHAVIOR_VENDOR;
        else if (args[1]=="follow") beh=BOT_BEHAVIOR_FOLLOW_GM;
        else if (args[1]=="duel" || args[1]=="pvp") beh=BOT_BEHAVIOR_DUEL;
        else if (args[1]=="war") beh=BOT_BEHAVIOR_WAR;
        else if (args[1]=="guild") beh=BOT_BEHAVIOR_GUILD;
        if (beh==BOT_BEHAVIOR_NONE) { reply="Unknown mode: town|level|party|vendor|follow|duel|war|guild"; return false; }
        const std::string lvBand = args.size()>=4 ? args[3] : "gm";
        const std::string clsChoice = args.size()>=5 ? args[4] : "random";
        return SpawnMode(gm, beh, a, lvBand, clsChoice, reply);
    }
    if ((args[0]=="quick" || args[0]=="clone") && (args.size()==1 || (args.size()==2 && Number(args[1],1,MAX_BOTS,a))))
    {
        if (args.size()==1) a=1;
        Preset quick=preset;
        quick.cloneStats=true;
        quick.stats=gm->m_sStats;
        quick.mode=HUNTING;
        quick.equipment.clear();
        for (unsigned slot=0; slot<SLOT_NSIZE_S_2; ++slot)
        {
            const SNATIVEID id=gm->m_PutOnItems[slot].sNativeID;
            if (id!=NATIVEID_NULL() && GLItemMan::GetInstance().GetItem(id))
                quick.equipment[slot]=id;
        }
        quick.skills.clear();
        const DWORD classMask=gm->m_emClass;
        for (auto it=gm->m_ExpSkills.begin(); it!=gm->m_ExpSkills.end(); ++it)
        {
            PGLSKILL sk=GLSkillMan::GetInstance().GetData(it->second.sNativeID);
            if (sk && (sk->m_sLEARN.dwCLASS & classMask) && it->second.wLevel < sk->m_sBASIC.dwMAXLEVEL)
                quick.skills[it->second.sNativeID.dwID]=it->second.wLevel;
        }
        const unsigned cls=static_cast<unsigned>(CharClassToIndex(gm->m_emClass));
        const unsigned lvl=gm->m_wLevel ? static_cast<unsigned>(gm->m_wLevel) : 1u;
        const unsigned sch=static_cast<unsigned>(gm->m_wSchool);
        return Spawn(gm,quick,a,cls,lvl,sch,reply);
    }
    if (args[0]=="spawn" && args.size()==5 && Number(args[1],1,MAX_BOTS,a) && Number(args[2],0,GLCI_NUM_8CLASS-1,b) &&
        Number(args[3],1,GLCONST_CHAR::wMAX_LEVEL,c) && Number(args[4],0,GLCONST_CHAR::wSCHOOLNUM-1,d))
        return Spawn(gm,preset,a,b,c,d,reply);
    if (args[0]=="party" && args.size()==2 && Number(args[1],1,8,a))
    { preset.partySize=a; reply="Party size saved for the next bot spawn."; return true; }
    if (args[0]=="team" && args.size()==2 && Number(args[1],0,1,a))
    {
        preset.team=a;
        reply="CTF team saved for the next spawn; existing bots keep their assigned team."; return true;
    }
    if (args[0]=="reset" && args.size()==1)
    { preset=Preset(); reply="Your next-spawn settings have been reset."; return true; }
    if (args[0]=="guild" && (args.size()==2 || args.size()==3))
    {
        if (args[1]!="off" && (args[1].size()>10 || args[1].find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_")!=std::string::npos))
        { reply="Invalid guild name."; return false; }
        if (args.size()==3 && (!GLCONST_CHAR::dwMAX_CLUBRANK || !Number(args[2],0,(std::min)(GLCONST_CHAR::dwMAX_CLUBRANK,static_cast<DWORD>(MAX_CLUBRANK))-1,a)))
        { reply="Invalid native guild rank."; return false; }
        preset.guild=args[1]=="off"?std::string():args[1]; preset.guildRank=args.size()==3?a:0;
        reply="Guild saved for the next bot spawn."; return true;
    }
    if (args[0]=="point" && args.size()==2 && args[1]=="here")
    { preset.map=gm->m_sMapID; preset.position=gm->GetPosition(); preset.hasPoint=true; reply="Spawn point set to your current map and position."; return true; }
    if (args[0]=="point" && args.size()==6 && Number(args[1],0,65534,a) && Number(args[2],0,65534,b) &&
        Coordinate(args[3],point.x) && Coordinate(args[4],point.y) && Coordinate(args[5],point.z))
    {
        SNATIVEID map(static_cast<WORD>(a),static_cast<WORD>(b));
        if (!GLGaeaServer::GetInstance().GetByMapID(map)) { reply="Map is not loaded on this Field server."; return false; }
        preset.map=map; preset.position=point; preset.hasPoint=true; reply="Spawn point saved."; return true;
    }
    if (args[0]=="attackpoint" && ((args.size()==2 && args[1]=="here") ||
        (args.size()==4 && Coordinate(args[1],point.x) && Coordinate(args[2],point.y) && Coordinate(args[3],point.z))))
    {
        if (args.size()==2) point=gm->GetPosition();
        unsigned moved=0;
        for (std::map<DWORD,Actor>::const_iterator i=m_actors.begin();i!=m_actors.end();++i)
            if (i->second.synthetic)
            {
                GLChar* actor=FindActor(i->first,i->second.characterID);
                if (!actor || actor->m_sMapID!=gm->m_sMapID) continue;
                GLMSG::SNETPC_GOTO message; message.vCurPos=actor->GetPosition(); message.vTarPos=point; message.dwActState=EM_ACT_RUN;
                if (SUCCEEDED(actor->ServerBotAction(reinterpret_cast<NET_MSG_GENERIC*>(&message))))
                { if (actor->m_pAutoPilot) actor->m_pAutoPilot->m_vPos=point; ++moved; }
            }
        std::ostringstream s; s<<moved<<" bot navigation requests accepted toward the attack point."; reply=s.str(); return moved!=0;
    }
    if (args[0]=="item" && args.size()==4 && Number(args[1],0,SLOT_NSIZE_S_2-1,a) && Number(args[2],0,65534,b) && Number(args[3],0,65534,c))
    {
        SNATIVEID id(static_cast<WORD>(b),static_cast<WORD>(c));
        if (!GLItemMan::GetInstance().GetItem(id)) { reply="Item definition is missing."; return false; }
        preset.equipment[a]=id; reply="Equipment saved for the next bot spawn."; return true;
    }
    if (args[0]=="skill" && args.size()==4 && Number(args[1],0,65534,a) && Number(args[2],0,65534,b) && Number(args[3],0,SKILL::MAX_SKILL_LEVEL-1,c))
    {
        SNATIVEID id(static_cast<WORD>(a),static_cast<WORD>(b)); PGLSKILL skill=GLSkillMan::GetInstance().GetData(id);
        if (!skill || c>=skill->m_sBASIC.dwMAXLEVEL) { reply="Skill definition/level is invalid."; return false; }
        preset.skills[id.dwID]=static_cast<WORD>(c); reply="Learned skill saved for the next bot spawn."; return true;
    }
    if ((args[0]=="hunt" || args[0]=="pvp" || args[0]=="stand") && args.size()==1)
    {
        preset.mode=args[0]=="hunt"?HUNTING:args[0]=="pvp"?EVENT_PVP:STANDING;
        for (std::map<DWORD,Actor>::iterator i=m_actors.begin();i!=m_actors.end();++i)
            if (i->second.synthetic) SetMode(FindActor(i->first,i->second.characterID),preset.mode);
        reply="Bot mode updated; combat uses normal server action validation."; return true;
    }
    if (args[0]=="event" && args.size()==2)
    {
        unsigned joined=0;
        for (std::map<DWORD,Actor>::iterator i=m_actors.begin();i!=m_actors.end();++i)
            if (i->second.synthetic)
            {
                GLChar* actor=FindActor(i->first,i->second.characterID);
                if (actor && GLServerBotEvents::Join(actor,args[1].c_str(),reply)) { SetMode(actor,EVENT_PVP); ++joined; }
            }
        if (!joined) { if (reply.empty()) reply="No eligible bot joined this event."; return false; }
        std::ostringstream s; s<<joined<<" bots accepted by native event registration."; reply=s.str(); return true;
    }
    if (args[0]=="clear" && args.size()==1)
    {
        for (std::map<DWORD,Actor>::const_iterator i=m_actors.begin();i!=m_actors.end();++i)
            if (i->second.synthetic) GLGaeaServer::GetInstance().ReserveDropOutPC(i->first);
        reply="All server bots scheduled for native world removal."; return true;
    }
    reply="Invalid bot command; use bot help."; return false;
}
