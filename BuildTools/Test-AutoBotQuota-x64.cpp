#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "../Lib_Client/G-Logic/GLAutoPilotQuota.h"
#include <stdexcept>
#include <iostream>
using namespace GLAutoBotQuota;
static void Check(bool value,const char* message){if(!value)throw std::runtime_error(message);}
static void Store(const std::string& root,DWORD account,DWORD day,uint64_t used,bool corrupt=false){
 Record record={0x51425041,1,account,day,used,0,0};record.checksum=Checksum(record);if(corrupt)record.checksum^=1;
 char name[80];sprintf_s(name,"\\Data\\AutoBotQuota\\account-%lu.usage",account);
 HANDLE file=CreateFileA((root+name).c_str(),GENERIC_WRITE,0,NULL,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
 Check(file!=INVALID_HANDLE_VALUE,"fixture ledger open");DWORD wrote=0;bool ok=WriteFile(file,&record,sizeof(record),&wrote,NULL)&&wrote==sizeof(record);CloseHandle(file);Check(ok,"fixture ledger write");
}
int main(int argc,char** argv){try{
 Check(argc==2,"isolated test directory required");std::string root=argv[1];Check(CreateDirectoryA(root.c_str(),NULL)!=FALSE,"new isolated test root required");
 static_assert(sizeof(Record)==32,"fixed quota ledger layout");
 Check(BangkokDay(17ULL*60*60*1000-1)==0,"before Bangkok midnight");
 Check(BangkokDay(17ULL*60*60*1000)==1,"Bangkok midnight reset");
 const DWORD day=20000;Account actor,duplicate,other;
 Check(actor.Open(root,101,day)==Ready&&actor.RemainingSeconds()==28800,"eight-hour initial account");
 Check(duplicate.Open(root,101,day)==Busy,"same-account cross-instance exclusive lease");
 Check(other.Open(root,102,day)==Ready,"other account independent lease");other.Close();
 Check(actor.Spend(250,day)==Ready&&actor.RemainingSeconds()==28799,"charge partial second before action");
 actor.Close();Check(actor.Open(root,101,day)==Ready&&actor.RemainingSeconds()==28799,"reconnect retains prepaid usage");
 Check(actor.Spend(1000,day)==Ready&&actor.RemainingSeconds()==28798,"continued quota charge");
 Check(actor.Spend(1000000,day)==Ready&&actor.RemainingSeconds()==28793,"elapsed clamp five seconds");
 actor.Close();Store(root,101,day,DailyMilliseconds-1000);
 Check(actor.Open(root,101,day)==Ready,"last second available");Check(actor.Spend(1000,day)==Ready&&actor.RemainingSeconds()==0,"last second charged");
 Check(actor.Spend(0,day)==Exhausted&&actor.Spend(1,day)==Exhausted,"no action credit after exhaustion");
 actor.Close();Check(actor.Open(root,101,day)==Exhausted,"exhaustion survives reconnect");
 Check(actor.Spend(1,day+1)==Ready&&actor.RemainingSeconds()==28799&&actor.Day()==day+1,"active session resets once at Bangkok next day");
 Check(actor.Spend(1,day)==IoFailure,"clock rollback fails closed");actor.Close();
 Check(actor.Open(root,101,day)==IoFailure,"persisted future day fails closed");
 Store(root,101,day+1,5000,true);Check(actor.Open(root,101,day+1)==IoFailure,"corrupt ledger fails closed");
 Check(actor.Open(root,0,day)==InvalidAccount,"zero account rejected");
 Check(GLAutoBotClock::Milliseconds()<=GLAutoBotClock::Milliseconds(),"monotonic clock");
 std::cout<<"PASS AutoBot quota: Bangkok midnight, 8h limit, reconnect, concurrent accounts, clamp, corruption and rollback.\n";return 0;
}catch(const std::exception& error){std::cerr<<"FAIL "<<error.what()<<"\n";return 1;}}
