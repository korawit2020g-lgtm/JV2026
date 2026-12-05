// Native offline checks: no graphics device, game/server process, or source-asset writes.
#include "../Lib_Engine/stdafx.h"
#include "../Lib_Engine/Common/ByteStream.h"
#include "../Lib_Engine/Common/SerialFile.h"
#include "../Lib_Engine/Meshs/DxMaterialWorldFile.h"
#include "../Lib_Engine/DxEffect/DxEffectDefine.h"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <vector>

static void Check(bool value, const char* reason) { if (!value) throw std::runtime_error(reason); }
static void Normalize(DxMaterialFile::WorldMultiTexRecord& v) { v.obsoleteTextureAddress=0; }
static void Normalize(DxMaterialFile::WorldNeonRecord& v) { v.obsoleteSourceAddress=0;v.obsoleteEffectAddress=0; }
static void Normalize(DxMaterialFile::WorldGlowRecord& v) { v.obsoleteTextureAddress=0; }
static void Normalize(DxMaterialFile::SpecularRecord& v) { v.obsoleteTextureAddress=0; }
static bool NoPointers(const DXMATERIAL_MULTITEX& v) { return !v.pTexture; }
static bool NoPointers(const DXMATERIAL_NEON& v) { return !v.pSrcTex&&!v.pNeonTex; }
static bool NoPointers(const DXUSERMATERIAL& v) { return !v.pGlowTex; }
static bool NoPointers(const DXMATERIAL_SPECREFLECT& v) { return !v.pSpecTex; }
static bool NoPointers(const DXMATERIAL_SPEC2& v) { return !v.pSpecTex; }
static LPDIRECT3DTEXTUREQ HighPointer() { return reinterpret_cast<LPDIRECT3DTEXTUREQ>(static_cast<UINT_PTR>(0x100001234ULL)); }
static void NativePointer(DXMATERIAL_MULTITEX& v,bool set) { v.pTexture=set?HighPointer():NULL; }
static void NativePointer(DXMATERIAL_NEON& v,bool set) { v.pSrcTex=set?HighPointer():NULL;v.pNeonTex=set?HighPointer():NULL; }
static void NativePointer(DXUSERMATERIAL& v,bool set) { v.pGlowTex=set?HighPointer():NULL; }
static void NativePointer(DXMATERIAL_SPECREFLECT& v,bool set) { v.pSpecTex=set?HighPointer():NULL; }
static void NativePointer(DXMATERIAL_SPEC2& v,bool set) { v.pSpecTex=set?HighPointer():NULL; }

static void Initialize(DxMaterialFile::WorldMultiTexRecord& v)
{
    const DWORD bits[17]={0x80000000,0x3f800000,0x7f800000,0x7f800001,0x7fc01234,0x00000001,0x3e800000,0x3f000000,0x3f800000,0x40000000,0x40800000,0x41000000,0x41800000,0x42000000,0x42800000,0x43000000,0x43800000};
    std::memcpy(&v.material,bits,sizeof(bits));v.obsoleteTextureAddress=0xdeadbeef;
    StringCchCopyA(v.texture,MAX_PATH,"legacy_\xe1\xa1_texture.dds");
}
static void Initialize(DxMaterialFile::WorldNeonRecord& v)
{
    v.enabled=-1;v.colour=0xfedcba98;const DWORD move[2]={0x80000000,0x7f800001};const DWORD scale[2]={0x3f800000,0x7fc01234};
    std::memcpy(&v.move,move,sizeof(move));std::memcpy(&v.scale,scale,sizeof(scale));
    v.obsoleteSourceAddress=0xdeadbeef;v.obsoleteEffectAddress=0x12345678;
    StringCchCopyA(v.texture,MAX_PATH,"neon_base.dds");StringCchCopyA(v.effectTexture,MAX_PATH,"neon_effect.dds");
}
static void Initialize(DxMaterialFile::WorldGlowRecord& v)
{
    v.enabled=-1;v.colourEnabled=1;v.colour=0x87654321;v.obsoleteTextureAddress=0xdeadbeef;
    StringCchCopyA(v.texture,MAX_PATH,"glow_base.dds");StringCchCopyA(v.effectTexture,MAX_PATH,"glow_effect.dds");
}
static void Initialize(DxMaterialFile::SpecularRecord& v)
{
    v.enabled=1;v.obsoleteTextureAddress=0xdeadbeef;
    StringCchCopyA(v.texture,MAX_PATH,"specular_base.dds");StringCchCopyA(v.effectTexture,MAX_PATH,"specular_effect.dds");
}

