#include <windows.h>
#include <cstdio>
#include <cstring>
#include <vector>
#include <zlib.h>
#include <lzo/lzo1x.h>
#include <libcpuid.h>
#include <ft2build.h>
#include FT_FREETYPE_H
#include <LuaPlus.h>
#include <boost/filesystem.hpp>
#include <boost/chrono.hpp>
#define CRYPTOPP_ENABLE_NAMESPACE_WEAK 1
#include <md5.h>
#include "../_Include/ggsrv.h"
#include <d3dx9.h>
#include "../../RanSDK/DirectX/Include/dxerr.h"
#include "../Lib_Engine/Meshs/D3DXFileRead.h"
#include <rmxftmpl.h>

static int fail(const char* detail) { std::fprintf(stderr, "FAIL: %s\n", detail); return 1; }
template<class T> struct ComObject {
    T* p;
    ComObject() : p(nullptr) {}
    ~ComObject() { if(p) p->Release(); }
    T* operator->() const { return p; }
    T** Address() { return &p; }
};

static bool testXFile(const char* path) {
    ComObject<ID3DXFile> file;
    if(FAILED(D3DXFileCreate(file.Address())) || FAILED(file->RegisterTemplates(D3DRM_XTEMPLATES,D3DRM_XTEMPLATE_BYTES))) return false;
    ComObject<ID3DXFileEnumObject> objects;
    if(FAILED(file->CreateEnumObject(path,D3DXF_FILELOAD_FROMFILE,objects.Address()))) return false;
    SIZE_T count = 0;
    if(FAILED(objects->GetChildren(&count)) || count != 2) return false;
    ComObject<ID3DXFileData> bone, transform, animationSet, animation, reference, key;
    if(FAILED(objects->GetChild(0,bone.Address())) || FAILED(bone->GetChild(0,transform.Address()))) return false;
    char name[64] = {}; SIZE_T nameSize = sizeof(name);
    if(FAILED(bone->GetName(name,&nameSize)) || std::strcmp(name,"Bone")) return false;
    {
        D3DXFileDataLock data(transform.p);
        if(FAILED(data.Result()) || data.Size() != sizeof(D3DXMATRIX)) return false;
        const D3DXMATRIX* matrix = static_cast<const D3DXMATRIX*>(data.Bytes());
        if(matrix->_11 != 1.0f || matrix->_44 != 1.0f) return false;
    }
    if(FAILED(objects->GetChild(1,animationSet.Address())) || FAILED(animationSet->GetChild(0,animation.Address())) ||
       FAILED(animation->GetChild(0,reference.Address())) || FAILED(animation->GetChild(1,key.Address()))) return false;
    if(!reference->IsReference()) return false;
    ComObject<ID3DXFileData> resolvedReference;
    if(FAILED(reference->QueryInterface(IID_ID3DXFileData,reinterpret_cast<void**>(resolvedReference.Address())))) return false;
    nameSize = sizeof(name);
    if(FAILED(resolvedReference->GetName(name,&nameSize)) || std::strcmp(name,"Bone")) return false;
    {
        D3DXFileDataLock data(key.p);
        if(FAILED(data.Result()) || data.Size() != 12 * sizeof(DWORD)) return false;
        const DWORD* values = static_cast<const DWORD*>(data.Bytes());
        const float* finalPosition = reinterpret_cast<const float*>(values + 9);
        if(values[0] != 2 || values[1] != 2 || values[7] != 10 || finalPosition[0] != 1.0f || finalPosition[2] != 3.0f) return false;
    }
    FILE* input = nullptr;
    if(fopen_s(&input,path,"rb") || !input) return false;
    std::fseek(input,0,SEEK_END); const long size = std::ftell(input); std::rewind(input);
    if(size <= 0) { std::fclose(input); return false; }
    std::vector<char> bytes(static_cast<size_t>(size));
    const size_t read = std::fread(bytes.data(),1,bytes.size(),input); std::fclose(input);
    if(read != bytes.size()) return false;
    D3DXF_FILELOADMEMORY memory = {bytes.data(),bytes.size()};
    ComObject<ID3DXFileEnumObject> memoryObjects;
    return SUCCEEDED(file->CreateEnumObject(&memory,D3DXF_FILELOAD_FROMMEMORY,memoryObjects.Address())) &&
           SUCCEEDED(memoryObjects->GetChildren(&count)) && count == 2;
}

