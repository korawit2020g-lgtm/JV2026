#include "stdafx.h"
#include "./GLServerBotEvents.h"
#include "./GLServerBots.h"
#include "./GLGaeaServer.h"
#include "./GLPVPTyrannyField.h"
#include "./GLPVPSchoolWarsField.h"
#include "./GLPVPCaptureTheFlagField.h"
#include "./GLPVPWoeField.h"
#include "./PVPClubDeathMatchField.h"
#include "./PVPPartyBattleGroundsField.h"
#include "./PVPPartyBattleGroundsMsg.h"

namespace
{
    template<class T> void Identity(T& data, GLChar* actor)
    {
        data.dwInfoCharID=actor->m_dwCharID;
        data.wInfoSchool=actor->m_wSchool;
        data.wInfoClass=static_cast<WORD>(CharClassToIndex(actor->m_emClass));
        StringCchCopy(data.szInfoCharName,_countof(data.szInfoCharName),actor->m_szName);
    }
    template<class T> bool Conditions(T& event, GLChar* actor, SNATIVEID map, std::string& error)
    {
        if ((!event.IsRegister() && !event.IsBattle()) || actor->m_sMapID!=map)
        { error="Event must be registering/battling and the bot must be on its configured event map."; return false; }
        if (actor->m_wLevel<event.m_wLevelReq)
        { error="Bot level does not meet this event's normal entry requirement."; return false; }
        return true;
    }
    template<class T> unsigned SchoolCount(T& event, WORD school)
    {
        unsigned count=0;
        GLGaeaServer& server=GLGaeaServer::GetInstance();
        for (DWORD id=0;id<server.GetMaxClient();++id)
        {
            GLChar* actor=server.GetChar(id);
            if (actor && actor->m_wSchool==school && event.PlayerDataGet(actor->m_dwCharID)) ++count;
        }
        return count;
    }
    unsigned TeamCount(GLPVPCaptureTheFlagField& event, WORD team)
    {
        unsigned count=0; GLGaeaServer& server=GLGaeaServer::GetInstance();
        for (DWORD id=0;id<server.GetMaxClient();++id)
        {
            GLChar* actor=server.GetChar(id);
            CAPTURE_THE_FLAG_PLAYER_DATA* data=actor?event.PlayerDataGet(actor->m_dwCharID):NULL;
            if (data && data->wInfoTeam==team) ++count;
        }
        return count;
    }
}

