#include <windows.h>
#include "../Lib_Network/DaumGameCrypt.h"
#include "../Lib_Network/DaumGameAuth.h"
#include <cstdio>

int main()
{
    static_assert(sizeof(void*) == 8, "x64 test required");
    CDaumGameCrypt crypt;
    // This workstation has only the legacy 32-bit in-process COM server.
    // Absence of a native vendor server must be an explicit failure.
    if(crypt.Init()) { std::puts("Unexpected native COM backend: run the vendor integration tests instead."); return 2; }
    if(crypt.SetKey("missing-backend-test")) return 1;
    char encrypted[32] = "must be cleared";
    char decrypted[32] = "must be cleared";
    if(crypt.Encrypt("example",encrypted,sizeof(encrypted)) || encrypted[0]) return 1;
    if(crypt.Decrypt("example",decrypted,sizeof(decrypted)) || decrypted[0]) return 1;
    if(crypt.Encrypt(NULL,encrypted,sizeof(encrypted)) || crypt.Decrypt(NULL,decrypted,sizeof(decrypted))) return 1;
    crypt.Destroy();
    CDaumGameAuth authentication;
    char field[32] = "must be cleared";
    if(authentication.SetSource("uninitialized") || authentication.Init("missing-backend-test") ||
       authentication.SetSource("unavailable") || authentication.GetData("UID",field,sizeof(field)) || field[0]) return 1;
    std::puts("PASS: DaumCrypt missing x64 COM backend fails without dereferencing null or returning plaintext");
    return 0;
}
