#include "stdafx.h"
#include "Verify-ClientRccEngineConsumers.h"
#include "../Lib_Engine/Common/SerialFile.h"
#include "../Lib_Engine/Common/SerialMemory.h"
#include "../Lib_Engine/Common/Unzipper.h"
#include "../Lib_Engine/G-Logic/GLogic.h"
#include "../Lib_Engine/Meshs/DxSkinAniMan.h"
#include "../Lib_Engine/Meshs/DxSkinDataDummy.h"
#include "../Lib_Engine/DxEffect/Char/DxEffCharData.h"
#include "../Lib_Client/G-Logic/GLMapAxisInfo.h"
#include <algorithm>
#include <memory>
#include <sstream>
#include <iomanip>
#include <vector>
#include <stdexcept>
#include <fstream>
#include <iterator>
#include <bcrypt.h>
#pragma comment(lib,"bcrypt.lib")
namespace {
void Require(bool good,const char* text){if(!good)throw std::runtime_error(text);}
struct Hash {
 unsigned __int64 value;Hash():value(14695981039346656037ULL){}
 void Bytes(const void* data,size_t size){const unsigned char* p=static_cast<const unsigned char*>(data);for(size_t i=0;i<size;++i){value^=p[i];value*=1099511628211ULL;}}
 template<class T>void Scalar(const T& v){Bytes(&v,sizeof(v));}
 void Text(const std::string& s){Bytes(s.data(),s.size());const char zero=0;Bytes(&zero,1);}
 std::string Hex()const{std::ostringstream out;out<<std::hex<<std::setw(16)<<std::setfill('0')<<value;return out.str();}
};
std::string Quote(const std::string& s){std::ostringstream out;out<<'"';for(unsigned char c:s){if(c=='"'||c=='\\')out<<'\\'<<c;else if(c<32)out<<"\\u"<<std::hex<<std::setw(4)<<std::setfill('0')<<unsigned(c)<<std::dec;else out<<c;}out<<'"';return out.str();}
std::wstring Wide(const std::string& s){int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.data(),static_cast<int>(s.size()),NULL,0);Require(n>0,"invalid UTF8 input path");std::wstring v(n,0);MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.data(),static_cast<int>(s.size()),&v[0],n);return v;}
std::string Utf8(const std::wstring& s){int n=WideCharToMultiByte(CP_UTF8,0,s.data(),static_cast<int>(s.size()),NULL,0,NULL,NULL);std::string v(n,0);if(n)WideCharToMultiByte(CP_UTF8,0,s.data(),static_cast<int>(s.size()),&v[0],n,NULL,NULL);return v;}
std::string Ansi(const std::string& utf8){std::wstring s=Wide(utf8);const UINT cp=GetACP();const DWORD flags=cp==CP_UTF8?0:WC_NO_BEST_FIT_CHARS;BOOL replaced=FALSE;BOOL* replacement=cp==CP_UTF8?NULL:&replaced;int n=WideCharToMultiByte(cp,flags,s.data(),static_cast<int>(s.size()),NULL,0,NULL,replacement);Require(n>0&&!replaced,"native ANSI path cannot represent UTF8 name losslessly");std::string v(n,0);Require(WideCharToMultiByte(cp,flags,s.data(),static_cast<int>(s.size()),&v[0],n,NULL,replacement)!=0&&!replaced,"native ANSI path replacement rejected");return v;}
std::string NativeNameUtf8(const std::string& bytes){int n=MultiByteToWideChar(CP_ACP,0,bytes.data(),static_cast<int>(bytes.size()),NULL,0);Require(n>0,"invalid native archive name");std::wstring wide(n,0);Require(MultiByteToWideChar(CP_ACP,0,bytes.data(),static_cast<int>(bytes.size()),&wide[0],n)!=0,"native archive name decode failed");std::string utf8=Utf8(wide);Require(Ansi(utf8)==bytes,"native archive name does not roundtrip");return utf8;}
std::string Sha256(const std::vector<unsigned char>& bytes){BCRYPT_ALG_HANDLE algorithm=NULL;BCRYPT_HASH_HANDLE hash=NULL;Require(BCryptOpenAlgorithmProvider(&algorithm,BCRYPT_SHA256_ALGORITHM,NULL,0)>=0,"SHA256 algorithm open");DWORD objectSize=0,got=0;bool ok=BCryptGetProperty(algorithm,BCRYPT_OBJECT_LENGTH,reinterpret_cast<PUCHAR>(&objectSize),sizeof(objectSize),&got,0)>=0;std::vector<unsigned char> object(objectSize),digest(32);if(ok)ok=BCryptCreateHash(algorithm,&hash,object.data(),objectSize,NULL,0,0)>=0;if(ok&&!bytes.empty())ok=bytes.size()<=ULONG_MAX&&BCryptHashData(hash,const_cast<PUCHAR>(bytes.data()),static_cast<ULONG>(bytes.size()),0)>=0;if(ok)ok=BCryptFinishHash(hash,digest.data(),static_cast<ULONG>(digest.size()),0)>=0;if(hash)BCryptDestroyHash(hash);BCryptCloseAlgorithmProvider(algorithm,0);Require(ok,"SHA256 native hash failed");std::ostringstream out;for(unsigned char c:digest)out<<std::hex<<std::setw(2)<<std::setfill('0')<<unsigned(c);return out.str();}
std::string Join(const std::string& a,const std::string& b){return a+(a.empty()||a.back()=='\\'?"":"\\")+b;}
std::string Lower(std::string s){for(char& c:s)if(c>='A'&&c<='Z')c=char(c-'A'+'a');return s;}
std::string Extension(const std::string& s){size_t at=s.find_last_of('.');return at==std::string::npos?"":Lower(s.substr(at));}
void Enumerate(const std::wstring& root,const std::wstring& prefix,std::vector<std::string>& out){
 WIN32_FIND_DATAW data;HANDLE search=FindFirstFileW((root+L"\\"+prefix+L"*").c_str(),&data);if(search==INVALID_HANDLE_VALUE)return;
 do{std::wstring name=data.cFileName;if(name==L"."||name==L"..")continue;std::wstring rel=prefix+name;
 if(data.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY){if(!(data.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT))Enumerate(root,rel+L"\\",out);}else out.push_back(Utf8(rel));
 }while(FindNextFileW(search,&data));FindClose(search);
}
struct Group {const char* name;const char* root;const char* archive;const char* extensions;};
const Group Groups[]={
 {"animation","data\\animation","data\\animation\\Animation.rcc",".cfg|"},
 {"effect","data\\effect","data\\effect\\Effect.rcc",".egp|"},
 {"effectChar","data\\effect\\char","data\\effect\\char\\EffectChar.rcc",".effskin|.effskin_a|"},
 {"skinObject","data\\skinobject","data\\skinobject\\SkinObject.rcc",".abf|.abl|.aps|.chf|.cps|.vcf|.vps|"},
 {"mapAxis","data\\map","data\\map\\Map.rcc",".mmp|"}
};
std::vector<std::string> Members(const Group& group,const std::string& input,const std::string& packedRoot,bool packed){
 std::vector<std::string> names;
 if(packed){CUnzipper zip(Ansi(Join(packedRoot,group.archive)).c_str());Require(zip.GetFileCount()>0,"packed engine archive is empty or missing");if(zip.GotoFirstFile())do{UZ_FileInfo info;Require(zip.GetFileInfo(info)!=FALSE,"archive enumeration failed");if(!info.bFolder)names.push_back(NativeNameUtf8(info.szFileName));}while(zip.GotoNextFile());}
 else Enumerate(Wide(Join(input,group.root)),L"",names);
 std::vector<std::string> result;
 for(std::string name:names){std::replace(name.begin(),name.end(),'/','\\');std::string lower=Lower(name),ext=Extension(lower);
 if(lower.find("backup")!=std::string::npos||lower.find("_before")!=std::string::npos)continue;
 if(ext.empty()||std::string(group.extensions).find(ext+"|")==std::string::npos)continue;
 // gltexfile strips folder names. Root MMP entries are the native addressable
 // canonical metadata; all nested alternate bytes are checked by the raw tool.
 if(std::string(group.name)=="mapAxis"&&name.find('\\')!=std::string::npos)continue;
 result.push_back(name);
 }
 std::sort(result.begin(),result.end());return result;
}
class LogicalFile:public CSerialFile {public:void Header(std::vector<unsigned char>& out){Require(GetDefaltOffSet()==132,"native logical file header length");out.resize(132);memcpy(out.data(),m_szFileType,128);memcpy(out.data()+128,&m_FileID,4);}size_t BodySize(){__int64 current=_ftelli64(m_FileStream);Require(current>=0&&_fseeki64(m_FileStream,0,SEEK_END)==0,"logical file length seek");__int64 end=_ftelli64(m_FileStream);Require(_fseeki64(m_FileStream,current,SEEK_SET)==0,"logical file cursor restore");end-=m_keyEnvelope.PrefixBytes()+GetDefaltOffSet();Require(end>=0&&end<=64*1024*1024,"engine metadata length outside bound");return static_cast<size_t>(end);}};
class LogicalMemory:public CSerialMemory {public:void Header(std::vector<unsigned char>& out){Require(GetDefaltOffSet()==132,"native logical memory header length");out.resize(132);memcpy(out.data(),m_szFileType,128);memcpy(out.data()+128,&m_FileID,4);}size_t BodySize(){Require(m_nBufSize>=GetDefaltOffSet(),"packed metadata short serial header");return m_nBufSize-GetDefaltOffSet();}};
std::unique_ptr<basestream> Stream(const Group& group,const std::string& name,const std::string& input,const std::string& packedRoot,bool packed,size_t& size){
 if(packed){std::unique_ptr<LogicalMemory> file(new LogicalMemory);Require(file->OpenFile(Ansi(Join(packedRoot,group.archive)).c_str(),Ansi(name).c_str())!=FALSE,"native CSerialMemory engine open failed");size=file->BodySize();return std::unique_ptr<basestream>(file.release());}
 std::unique_ptr<LogicalFile> file(new LogicalFile);Require(file->OpenFile(FOT_READ,Ansi(Join(Join(input,group.root),name)).c_str())!=FALSE,"native CSerialFile engine open failed");size=file->BodySize();return std::unique_ptr<basestream>(file.release());
}
std::vector<unsigned char> LogicalBody(basestream& stream,size_t size,Hash& hash){
 char type[FILETYPESIZE]={};DWORD version=0;stream.GetFileType(type,FILETYPESIZE,version);Require(memchr(type,0,sizeof(type))!=NULL,"unterminated serial file type");hash.Text(type);hash.Scalar(version);
 std::vector<unsigned char> body(size);Require(stream.SetOffSet(0)!=FALSE,"logical metadata seek failed");
 if(size)Require(stream.ReadBuffer(body.data(),static_cast<DWORD>(size))!=FALSE,"native metadata body short read");Require(stream.GetfTell()==static_cast<long>(size),"native metadata body cursor mismatch");hash.Bytes(body.data(),body.size());Require(stream.SetOffSet(0)!=FALSE,"logical metadata rewind failed");return body;
}
DWORD Dword(const std::vector<unsigned char>& body,size_t& at){Require(at<=body.size()&&body.size()-at>=4,"effect metadata truncated scalar");DWORD value;memcpy(&value,body.data()+at,4);at+=4;return value;}
void EffectPart(const std::vector<unsigned char>& body,size_t& at,Hash& hash){DWORD part=Dword(body,at),count=Dword(body,at);if(part>=PIECE_SIZE||count>10000){std::ostringstream error;error<<"effect part/count out of range: part="<<part<<" count="<<count<<" offset="<<(at-8);throw std::runtime_error(error.str());}hash.Scalar(part);hash.Scalar(count);for(DWORD i=0;i<count;++i){DWORD bytes=Dword(body,at);Require(at<=body.size()&&bytes<=body.size()-at,"effect material buffer outside bounds");hash.Scalar(bytes);hash.Bytes(body.data()+at,bytes);at+=bytes;}}
const char* KnownUnsupportedArraySha(const std::string& member){const std::string name=Lower(member);
 if(name=="grade_1.effskin_a")return "10369827e74bc1bf1d3a105c4f694ce2bbf040c586e59eba2d4646ca98a6badc";
 if(name=="grade_2.effskin_a")return "04b5ac1e1b6e0043729f0c9b3e94274c03d8dc6dc6407f35d6609647437d1f10";
 if(name=="grade_3.effskin_a")return "3b20e3c23cf5404d93f828bcf10fac4043d22f73f5e1f57d0b43f581f68f94f3";
 if(name=="grade_4.effskin_a")return "234f8a2ff435f89835a8fca8e33b2586c77f5efbbaaa1c212e5d5c44d2fe60b5";
 if(name=="grade_5.effskin_a")return "8d1b670cd9877c4c55632e36b68fb955daaa8e6ca504e87180839c95d7359263";
 return NULL;
}
std::string UnsupportedArrayBaseline(const Group& group,const std::string& member,const std::string& runtimeRoot,const std::string& packedRoot,bool packed,basestream& stream,const std::vector<unsigned char>& body){
 const char* expected=KnownUnsupportedArraySha(member);Require(expected!=NULL,"unsupported array lacks an exact source SHA256 allowlist");std::vector<unsigned char> physical;
 if(packed){CUnzipper unzip;PBYTE bytes=NULL;UINT count=unzip.UnzipToMemory(Ansi(Join(packedRoot,group.archive)).c_str(),Ansi(member).c_str(),bytes);std::unique_ptr<BYTE[]> owner(bytes);Require(count!=0&&count!=UINT_MAX&&bytes!=NULL,"known baseline native RCC raw extraction failed");physical.assign(bytes,bytes+count);}
 else{std::ifstream file(Ansi(Join(Join(runtimeRoot,group.root),member)).c_str(),std::ios::binary);Require(file.good(),"known baseline source file open failed");physical.assign(std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>());Require(!file.bad(),"known baseline source file read failed");}
 const std::string sourceSha=Sha256(physical);Require(sourceSha==expected,"unsupported array source SHA256 is not allowlisted");size_t at=0;const DWORD arrayCount=Dword(body,at),exists=Dword(body,at),part=Dword(body,at),effectCount=Dword(body,at);
 Require(arrayCount<=PIECE_SIZE&&exists==1&&(part>=PIECE_SIZE||effectCount>10000),"known array no longer demonstrates the native bounds violation");
 std::vector<unsigned char> logical;if(packed)static_cast<LogicalMemory&>(stream).Header(logical);else static_cast<LogicalFile&>(stream).Header(logical);logical.insert(logical.end(),body.begin(),body.end());
 std::ostringstream result;result<<"{\"member\":"<<Quote(member)<<",\"sourceSHA256\":"<<Quote(sourceSha)<<",\"logicalStreamSHA256\":"<<Quote(Sha256(logical))<<",\"logicalStreamBytes\":"<<logical.size()<<",\"observedArrayCount\":"<<arrayCount<<",\"observedFirstChildPart\":"<<part<<",\"observedFirstChildEffectCount\":"<<effectCount<<'}';return result.str();
}
void AnimationHash(const SANIMCONINFO& item,Hash& hash){
 Require(memchr(item.m_szName,0,sizeof(item.m_szName))&&memchr(item.m_szSkeletion,0,sizeof(item.m_szSkeletion)),"animation names lack terminator");
 hash.Text(item.m_szName);hash.Text(item.m_szSkeletion);hash.Scalar(item.m_MainType);hash.Scalar(item.m_SubType);hash.Scalar(item.m_dwFlag);hash.Scalar(item.m_dwSTime);hash.Scalar(item.m_dwETime);hash.Scalar(item.m_UNITTIME);
 Require(item.m_wDivCount<=ACF_DIV&&item.m_wStrikeCount<=ACF_STRIKE,"animation key/strike count out of range");hash.Scalar(item.m_wDivCount);hash.Scalar(item.m_wStrikeCount);
 for(WORD i=0;i<item.m_wDivCount;++i)hash.Scalar(item.m_wDivFrame[i]);
 for(WORD i=0;i<item.m_wStrikeCount;++i){hash.Scalar(item.m_sStrikeEff[i].m_emPiece);hash.Scalar(item.m_sStrikeEff[i].m_emEffect);hash.Scalar(item.m_sStrikeEff[i].m_dwFrame);}
}
}
bool VerifyClientRccEngineConsumers(const std::string& runtimeRoot,const std::string& packedRoot,bool packed,std::ostream& json){
 std::string location="engine initialization";
 try{
 GLOGIC::bGLOGIC_PACKFILE=FALSE;GLOGIC::bENGLIB_ZIPFILE=packed?TRUE:FALSE;GLOGIC::bGLOGIC_ZIPFILE=packed?TRUE:FALSE;
 const std::string active=packed?Join(packedRoot,"__no_loose_engine_metadata__"):runtimeRoot;
 GLOGIC::strANIMATION_ZIPFILE=Ansi(Join(packedRoot,Groups[0].archive));GLOGIC::strEFFECT_ZIPFILE=Ansi(Join(packedRoot,Groups[1].archive));GLOGIC::strEFFECT_CHAR_ZIPFILE=Ansi(Join(packedRoot,Groups[2].archive));GLOGIC::strSKINOBJ_ZIPFILE=Ansi(Join(packedRoot,Groups[3].archive));GLOGIC::strMAP_ZIPFILE=Ansi(Join(packedRoot,Groups[4].archive));
 std::string animation=Ansi(Join(active,"data\\animation\\")),skin=Ansi(Join(active,"data\\skinobject\\")),effects=Ansi(Join(active,"data\\effect\\char\\")),map=Ansi(Join(active,"data\\map\\"));
 DxSkinAniMan::GetInstance().OneTimeSceneInit(&animation[0]);DxSkinCharDataContainer::GetInstance().SetPath(&skin[0]);DxEffcharDataMan::GetInstance().SetPath(&effects[0]);GLMapAxisInfo::SetPath(map.c_str());
 std::ostringstream comparison,details;bool firstGroup=true,firstDetail=true;comparison<<'{';details<<'[';
 for(const Group& group:Groups){
  if(packed)Require(CUnzipper::LOADFILE_RCC(Ansi(Join(packedRoot,group.archive)))!=FALSE,"engine archive index registration failed");
  const std::vector<std::string> members=Members(group,runtimeRoot,packedRoot,packed);Require(!members.empty(),"engine native consumer group empty");Hash total;size_t semantic=0,streamOnly=0,baselineMismatch=0;std::ostringstream baselines;baselines<<'[';
  for(const std::string& member:members){
   location=std::string(group.name)+"/"+member;
   Hash item;item.Text(member);size_t size=0;const std::string ext=Extension(member);std::vector<unsigned char> body;std::unique_ptr<basestream> stream;
   if(ext!=".mmp"){stream=Stream(group,member,runtimeRoot,packedRoot,packed,size);body=LogicalBody(*stream,size,item);}
   const char* parser="native-common-stream-only-gpu-bound";
   if(ext==".cfg") {SANIMCONINFO info;Require(info.LoadFile(Ansi(member).c_str(),NULL)!=FALSE,"native animation CFG metadata load failed");AnimationHash(info,item);parser="SANIMCONINFO::LoadFile";++semantic;}
   else if(ext==".chf") {DxSkinDataDummy data;Require(data.LoadFile(Ansi(member).c_str())!=FALSE,"native CHF dummy metadata load failed");item.Scalar(data.m_fScale);item.Text(data.m_strSkeleton);for(int p=0;p<PIECE_SIZE;++p)item.Text(data.m_strPIECE[p]);DWORD count=static_cast<DWORD>(data.m_vecANIMINFO.size());item.Scalar(count);for(auto* info:data.m_vecANIMINFO){Require(info!=NULL,"CHF null animation metadata");AnimationHash(*info,item);}parser="DxSkinDataDummy::LoadFile";++semantic;}
   else if(ext==".effskin") {size_t at=0;EffectPart(body,at,item);Require(at==body.size(),"effskin trailing/misaligned metadata");DxEffCharData data;Require(data.LoadFile(Ansi(member).c_str())!=FALSE,"native single character effect metadata load failed");item.Scalar(data.GetPieceType());parser="DxEffCharData::LoadFile";++semantic;}
   else if(ext==".effskin_a") {
    if(KnownUnsupportedArraySha(member)){const std::string proof=UnsupportedArrayBaseline(group,member,runtimeRoot,packedRoot,packed,*stream,body);if(baselineMismatch)baselines<<',';baselines<<proof;item.Text(proof);parser="native-common-stream-only-baseline-unsupported-array";++streamOnly;++baselineMismatch;}
    else {size_t at=0;DWORD count=Dword(body,at);Require(count<=PIECE_SIZE,"effect array count out of range");item.Scalar(count);for(DWORD i=0;i<count;++i){DWORD exists=Dword(body,at);Require(exists<=1,"effect array boolean invalid");item.Scalar(exists);if(exists)EffectPart(body,at,item);}Require(at==body.size(),"effskin array trailing/misaligned metadata");DxEffCharDataArray data;Require(data.LoadFile(Ansi(member).c_str())!=FALSE,"native array character effect metadata load failed");parser="DxEffCharDataArray::LoadFile";++semantic;}
   }
   else if(ext==".mmp") {GLMapAxisInfo data;Require(data.LoadFile(Ansi(member).c_str()),"native map-axis metadata load failed");item.Scalar(data.GetMapSizeX());item.Scalar(data.GetMapSizeY());item.Scalar(data.GetMapStartX());item.Scalar(data.GetMapStartY());item.Text(data.GetMinMapTex());D3DXVECTOR2 s=data.GetMiniMapTexSize();D3DXVECTOR4 p=data.GetMiniMapTexPos();item.Scalar(s);item.Scalar(p);parser="GLMapAxisInfo::LoadFile";++semantic;}
   else ++streamOnly;
   total.Text(member);total.Text(item.Hex());
   if(!firstDetail)details<<',';firstDetail=false;details<<"{\"group\":"<<Quote(group.name)<<",\"member\":"<<Quote(member)<<",\"parser\":"<<Quote(parser)<<",\"bytes\":"<<size<<",\"digest\":"<<Quote(item.Hex())<<'}';
  }
  baselines<<']';if(!firstGroup)comparison<<',';firstGroup=false;comparison<<Quote(group.name)<<":{\"files\":"<<members.size()<<",\"semanticMetadataFiles\":"<<semantic<<",\"nativeCommonStreamOnlyFiles\":"<<streamOnly<<",\"baselineUnsupportedArrayFiles\":"<<baselineMismatch<<",\"unsupportedArrayBaselines\":"<<baselines.str()<<",\"digest\":"<<Quote(total.Hex())<<'}';
 }
 comparison<<'}';details<<']';json<<"{\"comparison\":"<<comparison.str()<<",\"details\":"<<details.str()<<",\"mode\":"<<Quote(packed?"packed":"loose")<<",\"limitations\":[\"EGP full property LoadFile calls GPU Create; tested native serial/ZIP/envelope/header/body adapters without a GPU.\",\"Non-CHF skin metadata includes GPU-dependent geometry loading; tested full native serial stream bytes, not rendering.\",\"Five original grade_1 through grade_5.effskin_a assets are SHA256-allowlisted unsupported-array baselines with an observed native bounds violation. Full genuine logical stream SHA256/length is compared; unsafe array parser is not invoked, no single-format/renderability claim.\",\"Nested alternate MMP entries are raw-entry verified separately; old map textual consumer uses flat basenames.\"]}";return true;
 }catch(const std::exception& e){json<<"{\"error\":"<<Quote(location+": "+e.what())<<'}';return false;}
}
