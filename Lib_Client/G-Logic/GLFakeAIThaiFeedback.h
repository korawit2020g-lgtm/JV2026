#pragma once
#include <climits>
#include <cstring>

// Field responses remain unchanged on the wire; only known UI messages are
// translated here so this client also works with an older Field build.
namespace FakeAIThaiFeedback
{
struct Entry { const char* original; const char* key; };

static const Entry kEntries[] = {
 {"Party size must be 1..8.","TH_GMC_AI_PARTY_SIZE"},
 {"A selected bot already belongs to a party.","TH_GMC_AI_ALREADY_PARTY"},
 {"Only ungrouped server bots may be grouped.","TH_GMC_AI_GROUP_UNGROUPED"},
 {"The native party manager rejected the bot party.","TH_GMC_AI_GROUP_REJECT"},
 {"Native party membership did not match the requested group.","TH_GMC_AI_GROUP_MISMATCH"},
 {"Bot guild name must contain letters, digits or underscore.","TH_GMC_AI_GUILD_NAME_CHARS"},
 {"Bot count exceeds the configured native guild-rank membership limit.","TH_GMC_AI_GUILD_CAPACITY"},
 {"That guild name already exists.","TH_GMC_AI_GUILD_EXISTS"},
 {"Native guild membership rejected a bot.","TH_GMC_AI_GUILD_MEMBER"},
 {"Native guild registration failed.","TH_GMC_AI_GUILD_REGISTER"},
 {"Invalid bot count/class/level/school, or global 100-bot capacity reached.","TH_GMC_AI_SPAWN_INVALID"},
 {"Spawn map is not loaded on this Field server.","TH_GMC_AI_SPAWN_MAP"},
 {"Configured skill does not support this bot class.","TH_GMC_AI_CLASS_SKILL"},
 {"Configured equipment fails native class/level/slot requirements.","TH_GMC_AI_EQUIP_INVALID"},
 {"Native CreatePC failed; check server initialization/map logs.","TH_GMC_AI_CREATE_FAIL"},
 {"Spawn stopped; partial bot group scheduled for removal.","TH_GMC_AI_PARTIAL"},
 {"Bot command is too long.","TH_GMC_AI_LONG"},
 {"Fake AI requires GM level 30.","TH_GMC_AI_REQUIRE30"},
 {"Too many command arguments.","TH_GMC_AI_MANY_ARGS"},
 {"bot spawn <1..100> <class0..15> <level> <school>; point here|<map> <sub> <x> <y> <z>; party <1..8>; guild <name|off> [rank]; team <0|1>; attackpoint here|<x> <y> <z>; item <slot> <main> <sub>; skill <main> <sub> <level0based>; hunt|pvp|stand; event <name>; clear; status","TH_GMC_AI_HELP"},
 {"Party size saved for the next bot spawn.","TH_GMC_AI_PARTY_SAVED"},
 {"CTF team saved for the next spawn; existing bots keep their assigned team.","TH_GMC_AI_TEAM_SAVED"},
 {"Your next-spawn settings have been reset.","TH_GMC_AI_RESET"},
 {"Invalid guild name.","TH_GMC_AI_GUILD_INVALID"},
 {"Invalid native guild rank.","TH_GMC_AI_RANK_INVALID"},
 {"Guild saved for the next bot spawn.","TH_GMC_AI_GUILD_SAVED"},
 {"Spawn point set to your current map and position.","TH_GMC_AI_POINT_HERE"},
 {"Map is not loaded on this Field server.","TH_GMC_AI_MAP_MISSING"},
 {"Spawn point saved.","TH_GMC_AI_POINT_SAVED"},
 {"Item definition is missing.","TH_GMC_AI_ITEM_MISSING"},
 {"Equipment saved for the next bot spawn.","TH_GMC_AI_ITEM_SAVED"},
 {"Skill definition/level is invalid.","TH_GMC_AI_SKILL_INVALID"},
 {"Learned skill saved for the next bot spawn.","TH_GMC_AI_SKILL_SAVED"},
 {"Bot mode updated; combat uses normal server action validation.","TH_GMC_AI_MODE_SAVED"},
 {"No eligible bot joined this event.","TH_GMC_AI_NO_EVENT"},
 {"All server bots scheduled for native world removal.","TH_GMC_AI_CLEARED"},
 {"Invalid bot command; use bot help.","TH_GMC_AI_INVALID"},
 {"Event must be registering/battling and the bot must be on its configured event map.","TH_GMC_AI_EVENT_STATE"},
 {"Bot level does not meet this event's normal entry requirement.","TH_GMC_AI_EVENT_LEVEL"},
 {"Only a live, server-owned character can use bot event enrollment.","TH_GMC_AI_EVENT_OWNER"},
 {"Tyranny school participant limit reached.","TH_GMC_AI_EVENT_TYRANNY_FULL"},
 {"School Wars school participant limit reached.","TH_GMC_AI_EVENT_SCHOOL_FULL"},
 {"Set bot team 0 or bot team 1 before CTF enrollment.","TH_GMC_AI_EVENT_CTF_TEAM"},
 {"CTF team participant limit reached.","TH_GMC_AI_EVENT_CTF_FULL"},
 {"WoE bots must belong to an actual server guild.","TH_GMC_AI_EVENT_WOE_GUILD"},
 {"Club DM requires a native guild meeting its configured rank limit.","TH_GMC_AI_EVENT_CLUB_GUILD"},
 {"Party Battle Grounds bots must be members of an actual server party.","TH_GMC_AI_EVENT_PBG_PARTY"},
 {"Unknown event: tyranny, schoolwars, ctf, woe, clubdm or pbg.","TH_GMC_AI_EVENT_UNKNOWN"},
 {"Native event registration did not create a participant record.","TH_GMC_AI_EVENT_FAILED"}
};

inline bool Consume(const char*& p,const char* s)
{
 const size_t n=strlen(s); if(strncmp(p,s,n)!=0)return false; p+=n; return true;
}
inline bool Number(const char*& p,unsigned& n)
{
 if(*p<'0'||*p>'9')return false; n=0;
 do { const unsigned digit=static_cast<unsigned>(*p-'0');
  if(n>(UINT_MAX-digit)/10)return false; n=n*10+digit; ++p;
 } while(*p>='0'&&*p<='9');
 return true;
}
inline CString Translate(const char* text)
{
 if(!text)return CString();
 for(size_t i=0;i<sizeof(kEntries)/sizeof(kEntries[0]);++i)
  if(strcmp(text,kEntries[i].original)==0)return CString(ID2GAMEEXTEXT(kEntries[i].key));
 unsigned a=0,b=0,c=0;const char* p=text;CString translated;
 if(Consume(p,"Spawned ")&&Number(p,a)&&Consume(p," native server characters; active bots ")&&Number(p,b)&&Consume(p,"/100.")&&!*p)
 {translated.Format(ID2GAMEEXTEXT("TH_GMC_AI_COUNT_FMT"),a,b);return translated;}
 p=text;
 if(Consume(p,"Native bots ")&&Number(p,a)&&Consume(p,"/100; party size ")&&Number(p,b)&&Consume(p,"; mode ")&&Number(p,c)&&!*p)
 {const char* mode=ID2GAMEEXTEXT(c==0?"TH_GMC_AI_MODE_STAND":c==1?"TH_GMC_AI_MODE_HUNT":c==2?"TH_GMC_AI_MODE_PVP":"TH_GMC_AI_MODE_UNKNOWN");translated.Format(ID2GAMEEXTEXT("TH_GMC_AI_STATUS_FMT"),a,b,mode);return translated;}
 p=text;
 if(Number(p,a)&&Consume(p," bot navigation requests accepted toward the attack point.")&&!*p)
 {translated.Format(ID2GAMEEXTEXT("TH_GMC_AI_MOVE_FMT"),a);return translated;}
 p=text;
 if(Number(p,a)&&Consume(p," bots accepted by native event registration.")&&!*p)
 {translated.Format(ID2GAMEEXTEXT("TH_GMC_AI_JOIN_FMT"),a);return translated;}
 return CString(text);
}
}
