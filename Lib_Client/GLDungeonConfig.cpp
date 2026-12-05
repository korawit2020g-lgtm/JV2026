#include "stdafx.h"
#include "G-Logic/GLDungeonConfig.h"
#include "../Lib_Engine/Common/IniLoader.h"
#include "../Lib_Engine/G-Logic/GLogic.h"
#include <cmath>

namespace JDungeon
{
namespace
{
    bool Text(CIniLoader& ini,const std::string& section,const char* key,std::string& value,int index=0,int size=1)
    { return ini.getflag<std::string>(section,key,index,size,value); }
    bool Number(CIniLoader& ini,const std::string& section,const char* key,DWORD& value,DWORD low,DWORD high,int index=0,int size=1)
    {
        std::string text; if(!Text(ini,section,key,text,index,size)||text.empty()||text.find_first_not_of("0123456789")!=std::string::npos)return false;
        char* end=NULL;unsigned long n=strtoul(text.c_str(),&end,10);
        if(!end||*end||n<low||n>high)return false;value=(DWORD)n;return true;
    }
    bool Real(CIniLoader& ini,const std::string& section,const char* key,float& value,float low,float high,int index=0,int size=1)
    {
        std::string text;if(!Text(ini,section,key,text,index,size)||text.empty())return false;
        char* end=NULL;double n=strtod(text.c_str(),&end);
        if(!end||*end||!std::isfinite(n)||n<low||n>high)return false;value=(float)n;return true;
    }
    bool MapID(CIniLoader& ini,const std::string& section,const char* key,SNATIVEID& value)
    { DWORD a=0,b=0;if(!Number(ini,section,key,a,0,MAXLANDMID-1,0,2)||!Number(ini,section,key,b,0,MAXLANDSID-1,1,2))return false;value=SNATIVEID((WORD)a,(WORD)b);return true; }
    void Hash(DWORD& hash,const void* bytes,size_t size) { const BYTE* p=(const BYTE*)bytes;for(size_t i=0;i<size;++i)hash=(hash^p[i])*16777619u; }
    template<class T>void Hash(DWORD& hash,const T& value){Hash(hash,&value,sizeof(value));}
}
Config& Config::Get(){static Config value;return value;}
const Definition* Config::Find(DWORD id)const{for(size_t i=0;i<m_definitions.size();++i)if(m_definitions[i].id==id)return &m_definitions[i];return NULL;}
bool Config::Load()
{
    if(m_attempted)return m_loaded;m_attempted=true;
    CIniLoader ini;ini.SetUseErrorMsgBox(FALSE);ini.SetZipFile(GLOGIC::strGLOGIC_SERVER_ZIPFILE);
    const std::string dungeonPath = std::string(GLOGIC::GetServerPath()) + "dungeon.ini";
    CIniLoader looseIni; looseIni.SetUseErrorMsgBox(FALSE);
    CIniLoader* activeIni = &ini;
    if (!ini.open(dungeonPath, false))
    {
        // Fallback to loose data\glogicserver\dungeon.ini when not packed in GLogicServer.rcc.
        if (!looseIni.open(dungeonPath, false)) return false;
        activeIni = &looseIni;
    }
    CIniLoader& cfg = *activeIni;
    std::string server;
    if(!Text(cfg,"SERVER","key",server)||server.empty()||server.size()>48||server.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-")!=std::string::npos)return false;
    std::vector<Definition> definitions;DWORD hash=2166136261u;
    Hash(hash,server.c_str(),server.size()+1);
    for(DWORD id=1;id<=MaxDefinitions;++id)
    {
        Definition d;d.id=id;char sec[32];sprintf_s(sec,"DUNGEON%lu",id);std::string name;DWORD waveCount=0,after=0;
        if(!Text(cfg,sec,"name",name)||name.empty()||name.size()>=sizeof(d.name)||
            !Number(cfg,sec,"min_level",d.minLevel,1,65534)||!Number(cfg,sec,"member_limit",d.memberLimit,1,MaxMembers)||
            !Number(cfg,sec,"min_members",d.minMembers,1,d.memberLimit)||!Number(cfg,sec,"daily_limit",d.dailyLimit,1,65535)||
            !Number(cfg,sec,"duration",d.duration,30,86400)||!Number(cfg,sec,"exit_delay",d.exitDelay,5,300)||
            !Number(cfg,sec,"reward_points",d.rewardPoints,1,1000000)||!MapID(cfg,sec,"base_map",d.baseMap)||
            !MapID(cfg,sec,"exit_map",d.exitMap)||d.baseMap.wSubID||d.exitMap.wSubID||
            !Number(cfg,sec,"entry_gate",d.entryGate,0,65535)||!Number(cfg,sec,"exit_gate",d.exitGate,0,65535)||
            !Number(cfg,sec,"after_clear",after,0,1)||!Number(cfg,sec,"wave_count",waveCount,1,MaxWaves))return false;
        StringCchCopyA(d.name,sizeof(d.name),name.c_str());d.afterClear=after!=0;
        Hash(hash,d.id);Hash(hash,d.minLevel);Hash(hash,d.memberLimit);Hash(hash,d.minMembers);Hash(hash,d.dailyLimit);Hash(hash,d.duration);Hash(hash,d.exitDelay);Hash(hash,d.rewardPoints);
        Hash(hash,d.baseMap.dwID);Hash(hash,d.exitMap.dwID);Hash(hash,d.entryGate);Hash(hash,d.exitGate);Hash(hash,after);Hash(hash,d.name,strlen(d.name)+1);Hash(hash,waveCount);
        for(DWORD w=1;w<=waveCount;++w)
        {
            char section[32];sprintf_s(section,"D%luW%lu",id,w);Wave wave;DWORD spawnCount=0,total=0;
            if(!Number(cfg,section,"delay",wave.delay,0,300)||!Number(cfg,section,"time_limit",wave.timeLimit,10,86400)||
               !Real(cfg,section,"spread",wave.spread,0.f,100.f)||!Number(cfg,section,"spawn_count",spawnCount,1,MaxSpawns))return false;
            Hash(hash,wave.delay);Hash(hash,wave.timeLimit);Hash(hash,wave.spread);Hash(hash,spawnCount);
            for(DWORD s=0;s<spawnCount;++s)
            {
                char key[20];sprintf_s(key,"spawn%lu",s);Spawn spawn;DWORD main=0,sub=0;
                if(!Number(cfg,section,key,main,0,2047,0,6)||!Number(cfg,section,key,sub,0,1023,1,6)||
                   !Number(cfg,section,key,spawn.count,1,512,2,6)||!Real(cfg,section,key,spawn.offset.x,-500.f,500.f,3,6)||
                   !Real(cfg,section,key,spawn.offset.y,-100.f,100.f,4,6)||!Real(cfg,section,key,spawn.offset.z,-500.f,500.f,5,6))return false;
                total+=spawn.count;if(total>512)return false;spawn.crow=SNATIVEID((WORD)main,(WORD)sub);
                Hash(hash,spawn.crow.dwID);Hash(hash,spawn.count);Hash(hash,spawn.offset.x);Hash(hash,spawn.offset.y);Hash(hash,spawn.offset.z);wave.spawns.push_back(spawn);
            }
            d.waves.push_back(wave);
        }
        definitions.push_back(d);
    }
    m_definitions.swap(definitions);m_serverKey=server;m_fingerprint=hash?hash:1;m_loaded=true;
    CDebugSet::ToLogFile("[DUNGEON] RCC config loaded: definitions=%u fingerprint=%08lx",(unsigned)m_definitions.size(),m_fingerprint);
    return true;
}
}