template<class Runtime>
static void CheckArray(const BYTE* bytes,DWORD count,DWORD byteCount)
{
    typedef typename DxMaterialFile::Traits<Runtime>::Record Record;
    CByteStream input(const_cast<BYTE*>(bytes),byteCount);Runtime* values=NULL;
    Check(DxMaterialFile::Read(input,values,count,byteCount),"Native fixed-record read failed");
    std::unique_ptr<Runtime[]> owner(values);
    Check(input.GetfTell()==static_cast<long>(byteCount),"Fixed-record boundary changed");
    CByteStream output;
    Check(DxMaterialFile::Write(output,values,count),"Native fixed-record write failed");
    BYTE* written=NULL;DWORD length=0;output.GetBuffer(written,length);
    Check(length==byteCount,"Writer expanded Win32 record stride");
    for(DWORD i=0;i<count;++i){
        Record expected={},actual={};std::memcpy(&expected,bytes+sizeof(Record)*i,sizeof(Record));Normalize(expected);
        std::memcpy(&actual,written+sizeof(Record)*i,sizeof(Record));
        Check(std::memcmp(&expected,&actual,sizeof(Record))==0,"Record changed float/path/flag bytes beyond obsolete pointer slots");
        Check(NoPointers(values[i]),"Imported a persisted process pointer");
        NativePointer(values[i],true);Record high={};DxMaterialFile::Traits<Runtime>::Encode(values[i],high);NativePointer(values[i],false);
        Check(std::memcmp(&expected,&high,sizeof(Record))==0,"Persisted a live high-bit native texture pointer");
    }
    Runtime* rejected=NULL;
    CByteStream truncated(const_cast<BYTE*>(bytes),byteCount-1);
    Check(!DxMaterialFile::Read(truncated,rejected,count,byteCount-1)&&!rejected,"Accepted a truncated world material array");
    CByteStream oversized(const_cast<BYTE*>(bytes),byteCount);
    Check(!DxMaterialFile::Read(oversized,rejected,MAXDWORD,byteCount)&&!rejected,"Accepted overflowing world material count");
}

template<class Runtime>
static void CodecCheck(const char* name,const std::string& file)
{
    typedef typename DxMaterialFile::Traits<Runtime>::Record Record;
    Record records[2]={};Initialize(records[0]);Initialize(records[1]);records[1].texture[0]='2';
    CheckArray<Runtime>(reinterpret_cast<const BYTE*>(records),2,sizeof(records));
    Runtime values[2];DxMaterialFile::Traits<Runtime>::Decode(records[0],values[0]);DxMaterialFile::Traits<Runtime>::Decode(records[1],values[1]);
    {CSerialFile output(FOT_WRITE,file.c_str(),EMRCRYPT_BYTE_TYPE_SKIN_PIECE_VER_1);Check(output.IsOpen()&&DxMaterialFile::WriteWorldMaterials(output,values,2),"Encrypted world array write failed");}
    {CSerialFile input(FOT_READ,file.c_str(),EMRCRYPT_BYTE_TYPE_SKIN_PIECE_VER_1);Runtime* loaded=NULL;Check(input.IsOpen()&&DxMaterialFile::Read(input,loaded,2,sizeof(records)),"Encrypted two-record world array read failed");std::unique_ptr<Runtime[]> owner(loaded);Record expected=records[1],actual={};Normalize(expected);DxMaterialFile::Traits<Runtime>::Encode(loaded[1],actual);Check(std::memcmp(&expected,&actual,sizeof(Record))==0,"Encrypted second record changed (cipher call boundary)");}
    Record invalid=records[0];std::memset(invalid.texture,'x',MAX_PATH);Runtime* rejected=NULL;CByteStream bad(reinterpret_cast<BYTE*>(&invalid),sizeof(invalid));
    Check(!DxMaterialFile::Read(bad,rejected,1,sizeof(invalid))&&!rejected,"Accepted an unterminated texture name");
    std::printf("PASS %s: Win32 stride %zu, exact bytes including float bit patterns, high pointer ignored, two-record encryption, truncation/count/path rejection.\n",name,sizeof(Record));
}

