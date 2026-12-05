#define NOMINMAX
#include <afxwin.h>
#include <strsafe.h>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <string>
#include <vector>
#include "../Lib_Engine/Common/gassert.h"
#include "../Lib_Engine/Common/IniLoader.h"
#include "../Lib_Engine/Common/StringFile.h"
#include "../Launcher/RLauncher.h"

namespace
{
    std::wstring Directory(const wchar_t*path)
    {
        HANDLE handle=CreateFileW(path,FILE_READ_ATTRIBUTES,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,FILE_FLAG_BACKUP_SEMANTICS,NULL);
        if(handle==INVALID_HANDLE_VALUE) throw std::runtime_error("Directory is not accessible");
        std::vector<wchar_t> buffer(32768,0);
        DWORD n=GetFinalPathNameByHandleW(handle,buffer.data(),(DWORD)buffer.size(),FILE_NAME_NORMALIZED);
        CloseHandle(handle);
        if(!n || n>=buffer.size()) throw std::runtime_error("Directory canonicalization failed");
        std::wstring result(buffer.data(),n);
        if(result.compare(0,8,L"\\\\?\\UNC\\")==0) result=L"\\\\"+result.substr(8);
        else if(result.compare(0,4,L"\\\\?\\")==0) result.erase(0,4);
        while(result.size()>3 && result.back()==L'\\') result.pop_back();
        return result;
    }
    bool Within(const std::wstring&child,const std::wstring&parent)
    {
        if(child.size()<parent.size()) return false;
        if(CompareStringOrdinal(child.data(),(int)parent.size(),parent.data(),(int)parent.size(),TRUE)!=CSTR_EQUAL) return false;
        return child.size()==parent.size() || child[parent.size()]==L'\\';
    }
    bool OwnedClientStage(const std::wstring&output,const std::wstring&source)
    {
        const std::wstring prefix=source+L"\\client._stage-";
        if(output.size()!=prefix.size()+36 || CompareStringOrdinal(output.data(),(int)prefix.size(),prefix.data(),(int)prefix.size(),TRUE)!=CSTR_EQUAL) return false;
        const std::wstring id=output.substr(prefix.size());
        for(size_t i=0;i<id.size();++i)
            if(i==8||i==13||i==18||i==23) { if(id[i]!=L'-') return false; }
            else if(!((id[i]>=L'0'&&id[i]<=L'9')||(id[i]>=L'a'&&id[i]<=L'f')||(id[i]>=L'A'&&id[i]<=L'F'))) return false;
        return true;
    }
    std::string Native(const std::wstring&path)
    {
        BOOL replaced=FALSE;
        int n=WideCharToMultiByte(CP_ACP,WC_NO_BEST_FIT_CHARS,path.data(),(int)path.size(),NULL,0,NULL,&replaced);
        if(!n||replaced) throw std::runtime_error("Path cannot be represented by the native launcher");
        std::string out(n,'\0'); replaced=FALSE;
        if(!WideCharToMultiByte(CP_ACP,WC_NO_BEST_FIT_CHARS,path.data(),(int)path.size(),&out[0],n,NULL,&replaced)||replaced) throw std::runtime_error("Native path conversion failed");
        return out;
    }
    bool Regular(const std::wstring&path)
    { DWORD flags=GetFileAttributesW(path.c_str()); return flags!=INVALID_FILE_ATTRIBUTES && !(flags&FILE_ATTRIBUTE_DIRECTORY); }
    void Encrypt(const std::wstring&path,const std::string&text)
    {
        const int version=CRijndael::VERSION;
        CRijndael cipher;
        cipher.Initialize(version,CRijndael::sm_Version[version-1].c_str(),CRijndael::sm_KeyLength[version-1]);
        int size=cipher.GetEncryptStringLength(text.c_str());
        if(size<=0 || size>65536) throw std::runtime_error("Launcher configuration size invalid");
        std::vector<char> encrypted(size);
        cipher.EncryptEx(text.data(),encrypted.data(),(int)text.size());
        HANDLE reserve=CreateFileW(path.c_str(),GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
        if(reserve==INVALID_HANDLE_VALUE) throw std::runtime_error("Output configuration exists or cannot be created");
        CloseHandle(reserve);
        FILE*file=_wfopen(path.c_str(),L"wb"); if(!file) throw std::runtime_error("Output configuration open failed");
        bool ok=fwrite(&version,sizeof(version),1,file)==1 && fwrite(encrypted.data(),1,encrypted.size(),file)==encrypted.size();
        if(fclose(file)) ok=false;
        if(!ok) throw std::runtime_error("Output configuration write failed");
    }
}
int wmain(int argc,wchar_t**argv)
{
    if(argc!=5 || wcscmp(argv[1],L"--source-root") || wcscmp(argv[3],L"--output-root"))
    {
        std::puts("LauncherConfigTool --source-root existing-runtime --output-root separate-staged-client");
        std::puts("Reads encrypted param.ini in memory and writes NEW encrypted rlauncher.ini; no game/network started.");
        return 2;
    }
    try
    {
        const std::wstring source=Directory(argv[2]),output=Directory(argv[4]);
        if(Within(output,source) && !OwnedClientStage(output,source)) throw std::runtime_error("Output must be separate from the source runtime or its explicitly named client._stage-GUID child");
        if(!Regular(source+L"\\data\\gui\\launcher.xml")) throw std::runtime_error("Source Data/GUI/launcher.xml is missing");
        CIniLoader parameter; parameter.SetUseErrorMsgBox(FALSE);
        if(!parameter.open(Native(source+L"\\param.ini"),true)) throw std::runtime_error("Native encrypted parameter read failed");
        std::string token;
        if(!parameter.getflag("GAME_FEATURE","game_launch_param",0,1,token) || token.empty() || token.size()>512 || token.find_first_of("/\\ \t\r\n,\"")!=std::string::npos)
            throw std::runtime_error("Native parameter launch token is missing or contains unsupported separators");
        const std::string launch=token+" /use_rcc";
        std::string text="[SETTING]\r\nurl_news=about:blank\r\nlauncher_text_file=launcher.xml\r\ngame_filename=GameClient.exe\r\ngame_parameter="+launch+"\r\ngame_minimize_other=0\r\npatch_function=0\r\n";
        for(int i=0;i<LAUNCHER_TOTAL_SERVER;++i) { char key[64]; sprintf_s(key,"patch_server_url_%d=about:blank\r\n",i); text+=key; }
        text+="patch_temp_folder=\\$temp$\\\r\npatch_file_list=file_list_client.bin\r\n";
        Encrypt(output+L"\\rlauncher.ini",text);
        // This is the genuine launcher's loader, linked from its source files.
        // It parses configuration only; no Launcher dialog/ShellExecute is used.
        rlauncher_setting::load_file(Native(output).c_str());
        if(rlauncher_setting::game_filename!="GameClient.exe" || rlauncher_setting::game_parameter!=launch ||
            rlauncher_setting::patch_function || rlauncher_setting::game_minimize_other ||
            rlauncher_setting::url_news!="about:blank" || rlauncher_setting::launcher_text_file!="launcher.xml")
            throw std::runtime_error("Genuine native launcher configuration round trip failed");
        SecureZeroMemory(&token[0],token.size());
        SecureZeroMemory(&text[0],text.size());
        SecureZeroMemory(&rlauncher_setting::game_parameter[0],rlauncher_setting::game_parameter.size());
        std::printf("PASS: encrypted native launcher configuration version %d; RCC enabled; patch/news disabled; no token displayed; no game launched.\n",CRijndael::VERSION);
        return 0;
    }
    catch(const std::exception&e) { std::fprintf(stderr,"Launcher configuration FAILED: %s\n",e.what()); return 1; }
    catch(...) { std::fputs("Launcher configuration FAILED (native failure).\n",stderr); return 1; }
}
