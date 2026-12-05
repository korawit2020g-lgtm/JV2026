#define NOMINMAX
#include <windows.h>
#include <cstdio>
#include <cstring>
#include <vector>
#include <string>
#include "../Lib_Engine/Common/AssetKeyEnvelope.h"
static int Fail(const char* message) { std::printf("FAIL: %s\n", message); return 1; }
int wmain(int argc,wchar_t** argv)
{
    if(argc != 2) return 2;
    std::vector<unsigned char> plain(131199);
    for(size_t i=0;i<plain.size();++i) plain[i]=static_cast<unsigned char>((i*127+i/37)&255);
    std::vector<unsigned char> first,second,decoded;
    if(!AssetKeyEnvelope::Encode(plain.data(),plain.size(),AssetKeyEnvelope::Serial,first) ||
       !AssetKeyEnvelope::Encode(plain.data(),plain.size(),AssetKeyEnvelope::Serial,second)) return Fail("encode");
    if(first==second || !AssetKeyEnvelope::Decode(first.data(),first.size(),AssetKeyEnvelope::Serial,decoded) || decoded!=plain) return Fail("random nonce/round trip");
    if(AssetKeyEnvelope::Decode(first.data(),first.size(),AssetKeyEnvelope::Xml,decoded)) return Fail("cross-family accepted");
    const size_t positions[]={8,12,16,20,24,40,56,64,96,128,first.size()-1};
    for(size_t i=0;i<sizeof(positions)/sizeof(positions[0]);++i){std::vector<unsigned char> bad(first);bad[positions[i]]^=1;if(AssetKeyEnvelope::Decode(bad.data(),bad.size(),AssetKeyEnvelope::Serial,decoded))return Fail("tampered file accepted");}
    if(AssetKeyEnvelope::Decode(first.data(),first.size()-1,AssetKeyEnvelope::Serial,decoded)) return Fail("truncated file accepted");
    std::wstring path=std::wstring(argv[1])+L"\\random-access.fixture";
    FILE* output=_wfopen(path.c_str(),L"w+b");
    if(!output) return Fail("fixture create");
    AssetKeyEnvelope::Context writing;
    if(!AssetKeyEnvelope::OpenWrite(output,writing,AssetKeyEnvelope::Serial)) return Fail("stream begin");
    size_t offset=0;
    while(offset<plain.size()){size_t count=(offset%1021)+1;if(count>plain.size()-offset)count=plain.size()-offset;if(AssetKeyEnvelope::Write(output,writing,plain.data()+offset,count)!=1)return Fail("chunk write");offset+=count;}
    const unsigned char patch[]={7,0,9,11,13,17,19};
    if(_fseeki64(output,AssetKeyEnvelope::HeaderBytes+133,SEEK_SET) || AssetKeyEnvelope::Write(output,writing,patch,sizeof(patch))!=1) return Fail("random patch");
    std::memcpy(plain.data()+133,patch,sizeof(patch));
    const size_t tail=plain.size()+37;
    if(_fseeki64(output,AssetKeyEnvelope::HeaderBytes+tail,SEEK_SET) || AssetKeyEnvelope::Write(output,writing,patch,sizeof(patch))!=1) return Fail("sparse forward write");
    plain.resize(tail+sizeof(patch),0);std::memcpy(plain.data()+tail,patch,sizeof(patch));
    if(!AssetKeyEnvelope::FinishWrite(output,writing) || fclose(output)) return Fail("stream commit");
    FILE* input=_wfopen(path.c_str(),L"rb");
    AssetKeyEnvelope::Context reading;
    if(!input || !AssetKeyEnvelope::OpenRead(input,reading,AssetKeyEnvelope::Serial)) return Fail("stream authenticate");
    std::vector<unsigned char> actual(plain.size());offset=0;
    while(offset<plain.size()){size_t count=(offset%701)+1;if(count>plain.size()-offset)count=plain.size()-offset;if(AssetKeyEnvelope::Read(input,reading,actual.data()+offset,count)!=1)return Fail("chunk read");offset+=count;}
    if(actual!=plain) return Fail("stream bytes");
    unsigned char region[37];
    if(_fseeki64(input,AssetKeyEnvelope::HeaderBytes+121,SEEK_SET) || AssetKeyEnvelope::Read(input,reading,region,sizeof(region))!=1 || std::memcmp(region,plain.data()+121,sizeof(region))) return Fail("random seek read");
    fclose(input);
    const std::wstring alias=std::wstring(argv[1])+L"\\.\\random-access.fixture";
    if(AssetKeyEnvelope::WrapFile(path.c_str(),alias.c_str(),AssetKeyEnvelope::Serial))return Fail("same canonical input/output accepted");
    const std::wstring hardlink=std::wstring(argv[1])+L"\\hardlink.fixture";
    if(CreateHardLinkW(hardlink.c_str(),path.c_str(),NULL) && AssetKeyEnvelope::WrapFile(path.c_str(),hardlink.c_str(),AssetKeyEnvelope::Serial))return Fail("hardlinked input/output accepted");
    std::puts("PASS: new-key authenticated envelopes, independent nonces, arbitrary chunk boundaries/random patches, wrong key ID/family/header/tag/body and truncation rejection. No game/server/GPU used.");
    return 0;
}
