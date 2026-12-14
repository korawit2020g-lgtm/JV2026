#pragma once
#include <windows.h>
namespace GLAgentOfflineState
{
    struct State
    {
        DWORD gaea, client, user, character, request;
        BYTE mode;
        bool disconnected;
        State() : gaea(0),client(0),user(0),character(0),request(0),mode(0),disconnected(false) {}
    };
    bool IsRetainedGaea(DWORD gaea);
    bool IsRetainedClient(DWORD client);
    bool IsDisconnectedClient(DWORD client);
    bool Get(DWORD gaea, State& state);
    bool Arm(const State& state);
    bool MarkDisconnected(DWORD gaea, State& state);
    bool Clear(DWORD gaea, DWORD user, DWORD character, State& previous);
    bool ForceClearByGaea(DWORD gaea, State& previous);
    bool ForceClearByClient(DWORD client, State& previous);
}
