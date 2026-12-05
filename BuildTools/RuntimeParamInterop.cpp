#include <afxwin.h>
#include <cstdio>
#include <vector>
#include "../Lib_Engine/Common/StringFile.h"

static bool ReadLines(const char* path, bool encrypted, CString& text)
{
    CStringFile input;
    if(!input.Open(path,encrypted)) return false;
    CString line;
    while(input.GetNextLine(line)) { text += line; text += "\r\n"; }
    input.Close();
    return !text.IsEmpty() && (text.Find("[") >= 0 || text.Find("<?xml") >= 0);
}

int main(int argc,char** argv)
{
    if(argc != 4) return 2;
    CString text;
    if(!ReadLines(argv[2],strcmp(argv[1],"decode")==0,text)) { std::puts("Input does not decode as a matching parameter document."); return 3; }
    if(strcmp(argv[1],"decode")==0)
    {
        FILE* file = NULL;
        if(fopen_s(&file,argv[3],"wb") || !file) return 4;
        const bool written = fwrite(text.GetString(),1,text.GetLength(),file) == static_cast<size_t>(text.GetLength());
        fclose(file);
        if(!written) return 5;
        std::puts("Decoded parameter document saved privately; no values displayed.");
        return 0;
    }
    if(strcmp(argv[1],"encode") != 0) return 2;
    // Use the exact native FileCrypt::TextEncrypt algorithm and established
    // current rotated writer. Legacy versions remain readable.
    const int version = CRijndael::VERSION;
    CRijndael cipher;
    cipher.Initialize(version,CRijndael::sm_Version[version-1].c_str(),CRijndael::sm_KeyLength[version-1]);
    const int size = cipher.GetEncryptStringLength(text);
    std::vector<char> encrypted(size);
    cipher.EncryptEx(text.GetString(),encrypted.data(),text.GetLength());
    FILE* file = NULL;
    if(fopen_s(&file,argv[3],"wb") || !file) return 4;
    const bool written = fwrite(&version,sizeof(version),1,file)==1 && fwrite(encrypted.data(),1,encrypted.size(),file)==encrypted.size();
    fclose(file);
    if(!written) return 5;
    CString actual;
    if(!ReadLines(argv[3],true,actual)) { std::puts("Native parameter round trip failed."); return 6; }
    // CStringFile reports a final empty line for the cipher's zero padding.
    // Compare every document byte while allowing that trailing line padding.
    CString expected(text);
    expected.TrimRight("\r\n"); actual.TrimRight("\r\n");
    if(actual != expected) { std::puts("Native parameter round trip failed."); return 6; }
    std::puts("PASS: current parameter ciphertext round-trips through the real engine loader.");
    return 0;
}