int main(int argc, char** argv) {
    static_assert(sizeof(void*) == 8, "This test must run as x64.");
    const char input[] = "RanOnline x64 compression and scripting dependency verification";
    unsigned char compressed[512] = {}, restored[512] = {};
    uLongf compressedSize = sizeof(compressed), restoredSize = sizeof(restored);
    if(compress(compressed, &compressedSize, reinterpret_cast<const Bytef*>(input), sizeof(input)) != Z_OK ||
       uncompress(restored, &restoredSize, compressed, compressedSize) != Z_OK ||
       restoredSize != sizeof(input) || std::memcmp(input, restored, sizeof(input))) return fail("zlib round trip");
    std::puts("PASS: zlib round trip");
    if(lzo_init() != LZO_E_OK) return fail("LZO initialization");
    std::vector<unsigned char> work(LZO1X_1_MEM_COMPRESS);
    lzo_uint lzoCompressed = sizeof(compressed), lzoRestored = sizeof(restored);
    if(lzo1x_1_compress(reinterpret_cast<const unsigned char*>(input), sizeof(input), compressed, &lzoCompressed, work.data()) != LZO_E_OK ||
       lzo1x_decompress_safe(compressed, lzoCompressed, restored, &lzoRestored, nullptr) != LZO_E_OK ||
       lzoRestored != sizeof(input) || std::memcmp(input, restored, sizeof(input))) return fail("LZO round trip");
    std::puts("PASS: LZO round trip");
    cpu_raw_data_t raw = {}; cpu_id_t cpu = {};
    if(cpuid_get_raw_data(&raw) != 0 || cpu_identify(&raw, &cpu) != 0) return fail("libcpuid identification");
    std::printf("PASS: libcpuid (%s)\n", cpu.brand_str);
    FT_Library fontLibrary = nullptr;
    if(FT_Init_FreeType(&fontLibrary)) return fail("FreeType initialization");
    FT_Done_FreeType(fontLibrary);
    std::puts("PASS: FreeType initialization");
    LuaPlus::LuaState* lua = LuaPlus::LuaState::Create(true);
    if(!lua || lua->DoString("answer = 6 * 7")) return fail("LuaPlus evaluation");
    {
        LuaPlus::LuaObject value = lua->GetGlobals().GetByName("answer");
        if(value.GetInteger() != 42) return fail("LuaPlus result");
    }
    LuaPlus::LuaState::Destroy(lua);
    std::puts("PASS: LuaPlus evaluation");
    if(boost::filesystem::current_path().empty() || boost::chrono::steady_clock::now().time_since_epoch().count() <= 0) return fail("Boost filesystem/chrono");
    std::puts("PASS: Boost filesystem and chrono");
    CryptoPP::Weak::MD5 md5;
    unsigned char digest[16]; md5.CalculateDigest(digest, reinterpret_cast<const unsigned char*>("abc"), 3);
    const unsigned char expected[] = {0x90,0x01,0x50,0x98,0x3c,0xd2,0x4f,0xb0,0xd6,0x96,0x3f,0x7d,0x28,0xe1,0x7f,0x72};
    if(std::memcmp(digest, expected, sizeof(expected))) return fail("CryptoPP MD5 known vector");
    std::puts("PASS: CryptoPP MD5 known vector");
    HMODULE bugTrap = LoadLibraryA("BugTrap.dll");
    if(!bugTrap || !GetProcAddress(bugTrap, "BT_SetAppName")) return fail("BugTrap x64 DLL load/export");
    FreeLibrary(bugTrap);
    std::puts("PASS: BugTrap x64 DLL loading");
    char protocolDirectory[] = "";
    const unsigned long guardStatus = InitGameguardAuth(protocolDirectory, 1000, FALSE, 0x03);
    if(guardStatus == ERROR_SUCCESS) return fail("GameGuard smoke folder must have no vendor backend");
    CCSAuth2 guard;
    if(guard.GetAuthQuery() == ERROR_SUCCESS || guard.CheckAuthAnswer() == ERROR_SUCCESS)
        return fail("GameGuard unavailable backend must reject authentication");
    CleanupGameguardAuth();
    std::puts("PASS: GameGuard missing backend rejects initialization and authentication");
    ID3DXBuffer* buffer = nullptr;
    if(FAILED(D3DXCreateBuffer(16, &buffer)) || !buffer || buffer->GetBufferSize() != 16)
        return fail("DirectX D3DX9 x64 buffer allocation");
    buffer->Release();
    if(argc != 2 || !testXFile(argv[1])) return fail("D3DX X-File skeleton, animation keys, references, and memory loading");
    if(!DXGetErrorStringA(E_FAIL)) return fail("DirectX DxErr x64 lookup");
    std::puts("PASS: DirectX D3DX9, X-File, and DxErr x64");
    return 0;
}
