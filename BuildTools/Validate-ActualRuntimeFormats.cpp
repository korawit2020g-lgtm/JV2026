#include <afxwin.h>
#include <strsafe.h>
#include <initguid.h>
#include <d3dx9.h>
#include <rmxftmpl.h>
#include <stdio.h>
#include <vector>
#include "D:/Juver2010/Source/Lib_Engine/DxCommon/MemoryXFile.h"
#include "D:/Juver2010/Source/Lib_Engine/Common/StringFile.h"
#include "D:/Juver2010/Source/Lib_Engine/Common/SerialFile.h"

static bool ParseX(const void *bytes, SIZE_T length)
{
    ID3DXFile *file = NULL;
    if (FAILED(D3DXFileCreate(&file))) return false;
    HRESULT hr = file->RegisterTemplates(D3DRM_XTEMPLATES,D3DRM_XTEMPLATE_BYTES);
    D3DXF_FILELOADMEMORY memory = { bytes,length };
    ID3DXFileEnumObject *enumeration = NULL;
    if (SUCCEEDED(hr)) hr = file->CreateEnumObject(&memory,D3DXF_FILELOAD_FROMMEMORY,&enumeration);
    SIZE_T children = 0;
    if (SUCCEEDED(hr)) hr = enumeration->GetChildren(&children);
    if (enumeration) enumeration->Release();
    file->Release();
    if (FAILED(hr) || !children) printf("X parse failure: hr=%08lx children=%Iu\n",hr,children);
    return SUCCEEDED(hr) && children > 0;
}

int main()
{
    const char root[] = "D:\\Juver2010\\jv2026\\";
    CStringFile parameter;
    const BOOL parameterSupported = parameter.Open("D:\\Juver2010\\jv2026\\param.ini",TRUE);
    parameter.Close();
    printf("native param.ini decoder: %s (file version 10, source max version %d)\n",
        parameterSupported ? "SUPPORTED" : "REJECTED", CRijndael::MAX_READ_VERSION);

    WIN32_FIND_DATAA found = {0};
    HANDLE search = FindFirstFileA("D:\\Juver2010\\jv2026\\data\\skeleton\\*.mxf",&found);
    if (search == INVALID_HANDLE_VALUE) return 1;
    int skeletons = 0, comparisons = 0, parseFailures = 0, version202 = 0, version202ParseFailures = 0;
    do {
        if (found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        char path[MAX_PATH] = {0};
        StringCchPrintfA(path,MAX_PATH,"%sdata\\skeleton\\%s",root,found.cFileName);
        int fileVersion = 0; FILE* encoded = fopen(path,"rb"); if(!encoded) return 9; fread(&fileVersion,sizeof(fileVersion),1,encoded); fclose(encoded);
        if(fileVersion == 0x202) ++version202;
        CMemoryXFile decoded;
        if (!decoded.LoadFileDec(path)) { printf("MXF decryption rejected after %d valid files: %s\n",skeletons,found.cFileName); return 2; }
        char plain[MAX_PATH] = {0};
        StringCchCopyA(plain,MAX_PATH,path);
        strcpy(strrchr(plain,'.'),".x");
        FILE *source = fopen(plain,"rb");
        if (source) {
            std::vector<BYTE> expected(decoded.GetSize()+1);
            const size_t read = fread(expected.data(),1,expected.size(),source);
            fclose(source);
            if (read != static_cast<size_t>(decoded.GetSize()) ||
                memcmp(expected.data(),decoded.GetData(),read)) { printf("MXF/plaintext mismatch: %s\n",found.cFileName); return 3; }
            ++comparisons;
        }
        if (!ParseX(decoded.GetData(),decoded.GetSize())) { if(parseFailures < 10) printf("MXF X parse rejected: %s\n",found.cFileName); ++parseFailures; if(fileVersion == 0x202) ++version202ParseFailures; }
        ++skeletons;
    } while (FindNextFileA(search,&found));
    FindClose(search);

    printf("Decoded %d MXF; compared %d plaintext counterparts; %d format202; %d format202 parse failures; %d total parse failures.\n",skeletons,comparisons,version202,version202ParseFailures,parseFailures);
    int configs = 0, missingSkeletons = 0;
    search = FindFirstFileA("D:\\Juver2010\\jv2026\\data\\animation\\*.cfg",&found);
    if (search == INVALID_HANDLE_VALUE) return 4;
    do {
        char path[MAX_PATH] = {0};
        StringCchPrintfA(path,MAX_PATH,"%sdata\\animation\\%s",root,found.cFileName);
        CSerialFile file;
        if (!file.OpenFile(FOT_READ,path)) return 5;
        char type[FILETYPESIZE] = {0};
        DWORD version = 0;
        file.GetFileType(type,FILETYPESIZE,version);
        if (version >= 0x200) file.SetEncodeType(EMRCRYPT_BYTE_TYPE_ANI_CFG_VER_1);
        if (version >= 0x201) file.SetEncodeType(EMRCRYPT_BYTE_TYPE_2021_ANI_CFG_V1);
        char name[128] = {0}, skeleton[128] = {0};
        if (!file.ReadBuffer(name,sizeof(name)) || !file.ReadBuffer(skeleton,sizeof(skeleton)) ||
            !memchr(name,0,sizeof(name)) || !memchr(skeleton,0,sizeof(skeleton)) || !skeleton[0]) { printf("Animation config decode failed: %s version=%lx after=%d\n",found.cFileName,version,configs); return 6; }
        StringCchPrintfA(path,MAX_PATH,"%sdata\\skeleton\\%s",root,skeleton);
        if (GetFileAttributesA(path) == INVALID_FILE_ATTRIBUTES) ++missingSkeletons;
        ++configs;
    } while (configs < 100 && FindNextFileA(search,&found));
    FindClose(search);
    printf("CHECK: %d genuine engine MXF decryptions; %d match original plaintext byte-for-byte; %d sampled animation configs decode to existing skeletons.\n",
        skeletons,comparisons,configs);
    printf("X parse failures: %d; missing referenced skeletons in sampled configs: %d\n",parseFailures,missingSkeletons);
    return 0;
}