template<class Effect>
static void CheckLoaderRejects(const std::string& path)
{
    {CSerialFile output(FOT_WRITE,path.c_str());Check(output.IsOpen()&&(output<<DWORD(0)),"Cannot write malformed fixture");}
    Effect effect;{CSerialFile input(FOT_READ,path.c_str());static_cast<DxEffectBase&>(effect).LoadBuffer(input,Effect::VERSION,NULL);}
    Check(effect.HasSerializationError(),"Void world loader did not propagate truncated-count failure");
    Effect setEffect;{CSerialFile input(FOT_READ,path.c_str());static_cast<DxEffectBase&>(setEffect).LoadBufferSet(input,Effect::VERSION,NULL);}
    Check(setEffect.HasSerializationError(),"Void world set-loader did not propagate truncated-count failure");
    Effect saveEffect;{CSerialFile readOnly(FOT_READ,path.c_str());static_cast<DxEffectBase&>(saveEffect).SaveBuffer(readOnly);}
    Check(saveEffect.HasSerializationError(),"Void world writer did not propagate read-only-stream failure");
}

static std::vector<BYTE> ReadAsset(const std::string& path)
{
    std::ifstream file(path.c_str(),std::ios::binary);Check(file.good(),"Cannot read actual world fixture");
    return std::vector<BYTE>(std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>());
}
static DWORD Scalar(CByteStream& stream,long end)
{
    DWORD value=0;Check(DxMaterialFile::ReadValue(stream,value,end),"Actual world scalar is truncated");return value;
}
static void SkipWorld(CByteStream& stream,unsigned __int64 bytes,long end)
{
    Check(DxMaterialFile::WorldRange(stream,end,bytes),"Actual world geometry/record block exceeds its declared boundary");
    if(!bytes)return;std::vector<BYTE> skip(static_cast<size_t>(bytes));
    Check(DxMaterialFile::ReadExact(stream,skip.data(),static_cast<DWORD>(bytes),end),"Actual world fixture is truncated");
}
template<class Runtime>
static void ActualArray(CByteStream& stream,DWORD count,long end)
{
    DWORD size=0;Check(DxMaterialFile::ByteCount<Runtime>(count,size),"Actual world material count overflow");
    BYTE* bytes=NULL;DWORD available=0;stream.GetBuffer(bytes,available);const long start=stream.GetfTell();
    Check(DxMaterialFile::WorldRange(stream,end,size),"Actual material array is outside its block");
    if(count)CheckArray<Runtime>(bytes+start,count,size);
    SkipWorld(stream,size,end);
}
static void ActualWorld(const std::string& root,const char* name,DWORD type,DWORD typeOffset,DWORD blockOffset)
{
    const std::string path=root+"\\"+name;const std::vector<BYTE> file=ReadAsset(path);
    Check(typeOffset+12<=file.size()&&blockOffset+4<=file.size(),"World fixture metadata offset is invalid");
    DWORD actualType=0,declared=0;std::memcpy(&actualType,file.data()+typeOffset,4);std::memcpy(&declared,file.data()+blockOffset,4);
    Check(actualType==type&&declared<=LONG_MAX&&static_cast<unsigned __int64>(blockOffset)+4+declared<=file.size(),"World fixture type/physical block boundary differs");
    CByteStream stream(const_cast<BYTE*>(file.data()+blockOffset),declared+4);long end=0;
    Check(DxMaterialFile::ReadWorldBlock(stream,end),"Actual world block header invalid");
    DWORD arrays=0;
    if(type==DEF_EFFECT_MULTITEX){
        const DWORD vertices=Scalar(stream,end);
        SkipWorld(stream,static_cast<unsigned __int64>(sizeof(VERTEX))*vertices,end);
        SkipWorld(stream,static_cast<unsigned __int64>(sizeof(VERTEXCOLORTEX2))*vertices,end);
        const DWORD faces=Scalar(stream,end);SkipWorld(stream,static_cast<unsigned __int64>(sizeof(WORD))*faces*3,end);
        SkipWorld(stream,static_cast<unsigned __int64>(sizeof(D3DXVECTOR2))*vertices,end);
        const DWORD attributes=Scalar(stream,end);SkipWorld(stream,static_cast<unsigned __int64>(sizeof(D3DXATTRIBUTERANGE))*attributes,end);
        ActualArray<DXMATERIAL_MULTITEX>(stream,Scalar(stream,end),end);arrays=1;
    }else if(type==DEF_EFFECT_GLOW){
        ActualArray<DXUSERMATERIAL>(stream,Scalar(stream,end),end);ActualArray<DXUSERMATERIAL>(stream,Scalar(stream,end),end);arrays=2;
    }else if(type==DEF_EFFECT_SPECREFLECT){
        ActualArray<DXMATERIAL_SPECREFLECT>(stream,Scalar(stream,end),end);ActualArray<DXMATERIAL_SPECREFLECT>(stream,Scalar(stream,end),end);arrays=2;
    }else Check(false,"Unrecognized actual world fixture type");
    Check(stream.GetfTell()==end,"Actual world array stride misaligned the next record");
    std::printf("PASS actual %s: %lu material arrays, exact full block boundary, preserved original bytes and truncated-array rejection.\n",path.c_str(),static_cast<unsigned long>(arrays));
}
static void ActualTree(const std::string& root)
{
    ActualWorld(root,"B2.wld",DEF_EFFECT_MULTITEX,231540,232316);
    ActualWorld(root,"character_slt_s01.wld",DEF_EFFECT_SPECREFLECT,75590,75914);
    ActualWorld(root,"character_slt_s02.wld",DEF_EFFECT_GLOW,1691,1755);
}

