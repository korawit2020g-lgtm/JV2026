#include "../Lib_Client/stdafx.h"
#include "../Lib_Client/G-Logic/GLMapNode.h"
#include <fstream>
#include <stdexcept>
#include <vector>
#include <iostream>
static CWinApp application;
static void Need(bool b,const char* error){if(!b)throw std::runtime_error(error);}
class AuditFile:public CSerialFile {
public:
 bool* watched;long flagOffset;AuditFile():watched(NULL),flagOffset(-1){}
 using CSerialFile::operator>>;
 BOOL operator>>(bool& value)override{if(&value==watched)flagOffset=GetfTell();return CSerialFile::operator>>(value);}
};
int main(int argc,char** argv){try{
 Need(argc==3,"Expected mapslist.mst and private TSV output");Need(AfxWinInit(GetModuleHandle(NULL),NULL,GetCommandLine(),0)!=FALSE,"MFC init");
 AuditFile file;Need(file.OpenFile(FOT_READ,argv[1]),"native mapslist open");char type[128]={};DWORD version=0;file.GetFileType(type,128,version);Need(!strcmp(type,"GLMAPS_LIST")&&version==0x202,"native mapslist schema");
 file.SetEncodeType(EMRCRYPT_BYTE_TYPE_2021_MAPS_LIST_V1);DWORD count=0;Need(file>>count,"map count read");Need(count>0&&count<=1000,"map count bound");
 std::ofstream out(argv[2]);Need(out.good(),"private report open");out<<"main\tsub\tused\tpeace\tpk\tfreePk\tclubBattle\tinstant\tautoPilot\tflagOffset\tfile\tname\n";
 unsigned enabled=0,normal=0;
 for(DWORD i=0;i<count;++i){SMAPNODE node;file.watched=&node.bUseAutoPilot;file.flagOffset=-1;Need(node.LOAD(file),"native map node load");Need(file.flagOffset>=0,"legacy record has no explicit AutoPilot flag");
 out<<node.sNativeID.wMainID<<'\t'<<node.sNativeID.wSubID<<'\t'<<node.bUsed<<'\t'<<node.bPeaceZone<<'\t'<<node.bPKZone<<'\t'<<node.bFreePK<<'\t'<<node.bClubBattleZone<<'\t'<<node.bInstantMap<<'\t'<<node.bUseAutoPilot<<'\t'<<file.flagOffset<<'\t'<<node.strFile<<'\t'<<node.strMapName<<'\n';
 if(node.bUseAutoPilot)++enabled;if(node.bUsed&&!node.bPeaceZone&&!node.bFreePK&&!node.bClubBattleZone)++normal;
 }
 std::cout<<"PASS native mapslist: records="<<count<<" enabled="<<enabled<<" nonpeaceCandidates="<<normal<<" logicalEnd="<<file.GetfTell()<<"\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
