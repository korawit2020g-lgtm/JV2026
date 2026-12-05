#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "../Lib_Client/G-Logic/GLAgentOfflineState.h"
#include <thread>
#include <atomic>
#include <iostream>
#include <stdexcept>
using namespace GLAgentOfflineState;
static void Need(bool value,const char* text){if(!value)throw std::runtime_error(text);}
static State Make(DWORD offset){State s;s.gaea=100+offset;s.client=200+offset;s.user=300+offset;s.character=400+offset;s.request=1+offset;s.mode=1;return s;}
int main(){try{
 State s=Make(0),copy;Need(Arm(s)&&Arm(s),"same identity arm/update");
 State duplicate=s;duplicate.gaea+=1000;Need(!Arm(duplicate),"duplicate account/client rejected");
 duplicate=s;duplicate.user+=1000;duplicate.character+=1000;Need(!Arm(duplicate),"changed account under same gaea rejected");
 duplicate=s;duplicate.client+=1000;Need(!Arm(duplicate),"changed client under same gaea rejected");
 Need(IsRetainedGaea(s.gaea)&&IsRetainedClient(s.client)&&!IsDisconnectedClient(s.client),"armed state");
 Need(!Clear(s.gaea,s.user+1,s.character,copy)&&Get(s.gaea,copy),"wrong account clear preserves state");
 Need(!Clear(s.gaea,s.user,s.character+1,copy),"wrong character clear rejected");
 Need(MarkDisconnected(s.gaea,copy)&&copy.disconnected&&IsDisconnectedClient(s.client),"disconnect retains exact identity");
 Need(!Arm(s),"disconnected identity cannot be silently restored by arm");
 Need(Clear(s.gaea,s.user,s.character,copy)&&copy.disconnected&&!IsRetainedGaea(s.gaea)&&!IsRetainedClient(s.client),"clear/restoration releases identity");
 Need(!Clear(s.gaea,s.user,s.character,copy),"duplicate clear rejected");
 s.client+=1000;Need(Arm(s)&&Clear(s.gaea,s.user,s.character,copy),"restored identity can arm on a new connection");
 std::atomic<unsigned> failures(0);
 auto work=[&](DWORD offset){for(unsigned i=0;i<1000;++i){State state=Make(offset),observed;
  if(!Arm(state)||!Get(state.gaea,observed)||observed.user!=state.user||!MarkDisconnected(state.gaea,observed)||!Clear(state.gaea,state.user,state.character,observed)||!observed.disconnected)++failures;
 }};
 std::thread first(work,1),second(work,2);first.join();second.join();Need(failures==0,"two-account concurrent lifecycle");
 std::cout<<"PASS Agent offline registry: exact identities, duplicate connections, restoration, 2000 threaded lifecycles.\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
