#include "../Lib_Client/stdafx.h"
#include "../Lib_Client/G-Logic/GLAutoPilotS.h"
#include <iostream>
#include <stdexcept>
using namespace GLAutoBotQuota;
static void Need(bool value,const char* message){if(!value)throw std::runtime_error(message);}
int main(int argc,char** argv){try{
 Need(argc==2,"isolated fixture root required");const std::string root=argv[1];
 Need(CreateDirectoryA(root.c_str(),NULL)!=FALSE,"new isolated fixture root required");
 Account denied,field,demo,second;
 Need(OpenForServerMode(denied,root,0,false)==InvalidAccount,"real Field account zero must remain denied");
 Need(GetFileAttributesA((root+"\\Cache").c_str())==INVALID_FILE_ATTRIBUTES,"real Field denial must not create emulator namespace");
 Need(OpenForServerMode(field,root,1,false)==Ready&&field.Spend(2000)==Ready,"normal account quota remains authoritative");
 Need(OpenForServerMode(demo,root,0,true)==Ready&&demo.RemainingSeconds()==28800,"explicit hosting-emulator mode gets isolated demo budget");
 Need(demo.Spend(1000)==Ready&&demo.RemainingSeconds()==28799,"demo charges normal eight-hour budget");
 Need(field.RemainingSeconds()==28798,"demo cannot change real account usage");
 Need(OpenForServerMode(second,root,999,true)==Busy,"demo identity is server-owned and cannot vary with supplied account");
 demo.Close();Need(OpenForServerMode(second,root,999,true)==Ready&&second.RemainingSeconds()==28799,"demo reconnect retains same ledger");
 Need(OpenForServerMode(denied,root,0,false)==InvalidAccount,"enabling demo never permits account zero on real Field");
 Need(GetFileAttributesA((root+"\\Data\\AutoBotQuota\\account-1.usage").c_str())!=INVALID_FILE_ATTRIBUTES,"normal ledger remains in real-account namespace");
 Need(GetFileAttributesA((root+"\\Cache\\EmulatorQuota\\Data\\AutoBotQuota\\account-1.usage").c_str())!=INVALID_FILE_ATTRIBUTES,"demo ledger remains under emulator cache namespace");
 second.Close();field.Close();
 const std::string blocked=root+"\\blocked";Need(CreateDirectoryA(blocked.c_str(),NULL)!=FALSE,"blocked fixture root");
 HANDLE file=CreateFileA((blocked+"\\Cache").c_str(),GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);Need(file!=INVALID_HANDLE_VALUE,"blocked cache fixture");CloseHandle(file);
 Need(OpenForServerMode(denied,blocked,0,true)==IoFailure,"cache parent must be a native verified directory");
 std::cout<<"PASS emulator quota: real Field zero account denied, explicit server mode, isolated ledger/lease, persistent eight-hour demo, checked cache directories.\n";return 0;
}catch(const std::exception& error){std::cerr<<"FAIL "<<error.what()<<"\n";return 1;}}