int main(int argc,char** argv)
{
    try{
        Check(argc>=2,"Provide a writable fixture prefix under the build directory");const std::string prefix=argv[1];
        if(argc>=4){ActualTree(argv[2]);ActualTree(argv[3]);}
        if(argc>=5&&std::strcmp(argv[4],"--actual-only")==0)return 0;
        CodecCheck<DXMATERIAL_MULTITEX>("MultiTex",prefix+"-multitex.bin");
        CodecCheck<DXMATERIAL_NEON>("Neon",prefix+"-neon.bin");
        CodecCheck<DXUSERMATERIAL>("Glow",prefix+"-glow.bin");
        CodecCheck<DXMATERIAL_SPECREFLECT>("SpecReflect",prefix+"-reflect.bin");
        CodecCheck<DXMATERIAL_SPEC2>("Specular2",prefix+"-specular.bin");
        CheckLoaderRejects<DxEffectMultiTex>(prefix+"-invalid.bin");CheckLoaderRejects<DxEffectNeon>(prefix+"-invalid.bin");
        CheckLoaderRejects<DxEffectGlow>(prefix+"-invalid.bin");CheckLoaderRejects<DxEffectSpecReflect>(prefix+"-invalid.bin");CheckLoaderRejects<DxEffectSpecular2>(prefix+"-invalid.bin");
        std::puts("PASS all ten production void load/set paths reject malformed input before GPU use; all five writers propagate native I/O failure.");
        return 0;
    }catch(const std::exception& error){std::fprintf(stderr,"FAIL: %s\n",error.what());return 1;}
}