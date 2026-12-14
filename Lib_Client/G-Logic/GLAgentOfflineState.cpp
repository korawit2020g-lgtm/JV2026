#include "stdafx.h"
#include "GLAgentOfflineState.h"
#include <map>
namespace
{
    struct Lock { CRITICAL_SECTION value; Lock(){InitializeCriticalSection(&value);} ~Lock(){DeleteCriticalSection(&value);} } lock;
    std::map<DWORD, GLAgentOfflineState::State> states;
    struct Guard { Guard(){EnterCriticalSection(&lock.value);} ~Guard(){LeaveCriticalSection(&lock.value);} };
}
namespace GLAgentOfflineState
{
    bool Get(DWORD gaea, State& state)
    { Guard guard; auto i=states.find(gaea); if(i==states.end())return false; state=i->second;return true; }
    bool IsRetainedGaea(DWORD gaea) { State state;return Get(gaea,state); }
    bool IsRetainedClient(DWORD client)
    { Guard guard;for(auto& entry:states)if(entry.second.client==client)return true;return false; }
    bool IsDisconnectedClient(DWORD client)
    { Guard guard;for(auto& entry:states)if(entry.second.client==client&&entry.second.disconnected)return true;return false; }
    bool Arm(const State& state)
    {
        if(!state.user||!state.character||!state.request||state.mode<1||state.mode>2)return false;
        Guard guard;auto i=states.find(state.gaea);
        if(i!=states.end()&&(i->second.user!=state.user||i->second.character!=state.character||i->second.client!=state.client||i->second.disconnected))return false;
        for(auto& entry:states)if(entry.first!=state.gaea&&(entry.second.user==state.user||entry.second.client==state.client))return false;
        states[state.gaea]=state;return true;
    }
    bool MarkDisconnected(DWORD gaea,State& state)
    { Guard guard;auto i=states.find(gaea);if(i==states.end()||i->second.disconnected)return false;i->second.disconnected=true;state=i->second;return true; }
    bool Clear(DWORD gaea,DWORD user,DWORD character,State& previous)
    { Guard guard;auto i=states.find(gaea);if(i==states.end()||i->second.user!=user||i->second.character!=character)return false;previous=i->second;states.erase(i);return true; }
    bool ForceClearByGaea(DWORD gaea,State& previous)
    { Guard guard;auto i=states.find(gaea);if(i==states.end())return false;previous=i->second;states.erase(i);return true; }
    bool ForceClearByClient(DWORD client,State& previous)
    { Guard guard;for(auto i=states.begin();i!=states.end();++i){if(i->second.client==client){previous=i->second;states.erase(i);return true;}}return false; }
}
