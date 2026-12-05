#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "../Lib_Client/G-Logic/GLOfflineClientState.h"
#include "../Lib_Client/G-Logic/GLFieldOfflineState.h"
#include "../Lib_Client/G-Logic/GLAgentOfflineState.h"
#include <atomic>
#include <iostream>
#include <stdexcept>
#include <thread>

namespace
{
    void Need(bool value, const char* message)
    {
        if (!value) throw std::runtime_error(message);
    }

    GLFieldOfflineState::State FieldState(DWORD offset)
    {
        GLFieldOfflineState::State state;
        state.gaea=100+offset; state.client=200+offset; state.user=300+offset;
        state.character=400+offset; state.request=500+offset; state.mode=1;
        return state;
    }

    void ClientRequests()
    {
        GLOfflineClientState request;
        Need(!request.Complete(1,1,400,true,100),"unsolicited ACK must not return to login");
        Need(request.Begin(1,400,100),"explicit AFK request");
        const DWORD first=request.Request();
        Need(!request.TakeReady() && request.Pending(),"pending survives normal frame");
        Need(!request.Begin(2,400,101),"cannot overlap requests");
        Need(!request.Complete(first,2,400,true,101),"wrong mode ACK");
        Need(!request.Complete(first,1,401,true,101),"wrong character ACK");
        request.Reset();
        Need(!request.Complete(first,1,400,true,102),"cancelled ACK ignored");
        Need(request.Begin(1,400,103),"rearm after cancellation");
        const DWORD second=request.Request();
        Need(second!=first && !request.Complete(first,1,400,true,104),"old ACK cannot complete new request");
        Need(request.Complete(second,1,400,true,104),"exact ACK schedules transition");
        Need(request.TakeReady() && !request.TakeReady(),"transition executes once");
        Need(request.Begin(2,400,1000),"hunt pending timeout");
        Need(request.Expired(16000) && !request.Complete(request.Request(),2,400,true,16000),"late ACK cannot disconnect");
        request.Reset();
        Need(request.Begin(2,400,20000),"server rejection request");
        Need(request.Complete(request.Request(),2,400,false,20001) && !request.TakeReady(),"server rejection keeps client connected");
        Need(!request.Begin(0,400,30000) && !request.Begin(2,0,30000),"invalid mode/character rejected");
    }

    void FieldRace()
    {
        GLFieldOfflineState::Registry registry;
        GLFieldOfflineState::State state=FieldState(0), observed;
        Need(!registry.Retain(state.gaea,state.client,state.user,state.character),"early direct close must follow normal cleanup");
        Need(registry.Confirm(state),"trusted ACK retains exact Field identity");
        Need(!registry.Retain(state.gaea,state.client+1,state.user,state.character),"wrong transport cannot retain");
        Need(!registry.Retain(state.gaea,state.client,state.user+1,state.character),"wrong account cannot retain");
        Need(!registry.Retain(state.gaea,state.client,state.user,state.character+1),"wrong character cannot retain");
        Need(registry.Retain(state.gaea,state.client,state.user,state.character),"direct Field closes before Agent detach");
        Need(registry.Retain(state.gaea,state.client,state.user,state.character),"duplicate close is idempotent");
        Need(registry.Get(state.gaea,observed) && observed.disconnected,"reserved actor remains until Agent detach");
        Need(!registry.Confirm(state),"late duplicate ACK cannot reset disconnected session");
        registry.Clear(state.gaea,state.user,state.character,state.request+1);
        Need(registry.Get(state.gaea,observed),"old cancellation cannot clear a different token");
        registry.Clear(state.gaea,state.user,state.character,state.request);
        Need(!registry.Retain(state.gaea,state.client,state.user,state.character),"cancelled session no longer retains");
        ++state.request;
        Need(registry.Confirm(state),"new identity request may arm after clear");
        registry.Clear(state.gaea,state.user,state.character,0);
        Need(!registry.Get(state.gaea,observed),"Agent transport loss removes retention");

        std::atomic<unsigned> failures(0);
        auto worker=[&](DWORD offset)
        {
            for (unsigned n=0;n<2000;++n)
            {
                GLFieldOfflineState::State s=FieldState(offset), copy;
                s.request+=n;
                if (!registry.Confirm(s) || !registry.Retain(s.gaea,s.client,s.user,s.character) ||
                    !registry.Get(s.gaea,copy) || !copy.disconnected || copy.request!=s.request)
                    ++failures;
                registry.Clear(s.gaea,s.user,s.character,s.request);
            }
        };
        std::thread first(worker,1), second(worker,2);
        first.join(); second.join();
        Need(failures==0,"threaded Field close/confirm/cancel identities");
    }

    void AgentToken()
    {
        GLAgentOfflineState::State state, observed;
        state.gaea=100;state.client=200;state.user=300;state.character=400;state.mode=1;
        Need(!GLAgentOfflineState::Arm(state),"uncorrelated Agent arm rejected");
        state.request=7;
        Need(GLAgentOfflineState::Arm(state),"Agent accepts correlated request");
        Need(GLAgentOfflineState::MarkDisconnected(state.gaea,observed) && observed.request==7,"Agent detach preserves token");
        Need(GLAgentOfflineState::Clear(state.gaea,state.user,state.character,observed),"Agent cleanup");
    }
}

int main()
{
    try
    {
        ClientRequests(); FieldRace(); AgentToken();
        std::cout<<"PASS offline lifecycle: explicit requests, cancel/rearm/late ACKs, one deferred transition, direct-Field-first retention, Agent token, 4000 threaded lifecycles.\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr<<"FAIL "<<error.what()<<"\n";
        return 1;
    }
}
