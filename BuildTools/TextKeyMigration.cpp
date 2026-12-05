#include <afxwin.h>
#include <strsafe.h>
#include <d3dx9.h>
#include <wincrypt.h>
#include "../Lib_Engine/Common/Rijndael.h"
#include "../Lib_Engine/Common/RijndaelGS.h"
#include "../Lib_Engine/Common/RijndaelGSV4.h"
#include "../Lib_Engine/Common/StringFile.h"
#include "../Lib_Engine/Common/StringFileGS.h"
#include "../Lib_Engine/Common/StringFileGSV4.h"
#include "../Lib_Engine/Common/StringMemory.h"
#include "../Lib_Engine/Common/StringMemoryGS.h"
#include "../Lib_Engine/Common/StringMemoryGSV4.h"
#include "../Lib_Engine/Common/Unzipper.h"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace fs=std::filesystem;
enum Family { Normal, GS, GSV4 };
static const char* Names[]={"normal","gs","gsv4"};
static void Require(bool condition,const char* message){if(!condition)throw std::runtime_error(message);}
static std::vector<char> ReadFile(const fs::path& path){std::ifstream in(path,std::ios::binary);Require(in.good(),"File read failed");return std::vector<char>(std::istreambuf_iterator<char>(in),{});}
static void WriteFile(const fs::path& path,const std::vector<char>& bytes){std::ofstream out(path,std::ios::binary|std::ios::trunc);Require(out.good(),"File create failed");out.write(bytes.data(),bytes.size());out.close();Require(out.good(),"File write failed");}
static std::string Sha256(const std::vector<char>& bytes){HCRYPTPROV provider=0;HCRYPTHASH hash=0;Require(CryptAcquireContext(&provider,NULL,NULL,PROV_RSA_AES,CRYPT_VERIFYCONTEXT)!=FALSE,"SHA256 provider failed");Require(CryptCreateHash(provider,CALG_SHA_256,0,0,&hash)!=FALSE,"SHA256 init failed");const bool ok=CryptHashData(hash,reinterpret_cast<const BYTE*>(bytes.data()),static_cast<DWORD>(bytes.size()),0)!=FALSE;BYTE value[32];DWORD size=sizeof(value);const bool got=CryptGetHashParam(hash,HP_HASHVAL,value,&size,0)!=FALSE;CryptDestroyHash(hash);CryptReleaseContext(provider,0);Require(ok&&got&&size==32,"SHA256 failed");std::string result;for(BYTE b:value){char hex[3];sprintf_s(hex,"%02x",b);result+=hex;}return result;}
static std::string Json(const std::string& value){std::string out="\"";for(unsigned char c:value){if(c=='"'||c=='\\'){out+='\\';out+=c;}else if(c<32){char hex[7];sprintf_s(hex,"\\u%04x",c);out+=hex;}else out+=c;}return out+'"';}
static std::string HeaderHex(const std::vector<char>& bytes){Require(bytes.size()>=4,"Short text header");std::string out;for(unsigned i=0;i<4;++i){char hex[3];sprintf_s(hex,"%02x",static_cast<BYTE>(bytes[i]));out+=hex;}return out;}
static int KeyVersion(Family family,int wire){if(family==Normal)return wire>0&&wire<=CRijndael::MAX_READ_VERSION?wire:0;if(family==GS)return CRijndaelGS::KeyVersionFromFile(wire);return CRijndaelGSV4::KeyVersionFromFile(wire);}
static int NewWire(Family family){return family==Normal?CRijndael::VERSION:family==GS?CRijndaelGS::FORMAT_VERSION:CRijndaelGSV4::FORMAT_VERSION;}
static void Init(CRijndael& cipher,int version){cipher.Initialize(version,CRijndael::sm_Version[version-1].data(),CRijndael::sm_KeyLength[version-1],CRijndael::sm_chain0,CRijndael::sm_KeyLength[version-1]);}
static void Init(CRijndaelGS& cipher,int version){cipher.Initialize(CRijndaelGS::sm_Version[version-1].data(),CRijndaelGS::sm_KeyLength[version-1],CRijndaelGS::VersionDateForKey(version),version,CRijndaelGS::sm_chain0,CRijndaelGS::sm_KeyLength[version-1]);}
static void Init(CRijndaelGSV4& cipher,int version){cipher.Initialize(CRijndaelGSV4::sm_Version[version-1].data(),CRijndaelGSV4::sm_KeyLength[version-1],CRijndaelGSV4::sm_chain0,CRijndaelGSV4::sm_KeyLength[version-1]);}
template<class Cipher>static std::vector<char> Transform(const std::vector<char>& bytes,int version,bool encrypt){Cipher cipher;Init(cipher,version);cipher.ResetChain();std::vector<char> out(bytes.size());if(encrypt)cipher.Encrypt(bytes.data(),out.data(),bytes.size());else cipher.Decrypt(bytes.data(),out.data(),bytes.size());return out;}
static std::vector<char> Transform(Family family,const std::vector<char>& bytes,int version,bool encrypt){Require(!bytes.empty()&&bytes.size()%16==0&&bytes.size()<=INT_MAX,"Invalid AES payload length");if(family==Normal)return Transform<CRijndael>(bytes,version,encrypt);if(family==GS)return Transform<CRijndaelGS>(bytes,version,encrypt);return Transform<CRijndaelGSV4>(bytes,version,encrypt);}
static bool IsDocument(const std::vector<char>& plain,size_t& meaningful){meaningful=0;while(meaningful<plain.size()&&plain[meaningful])++meaningful;for(size_t i=meaningful;i<plain.size();++i)if(plain[i])return false;if(!meaningful)return true;for(size_t i=0;i<meaningful;++i){const BYTE c=plain[i];if(c<32&&c!='\r'&&c!='\n'&&c!='\t')return false;if(c==127)return false;}const std::string text(plain.data(),meaningful);return (text.find('[')!=std::string::npos&&text.find(']')!=std::string::npos)||(text.find('<')!=std::string::npos&&text.find('>')!=std::string::npos)||(text.find_first_of("\r\n\t")!=std::string::npos&&std::any_of(text.begin(),text.end(),[](unsigned char c){return (c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9');}));}
struct Identified{Family family;int wire;size_t meaningful;std::vector<char> plain;};
static std::vector<Identified> Identify(const std::vector<char>& bytes){std::vector<Identified> found;if(bytes.size()<20||(bytes.size()-4)%16)return found;int wire=0;memcpy(&wire,bytes.data(),4);std::vector<char> payload(bytes.begin()+4,bytes.end());for(unsigned f=0;f<3;++f){const Family family=static_cast<Family>(f);const int version=KeyVersion(family,wire);if(!version)continue;try{auto plain=Transform(family,payload,version,false);size_t meaningful=0;if(IsDocument(plain,meaningful))found.push_back({family,wire,meaningful,std::move(plain)});}catch(const std::exception&){}}return found;}
static std::vector<char> Envelope(Family family,int wire,const std::vector<char>& paddedPlain){const int version=KeyVersion(family,wire);Require(version!=0,"Unknown text format version");auto encrypted=Transform(family,paddedPlain,version,true);std::vector<char> file(4+encrypted.size());memcpy(file.data(),&wire,4);memcpy(file.data()+4,encrypted.data(),encrypted.size());return file;}
template<class Reader>static bool CheckReader(const fs::path& file){Reader reader(static_cast<UINT>((fs::file_size(file)+15)/16*16));if(!reader.Open(file.string().c_str(),TRUE))return false;CString line;unsigned count=0;while(reader.GetNextLine(line)){if(++count>1000000)return false;}return count>0;}
static bool NativeReader(Family family,const fs::path& file){if(family==Normal)return CheckReader<CStringFile>(file);if(family==GS)return CheckReader<CStringFileGS>(file);return CheckReader<CStringFileGSV4>(file);}
static bool IsWithin(const fs::path& file,const fs::path& root){auto p=fs::weakly_canonical(file),r=fs::weakly_canonical(root);auto a=p.begin(),b=r.begin();for(;b!=r.end();++a,++b)if(a==p.end()||_wcsicmp(a->c_str(),b->c_str()))return false;return true;}
static int Process(const std::string& mode,const fs::path& root,const fs::path& destination,const fs::path& report){Require(fs::is_directory(root),"Source directory not found");const bool migrate=mode=="migrate";if(migrate)Require(!IsWithin(destination,root)&&!IsWithin(root,destination),"Use a separate temporary staging root; original-runtime writes are forbidden");std::ofstream manifest(report,std::ios::binary|std::ios::trunc);Require(manifest.good(),"Cannot create private report");manifest<<"{\"mode\":"<<Json(mode)<<",\"normalVersion\":"<<CRijndael::VERSION<<",\"files\":[\n";bool comma=false;unsigned scanned=0,identified=0,rejected=0,ambiguous=0;unsigned familyCounts[3]={};for(const auto& entry:fs::recursive_directory_iterator(root)){if(!entry.is_regular_file())continue;++scanned;const auto length=entry.file_size();if(length<20||(length-4)%16||length>INT_MAX)continue;int wire=0;{std::ifstream header(entry.path(),std::ios::binary);header.read(reinterpret_cast<char*>(&wire),4);if(!header)continue;}if(!KeyVersion(Normal,wire)&&!KeyVersion(GS,wire)&&!KeyVersion(GSV4,wire))continue;const auto encrypted=ReadFile(entry.path());auto found=Identify(encrypted);const fs::path relative=entry.path().lexically_relative(root);if(comma)manifest<<",\n";comma=true;manifest<<"{\"path\":"<<Json(relative.generic_u8string())<<",\"oldWireVersion\":"<<wire<<",\"sourceSha256\":"<<Json(Sha256(encrypted));if(found.size()!=1){if(found.empty())++rejected;else ++ambiguous;manifest<<",\"status\":"<<Json(found.empty()?"unvalidated-header-candidate":"ambiguous-family")<<"}";continue;}Identified& item=found[0];++identified;++familyCounts[item.family];manifest<<",\"family\":"<<Json(Names[item.family])<<",\"paddedPlainBytes\":"<<item.plain.size()<<",\"meaningfulTextBytes\":"<<item.meaningful<<",\"paddedPlainSha256\":"<<Json(Sha256(item.plain));if(migrate){const fs::path target=destination/relative;Require(IsWithin(target,destination),"Destination path escapes staging");if(fs::exists(target)){Require(!fs::equivalent(entry.path(),target),"Refusing an original/hardlinked target");Require(Sha256(ReadFile(target))==Sha256(encrypted),"Destination already differs from original; review rather than overwrite it");}fs::create_directories(target.parent_path());const auto changed=Envelope(item.family,NewWire(item.family),item.plain);const auto check=Identify(changed);Require(check.size()==1&&check[0].family==item.family&&check[0].plain==item.plain,"Raw plaintext comparison failed");const fs::path temporary=target.wstring()+L".text-key-rotation.tmp";Require(!fs::exists(temporary),"Existing temporary conversion requires review");WriteFile(temporary,changed);Require(ReadFile(temporary)==changed&&NativeReader(item.family,temporary),"Native engine text reader rejected staged ciphertext");Require(MoveFileExW(temporary.c_str(),target.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=FALSE,"Atomic staged replacement failed");manifest<<",\"newWireVersion\":"<<NewWire(item.family)<<",\"targetSha256\":"<<Json(Sha256(changed))<<",\"status\":\"converted-and-byte-verified\"";}else manifest<<",\"status\":\"validated\"";manifest<<"}";}manifest<<"\n],\"scanned\":"<<scanned<<",\"identified\":"<<identified<<",\"unvalidated\":"<<rejected<<",\"ambiguous\":"<<ambiguous<<"}\n";manifest.close();Require(manifest.good(),"Report write failed");std::printf("Text %s complete: scanned=%u validated=%u normal=%u gs=%u gsv4=%u unvalidated=%u ambiguous=%u. No plaintext or key values displayed.\n",mode.c_str(),scanned,identified,familyCounts[0],familyCounts[1],familyCounts[2],rejected,ambiguous);return (ambiguous||(migrate&&rejected))?3:0;}
static int Batch(const fs::path& input,const fs::path& report)
{
    std::ifstream list(input,std::ios::binary);
    Require(list.good(),"Cannot open UTF-8 batch manifest");
    std::ofstream output(report,std::ios::binary|std::ios::trunc);
    Require(output.good(),"Cannot create batch report");
    output<<"{\"mode\":\"batch\",\"files\":[\n";
    std::string line;unsigned count=0,failed=0;bool comma=false;
    while(std::getline(list,line))
    {
        if(count==0&&line.compare(0,3,"\xef\xbb\xbf")==0)line.erase(0,3);
        if(!line.empty()&&line.back()=='\r')line.pop_back();
        if(line.empty())continue;
        ++count;if(comma)output<<",\n";comma=true;
        const size_t tab=line.find('\t'),tab2=tab==std::string::npos?std::string::npos:line.find('\t',tab+1);
        Require(tab!=std::string::npos&&(tab2==std::string::npos||line.find('\t',tab2+1)==std::string::npos),"Batch requires source<TAB>destination[<TAB>source-proven-family]");
        const std::string hint=tab2==std::string::npos?std::string():line.substr(tab2+1);
        const fs::path source=fs::u8path(line.substr(0,tab)),target=fs::u8path(line.substr(tab+1,tab2==std::string::npos?std::string::npos:tab2-tab-1));
        output<<"{\"source\":"<<Json(source.generic_u8string())<<",\"destination\":"<<Json(target.generic_u8string());
        try
        {
            Require(source.is_absolute()&&target.is_absolute(),"Batch paths must be absolute");
            Require(_wcsicmp(fs::weakly_canonical(source).c_str(),fs::weakly_canonical(target).c_str())!=0,"Use a separate staging destination");
            const auto encrypted=ReadFile(source);
            auto found=Identify(encrypted);
            if(!hint.empty())
            {
                Require(hint=="normal"||hint=="gs"||hint=="gsv4","Unknown explicit source-reader family");
                Require(encrypted.size()>=20&&(encrypted.size()-4)%16==0,"Explicit source is not an AES text envelope");
                const Family family=hint=="normal"?Normal:hint=="gs"?GS:GSV4;
                int wire=0;memcpy(&wire,encrypted.data(),4);
                const int version=KeyVersion(family,wire);Require(version!=0,"Explicit reader family does not accept the source header");
                const std::vector<char> payload(encrypted.begin()+4,encrypted.end());
                auto plain=Transform(family,payload,version,false);size_t meaningful=0;IsDocument(plain,meaningful);
                found.clear();found.push_back({family,wire,meaningful,std::move(plain)});
            }
            Require(found.size()==1,"Batch source is unvalidated or ambiguous; no key-family guess was made");
            const auto& item=found[0];
            size_t meaningful=0;const bool readableDocument=IsDocument(item.plain,meaningful);
            Require(Envelope(item.family,item.wire,item.plain)==encrypted,"Legacy ciphertext recovery comparison failed");
            if(fs::exists(target))
            {
                Require(!fs::equivalent(source,target),"Refusing an original/hardlinked target");
                Require(Sha256(ReadFile(target))==Sha256(encrypted),"Staging target differs from source; review it rather than overwrite");
            }
            const auto changed=Envelope(item.family,NewWire(item.family),item.plain);
            const std::vector<char> changedPayload(changed.begin()+4,changed.end());
            Require(Transform(item.family,changedPayload,KeyVersion(item.family,NewWire(item.family)),false)==item.plain,"Full padded plaintext comparison failed");
            fs::create_directories(target.parent_path());
            const fs::path temporary=target.wstring()+L".text-key-rotation.tmp";
            Require(!fs::exists(temporary),"Existing staging temporary requires review");
            WriteFile(temporary,changed);
            Require(ReadFile(temporary)==changed&&NativeReader(item.family,temporary),"Native file reader rejected staged ciphertext");
            Require(MoveFileExW(temporary.c_str(),target.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=FALSE,"Atomic staged replacement failed");
            output<<",\"family\":"<<Json(Names[item.family])<<",\"oldWireVersion\":"<<item.wire<<",\"newWireVersion\":"<<NewWire(item.family)
                  <<",\"paddedPlainBytes\":"<<item.plain.size()<<",\"meaningfulTextBytes\":"<<(readableDocument?std::to_string(item.meaningful):"null")<<",\"firstNulOffset\":"<<item.meaningful
                  <<",\"sourceSha256\":"<<Json(Sha256(encrypted))<<",\"targetSha256\":"<<Json(Sha256(changed))
                  <<",\"paddedPlainSha256\":"<<Json(Sha256(item.plain))
                  <<",\"familySelection\":"<<Json(hint.empty()?"validated-automatic":"explicit-source-reader")
                  <<",\"plaintextValidation\":"<<Json(readableDocument?"text-document":"opaque-baseline")
                  <<",\"legacyKeyVersion\":"<<KeyVersion(item.family,item.wire)
                  <<",\"legacyVersionDate\":"<<(item.family==GS?CRijndaelGS::VersionDateForKey(KeyVersion(item.family,item.wire)):0)
                  <<",\"legacyHeaderBytes\":4,\"legacyHeaderHex\":"<<Json(HeaderHex(encrypted))<<",\"legacyCipherRecoveryVerified\":true,\"status\":\"converted-and-byte-verified\"";
        }
        catch(const std::exception& error){++failed;output<<",\"status\":\"error\",\"reason\":"<<Json(error.what());}
        output<<"}";
    }
    output<<"\n],\"count\":"<<count<<",\"failed\":"<<failed<<"}\n";
    output.close();Require(output.good(),"Batch report write failed");
    std::printf("Text batch complete: files=%u converted=%u failed=%u. Source files were not written; no plaintext/key values displayed.\n",count,count-failed,failed);
    return failed?3:0;
}
static int Diagnose(const fs::path& path)
{
    const auto input=ReadFile(path);Require(input.size()>=20&&(input.size()-4)%16==0,"Not an aligned text envelope");
    int wire=0;memcpy(&wire,input.data(),4);const std::vector<char> payload(input.begin()+4,input.end());
    for(unsigned f=0;f<3;++f){const Family family=static_cast<Family>(f);const int version=KeyVersion(family,wire);if(!version)continue;
        const auto plain=Transform(family,payload,version,false);size_t firstNul=0;while(firstNul<plain.size()&&plain[firstNul])++firstNul;
        unsigned controls=0,zeros=0,high=0,nonZeroTail=0,newlines=0,tabs=0;
        for(size_t i=0;i<plain.size();++i){const BYTE c=plain[i];if(!c)++zeros;if(c>=128)++high;if(c=='\r'||c=='\n')++newlines;if(c=='\t')++tabs;if(c&&c<32&&c!='\r'&&c!='\n'&&c!='\t')++controls;if(i>=firstNul&&c)++nonZeroTail;}
        const std::string text(plain.data(),firstNul);
        std::printf("{\"family\":\"%s\",\"wire\":%d,\"paddedBytes\":%Iu,\"firstNul\":%Iu,\"zeros\":%u,\"nonZeroAfterFirstNul\":%u,\"controls\":%u,\"highBytes\":%u,\"newlines\":%u,\"tabs\":%u,\"sectionPair\":%s,\"anglePair\":%s,\"equals\":%s}\n",Names[f],wire,plain.size(),firstNul,zeros,nonZeroTail,controls,high,newlines,tabs,(text.find('[')!=std::string::npos&&text.find(']')!=std::string::npos)?"true":"false",(text.find('<')!=std::string::npos&&text.find('>')!=std::string::npos)?"true":"false",text.find('=')!=std::string::npos?"true":"false");
    }
    return 0;
}
static std::vector<char> Sample(){const std::string text="[KEY_ROTATION_TEST]\r\nvalue = preserve exact bytes\r\n";std::vector<char> out(((text.size()+15)/16)*16,0);memcpy(out.data(),text.data(),text.size());return out;}
static int SelfTest(const fs::path& folder){fs::create_directories(folder);const auto plain=Sample();unsigned cases=0;for(unsigned f=0;f<3;++f){const Family family=static_cast<Family>(f);const int maximum=family==Normal?10:family==GS?5:4;for(int version=1;version<=maximum;++version){const auto old=Envelope(family,version,plain);const auto identified=Identify(old);Require(std::any_of(identified.begin(),identified.end(),[&](const Identified& value){return value.family==family&&value.plain==plain;}),"Legacy family/version changed");const auto changed=Envelope(family,NewWire(family),plain);const auto verified=Identify(changed);Require(verified.size()==1&&verified[0].family==family&&verified[0].plain==plain,"New family/version failed byte comparison");const fs::path file=folder/(std::string(Names[f])+"-legacy-"+std::to_string(version)+".ini");WriteFile(file,old);Require(NativeReader(family,file),"Native legacy text reader failed");++cases;}const fs::path file=folder/(std::string(Names[f])+"-new.ini");WriteFile(file,Envelope(family,NewWire(family),plain));Require(NativeReader(family,file),"Native rotated text reader failed");}std::vector<char> opaque(64,0);for(size_t i=0;i<48;++i)opaque[i]=static_cast<char>((i*73+7)%255);WriteFile(folder/"normal-opaque-legacy-8.bin",Envelope(Normal,8,opaque));std::printf("PASS text rotation: %u legacy family/version cases, three new formats, full padded plaintext equality and native file-reader checks.\n",cases);return 0;}
template<class Reader>static void CheckZip(const fs::path& zip,const std::string& member){Reader reader;Require(reader.Open(zip.string().c_str(),member.c_str(),TRUE,FALSE)!=FALSE,"Native ZIP text reader open failed");CString line;Require(reader.GetNextLine(line)>0,"Native ZIP text reader decode failed");}
static int ZipTest(const fs::path& zip){Require(CUnzipper::LOADFILE_RCC(zip.string())!=FALSE,"Native ZIP index initialization failed");for(const char* member:{"normal-legacy-9.ini","normal-legacy-10.ini","normal-new.ini"})CheckZip<CStringMemory>(zip,member);for(const char* member:{"gs-legacy-5.ini","gs-new.ini"})CheckZip<CStringMemoryGS>(zip,member);for(const char* member:{"gsv4-legacy-4.ini","gsv4-new.ini"})CheckZip<CStringMemoryGSV4>(zip,member);std::puts("PASS native ZIP text readers: legacy normal9/10, GS5, GSV4-4 and all three rotated formats.");return 0;}
int main(int argc,char** argv){try{Require(argc>=3,"Usage: inventory ROOT REPORT | migrate SOURCE TEMP-STAGING REPORT | selftest WORK | ziptest ZIP");const std::string mode=argv[1];if(mode=="diagnose")return Diagnose(argv[2]);if(mode=="selftest")return SelfTest(argv[2]);if(mode=="ziptest")return ZipTest(argv[2]);if(mode=="batch"){Require(argc==4,"batch manifest report arguments");return Batch(argv[2],argv[3]);}if(mode=="inventory"){Require(argc==4,"inventory arguments");return Process(mode,fs::absolute(argv[2]),{},argv[3]);}Require(mode=="migrate"&&argc==5,"migrate arguments");return Process(mode,fs::absolute(argv[2]),fs::absolute(argv[3]),argv[4]);}catch(const std::exception& error){std::fprintf(stderr,"Text migration failed: %s. Original source files were not written.\n",error.what());return 1;}}
