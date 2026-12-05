#define NOMINMAX
#include <afxwin.h>
#include <cstdio>
#include <string>
#include <vector>
#include <fstream>
#include <cstring>
#include "../Lib_Engine/Common/AssetKeyEnvelope.h"
#include "../Lib_Engine/Common/RCryptXML.h"
#include "../Lib_Engine/GUInterface/tinyxml.h"

static std::wstring Wide(const std::string& value)
{
    const int size=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,value.data(),static_cast<int>(value.size()),NULL,0);
    if(!size) return std::wstring();
    std::wstring result(size,L'\0');
    if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,value.data(),static_cast<int>(value.size()),&result[0],size)) return std::wstring();
    return result;
}
static bool ReadAll(const wchar_t* path,std::vector<unsigned char>& bytes)
{
    FILE* file=_wfopen(path,L"rb");if(!file)return false;
    bool ok=!_fseeki64(file,0,SEEK_END);
    const __int64 size=_ftelli64(file);
    if(!ok||size<0||size>LONG_MAX||_fseeki64(file,0,SEEK_SET)){fclose(file);return false;}
    bytes.resize(static_cast<size_t>(size));
    ok=bytes.empty()||fread(bytes.data(),1,bytes.size(),file)==bytes.size();
    fclose(file);return ok;
}
static bool NewOutput(const wchar_t* path)
{
    HANDLE file=CreateFileW(path,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
    if(file==INVALID_HANDLE_VALUE)return false;
    return CloseHandle(file)!=FALSE;
}
static bool IsXml(const std::vector<unsigned char>& bytes)
{
    if(bytes.empty())return false;
    std::string text(reinterpret_cast<const char*>(bytes.data()),bytes.size());
    TiXmlDocument document;
    document.Parse(text.c_str());
    return !document.Error()&&document.RootElement()!=NULL;
}
static bool SerialShape(const wchar_t* path)
{
    FILE* file=_wfopen(path,L"rb");if(!file)return false;
    unsigned char header[132];const bool read=fread(header,1,sizeof(header),file)==sizeof(header);fclose(file);
    if(!read)return false;
    if(AssetKeyEnvelope::HasMagic(header,sizeof(header)))return true;
    size_t end=0;while(end<128&&header[end]){if(header[end]<32||header[end]>126)return false;++end;}
    if(!end||end==128)return false;
    for(size_t i=end;i<128;++i)if(header[i])return false;
    return true;
}
static bool SerialProof(const wchar_t* original,const wchar_t* converted,AssetKeyEnvelope::Family family)
{
    FILE* source=_wfopen(original,L"rb");FILE* target=_wfopen(converted,L"rb");
    if(!source||!target){if(source)fclose(source);if(target)fclose(target);return false;}
    AssetKeyEnvelope::Context decoded;
    bool ok=AssetKeyEnvelope::OpenRead(target,decoded,family)&&decoded.active;
    unsigned char oldBytes[65536],newBytes[65536];
    while(ok){const size_t count=fread(oldBytes,1,sizeof(oldBytes),source);if(count&&(AssetKeyEnvelope::Read(target,decoded,newBytes,count)!=1||memcmp(oldBytes,newBytes,count))){ok=false;break;}if(count<sizeof(oldBytes)){ok=!ferror(source);break;}}
    if(ok)ok=_ftelli64(source)==static_cast<__int64>(decoded.header.payloadBytes);
    fclose(source);fclose(target);return ok;
}
static bool Convert(const std::string& family,const std::wstring& source,const std::wstring& output,std::string& status)
{
    if(source.empty()||output.empty()||!_wcsicmp(source.c_str(),output.c_str())){status="unsafe paths";return false;}
    if(family=="serial"||family=="serial-opaque"||family=="rcc-entry")
    {
        const AssetKeyEnvelope::Family envelopeFamily=family=="rcc-entry"?AssetKeyEnvelope::RccEntry:AssetKeyEnvelope::Serial;
        if(family=="serial"&&!SerialShape(source.c_str())){status="not a supported serial header shape";return false;}
        FILE* check=_wfopen(source.c_str(),L"rb");unsigned char prefix[8];const size_t got=check?fread(prefix,1,8,check):0;if(check)fclose(check);
        if(family!="rcc-entry"&&AssetKeyEnvelope::HasMagic(prefix,got)){status="already enveloped: validate separately, no double encryption";return false;}
        if(!NewOutput(output.c_str())){status="destination exists or cannot be reserved";return false;}
        if(!AssetKeyEnvelope::WrapFile(source.c_str(),output.c_str(),envelopeFamily)||!SerialProof(source.c_str(),output.c_str(),envelopeFamily)){status="native raw-byte proof failed";return false;}
        status=family+";new-key;original-byte-proof=PASS";return true;
    }
    if(family=="xml")
    {
        std::vector<unsigned char> original,plain,encrypted,verified;
        if(!ReadAll(source.c_str(),original)){status="input read failed";return false;}
        if(AssetKeyEnvelope::HasMagic(original.data(),original.size())){status="already enveloped";return false;}
        if(IsXml(original)){status="plaintext XML: no legacy file key to rotate";return false;}
        plain=original;
        CRCryptXML legacy;legacy.Initialize();
        if(plain.empty()||!legacy.Decrypt(plain.data(),static_cast<DWORD>(plain.size()))||!IsXml(plain)){status="not validated legacy XMLCrypt";return false;}
        std::vector<unsigned char> legacyCheck=plain;
        if(!legacy.Encrypt(legacyCheck.data(),static_cast<DWORD>(legacyCheck.size()))||legacyCheck!=original){status="legacy XML cipher recovery failed";return false;}
        if(!AssetKeyEnvelope::Encode(plain.data(),plain.size(),AssetKeyEnvelope::Xml,encrypted)||!AssetKeyEnvelope::Decode(encrypted.data(),encrypted.size(),AssetKeyEnvelope::Xml,verified)||verified!=plain){status="XML plaintext proof failed";return false;}
        if(!NewOutput(output.c_str())){status="destination exists";return false;}
        FILE* file=_wfopen(output.c_str(),L"wb");if(!file){status="output open failed";return false;}
        const bool written=fwrite(encrypted.data(),1,encrypted.size(),file)==encrypted.size();const int close=fclose(file);
        if(!written||close){status="output write failed";return false;}
        std::vector<unsigned char> installed;
        if(!ReadAll(output.c_str(),installed)||!AssetKeyEnvelope::Decode(installed.data(),installed.size(),AssetKeyEnvelope::Xml,verified)||verified!=plain){status="XML disk proof failed";return false;}
        status="xml;new-key;plaintext-and-old-cipher-proof=PASS";return true;
    }
    status="unknown family";return false;
}
int wmain(int argc,wchar_t** argv)
{
    if(argc==4&&!wcscmp(argv[1],L"--batch"))
    {
        std::ifstream manifest(argv[2],std::ios::binary);
        if(!manifest||!NewOutput(argv[3]))return 2;
        FILE* report=_wfopen(argv[3],L"wb");if(!report)return 2;
        std::string line;size_t row=0,failed=0;
        while(std::getline(manifest,line))
        {
            ++row;if(row==1&&line.size()>=3&&static_cast<unsigned char>(line[0])==0xef)line.erase(0,3);if(!line.empty()&&line.back()=='\r')line.pop_back();if(line.empty())continue;
            const size_t first=line.find('\t'),second=first==std::string::npos?first:line.find('\t',first+1);
            std::string details;bool ok=false;
            if(first!=std::string::npos&&second!=std::string::npos&&line.find('\t',second+1)==std::string::npos)ok=Convert(line.substr(0,first),Wide(line.substr(first+1,second-first-1)),Wide(line.substr(second+1)),details);
            else details="invalid UTF-8 TSV row";
            std::fprintf(report,"%llu\t%s\t%s\n",static_cast<unsigned long long>(row),ok?"OK":"FAIL",details.c_str());
            if(!ok)++failed;
        }
        if(std::fclose(report))return 3;
        std::printf("Envelope conversion: %llu rows, %llu failed. No input modified.\n",static_cast<unsigned long long>(row),static_cast<unsigned long long>(failed));
        return failed?1:0;
    }
    if(argc==4&&(!wcscmp(argv[1],L"--serial")||!wcscmp(argv[1],L"--xml")))
    {
        std::string details;const bool ok=Convert(!wcscmp(argv[1],L"--serial")?"serial":"xml",argv[2],argv[3],details);std::puts(details.c_str());return ok?0:1;
    }
    std::puts("Usage: --serial|--xml input staged-output OR --batch UTF8.tsv report.tsv");return 2;
}
