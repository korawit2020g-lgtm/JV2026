#include <afxwin.h>
#include <strsafe.h>
#include <d3dx9.h>
#define LPDIRECT3DTEXTUREQ LPDIRECT3DTEXTURE9
#define D3DMATERIALQ D3DMATERIAL9
#include "../Lib_Engine/Common/ByteStream.h"
#include "../Lib_Engine/Common/SerialFile.h"
#include "../Lib_Engine/Meshs/DxMaterialFile.h"
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <vector>

static void Check(bool value, const char* message)
{
    if (!value) throw std::runtime_error(message);
}
static std::vector<BYTE> FileBytes(const std::string& path)
{
    std::ifstream file(path.c_str(), std::ios::binary);
    Check(file.good(), "Cannot open fixture");
    return std::vector<BYTE>(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
}
static DWORD Read32(basestream& stream, long end)
{
    DWORD value = 0;
    Check(DxMaterialFile::ReadValue(stream, value, end), "Truncated scalar");
    return value;
}
static void Skip(basestream& stream, DWORD count, long end)
{
    const long start = stream.GetfTell();
    Check(start >= 0 && end >= start && count <= static_cast<DWORD>(end-start), "Truncated skip");
    if (!count) return;
    std::vector<BYTE> bytes(count);
    Check(DxMaterialFile::ReadExact(stream, bytes.data(), count, end), "Truncated buffer");
}
static void SkipString(basestream& stream, long end) { Skip(stream, Read32(stream, end), end); }
static bool TexturePointerIsNull(const DXMATERIAL_CHAR_EFF& value) { return value.pEffTex == NULL; }
static bool TexturePointerIsNull(const DXMATERIAL_CHAR_EFF_100& value) { return value.pEffTex == NULL; }
static bool TexturePointerIsNull(const DXMATERIAL_SPECULAR& value) { return value.pSpecTex == NULL; }

template<class Runtime>
static void CheckMaterialArray(CByteStream& stream, DWORD count, long end)
{
    typedef typename DxMaterialFile::Traits<Runtime>::Record Record;
    BYTE* originalBytes=NULL; DWORD originalSize=0;
    stream.GetBuffer(originalBytes,originalSize);
    const long originalOffset=stream.GetfTell();
    Runtime* loaded = NULL;
    Check(DxMaterialFile::Read(stream, loaded, count, end), "Legacy material decode failed");
    std::unique_ptr<Runtime[]> owner(loaded);
    CByteStream written;
    Check(DxMaterialFile::Write(written, loaded, count), "Legacy material encode failed");
    BYTE* bytes = NULL; DWORD size = 0;
    written.GetBuffer(bytes, size);
    Check(size == sizeof(Record)*count, "Writer expanded legacy disk records");
    Runtime* roundTrip = NULL;
    CByteStream reread(bytes, size);
    Check(DxMaterialFile::Read(reread, roundTrip, count, size), "Legacy material reread failed");
    std::unique_ptr<Runtime[]> secondOwner(roundTrip);
    for (DWORD i=0; i<count; ++i)
    {
        Record first = {}, second = {};
        DxMaterialFile::Traits<Runtime>::Encode(loaded[i], first);
        DxMaterialFile::Traits<Runtime>::Encode(roundTrip[i], second);
        Record original = {};
        Check(originalOffset >= 0 && originalOffset+sizeof(Record)*(i+1) <= originalSize,"Original record bounds");
        std::memcpy(&original,originalBytes+originalOffset+sizeof(Record)*i,sizeof(Record));
        original.obsoleteTextureAddress=0;
        Check(std::memcmp(&original,&first,sizeof(Record))==0,"Original material bytes changed beyond obsolete pointer slot");
        Check(std::memcmp(&first, &second, sizeof(Record)) == 0, "Material field round trip changed bytes");
        Check(TexturePointerIsNull(loaded[i])&&TexturePointerIsNull(roundTrip[i]),"Imported a stored process pointer");
        Check(first.obsoleteTextureAddress == 0, "Persisted live texture pointer");
    }
}

static unsigned CheckCps(const std::string& path)
{
    std::vector<BYTE> bytes = FileBytes(path);
    Check(bytes.size() > 140 && bytes.size() <= LONG_MAX, "Invalid CPS fixture size");
    CByteStream stream(bytes.data()+132, static_cast<DWORD>(bytes.size()-132));
    const long end = static_cast<long>(bytes.size()-132);
    const DWORD version = Read32(stream,end);
    Check(version >= 0x0101 && version <= 0x0110, "Fixture skin version is outside this legacy parser");
    Read32(stream,end); // reference
    if (version >= 0x0108) { SkipString(stream,end); SkipString(stream,end); SkipString(stream,end); }
    else {
        SkipString(stream,end); SkipString(stream,end); Read32(stream,end);
        if (version >= 0x0106) Read32(stream,end);
        SkipString(stream,end);
    }
    const DWORD materialCount = Read32(stream,end);
    Check(materialCount < 1024, "Implausible fixture material count");
    for (DWORD i=0;i<materialCount;++i) { Read32(stream,end); Skip(stream,Read32(stream,end),end); }
    if (version >= 0x0108) { Read32(stream,end); Read32(stream,end); }
    const DWORD traceCount = Read32(stream,end);
    Check(traceCount < 1024, "Implausible fixture trace count");
    for (DWORD i=0;i<traceCount;++i)
    {
        SkipString(stream,end);
        const DWORD traceVersion=Read32(stream,end), traceSize=Read32(stream,end);
        if (traceVersion == 0x0101) {
            // The original SVERTEXINFLU writer double-counted bone sizes in
            // its advertised length; follow its real field reader instead.
            Skip(stream,28,end); const DWORD bones=Read32(stream,end);
            Check(bones <= 6 || bones == MAXDWORD, "Invalid fixture trace bones");
            if (bones && bones != MAXDWORD) Skip(stream,bones*8,end);
        } else Skip(stream,traceSize,end);
    }
    const DWORD effectCount = Read32(stream,end);
    Check(effectCount < 1024, "Implausible fixture effect count");
    unsigned arrays=0;
    for (DWORD i=0;i<effectCount;++i)
    {
        const DWORD type=Read32(stream,end);
        Check(type <= 34, "Misaligned effect type header");
        DWORD effectVersion=0, effectSize=0; long effectEnd=0;
        Check(DxMaterialFile::ReadHeader(stream,effectVersion,effectSize,effectEnd), "Truncated effect header");
        Check(effectEnd <= end, "Effect block exceeds actual file");
        DWORD propertyBytes=0;
        if (type==21 && effectVersion==0x0102) propertyBytes=44;
        if (type==11 && (effectVersion==0x0104 || effectVersion==0x0105)) propertyBytes=272;
        if (type==17 && effectVersion==0x0105) propertyBytes=860;
        if (type==19 && (effectVersion==0x0105 || effectVersion==0x0106)) propertyBytes=28;
        if (type==14 && effectVersion==0x0104) propertyBytes=288;
        if (type==25 && effectVersion==0x0102) propertyBytes=24;
        if (propertyBytes)
        {
            Skip(stream,propertyBytes,effectEnd);
            const DWORD count=Read32(stream,effectEnd);
            Check(count > 0, "Expected material-bearing fixture");
            const long materialOffset=stream.GetfTell();
            CheckMaterialArray<DXMATERIAL_CHAR_EFF>(stream,count,effectEnd);
            Check(stream.GetfTell()==effectEnd, "Material read did not finish at next effect boundary");
            // Compare fields with the actual original disk bytes. Only the
            // obsolete address slot is intentionally canonicalized to zero.
            CByteStream expected(bytes.data()+132+materialOffset,count*DxMaterialFile::CharEffSize);
            DXMATERIAL_CHAR_EFF* check=NULL;
            Check(DxMaterialFile::Read(expected,check,count,count*DxMaterialFile::CharEffSize), "Original record check failed");
            std::unique_ptr<DXMATERIAL_CHAR_EFF[]> checkOwner(check);
            for(DWORD n=0;n<count;++n) Check(check[n].pEffTex==NULL,"Loaded a stored process pointer");
            ++arrays;
        }
        else Skip(stream,effectSize,effectEnd);
    }
    if(version>=0x0105) Read32(stream,end); // piece flags
    Check(stream.GetfTell()==end, "CPS parse did not reach exact file end");
    std::printf("PASS CPS: %s; effects=%lu; material arrays=%u\n",path.substr(path.find_last_of("\\/")+1).c_str(),effectCount,arrays);
    return arrays;
}

template<class Runtime>
static void CheckSynthetic()
{
    typedef typename DxMaterialFile::Traits<Runtime>::Record Record;
    Record records[2] = {};
    for (unsigned i=0;i<2;++i) {
        records[i].enabled=i;
        records[i].obsoleteTextureAddress=0xdeadbeef;
        strcpy_s(records[i].texture,"source.dds");
        strcpy_s(records[i].effectTexture,"effect.dds");
    }
    CByteStream input(reinterpret_cast<BYTE*>(records),sizeof(records));
    CheckMaterialArray<Runtime>(input,2,sizeof(records));
    for (DWORD cut=0;cut<sizeof(Record);++cut) {
        CByteStream truncated(reinterpret_cast<BYTE*>(records),cut);
        Runtime* result=NULL;
        Check(!DxMaterialFile::Read(truncated,result,1,sizeof(Record)),"Accepted truncated material record");
        Check(!result,"Returned partial runtime array");
    }
    CByteStream shortBlock(reinterpret_cast<BYTE*>(records),sizeof(records));
    Runtime* result=NULL;
    Check(!DxMaterialFile::Read(shortBlock,result,2,sizeof(records)-1),"Read beyond enclosing block");
    Check(shortBlock.GetfTell()==0,"Invalid count consumed bytes");
    Check(!DxMaterialFile::Read(shortBlock,result,MAXDWORD,LONG_MAX),"Accepted overflowing record count");
    memset(records[0].texture,'x',MAX_PATH);
    CByteStream unterminated(reinterpret_cast<BYTE*>(records),sizeof(Record));
    Check(!DxMaterialFile::Read(unterminated,result,1,sizeof(Record)),"Accepted unterminated texture name");
}

int main(int argc,char** argv)
{
    try {
        Check(argc==3,"Usage: fixture-root scratch-file");
        unsigned arrays=0;
        const char* names[]={"mob_mantis_boss.cps","mob_dr_01.cps","mob_raikan_2.cps","mob_zb_02.cps","mob_gr_01_1.cps","pe01_dw_body.cps","m_hair00.cps"};
        for(unsigned i=0;i<sizeof(names)/sizeof(names[0]);++i) arrays+=CheckCps(std::string(argv[1])+"\\"+names[i]);
        Check(arrays==14,"Not all fourteen affected material arrays were exercised");
        CheckSynthetic<DXMATERIAL_CHAR_EFF>();
        CheckSynthetic<DXMATERIAL_CHAR_EFF_100>();
        CheckSynthetic<DXMATERIAL_SPECULAR>();
        BYTE rawHeader[8]={0,1,0,0,0,0,0,0};
        for(DWORD cut=0;cut<8;++cut) {
            CByteStream truncated(rawHeader,cut);DWORD version=0,size=0;long end=0;
            Check(!DxMaterialFile::ReadHeader(truncated,version,size,end),"Accepted truncated effect header");
        }
        BYTE propertyAndCount[8]={0,0,0,0,0,0,0,0};
        for(DWORD cut=0;cut<8;++cut) {
            CByteStream truncated(propertyAndCount,cut);DWORD property=0,count=0;
            const bool valid=DxMaterialFile::ReadExact(truncated,&property,4,8)&&DxMaterialFile::ReadValue(truncated,count,8);
            Check(!valid,"Zero-count path accepted missing property/count bytes");
        }
        DXMATERIAL_CHAR_EFF value[2];
        strcpy_s(value[0].szTexture,"source.dds");strcpy_s(value[0].szEffTex,"effect.dds");
        strcpy_s(value[1].szTexture,"source2.dds");strcpy_s(value[1].szEffTex,"effect2.dds");
        {
            CSerialFile output(FOT_WRITE,argv[2],EMRCRYPT_BYTE_TYPE_SKIN_PIECE_VER_1);
            Check(output.IsOpen()&&DxMaterialFile::Write(output,value,2),"Encrypted legacy writer failed");
        }
        {
            CSerialFile input(FOT_READ,argv[2],EMRCRYPT_BYTE_TYPE_SKIN_PIECE_VER_1);
            DXMATERIAL_CHAR_EFF* loaded=NULL;
            Check(input.IsOpen()&&DxMaterialFile::Read(input,loaded,2,DxMaterialFile::CharEffSize*2),"Encrypted legacy reader failed");
            std::unique_ptr<DXMATERIAL_CHAR_EFF[]> owner(loaded);
            Check(strcmp(loaded[0].szEffTex,"effect.dds")==0&&loaded[0].pEffTex==NULL,"Encrypted fields changed");
            Check(strcmp(loaded[1].szEffTex,"effect2.dds")==0&&loaded[1].pEffTex==NULL,"Encrypted second-record fields changed");
        }
        std::puts("PASS: seven actual CPS files; fourteen material arrays; fixed 596/532/528-byte records; exact boundaries; encrypted native stream; truncated headers/properties/counts/records, oversized counts and unterminated names rejected. No GPU or game/server process used.");
        return 0;
    } catch(const std::exception& error) {std::fprintf(stderr,"FAIL: %s\n",error.what());return 1;}
}
