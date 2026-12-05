// CPU-only binary asset migration. No GPU, parser re-save, game/server process, or SQL.
#include "../Lib_Engine/stdafx.h"
#include "../Lib_Engine/DxCommon/MemoryXFile.h"
#include "../Lib_Engine/DxCommon/MemoryTexture.h"
#include "../_Private/KeyRotation20261101/LegacyTexture203.generated.h"
#include <cstdio>
#include <cwchar>
#include <algorithm>
#include <cstring>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

struct FileCloser { void operator()(FILE* file) const { if(file)std::fclose(file); } };
typedef std::unique_ptr<FILE,FileCloser> File;
static void Require(bool value,const char* why){if(!value)throw std::runtime_error(why);}
static std::wstring Wide(const std::string& utf8)
{
    if(utf8.empty())return std::wstring();
    const int count=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,utf8.data(),static_cast<int>(utf8.size()),NULL,0);
    Require(count>0,"Manifest contains invalid UTF-8");std::wstring result(count,L'\0');
    Require(MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,utf8.data(),static_cast<int>(utf8.size()),&result[0],count)==count,"UTF-8 path conversion failed");return result;
}
static std::wstring Full(const std::wstring& path)
{
    const DWORD needed=GetFullPathNameW(path.c_str(),0,NULL,NULL);Require(needed>0,"Invalid file path");
    std::vector<wchar_t> buffer(needed+1);Require(GetFullPathNameW(path.c_str(),static_cast<DWORD>(buffer.size()),buffer.data(),NULL)>0,"Cannot resolve file path");return buffer.data();
}
static std::vector<BYTE> Bytes(FILE* file)
{
    Require(file&&_fseeki64(file,0,SEEK_END)==0,"Cannot inspect input");const __int64 size=_ftelli64(file);
    Require(size>0&&size<=INT_MAX&&_fseeki64(file,0,SEEK_SET)==0,"Input size is invalid");std::vector<BYTE> bytes(static_cast<size_t>(size));
    Require(std::fread(bytes.data(),1,bytes.size(),file)==bytes.size(),"Input is truncated");return bytes;
}
static DWORD At32(const BYTE* bytes){DWORD value=0;std::memcpy(&value,bytes,4);return value;}
static bool IsX(const BYTE* bytes,int count){return bytes&&count>=16&&std::memcmp(bytes,"xof ",4)==0;}
static bool IsTexture(const BYTE* bytes,int count,int type)
{
    if(!bytes||count<=0||type<0||type>=CMemoryTexture::TEXTURE_TYPE)return false;
    // Header type is retained metadata, not an extension promise: legacy tools
    // also wrapped PNG/JPEG/TGA/BMP bytes with a DDS type slot. Inspect the real
    // image header through the CPU-only native reader; never re-save pixels.
    D3DXIMAGE_INFO info={};
    return SUCCEEDED(D3DXGetImageInfoFromFileInMemory(bytes,static_cast<UINT>(count),&info));
}
struct Decoded{std::vector<BYTE> bytes;int type;DWORD sourceVersion;bool skin;bool opaque;bool baseline;bool empty;Decoded():type(0),sourceVersion(0),skin(false),opaque(false),baseline(false),empty(false){}};
static bool Decode(FILE* input,bool skin,Decoded& result,bool preserve=false)
{
    int header[3]={};if(!input||_fseeki64(input,0,SEEK_END)!=0)return false;const __int64 physical=_ftelli64(input);
    if(physical<12||physical>INT_MAX||_fseeki64(input,0,SEEK_SET)!=0||std::fread(header,4,3,input)!=3||header[1]<0||header[1]!=physical-12)return false;
    const bool versionKnown=skin?(header[0]==0x100||header[0]==0x200||header[0]==0x201||header[0]==0x202||header[0]==CMemoryXFile::SKIN_VERSION):(header[0]==0x100||header[0]==0x200||header[0]==0x201||header[0]==0x202||header[0]==0x203||header[0]==CMemoryTexture::TEX_VERSION);
    if(!versionKnown||(preserve&&header[2]!=0))return false;
    if(!header[1]&&preserve){
        if(skin){CMemoryXFile native;if(native.DecryptSkin(input))return false;}
        else{CMemoryTexture native;int type=0;if(native.DecryptTexture(input,type))return false;}
        result.bytes.clear();result.type=header[2];result.sourceVersion=static_cast<DWORD>(header[0]);result.skin=skin;result.opaque=true;result.baseline=true;result.empty=true;return true;
    }
    const bool strong=skin?header[0]==CMemoryXFile::SKIN_VERSION:(header[0]==CMemoryTexture::TEX_VERSION||header[0]==0x203);
    if(skin){CMemoryXFile value;if(!value.DecryptSkin(input))return false;result.opaque=!IsX(value.GetData(),value.GetSize());if(result.opaque&&!strong&&!preserve)return false;result.bytes.assign(value.GetData(),value.GetData()+value.GetSize());result.type=value.GetFileType();}
    else{CMemoryTexture value;int type=0;if(!value.DecryptTexture(input,type))return false;result.opaque=!IsTexture(value.GetData(),value.GetSize(),type);if(result.opaque&&!strong&&!preserve)return false;result.bytes.assign(value.GetData(),value.GetData()+value.GetSize());result.type=type;}
    result.sourceVersion=static_cast<DWORD>(header[0]);result.skin=skin;result.baseline=preserve;return true;
}
static Decoded Classify(FILE* input,const std::wstring& family)
{
    Decoded skin,texture;
    const bool preserve=family==L"mxf-preserve"||family==L"mtf-preserve";
    const bool permitSkin=family==L"auto"||family==L"mxf"||family==L"mxf-preserve",permitTexture=family==L"auto"||family==L"mtf"||family==L"mtf-preserve";
    Require(permitSkin||permitTexture,"Family must be auto, mxf, mtf, mxf-preserve, or mtf-preserve");
    const bool x=permitSkin&&Decode(input,true,skin,preserve),t=permitTexture&&Decode(input,false,texture,preserve);
    Require(x!=t,"Input has unsupported/ambiguous container header or decoded payload signature");return x?skin:texture;
}
static void NewFile(const std::wstring& path,const std::vector<BYTE>& bytes)
{
    HANDLE file=CreateFileW(path.c_str(),GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
    Require(file!=INVALID_HANDLE_VALUE,"Destination exists or cannot be created (no overwrite allowed)");bool good=true;
    for(size_t offset=0;offset<bytes.size()&&good;){const DWORD wanted=static_cast<DWORD>((std::min)(bytes.size()-offset,static_cast<size_t>(1024*1024)));DWORD written=0;good=WriteFile(file,bytes.data()+offset,wanted,&written,NULL)!=FALSE&&written==wanted;offset+=written;}
    if(good)good=FlushFileBuffers(file)!=FALSE;if(!CloseHandle(file))good=false;
    if(!good){DeleteFileW(path.c_str());throw std::runtime_error("Destination write/flush failed");}
}
static void LegacyFixture(bool skin,int version,int type,const std::vector<BYTE>& plain,std::vector<BYTE>& encoded);
static void VerifyOriginal(FILE* input,const Decoded& decoded)
{
    if(decoded.baseline){const std::vector<BYTE> original=Bytes(input);std::vector<BYTE> restored;const DWORD current=static_cast<DWORD>(decoded.skin?CMemoryXFile::SKIN_VERSION:CMemoryTexture::TEX_VERSION);if(decoded.sourceVersion==current){if(decoded.empty){restored.resize(12);const int h[3]={static_cast<int>(current),0,decoded.type};std::memcpy(restored.data(),h,12);}else Require(decoded.skin?CMemoryXFile::EncodeBuffer(decoded.bytes.data(),decoded.bytes.size(),decoded.type,restored):CMemoryTexture::EncodeBuffer(decoded.bytes.data(),decoded.bytes.size(),decoded.type,restored),"Cannot reconstruct current cipher");}else LegacyFixture(decoded.skin,static_cast<int>(decoded.sourceVersion),decoded.type,decoded.bytes,restored);Require(restored==original,"Inverse native legacy selector did not recover original cipher bytes/header");}
}
static int Convert(const std::wstring& family,const std::wstring& source,const std::wstring& destination)
{
    const std::wstring inputPath=Full(source),outputPath=Full(destination);
    Require(_wcsicmp(inputPath.c_str(),outputPath.c_str())!=0,"Source and destination must differ; parent performs verified atomic replacement");
    File input(_wfopen(inputPath.c_str(),L"rb"));Require(input.get()!=NULL,"Cannot open source");const Decoded decoded=Classify(input.get(),family);
    VerifyOriginal(input.get(),decoded);
    input.reset();
    std::vector<BYTE> encoded;bool encodedOk=false;if(decoded.empty){encoded.resize(12);const int h[3]={decoded.skin?CMemoryXFile::SKIN_VERSION:CMemoryTexture::TEX_VERSION,0,decoded.type};std::memcpy(encoded.data(),h,12);encodedOk=true;}else encodedOk=decoded.skin?CMemoryXFile::EncodeBuffer(decoded.bytes.data(),decoded.bytes.size(),decoded.type,encoded):CMemoryTexture::EncodeBuffer(decoded.bytes.data(),decoded.bytes.size(),decoded.type,encoded);
    Require(encodedOk,"New raw container encoding failed");NewFile(outputPath,encoded);
    try{
        File output(_wfopen(outputPath.c_str(),L"rb"));Decoded verified;
        Require(output.get()&&Decode(output.get(),decoded.skin,verified,decoded.empty),"New native reader rejected converted output");
        Require(verified.bytes==decoded.bytes&&verified.type==decoded.type&&verified.empty==decoded.empty&&verified.sourceVersion==static_cast<DWORD>(decoded.skin?CMemoryXFile::SKIN_VERSION:CMemoryTexture::TEX_VERSION),"Decoded bytes/type/version proof failed");
    }catch(...){DeleteFileW(outputPath.c_str());throw;}
    return decoded.empty?3:(decoded.baseline?2:(decoded.opaque?1:0));
}
static void LegacyFixture(bool skin,int version,int type,const std::vector<BYTE>& plain,std::vector<BYTE>& encoded)
{
    encoded.resize(12+plain.size());const int fields[3]={version,static_cast<int>(plain.size()),type};std::memcpy(encoded.data(),fields,12);
    const BYTE* key=NULL;
    if(skin){if(version==0x200)key=CMemoryXFile::m_skin_file_xor_key_v2;else if(version==0x201)key=CMemoryXFile::m_skin_file_xor_key_v3;else if(version==0x202)key=CMemoryXFile::m_skin_file_xor_key_v4;}
    else{if(version==0x200)key=CMemoryTexture::m_texture_xor_key_v2;else if(version==0x201)key=CMemoryTexture::m_texture_xor_key_v3;else if(version==0x202)key=CMemoryTexture::m_texture_xor_key_v4;else if(version==0x203)key=JuverBinaryLegacyTexture203::Texture203;}
    for(size_t i=0;i<plain.size();++i){if(version==0x100)encoded[12+i]=static_cast<BYTE>((plain[i]^(skin?CMemoryXFile::SKIN_XOR_DATA:CMemoryTexture::TEX_XOR_DATA))-(skin?CMemoryXFile::SKIN_DIFF_DATA:CMemoryTexture::TEX_DIFF_DATA));else encoded[12+i]=static_cast<BYTE>((plain[i]^key[i%256])+0xff);}
}
static bool DecodeFixture(bool skin,const std::vector<BYTE>& encoded,std::vector<BYTE>& result,int& type)
{
    FILE* raw=NULL;if(tmpfile_s(&raw)!=0||!raw)return false;File file(raw);
    if(std::fwrite(encoded.data(),1,encoded.size(),raw)!=encoded.size())return false;
    if(skin){CMemoryXFile value;if(!value.DecryptSkin(raw))return false;result.assign(value.GetData(),value.GetData()+value.GetSize());type=value.GetFileType();}
    else{CMemoryTexture value;if(!value.DecryptTexture(raw,type))return false;result.assign(value.GetData(),value.GetData()+value.GetSize());}
    return true;
}
static void SelfTest()
{
    std::vector<BYTE> plain(4099);for(size_t i=0;i<plain.size();++i)plain[i]=static_cast<BYTE>(i*29+i/257);
    const int versions[]={0x100,0x200,0x201,0x202,0x203};unsigned legacy=0;
    for(int family=0;family<2;++family)for(size_t v=0;v<_countof(versions);++v)for(int type=0;type<(family?3:1);++type){if(!family&&versions[v]==0x203)continue;std::vector<BYTE> old,decoded,newBytes,reread;int actual=-1;LegacyFixture(!family,versions[v],type,plain,old);Require(DecodeFixture(!family,old,decoded,actual)&&decoded==plain&&actual==type,"Legacy native decoder changed bytes/type");const bool ok=family?CMemoryTexture::EncodeBuffer(decoded.data(),decoded.size(),actual,newBytes):CMemoryXFile::EncodeBuffer(decoded.data(),decoded.size(),actual,newBytes);Require(ok&&At32(newBytes.data())==static_cast<DWORD>(family?CMemoryTexture::TEX_VERSION:CMemoryXFile::SKIN_VERSION),"New writer marker differs");Require(DecodeFixture(!family,newBytes,reread,actual)&&reread==plain&&actual==type,"New native roundtrip changed payload/type");++legacy;}
    std::vector<BYTE> encoded;Require(CMemoryTexture::EncodeBuffer(plain.data(),plain.size(),0,encoded),"Test encode failed");std::vector<BYTE> result;int type=0;
    std::vector<BYTE> shortFile=encoded;shortFile.pop_back();Require(!DecodeFixture(false,shortFile,result,type),"Truncated payload accepted");
    std::vector<BYTE> invalid=encoded;const int negative=-1;std::memcpy(invalid.data()+4,&negative,4);Require(!DecodeFixture(false,invalid,result,type),"Negative length accepted");
    invalid=encoded;const int badType=3;std::memcpy(invalid.data()+8,&badType,4);Require(!DecodeFixture(false,invalid,result,type),"Invalid texture type accepted");
    invalid=encoded;const int badVersion=0x7ffffffe;std::memcpy(invalid.data(),&badVersion,4);Require(!DecodeFixture(false,invalid,result,type),"Unknown version accepted");
    Require(!CMemoryTexture::EncodeBuffer(NULL,1,0,result)&&!CMemoryTexture::EncodeBuffer(plain.data(),0,0,result)&&!CMemoryTexture::EncodeBuffer(plain.data(),static_cast<size_t>(INT_MAX),0,result),"Invalid encode size accepted");
    std::printf("PASS %u legacy/native-new payload/type roundtrips; unique family markers; truncated/negative/oversized/type/version rejection. No GPU or asset writes.\n",legacy);
}
static int Batch(const wchar_t* manifest,const wchar_t* report,bool inspectOnly=false)
{
    File input(_wfopen(manifest,L"rb"));Require(input.get()!=NULL,"Cannot open manifest");const std::vector<BYTE> raw=Bytes(input.get());
    std::string text(raw.begin(),raw.end());if(text.size()>=3&&static_cast<BYTE>(text[0])==0xef&&static_cast<BYTE>(text[1])==0xbb&&static_cast<BYTE>(text[2])==0xbf)text.erase(0,3);
    File output(_wfopen(report,L"wbx"));Require(output.get()!=NULL,"Report already exists or cannot be created");
    unsigned lineNumber=0,converted=0,failed=0,opaque=0;size_t start=0;
    while(start<text.size()){
        const size_t stop=text.find('\n',start);std::string line=text.substr(start,stop==std::string::npos?std::string::npos:stop-start);start=stop==std::string::npos?text.size():stop+1;++lineNumber;if(!line.empty()&&line.back()=='\r')line.pop_back();if(line.empty()||line[0]=='#')continue;
        try{
            const size_t first=line.find('\t'),second=first==std::string::npos?std::string::npos:line.find('\t',first+1);Require(first!=std::string::npos,"Manifest line requires tab-separated source/destination");
            std::wstring family=L"auto",source,destination;
            if(second==std::string::npos){source=Wide(line.substr(0,first));destination=Wide(line.substr(first+1));}
            else{Require(line.find('\t',second+1)==std::string::npos,"Unexpected extra manifest columns");family=Wide(line.substr(0,first));source=Wide(line.substr(first+1,second-first-1));destination=Wide(line.substr(second+1));}
            if(inspectOnly){
                File file(_wfopen(Full(source).c_str(),L"rb"));Require(file.get()!=NULL,"Cannot open classification source");const Decoded decoded=Classify(file.get(),family);VerifyOriginal(file.get(),decoded);++converted;if(decoded.opaque)++opaque;
                std::fprintf(output.get(),"%u\tOK\tfamily=%s;version=%08lX;fileType=%d;payload=%zu;kind=%s\n",lineNumber,decoded.skin?"mxf":"mtf",static_cast<unsigned long>(decoded.sourceVersion),decoded.type,decoded.bytes.size(),decoded.empty?"empty-placeholder-baseline":(decoded.baseline?"opaque-baseline":(decoded.opaque?"opaque":"native-content")));
            }else{
                const int preservedOpaque=Convert(family,source,destination);++converted;if(preservedOpaque)++opaque;
                std::fprintf(output.get(),"%u\tOK\t%sdecoded-bytes-and-fileType-equal\n",lineNumber,preservedOpaque==3?"empty-placeholder-baseline;native-rejection-preserved;old-cipher-recoverable;":(preservedOpaque==2?"opaque-baseline;old-cipher-recoverable;":(preservedOpaque?"opaque-preserved;":"")));
            }
        }catch(const std::exception& error){++failed;std::fprintf(output.get(),"%u\tFAIL\t%s\n",lineNumber,error.what());}
        Require(std::fflush(output.get())==0,"Report write failed");
    }
    std::printf("Batch complete: %u %s; %u opaque containers; %u rejected. Source files unchanged.\n",converted,inspectOnly?"classified (no asset writes)":"converted and byte-verified (CREATE_NEW)",opaque,failed);return failed?2:0;
}
int wmain(int argc,wchar_t** argv)
{
    try{
        if(argc==2&&std::wcscmp(argv[1],L"--selftest")==0){SelfTest();return 0;}
        if(argc==4&&std::wcscmp(argv[1],L"--batch")==0)return Batch(argv[2],argv[3]);
        if(argc==4&&std::wcscmp(argv[1],L"--classify")==0)return Batch(argv[2],argv[3],true);
        if(argc==4&&(std::wcscmp(argv[1],L"--auto")==0||std::wcscmp(argv[1],L"--mxf")==0||std::wcscmp(argv[1],L"--mtf")==0||std::wcscmp(argv[1],L"--mxf-preserve")==0||std::wcscmp(argv[1],L"--mtf-preserve")==0)){const int opaque=Convert(std::wstring(argv[1]+2),argv[2],argv[3]);std::puts(opaque>=2?"PASS explicit opaque baseline preserved; inverse old cipher/header and new native observable bytes/type/rejection proven. Source unchanged.":(opaque?"PASS opaque-preserved: raw decoded bytes/type/length verified equal; no image-validity claim. Source unchanged.":"PASS converted to new family marker; native decoded bytes and fileType verified equal. Source unchanged."));return 0;}
        std::fputs("Usage: RotateBinaryAssets --selftest | --auto/--mxf/--mtf input output | --batch/--classify UTF8.tsv report.tsv\nTSV: source<TAB>destination, or family<TAB>source<TAB>destination. Preserve families require explicit mxf-preserve/mtf-preserve. Output/report must not already exist.\n",stderr);return 1;
    }catch(const std::exception& error){std::fprintf(stderr,"FAIL: %s\n",error.what());return 1;}
}