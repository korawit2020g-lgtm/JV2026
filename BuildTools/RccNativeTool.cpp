#define NOMINMAX
#include <afxwin.h>
#include <bcrypt.h>
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <fstream>
#include <memory>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
#include <sys/stat.h>
#include "../Lib_Engine/Common/AssetKeyEnvelope.h"
#include "../Lib_Engine/Common/Unzipper.h"
#pragma comment(lib,"bcrypt.lib")

namespace
{
    const uint64_t MaxEntryBytes=256ULL*1024*1024;
    struct Hash
    {
        BCRYPT_ALG_HANDLE alg; BCRYPT_HASH_HANDLE hash;
        std::vector<unsigned char> object;
        Hash() : alg(NULL),hash(NULL)
        {
            DWORD size=0,got=0;
            if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,NULL,0)<0 ||
                BCryptGetProperty(alg,BCRYPT_OBJECT_LENGTH,(PUCHAR)&size,sizeof(size),&got,0)<0)
                throw std::runtime_error("SHA256 provider unavailable");
            object.resize(size);
            if(BCryptCreateHash(alg,&hash,object.data(),size,NULL,0,0)<0) throw std::runtime_error("SHA256 initialization failed");
        }
        ~Hash() { if(hash) BCryptDestroyHash(hash); if(alg) BCryptCloseAlgorithmProvider(alg,0); }
        void Add(const void*data,size_t size)
        { if(size && BCryptHashData(hash,(PUCHAR)data,(ULONG)size,0)<0) throw std::runtime_error("SHA256 update failed"); }
        std::string Finish()
        {
            unsigned char bytes[32]; if(BCryptFinishHash(hash,bytes,sizeof(bytes),0)<0) throw std::runtime_error("SHA256 finish failed");
            const char*digits="0123456789abcdef"; std::string out;
            for(size_t i=0;i<sizeof(bytes);++i) { out+=digits[bytes[i]>>4]; out+=digits[bytes[i]&15]; }
            return out;
        }
    };
    struct File
    {
        FILE* value;
        File(const std::wstring&path,const wchar_t*mode) : value(_wfopen(path.c_str(),mode)) {}
        ~File() { if(value) fclose(value); }
    };
    std::wstring Wide(const std::string&text)
    {
        if(text.empty()) throw std::runtime_error("Empty UTF8 path");
        int size=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,text.data(),(int)text.size(),NULL,0);
        if(!size) throw std::runtime_error("Invalid UTF8 path");
        std::wstring out(size,L'\0');
        if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,text.data(),(int)text.size(),&out[0],size)) throw std::runtime_error("Invalid UTF8 path");
        return out;
    }
    std::string LowerAscii(std::string value)
    { for(size_t i=0;i<value.size();++i) if(value[i]>='A' && value[i]<='Z') value[i]+='a'-'A'; return value; }
    std::string NativeAnsi(const std::wstring&value)
    {
        if(value.empty()) throw std::runtime_error("Empty native archive path/member");
        BOOL replaced=FALSE;
        const UINT cp=GetACP();
        const DWORD flags=cp==CP_UTF8?WC_ERR_INVALID_CHARS:WC_NO_BEST_FIT_CHARS;
        BOOL*replacement=cp==CP_UTF8?NULL:&replaced;
        int count=WideCharToMultiByte(cp,flags,value.data(),(int)value.size(),NULL,0,NULL,replacement);
        if(count<=0 || replaced) throw std::runtime_error("Name is not representable in the native ANSI code page");
        std::string bytes(count,'\0'); replaced=FALSE;
        if(!WideCharToMultiByte(cp,flags,value.data(),(int)value.size(),&bytes[0],count,NULL,replacement) || replaced)
            throw std::runtime_error("Native ANSI name conversion failed");
        int wideCount=MultiByteToWideChar(cp,0,bytes.data(),count,NULL,0);
        if(wideCount<=0) throw std::runtime_error("Native ANSI name reverse conversion failed");
        std::wstring reverse(wideCount,L'\0');
        if(!MultiByteToWideChar(cp,0,bytes.data(),count,&reverse[0],wideCount) || reverse!=value)
            throw std::runtime_error("Native ANSI name does not round trip");
        return bytes;
    }
    void NativeBytesRoundTrip(const std::string&bytes)
    {
        int count=MultiByteToWideChar(CP_ACP,0,bytes.data(),(int)bytes.size(),NULL,0);
        if(count<=0) throw std::runtime_error("Stored ZIP name is not a native ANSI name");
        std::wstring value(count,L'\0');
        if(!MultiByteToWideChar(CP_ACP,0,bytes.data(),(int)bytes.size(),&value[0],count) || NativeAnsi(value)!=bytes)
            throw std::runtime_error("Stored ZIP ANSI bytes do not round trip");
    }
    void Member(const std::string&value)
    {
        if(value.empty()) throw std::runtime_error("Empty native RCC member");
        for(size_t i=0;i<value.size();++i) if((unsigned char)value[i]<32 || value[i]==127)
            throw std::runtime_error("Control byte in native RCC member");
        NativeBytesRoundTrip(value);
        if(value.size()>=MAX_PATH || value.front()=='\\' || value.back()=='\\' || value.find_first_of("/:\"<>|?*")!=std::string::npos)
            throw std::runtime_error("Unsafe or oversized native RCC member name");
        size_t begin=0;
        do
        {
            size_t end=value.find('\\',begin); if(end==std::string::npos) end=value.size();
            const std::string part=value.substr(begin,end-begin);
            if(part.empty() || part=="." || part==".." || part.size()>255) throw std::runtime_error("Unsafe RCC path component");
            if(end==value.size()) break; begin=end+1;
        } while(true);
    }
    std::string Json(const std::string&value)
    {
        std::string out="\"";
        for(size_t i=0;i<value.size();++i)
        {
            unsigned char c=value[i];
            if(c=='"'||c=='\\') { out+='\\'; out+=(char)c; }
            else if(c<32) { char hex[7]; sprintf_s(hex,"\\u%04x",c); out+=hex; }
            else out+=(char)c;
        }
        return out+'"';
    }
    std::vector<std::string> Split(const std::string&line)
    {
        std::vector<std::string> out; size_t begin=0;
        for(;;) { size_t end=line.find('\t',begin); out.push_back(line.substr(begin,end==std::string::npos?end:end-begin)); if(end==std::string::npos) return out; begin=end+1; }
    }
    uint64_t Size(const std::wstring&path)
    {
        struct _stat64 st;
        if(_wstat64(path.c_str(),&st) || !(st.st_mode&_S_IFREG) || st.st_size<0) throw std::runtime_error("Source is not a readable regular file");
        if((uint64_t)st.st_size>MaxEntryBytes) throw std::runtime_error("Source exceeds 256MiB native member safety limit");
        return (uint64_t)st.st_size;
    }
    void IndexArchive(const std::string&archive,const std::wstring&archiveWide)
    {
        struct _stat64 st;
        if(_wstat64(archiveWide.c_str(),&st)||st.st_size<0||(uint64_t)st.st_size>=UINT_MAX)
            throw std::runtime_error("Native RCC archive must fit its existing 32bit index");
        unzFile handle=unzOpen(archive.c_str());
        if(!handle) throw std::runtime_error("ZIP preflight open failed");
        try
        {
            unz_global_info global={0};
            if(unzGetGlobalInfo(handle,&global)!=UNZ_OK || !global.number_entry || global.number_entry>=65535)
                throw std::runtime_error("Unsupported native ZIP entry count");
            if(unzGoToFirstFile(handle)!=UNZ_OK) throw std::runtime_error("ZIP first entry missing");
            std::set<std::string> names;
            for(uLong i=0;i<global.number_entry;++i)
            {
                unz_file_info info={0};
                if(unzGetCurrentFileInfo(handle,&info,NULL,0,NULL,0,NULL,0)!=UNZ_OK || !info.size_filename || info.size_filename>=MAX_PATH ||
                    info.flag&(1|0x800) || (info.compression_method!=0 && info.compression_method!=8) || info.uncompressed_size>MaxEntryBytes+AssetKeyEnvelope::HeaderBytes)
                    throw std::runtime_error("Unsafe/oversized/encrypted ZIP entry metadata");
                std::vector<char> name(info.size_filename+1,0);
                if(unzGetCurrentFileInfo(handle,&info,name.data(),(uLong)name.size(),NULL,0,NULL,0)!=UNZ_OK || strlen(name.data())!=info.size_filename)
                    throw std::runtime_error("Invalid ZIP member name");
                Member(name.data());
                if(!names.insert(LowerAscii(name.data())).second) throw std::runtime_error("Archive contains duplicate/case-colliding member names");
                const int next=unzGoToNextFile(handle);
                if((i+1<global.number_entry && next!=UNZ_OK) || (i+1==global.number_entry && next!=UNZ_END_OF_LIST_OF_FILE))
                    throw std::runtime_error("ZIP entry count/index mismatch");
            }
            unzClose(handle); handle=NULL;
        }
        catch(...) { if(handle) unzClose(handle); throw; }
        if(!CUnzipper::LOADFILE_RCC(archive)) throw std::runtime_error("Native RCC indexing failed");
    }
    bool Reserve(const std::wstring&path)
    {
        HANDLE file=CreateFileW(path.c_str(),GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
        if(file==INVALID_HANDLE_VALUE) return false;
        return CloseHandle(file)!=FALSE;
    }
    void Expected(const std::string&actual,const std::string&expected)
    {
        if(expected.empty()) return;
        if(expected.size()!=64 || expected.find_first_not_of("0123456789abcdefABCDEF")!=std::string::npos || LowerAscii(expected)!=actual)
            throw std::runtime_error("Pinned source SHA256 mismatch");
    }
    struct Proof { uint64_t bytes; std::string raw,decoded; Proof():bytes(0) {} };
    Proof CompareWrapped(const std::wstring&source,const std::wstring&wrapped)
    {
        Size(source); File a(source,L"rb"),b(wrapped,L"rb");
        if(!a.value||!b.value) throw std::runtime_error("Cannot open wrapped-byte proof inputs");
        AssetKeyEnvelope::Context context;
        if(!AssetKeyEnvelope::OpenRead(b.value,context,AssetKeyEnvelope::RccEntry)||!context.active || context.header.payloadBytes>MaxEntryBytes)
            throw std::runtime_error("RCC family/current-key/HMAC validation failed");
        Hash raw,decoded; Proof out; unsigned char left[65536],right[65536];
        for(;;)
        {
            size_t n=fread(left,1,sizeof(left),a.value);
            if(n && (AssetKeyEnvelope::Read(b.value,context,right,n)!=1 || memcmp(left,right,n))) throw std::runtime_error("Wrapped bytes differ from source");
            raw.Add(left,n); decoded.Add(right,n); out.bytes+=n;
            if(n<sizeof(left)) { if(ferror(a.value)) throw std::runtime_error("Source read failed"); break; }
        }
        if(out.bytes!=context.header.payloadBytes) throw std::runtime_error("Wrapped payload length differs from source");
        out.raw=raw.Finish(); out.decoded=decoded.Finish(); return out;
    }
    Proof CompareExtracted(const std::wstring&source,const unsigned char*bytes,size_t count)
    {
        if(Size(source)!=count) throw std::runtime_error("Native extraction length differs from source");
        File file(source,L"rb"); if(!file.value) throw std::runtime_error("Cannot read loose source");
        Proof out; Hash raw,decoded; unsigned char buffer[65536];
        for(;;)
        {
            size_t n=fread(buffer,1,sizeof(buffer),file.value);
            if(out.bytes>count || n>count-out.bytes || (n&&memcmp(buffer,bytes+out.bytes,n))) throw std::runtime_error("Native RCC decoded bytes differ from source");
            raw.Add(buffer,n); if(n) decoded.Add(bytes+out.bytes,n); out.bytes+=n;
            if(n<sizeof(buffer)) { if(ferror(file.value)) throw std::runtime_error("Loose source read failed"); break; }
        }
        if(out.bytes!=count) throw std::runtime_error("Native extraction/source length mismatch");
        out.raw=raw.Finish(); out.decoded=decoded.Finish(); return out;
    }
    void Report(FILE*report,size_t row,const char*mode,const std::vector<std::string>&fields,const Proof*proof,const std::string&error)
    {
        std::ostringstream json;
        json<<"{\"row\":"<<row<<",\"mode\":"<<Json(mode)<<",\"status\":"<<Json(error.empty()?"ok":"failed")<<",\"source\":"<<Json(fields.empty()?"":fields[std::string(mode)=="wrap"?0:(fields.size()>2?2:0)]);
        if(std::string(mode)=="wrap") json<<",\"destination\":"<<Json(fields.size()>1?fields[1]:"");
        else json<<",\"archive\":"<<Json(fields.empty()?"":fields[0])<<",\"member\":"<<Json(fields.size()>1?fields[1]:"");
        if(proof) json<<",\"bytes\":"<<proof->bytes<<",\"rawSourceSHA256\":"<<Json(proof->raw)<<",\"packedDecodedSHA256\":"<<Json(proof->decoded);
        if(!error.empty()) json<<",\"error\":"<<Json(error);
        json<<"}\n"; const std::string text=json.str();
        if(fwrite(text.data(),1,text.size(),report)!=text.size()||fflush(report)) throw std::runtime_error("Report write failed");
    }
    void NameReport(FILE*report,size_t row,const std::string&member,const std::string&bytes,const std::string&error)
    {
        const char*digits="0123456789abcdef"; std::string hex;
        for(size_t i=0;i<bytes.size();++i) { unsigned char b=(unsigned char)bytes[i]; hex+=digits[b>>4];hex+=digits[b&15]; }
        std::ostringstream out; out<<"{\"row\":"<<row<<",\"member\":"<<Json(member)<<",\"ansiNameHex\":"<<Json(hex)<<",\"codePage\":"<<GetACP()<<",\"roundTrip\":"<<(error.empty()?"true":"false")<<",\"status\":"<<Json(error.empty()?"ok":"failed");
        if(!error.empty()) out<<",\"error\":"<<Json(error);
        out<<"}\n"; const std::string text=out.str();
        if(fwrite(text.data(),1,text.size(),report)!=text.size()||fflush(report)) throw std::runtime_error("Report write failed");
    }
}
int wmain(int argc,wchar_t**argv)
{
    if(argc!=4 || (wcscmp(argv[1],L"--wrap-batch") && wcscmp(argv[1],L"--verify-batch") && wcscmp(argv[1],L"--name-batch")))
    {
        std::puts("RccNativeTool --wrap-batch UTF8.tsv report.jsonl | --verify-batch UTF8.tsv report.jsonl");
        std::puts("wrap TSV: source TAB new-destination [TAB pinned-SHA256]. verify TSV: archive TAB member TAB loose-source [TAB pinned-SHA256].");
        std::puts("--name-batch UTF8-members.txt report.jsonl: one UTF8 member per row, strict native ACP round trip and raw ANSI name hex.");
        return 2;
    }
    const bool wrap=wcscmp(argv[1],L"--wrap-batch")==0;
    const bool names=wcscmp(argv[1],L"--name-batch")==0;
    size_t row=0,passed=0;
    try
    {
        std::ifstream manifest(argv[2],std::ios::binary);
        if(!manifest) throw std::runtime_error("Cannot open manifest");
        if(!Reserve(argv[3])) throw std::runtime_error("Report exists or cannot be reserved");
        File report(argv[3],L"wb"); if(!report.value) throw std::runtime_error("Cannot open report");
        CUnzipper::m_mapZipPos.clear();
        std::set<std::string> loaded,lookups,destinations;
        std::string line;
        while(std::getline(manifest,line))
        {
            ++row;
            if(row==1 && line.size()>=3 && (unsigned char)line[0]==0xef && (unsigned char)line[1]==0xbb && (unsigned char)line[2]==0xbf) line.erase(0,3);
            if(!line.empty()&&line.back()=='\r') line.pop_back();
            if(line.empty() || line.size()>32768) throw std::runtime_error("Empty/oversized manifest row");
            std::vector<std::string> fields=Split(line);
            if(names)
            {
                try
                {
                    if(fields.size()!=1) throw std::runtime_error("Name manifest must have one UTF8 member per row");
                    const std::string native=NativeAnsi(Wide(fields[0])); Member(native);
                    if(!lookups.insert(LowerAscii(native)).second) throw std::runtime_error("Duplicate/case-colliding native member");
                    NameReport(report.value,row,fields[0],native,""); ++passed;
                }
                catch(const std::exception&e) { NameReport(report.value,row,fields.empty()?"":fields[0],"",e.what()); throw; }
                continue;
            }
            try
            {
                if((wrap&&(fields.size()<2||fields.size()>3)) || (!wrap&&(fields.size()<3||fields.size()>4))) throw std::runtime_error("Invalid TSV field count");
                Proof proof;
                if(wrap)
                {
                    const std::wstring source=Wide(fields[0]),destination=Wide(fields[1]); Size(source);
                    if(!destinations.insert(LowerAscii(fields[1])).second) throw std::runtime_error("Duplicate output path");
                    if(!Reserve(destination)) throw std::runtime_error("Destination exists or cannot be reserved");
                    if(!AssetKeyEnvelope::WrapFile(source.c_str(),destination.c_str(),AssetKeyEnvelope::RccEntry)) throw std::runtime_error("Native RCC wrapping failed");
                    proof=CompareWrapped(source,destination); Expected(proof.raw,fields.size()==3?fields[2]:"");
                }
                else
                {
                    const std::wstring archiveWide=Wide(fields[0]); const std::string archive=NativeAnsi(archiveWide),member=NativeAnsi(Wide(fields[1]));
                    Member(member); const std::wstring source=Wide(fields[2]); const uint64_t sourceBytes=Size(source);
                    if(!lookups.insert(LowerAscii(archive+member)).second) throw std::runtime_error("Duplicate/case-colliding native lookup");
                    if(loaded.insert(LowerAscii(archive)).second) IndexArchive(archive,archiveWide);
                    CUnzipper zip; PBYTE extracted=NULL;
                    UZ_FileInfo info;
                    if(!zip.OpenZip(archive.c_str()) || !zip.GOTOFILEPOS(archive+member) || !zip.GetFileInfo(info) ||
                        info.dwUncompressedSize!=sourceBytes+AssetKeyEnvelope::HeaderBytes)
                        throw std::runtime_error("Member is missing or lacks the new family3 envelope length");
                    const UINT count=zip.UnzipToMemory(archive.c_str(),member.c_str(),extracted);
                    std::unique_ptr<BYTE[]> owned(extracted);
                    if(count==UINT_MAX || !extracted || count>MaxEntryBytes) throw std::runtime_error("Native RCC extraction/authentication failed");
                    proof=CompareExtracted(source,extracted,count); Expected(proof.raw,fields.size()==4?fields[3]:"");
                }
                Report(report.value,row,wrap?"wrap":"verify",fields,&proof,""); ++passed;
            }
            catch(const std::exception&e)
            { Report(report.value,row,wrap?"wrap":"verify",fields,NULL,e.what()); throw; }
        }
        if(!manifest.eof()||!row) throw std::runtime_error("Manifest read failed or empty manifest");
        std::printf("RCC native %s PASS: %llu members; code page %u; no source modified.\n",names?"names":(wrap?"wrap":"verify"),(unsigned long long)passed,GetACP());
        return 0;
    }
    catch(const std::exception&e)
    { std::fprintf(stderr,"RCC native operation FAILED at row %llu after %llu verified members: %s\n",(unsigned long long)row,(unsigned long long)passed,e.what()); return 1; }
    catch(...)
    { std::fprintf(stderr,"RCC native operation FAILED at row %llu (unexpected native failure).\n",(unsigned long long)row); return 1; }
}