bool GLServerBotEvents::Join(GLChar* actor, const char* name, std::string& error)
{
    if (!actor || !name || !actor->m_pLandMan || !actor->IsValidBody() ||
        GLGaeaServer::GetInstance().GetChar(actor->m_dwGaeaID)!=actor ||
        !GLServerBots::IsSyntheticCharacterID(actor->m_dwCharID) ||
        actor->m_wSchool>=GLCONST_CHAR::wSCHOOLNUM || CharClassToIndex(actor->m_emClass)>=GLCI_NUM_8CLASS)
    { error="Only a live, server-owned character can use bot event enrollment."; return false; }
    if (!strcmp(name,"tyranny"))
    {
        GLPVPTyrannyField& event=GLPVPTyrannyField::GetInstance();
        if (!actor->m_pLandMan->m_bPVPTyrannyMap || !Conditions(event,actor,event.m_sScheduleNext.getBatteMap(),error)) return false;
        if (event.PlayerDataGet(actor->m_dwCharID)) return true;
        if (!event.m_wPlayerLimit || SchoolCount(event,actor->m_wSchool)>=event.m_wPlayerLimit)
        { error="Tyranny school participant limit reached."; return false; }
        TYRANNY_REGISTER_DATA data; Identity(data,actor); data.bLateJoin=event.IsBattle()?TRUE:FALSE;
        GLMSG::SNETPC_TYRANNY_A2F_PLAYER_DATA message; message.ADDRANK(data);
        event.MsgProcess(reinterpret_cast<NET_MSG_GENERIC*>(&message),actor->m_dwClientID,actor->m_dwGaeaID);
        if (event.PlayerDataGet(actor->m_dwCharID)) return true;
    }
    else if (!strcmp(name,"schoolwars"))
    {
        GLPVPSchoolWarsField& event=GLPVPSchoolWarsField::GetInstance();
        if (!actor->m_pLandMan->m_bPVPSchoolWarsMap || !Conditions(event,actor,event.m_sMap,error)) return false;
        if (event.PlayerDataGet(actor->m_dwCharID)) return true;
        if (!event.m_wPlayerLimit || SchoolCount(event,actor->m_wSchool)>=event.m_wPlayerLimit)
        { error="School Wars school participant limit reached."; return false; }
        SCHOOLWARS_REGISTER_DATA data; Identity(data,actor);
        GLMSG::SNETPC_SCHOOLWARS_A2F_PLAYER_DATA message; message.ADDRANK(data);
        event.MsgProcess(reinterpret_cast<NET_MSG_GENERIC*>(&message),actor->m_dwClientID,actor->m_dwGaeaID);
        if (event.PlayerDataGet(actor->m_dwCharID)) return true;
    }
    else if (!strcmp(name,"ctf"))
    {
        GLPVPCaptureTheFlagField& event=GLPVPCaptureTheFlagField::GetInstance();
        if (!actor->m_pLandMan->m_bPVPCaptureTheFlagMap || !Conditions(event,actor,event.m_sMap,error)) return false;
        if (actor->m_wCaptureTheFlagTeam>=CAPTURE_THE_FLAG_TEAM_SIZE)
        { error="Set bot team 0 or bot team 1 before CTF enrollment."; return false; }
        if (event.PlayerDataGet(actor->m_dwCharID)) return true;
        const unsigned count=TeamCount(event,actor->m_wCaptureTheFlagTeam);
        if (!event.m_wPlayerLimit || count>=event.m_wPlayerLimit)
        { error="CTF team participant limit reached."; return false; }
        CAPTURE_THE_FLAG_REGISTER_DATA data; Identity(data,actor); data.wInfoTeam=actor->m_wCaptureTheFlagTeam;
        GLMSG::SNETPC_CAPTURE_THE_FLAG_A2F_PLAYER_DATA message; message.ADDRANK(data);
        event.MsgProcess(reinterpret_cast<NET_MSG_GENERIC*>(&message),actor->m_dwClientID,actor->m_dwGaeaID);
        if (event.PlayerDataGet(actor->m_dwCharID)) return true;
    }
    else if (!strcmp(name,"woe"))
    {
        GLPVPWoeField& event=GLPVPWoeField::GetInstance();
        if (!actor->m_pLandMan->m_bPVPWoeMap || !Conditions(event,actor,event.m_sMap,error)) return false;
        GLCLUB* guild=GLGaeaServer::GetInstance().GetClubMan().GetClub(actor->m_dwGuild);
        if (!guild || !guild->GetMember(actor->m_dwCharID))
        { error="WoE bots must belong to an actual server guild."; return false; }
        if (event.PlayerDataGet(actor->m_dwCharID)) return true;
        WOE_REGISTER_DATA data; Identity(data,actor);
        GLMSG::SNETPC_WOE_A2F_PLAYER_DATA message; message.ADDRANK(data);
        event.MsgProcess(reinterpret_cast<NET_MSG_GENERIC*>(&message),actor->m_dwClientID,actor->m_dwGaeaID);
        if (event.PlayerDataGet(actor->m_dwCharID)) return true;
    }
    else if (!strcmp(name,"clubdm"))
    {
        PVPClubDeathMatchField& event=PVPClubDeathMatchField::GetInstance();
        if (!actor->m_pLandMan->m_bPVPClubDeathMatchBattleMap || !Conditions(event,actor,event.m_sBattleMap,error)) return false;
        GLCLUB* guild=GLGaeaServer::GetInstance().GetClubMan().GetClub(actor->m_dwGuild);
        if (!guild || !guild->GetMember(actor->m_dwCharID) || guild->m_dwRank<event.m_wClubLevelLimit)
        { error="Club DM requires a native guild meeting its configured rank limit."; return false; }
        PVP_CLUB_DEATH_MATCH_CLUB_DATA* current=event.GetClubData(guild->m_dwID);
        if (current && current->PlayerDataGet(actor->m_dwCharID)) return true;
        PVP_CLUB_DEATH_MATCH_REGISTER_DATA data;
        data.dwCharID=actor->m_dwCharID; data.wCharSchool=actor->m_wSchool;
        data.wCharClass=static_cast<WORD>(CharClassToIndex(actor->m_emClass));
        StringCchCopy(data.szCharName,_countof(data.szCharName),actor->m_szName);
        GLMSG::SNETPC_PVP_CLUB_DEATH_MATCH_A2F_CLUB_DATA message;
        message.dwClubID=guild->m_dwID; message.dwClubMarkVer=guild->m_dwMarkVER;
        StringCchCopy(message.szClubName,_countof(message.szClubName),guild->m_szName);
        StringCchCopy(message.szMasterName,_countof(message.szMasterName),guild->m_szMasterName);
        message.ADDRANK(data);
        event.MsgProcess(reinterpret_cast<NET_MSG_GENERIC*>(&message),actor->m_dwClientID,actor->m_dwGaeaID);
        current=event.GetClubData(guild->m_dwID);
        if (current && current->PlayerDataGet(actor->m_dwCharID)) return true;
    }
    else if (!strcmp(name,"pbg"))
    {
        PVPPBG::ManagerField& event=PVPPBG::ManagerField::GetInstance();
        if (!actor->m_pLandMan->m_bPVPPBGBattleMap || !Conditions(event,actor,event.m_sBattleMap,error)) return false;
        GLPARTY_FIELD* party=GLGaeaServer::GetInstance().GetParty(actor->m_dwPartyID);
        if (!party || !party->ISMEMBER(actor->m_dwGaeaID))
        { error="Party Battle Grounds bots must be members of an actual server party."; return false; }
        if (event.PlayerDataGet(actor->m_dwCharID)) return true;
        PVPPBG::REGISTER_DATA data; Identity(data,actor);
        GLMSG::SNETPC_PVP_PBG_A2F_PLAYER_DATA message; message.ADDRANK(data);
        event.MsgProcess(reinterpret_cast<NET_MSG_GENERIC*>(&message),actor->m_dwClientID,actor->m_dwGaeaID);
        if (event.PlayerDataGet(actor->m_dwCharID)) return true;
    }
    else { error="Unknown event: tyranny, schoolwars, ctf, woe, clubdm or pbg."; return false; }
    error="Native event registration did not create a participant record.";
    return false;
}
