// Offline integration proof against the real Engine library. No game/GPU/server startup.
#include "../Lib_Engine/stdafx.h"
#include "../Lib_Engine/Common/AssetKeyEnvelope.h"
#include "../Lib_Engine/Common/SerialFile.h"
#include "../Lib_Engine/Common/SerialMemory.h"
#include "../Lib_Engine/Common/Unzipper.h"
#include "../Lib_Engine/Common/RCryptXML.h"
#include "../Lib_Engine/GUInterface/tinyxml.h"
#include "../Lib_Engine/DxCommon/MemoryXFile.h"
#include "../Lib_Engine/DxCommon/MemoryTexture.h"
#include "../Lib_Engine/Common/gltexfile.h"
#include "../Lib_Engine/Meshs/DxSkinDataDummy.h"
#include "../Lib_Engine/Meshs/DxSkinAniMan.h"
#include "../Lib_Engine/G-Logic/GLogic.h"
#include <bcrypt.h>
#include <set>
#pragma comment(lib,"bcrypt.lib")
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <memory>

typedef std::vector<unsigned char> Bytes;
static void Check(bool ok,const char* message) { if(!ok) throw std::runtime_error(message); }
static Bytes Read(const std::string& path) {
    std::ifstream file(path.c_str(),std::ios::binary); Check(file.good(),"fixture file open failed");
    return Bytes(std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>());
}
static void Write(const std::string& path,const Bytes& bytes) {
    std::ofstream file(path.c_str(),std::ios::binary|std::ios::trunc);Check(file.good(),"fixture output open failed");
    if(!bytes.empty()) file.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());
    file.close();Check(!file.fail(),"fixture output write failed");
}
static DWORD Crc(const Bytes& bytes) {
    DWORD crc=0xffffffff;
    for(size_t i=0;i<bytes.size();++i) {crc^=bytes[i];for(int b=0;b<8;++b) crc=(crc>>1)^(0xedb88320U&static_cast<DWORD>(-static_cast<int>(crc&1)));}
    return ~crc;
}
static void U16(Bytes& out,unsigned value) {out.push_back(static_cast<BYTE>(value));out.push_back(static_cast<BYTE>(value>>8));}
static void U32(Bytes& out,DWORD value) {U16(out,value&0xffff);U16(out,value>>16);}
struct Entry {std::string name;Bytes data;Entry(const char* n,const Bytes& d):name(n),data(d){}};
static void StoreZip(const std::string& path,const std::vector<Entry>& entries) {
    Bytes out,central;
    for(size_t i=0;i<entries.size();++i) {
        const Entry& e=entries[i];Check(e.data.size()<UINT_MAX&&e.name.size()<0xffff,"fixture zip size overflow");
        DWORD offset=static_cast<DWORD>(out.size()),size=static_cast<DWORD>(e.data.size()),crc=Crc(e.data);
        U32(out,0x04034b50);U16(out,20);U16(out,0);U16(out,0);U16(out,0);U16(out,0);U32(out,crc);U32(out,size);U32(out,size);U16(out,static_cast<WORD>(e.name.size()));U16(out,0);
        out.insert(out.end(),e.name.begin(),e.name.end());out.insert(out.end(),e.data.begin(),e.data.end());
        U32(central,0x02014b50);U16(central,20);U16(central,20);U16(central,0);U16(central,0);U16(central,0);U16(central,0);U32(central,crc);U32(central,size);U32(central,size);U16(central,static_cast<WORD>(e.name.size()));U16(central,0);U16(central,0);U16(central,0);U16(central,0);U32(central,0);U32(central,offset);central.insert(central.end(),e.name.begin(),e.name.end());
    }
    DWORD start=static_cast<DWORD>(out.size());out.insert(out.end(),central.begin(),central.end());
    U32(out,0x06054b50);U16(out,0);U16(out,0);U16(out,static_cast<WORD>(entries.size()));U16(out,static_cast<WORD>(entries.size()));U32(out,static_cast<DWORD>(central.size()));U32(out,start);U16(out,0);Write(path,out);
}
static const DWORD Prefix=0x1234abcd,Patched=0xfedcba98,Trailer=0xa1b2c3d4;
static const EMRCRYPT_BYTE_TYPE Crypt=EMRCRYPT_BYTE_TYPE_LEVEL_VER_3;
static Bytes Pattern() {Bytes p(8211);for(size_t i=0;i<p.size();++i)p[i]=static_cast<BYTE>((i*109+(i>>8)*31)^0xa5);return p;}
template<class Stream> static void VerifySerial(Stream& file) {
    char type[128]={};DWORD id=0;file.GetFileType(type,128,id);
    Check(!strcmp(type,"KEYSET-INTEGRATION")&&id==0x20261101,"serial file header changed");
    Check(file.GetDefaltOffSet()==132&&file.GetfTell()==0,"serial logical header offset changed");
    DWORD value=0;Check((file>>value)&&value==Prefix,"serial clear prefix mismatch");file.SetEncodeType(Crypt);
    Bytes expected=Pattern();Check(file.ReadBlockSize()==sizeof(DWORD)+expected.size(),"serial block backpatch mismatch");
    Check((file>>value)&&value==Patched,"serial random write mismatch");Bytes body(expected.size());
    Check(file.ReadBuffer(body.data(),static_cast<DWORD>(body.size()))&&body==expected,"serial encrypted body mismatch");
    Check((file>>value)&&value==Trailer,"serial trailer mismatch");long end=file.GetfTell();
    Check(file.SetOffSet(8)&&(file>>value)&&value==Patched,"serial random seek scalar mismatch");
    Check(file.SetOffSet(12+2033),"serial random seek buffer failed");BYTE seekBytes[173]={};
    Check(file.ReadBuffer(seekBytes,sizeof(seekBytes))&&!memcmp(seekBytes,expected.data()+2033,sizeof(seekBytes)),"serial CTR seek alignment mismatch");
    Check(file.SetOffSet(end)&&file.GetfTell()==end,"serial end position changed");
}
static Bytes MakeSerial(const std::string& path) {
    CSerialFile file;file.SetFileType("KEYSET-INTEGRATION",0x20261101);Check(file.OpenFile(FOT_WRITE,path.c_str()),"serial writer open failed");
    Check(file.GetDefaltOffSet()==132&&file.GetfTell()==0,"writer logical offset not 132");
    Check(file<<Prefix,"clear scalar write failed");file.SetEncodeType(Crypt);Check(file.BeginBlock(),"begin block failed");
    Check(file<<DWORD(0),"placeholder write failed");Bytes body=Pattern();Check(file.WriteBuffer(body.data(),static_cast<DWORD>(body.size())),"encrypted body write failed");
    Check(file.EndBlock(),"end block failed");Check(file<<Trailer,"trailer write failed");long end=file.GetfTell();
    Check(file.SetOffSet(8)&&(file<<Patched)&&file.SetOffSet(end),"backpatch seek failed");file.CloseFile();
    Bytes encoded=Read(path),raw;Check(AssetKeyEnvelope::HasMagic(encoded.data(),encoded.size()),"new serial lacks envelope");
    Check(AssetKeyEnvelope::Decode(encoded.data(),encoded.size(),AssetKeyEnvelope::Serial,raw),"new serial authentication failed");
    Check(raw.size()==132+16+body.size(),"new serial inner raw size changed");
    Check(memcmp(raw.data()+144,body.data(),body.size())!=0,"legacy encrypted body unexpectedly plaintext");
    CSerialFile input;Check(input.OpenFile(FOT_READ,path.c_str()),"new serial reader open failed");VerifySerial(input);input.CloseFile();return raw;
}
static UINT Unzip(const std::string& archive,const char* name,Bytes& bytes) {
    CUnzipper unzip;PBYTE data=NULL;UINT size=unzip.UnzipToMemory(archive.c_str(),name,data);std::unique_ptr<BYTE[]> owner(data);
    if(size!=UINT_MAX&&size&&data)bytes.assign(data,data+size);else bytes.clear();return size;
}
static void RejectSerial(const std::string& path,const Bytes& bytes) {Write(path,bytes);CSerialFile file;Check(!file.OpenFile(FOT_READ,path.c_str()),"serial accepted corrupt/wrong-family envelope");}
static void SerialTests(const std::string& dir) {
    std::string modern=dir+"\\serial.new",legacy=dir+"\\serial.old";Bytes raw=MakeSerial(modern),sealed=Read(modern);
    Write(legacy,raw);CSerialFile old;Check(old.OpenFile(FOT_READ,legacy.c_str()),"legacy raw serial reader failed");VerifySerial(old);old.CloseFile();
    Bytes changed=sealed;changed.back()^=1;RejectSerial(dir+"\\serial.tampered",changed);changed=sealed;changed.pop_back();RejectSerial(dir+"\\serial.truncated",changed);
    Check(AssetKeyEnvelope::Encode(raw.data(),raw.size(),AssetKeyEnvelope::Xml,changed),"wrong-family fixture encoding failed");RejectSerial(dir+"\\serial.wrong-family",changed);
    std::vector<Entry> entries;entries.push_back(Entry("new.bin",sealed));entries.push_back(Entry("old.bin",raw));
    Bytes nested;Check(AssetKeyEnvelope::Encode(sealed.data(),sealed.size(),AssetKeyEnvelope::RccEntry,nested),"nested envelope failed");entries.push_back(Entry("nested.bin",nested));
    changed=sealed;changed[AssetKeyEnvelope::HeaderBytes+151]^=1;entries.push_back(Entry("bad.bin",changed));
    std::string zip=dir+"\\serial.zip";StoreZip(zip,entries);Check(CUnzipper::LOADFILE_RCC(zip),"serial zip index failed");
    const char* names[]={"new.bin","old.bin","nested.bin"};
    for(int i=0;i<3;++i){CSerialMemory memory;Check(memory.OpenFile(zip.c_str(),names[i]),"serial memory member open failed");VerifySerial(memory);memory.CloseFile();}
    CSerialMemory bad;Check(!bad.OpenFile(zip.c_str(),"bad.bin"),"serial memory accepted tampering");
    printf("PASS CSerialFile new/legacy logical132, encrypted block backpatch/random seeks; CSerialMemory ZIP new/legacy/nested; tamper/truncation/family rejection\n");
}
static void RccTests(const std::string& dir) {
    Bytes raw(70019);for(size_t i=0;i<raw.size();++i)raw[i]=static_cast<BYTE>(i*47+(i>>12));Bytes sealed;
    Check(AssetKeyEnvelope::Encode(raw.data(),raw.size(),AssetKeyEnvelope::RccEntry,sealed),"RCC seal failed");Bytes corrupt=sealed;corrupt[200]^=0x80;
    std::vector<Entry> entries;entries.push_back(Entry("legacy.bin",raw));entries.push_back(Entry("rotated.bin",sealed));entries.push_back(Entry("tampered.bin",corrupt));
    corrupt=sealed;corrupt.pop_back();entries.push_back(Entry("truncated.bin",corrupt));
    std::string zip=dir+"\\rcc-proof.rcc";StoreZip(zip,entries);Check(CUnzipper::LOADFILE_RCC(zip),"RCC index failed");Bytes output;
    Check(Unzip(zip,"legacy.bin",output)==raw.size()&&output==raw,"legacy expanded bytes mismatch");
    Check(Unzip(zip,"rotated.bin",output)==raw.size()&&output==raw,"family3 expanded raw bytes changed");
    Check(Unzip(zip,"tampered.bin",output)==UINT_MAX&&output.empty(),"RCC accepted authenticated tampering with valid ZIP CRC");
    Check(Unzip(zip,"truncated.bin",output)==UINT_MAX&&output.empty(),"RCC accepted truncated envelope with valid ZIP CRC");
    printf("PASS CUnzipper family3 exact70019 raw bytes; independent valid ZIP CRC tamper/truncation rejection\n");
}
static bool XmlLoad(const std::string& path,bool legacy) {
    FILE* f=fopen(path.c_str(),"rb");Check(f!=NULL,"XML fixture open failed");TiXmlDocument document;bool ok=document.LoadFile(f,TIXML_ENCODING_UTF8,legacy);fclose(f);
    if(!ok)return false;TiXmlElement* root=document.RootElement();return root&&!strcmp(root->Value(),"proof")&&root->Attribute("value")&&!strcmp(root->Attribute("value"),"173")&&root->FirstChildElement("child")&&!strcmp(root->FirstChildElement("child")->GetText(),"byte-preserved");
}
static void XmlTests(const std::string& dir) {
    const char text[]="<?xml version=\"1.0\"?><proof value=\"173\">\r\n<child>byte-preserved</child>\r\n</proof>";
    Bytes plain(text,text+strlen(text)),sealed;Check(AssetKeyEnvelope::Encode(plain.data(),plain.size(),AssetKeyEnvelope::Xml,sealed),"XML seal failed");
    std::string path=dir+"\\xml.new";Write(path,sealed);Check(XmlLoad(path,false)&&XmlLoad(path,true),"new XML reader failed");
    TiXmlDocument named;Check(named.LoadFile(path.c_str()),"XML filename LoadFile failed");
    CRCryptXML crypt;Bytes legacy=plain;Check(crypt.Encrypt(legacy.data(),static_cast<DWORD>(legacy.size())),"legacy XML encryption failed");
    path=dir+"\\xml.old";Write(path,legacy);Check(XmlLoad(path,true),"legacy CRCryptXML reader failed");
    path=dir+"\\xml.tampered";sealed.back()^=1;Write(path,sealed);Check(!XmlLoad(path,true),"XML reader accepted authenticated tampering");
    Check(AssetKeyEnvelope::Encode(plain.data(),plain.size(),AssetKeyEnvelope::Serial,sealed),"wrong family XML setup failed");Write(path,sealed);Check(!XmlLoad(path,false),"XML reader accepted serial family");
    printf("PASS tinyxml family2 FILE*/filename adapters and retained legacy CRCryptXML; tamper/family rejection\n");
}
static void ActualArchives(const char* manifest) {
    std::ifstream list(manifest);Check(list.good(),"actual archive manifest open failed");std::string line;unsigned archives=0,checks=0;
    while(std::getline(list,line)){
        if(!line.empty()&&line.back()=='\r')line.pop_back();if(line.empty()||line[0]=='#')continue;size_t tab=line.find('\t');Check(tab!=std::string::npos,"actual archive manifest row invalid");
        std::string oldPath=line.substr(0,tab),newPath=line.substr(tab+1);CUnzipper catalog;Check(catalog.OpenZip(oldPath.c_str()),"actual legacy archive open failed");int count=catalog.GetFileCount();Check(count>0,"actual archive has no entries");
        Check(CUnzipper::LOADFILE_RCC(oldPath)&&CUnzipper::LOADFILE_RCC(newPath),"actual archive index failed");int indices[3]={0,count/2,count-1};
        for(int n=0;n<3;++n){UZ_FileInfo info;Check(catalog.GetFileInfo(indices[n],info),"actual archive entry metadata failed");Bytes oldBytes,newBytes;UINT a=Unzip(oldPath,info.szFileName,oldBytes),b=Unzip(newPath,info.szFileName,newBytes);Check(a!=UINT_MAX&&b!=UINT_MAX&&a==info.dwUncompressedSize&&a==b&&oldBytes==newBytes,"actual RCC native old/new expanded bytes differ");++checks;}
        ++archives;printf("PASS actual RCC archive%u first/middle/last native expanded-byte equality (%d entries)\n",archives,count);
    }
    Check(archives==8&&checks==24,"expected eight actual RCC archives");
}
static std::string Sha256(const Bytes& bytes) {
    BCRYPT_ALG_HANDLE algorithm=NULL;BCRYPT_HASH_HANDLE hash=NULL;DWORD objectBytes=0,returned=0;BYTE digest[32]={};
    Check(BCryptOpenAlgorithmProvider(&algorithm,BCRYPT_SHA256_ALGORITHM,NULL,0)>=0,"SHA256 provider failed");
    bool ok=BCryptGetProperty(algorithm,BCRYPT_OBJECT_LENGTH,reinterpret_cast<BYTE*>(&objectBytes),sizeof(objectBytes),&returned,0)>=0;
    Bytes object(objectBytes);
    if(ok)ok=BCryptCreateHash(algorithm,&hash,object.data(),objectBytes,NULL,0,0)>=0;
    if(ok&&!bytes.empty())ok=bytes.size()<=ULONG_MAX&&BCryptHashData(hash,const_cast<BYTE*>(bytes.data()),static_cast<ULONG>(bytes.size()),0)>=0;
    if(ok)ok=BCryptFinishHash(hash,digest,sizeof(digest),0)>=0;
    if(hash)BCryptDestroyHash(hash);BCryptCloseAlgorithmProvider(algorithm,0);Check(ok,"SHA256 calculation failed");
    const char hex[]="0123456789abcdef";std::string out;for(size_t i=0;i<sizeof(digest);++i){out+=hex[digest[i]>>4];out+=hex[digest[i]&15];}return out;
}
static Bytes FromHex(const std::string& text) {
    Check(!(text.size()%2),"original header hexadecimal length invalid");Bytes out;
    for(size_t i=0;i<text.size();i+=2){unsigned value=0;for(int n=0;n<2;++n){char c=text[i+n];unsigned d=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:16;Check(d<16,"original header hexadecimal invalid");value=value*16+d;}out.push_back(static_cast<BYTE>(value));}return out;
}
static std::string NativePath(const std::string& utf8) {
    // Manifests are UTF8; the production APIs accept the Windows ANSI code page.
    // Reject lossy conversion instead of testing a different filesystem path.
    if(GetACP()==CP_UTF8)return utf8;
    int length=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,utf8.data(),static_cast<int>(utf8.size()),NULL,0);Check(length>0,"manifest path UTF8 invalid");
    std::vector<wchar_t> wide(length);Check(MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,utf8.data(),static_cast<int>(utf8.size()),wide.data(),length)==length,"manifest path decode failed");
    BOOL substituted=FALSE;int size=WideCharToMultiByte(CP_ACP,WC_NO_BEST_FIT_CHARS,wide.data(),length,NULL,0,NULL,&substituted);Check(size>0&&!substituted,"path cannot be represented by existing native ANSI API");
    std::string native(size,'\0');Check(WideCharToMultiByte(CP_ACP,WC_NO_BEST_FIT_CHARS,wide.data(),length,&native[0],size,NULL,&substituted)==size&&!substituted,"manifest path ANSI conversion failed");return native;
}
static void InspectPhysical(const char* manifest) {
    std::ifstream list(manifest);Check(list.good(),"physical asset manifest open failed");std::string line;unsigned count=0;
    while(std::getline(list,line)){
        if(!line.empty()&&line.back()=='\r')line.pop_back();if(line.empty()||line[0]=='#')continue;
        std::vector<std::string> parts;size_t start=0,tab;
        while((tab=line.find('\t',start))!=std::string::npos){parts.push_back(line.substr(start,tab-start));start=tab+1;}parts.push_back(line.substr(start));Check(parts.size()>=2,"physical asset manifest row invalid");
        const std::string& family=parts[0];const std::string path=NativePath(parts[1]);Bytes physical=Read(path);
        if(family=="serial"||family=="serial-opaque"){
            Check(parts.size()==4,"serial proof requires original SHA256 and header hex");Bytes raw;Check(AssetKeyEnvelope::Decode(physical.data(),physical.size(),AssetKeyEnvelope::Serial,raw)&&raw.size()>=132,"actual serial envelope failed");
            Check(Sha256(raw)==parts[2],"actual serial raw hash differs from original private journal");Bytes originalHeader=FromHex(parts[3]);Check(!originalHeader.empty()&&originalHeader.size()<=raw.size()&&!memcmp(originalHeader.data(),raw.data(),originalHeader.size()),"actual serial original header changed");
            CSerialFile reader;Check(reader.OpenFile(FOT_READ,path.c_str()),"actual native serial open failed");Check(reader.GetDefaltOffSet()==132&&reader.GetfTell()==0,"actual serial logical offset changed");
            Check(reader.SetOffSet(-132),"actual serial original header seek failed");Bytes throughAdapter(raw.size());size_t offset=0;
            while(offset<raw.size()){DWORD take=static_cast<DWORD>((std::min)(raw.size()-offset,size_t(10007)));Check(reader.ReadBuffer(throughAdapter.data()+offset,take),"actual serial native raw read failed");offset+=take;}
            Check(throughAdapter==raw,"actual CSerialFile full raw bytes differ from authenticated payload");
            Check(reader.SetOffSet(0)&&reader.GetfTell()==0,"actual serial logical seek reset failed");reader.CloseFile();
            printf("PASS actual %s sample%u raw SHA256/header/native full-byte equality; logical132\n",family.c_str(),++count);
        }else if(family=="xml"){
            Bytes plain;Check(AssetKeyEnvelope::Decode(physical.data(),physical.size(),AssetKeyEnvelope::Xml,plain),"actual XML envelope failed");TiXmlDocument document;Check(document.LoadFile(path.c_str())&&!document.Error()&&document.RootElement(),"actual tinyxml filename load failed");
            printf("PASS actual XML sample%u authenticated native tinyxml parse\n",++count);
        }else if(family=="mxf"||family=="mtf"){
            Check(physical.size()>=12,"actual binary header missing");DWORD header[3];memcpy(header,physical.data(),sizeof(header));bool skin=family=="mxf";
            Check(header[0]==static_cast<DWORD>(skin?CMemoryXFile::SKIN_VERSION:CMemoryTexture::TEX_VERSION)&&header[1]==physical.size()-12,"actual binary new tag/length mismatch");
            Bytes encoded;bool accepted=false;int size=0,type=-1;
            if(skin){CMemoryXFile file;accepted=file.LoadFileDec(path.c_str());size=file.GetSize();type=file.GetFileType();if(accepted)Check(CMemoryXFile::EncodeBuffer(file.GetData(),size,type,encoded),"actual MXF native reencode failed");}
            else{CMemoryTexture file;accepted=file.LoadFileDec(path.c_str());size=file.GetSize();type=file.GetFileType();if(accepted)Check(CMemoryTexture::EncodeBuffer(file.GetData(),size,type,encoded),"actual MTF native reencode failed");}
            if(header[1]==0){Check(skin&&!accepted&&size==0,"empty placeholder native rejection changed");printf("PASS actual MXF sample%u empty-placeholder native rejection preserved\n",++count);}
            else{Check(accepted&&size==header[1]&&type==header[2]&&encoded==physical,"actual binary native decode/reencode bytes or type changed");printf("PASS actual %s sample%u native decode/reencode exact bytes/type\n",family.c_str(),++count);}
        }else Check(false,"unknown physical fixture family");
    }
    Check(count>0,"physical fixture manifest empty");printf("PASS actual migrated native assets %u samples\n",count);
}
static DWORD ReadDword(CSerialFile& file){DWORD value=0;Check(file>>value,"CHF DWORD read failed");return value;}
static std::string ReadString(CSerialFile& file){DWORD length=ReadDword(file);Check(length&&length<=65536,"CHF string length invalid");Bytes bytes(length);Check(file.ReadBuffer(bytes.data(),length)&&bytes.back()==0,"CHF string read failed");return std::string(reinterpret_cast<const char*>(bytes.data()),length-1);}
static std::vector<std::string> ChfReferences(const std::string& path){
    CSerialFile file;Check(file.OpenFile(FOT_READ,path.c_str()),"CHF native reader open failed");DWORD version=ReadDword(file);
    if(version>=DxSkinCharData::VERSION_ENCRYPT_BYTE_CRYPT)file.SetEncodeType(EMRCRYPT_BYTE_TYPE_SKIN_CONTAINER_VER_1);
    if(version>=DxSkinCharData::VERSION_ENCRYPT_BYTE_CRYPT2)file.SetEncodeType(EMRCRYPT_BYTE_TYPE_SKIN_CONTAINER_VER_2);
    if(version>=DxSkinCharData::ENCODE_VER_BYTE_CRYPT_2021_SKIN_CHAR_V1)file.SetEncodeType(EMRCRYPT_BYTE_TYPE_2021_SKIN_CHAR_V1);
    Check(version==0x100||version==0x101||version==0x102||version==0x103||version==0x104||version==0x106||version==0x107||version==0x108||version==0x200||version==0x201||version==0x202,"CHF metadata version unsupported");
    if(version>=0x200)ReadString(file);else if(version>=0x101&&version<=0x103){float scale=0;Check(file.ReadBuffer(&scale,sizeof(scale)),"CHF scale read failed");}
    DWORD pieces=ReadDword(file);Check(pieces<=1024,"CHF piece count invalid");for(DWORD i=0;i<pieces;++i)if(ReadDword(file))ReadString(file);
    if(version==0x100){char name[MAX_PATH]={};Check(file.ReadBuffer(name,sizeof(name)),"CHF fixed skeleton read failed");}else if(version<0x200)ReadString(file);
    DWORD count=ReadDword(file);Check(count<=50000,"CHF animation count invalid");std::vector<std::string> refs;
    for(DWORD i=0;i<count;++i){if(version==0x100){char name[ACF_SZNAME]={};Check(file.ReadBuffer(name,sizeof(name))&&memchr(name,0,sizeof(name)),"CHF fixed animation name invalid");refs.push_back(name);}else refs.push_back(ReadString(file));}return refs;
}
static void JsonString(std::ostream& out,const std::string& value){out<<'"';for(size_t i=0;i<value.size();++i){BYTE ch=value[i];if(ch=='"'||ch=='\\')out<<'\\'<<char(ch);else if(ch>=32)out<<char(ch);else{const char hex[]="0123456789abcdef";out<<"\\u00"<<hex[ch>>4]<<hex[ch&15];}}out<<'"';}
static bool Exists(const std::string& path){DWORD attributes=GetFileAttributesA(path.c_str());return attributes!=INVALID_FILE_ATTRIBUTES&&!(attributes&FILE_ATTRIBUTE_DIRECTORY);}
static void JsonStrings(std::ostream& out,const std::vector<std::string>& values){out<<'[';for(size_t i=0;i<values.size();++i){if(i)out<<',';JsonString(out,values[i]);}out<<']';}
static void AnimationCoverage(const char* master,const char* report){
    const std::string root=master,skinRoot=root+"\\data\\skinobject\\",aniRoot=root+"\\data\\animation\\",logicRoot=root+"\\data\\glogic\\";
    GLOGIC::bENGLIB_ZIPFILE=FALSE;GLOGIC::bGLOGIC_PACKFILE=FALSE;GLOGIC::bGLOGIC_ZIPFILE=FALSE;
    char skinPath[MAX_PATH],aniPath[MAX_PATH];StringCchCopyA(skinPath,MAX_PATH,skinRoot.c_str());StringCchCopyA(aniPath,MAX_PATH,aniRoot.c_str());DxSkinCharDataContainer::GetInstance().SetPath(skinPath);DxSkinAniMan::GetInstance().OneTimeSceneInit(aniPath);
    gltexfile config;const char separators[]="\t ,{}[]()|\"";for(size_t i=0;i<sizeof(separators)-1;++i)config.reg_sep(separators[i]);Check(config.open(logicRoot+"default.charclass",true,FALSE),"actual default.charclass load failed");
    const int indices[]={0,1,4,5,10,11,12,13};const char* flags[]={"BRAWLER_M.SKINFILE","SWORDSMAN_M.SKINFILE","EXTREME_M.SKINFILE","EXTREME_W.SKINFILE","GUNNER_M.SKINFILE","GUNNER_W.SKINFILE","ASSASSIN_M.SKINFILE","ASSASSIN_W.SKINFILE"};
    std::ofstream out(report,std::ios::binary|std::ios::trunc);Check(out.good(),"animation private report create failed");out<<"{\"gpuUsed\":false,\"classSets\":[";
    unsigned loadedClasses=0,missingCfgTotal=0,missingBinTotal=0,invalidPairs=0;
    for(size_t n=0;n<sizeof(indices)/sizeof(indices[0]);++n){
        std::string skin=(indices[n]==5||indices[n]==11||indices[n]==13)?"o_w.chf":"o_m.chf";if(config.findflag(flags[n]))Check(config.getflag(flags[n],1,1,skin),"actual class skin mapping invalid");
        std::vector<std::string> refs=ChfReferences(skinRoot+skin),missingCfg,missingBin;for(size_t i=0;i<refs.size();++i){size_t dot=refs[i].find_last_of('.');std::string cfg=(dot==std::string::npos?refs[i]:refs[i].substr(0,dot))+".cfg";if(!Exists(aniRoot+cfg))missingCfg.push_back(cfg);std::string bin=(dot==std::string::npos?refs[i]:refs[i].substr(0,dot))+".bin";if(!Exists(aniRoot+bin))missingBin.push_back(bin);}
        DxSkinDataDummy metadata;BOOL loaded=metadata.LoadFile(skin.c_str());if(loaded)++loadedClasses;std::set<std::pair<int,int> > pairs;unsigned invalid=0,rawXInfos=0;
        for(size_t i=0;i<metadata.m_vecANIMINFO.size();++i){SANIMCONINFO* item=metadata.m_vecANIMINFO[i];if(item->m_dwFlag&ACF_NEWINFO)++rawXInfos;int mainType=item->m_MainType,subType=item->m_SubType;if(mainType<0||mainType>=AN_TYPE_SIZE||subType<0||subType>=AN_SUB_00_SIZE)++invalid;else pairs.insert(std::make_pair(mainType,subType));}
        if(n)out<<',';out<<"{\"classIndex\":"<<indices[n]<<",\"skin\":";JsonString(out,skin);out<<",\"nativeDummyLoaded\":"<<(loaded?"true":"false")<<",\"nativeAnimationInfos\":"<<metadata.m_vecANIMINFO.size()<<",\"referenceCount\":"<<refs.size()<<",\"animationReferences\":";JsonStrings(out,refs);out<<",\"missingCfg\":";JsonStrings(out,missingCfg);out<<",\"missingAnimationBinary\":";JsonStrings(out,missingBin);out<<",\"invalidPairs\":"<<invalid<<",\"rawXAnimationInfos\":"<<rawXInfos<<",\"pairs\":[";
        bool first=true;for(std::set<std::pair<int,int> >::const_iterator it=pairs.begin();it!=pairs.end();++it){if(!first)out<<',';first=false;out<<'['<<it->first<<','<<it->second<<']';}out<<"],\"schoolPresets\":[";
        for(int school=0;school<3;++school){char name[40],key[40];sprintf_s(name,"class%X%X.charset",school,indices[n]);sprintf_s(key,"strCLASS_INIT_%d",school);std::string preset=name;if(config.findflag(key))Check(config.getflag(key,1+indices[n],16,preset),"actual school class preset mapping invalid");if(school)out<<',';out<<"{\"school\":"<<school<<",\"file\":";JsonString(out,preset);out<<",\"exists\":"<<(Exists(logicRoot+preset)?"true":"false")<<'}';}out<<"]}";
        missingCfgTotal+=static_cast<unsigned>(missingCfg.size());missingBinTotal+=static_cast<unsigned>(missingBin.size());invalidPairs+=invalid;
        printf("ANIMATION class%d: native=%d infos=%zu refs=%zu pairs=%zu missingCFG=%zu missingBinary=%zu invalidPairs=%u\n",indices[n],loaded,metadata.m_vecANIMINFO.size(),refs.size(),pairs.size(),missingCfg.size(),missingBin.size(),invalid);
    }
    out<<"],\"loadedClasses\":"<<loadedClasses<<",\"missingCfgTotal\":"<<missingCfgTotal<<",\"missingBinaryTotal\":"<<missingBinTotal<<",\"invalidPairsTotal\":"<<invalidPairs<<'}';out.close();Check(!out.fail(),"animation private report write failed");Check(loadedClasses==8,"native animation metadata failed for a class");
}
int main(int argc,char** argv) {
    try {Check(argc>=2,"usage: KeyRotationIntegration scratch [old-new-archive.tsv], or --inspect manifest.tsv, or --rcc manifest.tsv, or --animations master report.json");Check(sizeof(void*)==8,"fixture must be native x64");if(!strcmp(argv[1],"--animations")){Check(argc==4,"animation root and report required");AnimationCoverage(argv[2],argv[3]);return 0;}if(!strcmp(argv[1],"--inspect")){Check(argc==3,"inspect manifest required");InspectPhysical(argv[2]);return 0;}if(!strcmp(argv[1],"--rcc")){Check(argc==3,"RCC manifest required");ActualArchives(argv[2]);return 0;}std::string dir=argv[1];Check(CreateDirectoryA(dir.c_str(),NULL)||GetLastError()==ERROR_ALREADY_EXISTS,"fixture scratch directory failed");SerialTests(dir);RccTests(dir);XmlTests(dir);if(argc>=3)ActualArchives(argv[2]);printf("PASS KEYSET native adapter integration\n");return 0;}
    catch(const std::exception& e){fprintf(stderr,"FAIL KEYSET native adapter integration: %s\n",e.what());return 1;}
}
