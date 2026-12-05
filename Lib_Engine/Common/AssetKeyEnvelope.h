#pragma once
#include <cstdio>
#include <cstddef>
#include <cstdint>
#include <vector>

// Versioned outer encryption preserves legacy binary serialization verbatim.
// The authenticated family/key ID prevents choosing keys from an extension.
namespace AssetKeyEnvelope
{
    enum Family { Serial = 1, Xml = 2, RccEntry = 3 };
    enum { HeaderBytes = 128 };
#pragma pack(push, 1)
    struct Header
    {
        unsigned char magic[8];
        uint32_t version;
        uint32_t family;
        uint32_t headerBytes;
        uint32_t flags;
        unsigned char keyId[16];
        unsigned char nonce[16];
        uint64_t payloadBytes;
        unsigned char authentication[32];
        unsigned char reserved[32];
    };
#pragma pack(pop)
    static_assert(sizeof(Header) == HeaderBytes, "Asset key envelope wire header");
    struct Context
    {
        Header header;
        bool active;
        bool writing;
        bool failed;
        Context() : header(), active(false), writing(false), failed(false) {}
        long PrefixBytes() const { return active ? HeaderBytes : 0; }
    };

    bool HasMagic(const void* bytes, size_t size);
    bool OpenRead(FILE* file, Context& context, Family expected);
    bool OpenWrite(FILE* file, Context& context, Family family);
    bool FinishWrite(FILE* file, Context& context);
    size_t Read(FILE* file, Context& context, void* bytes, size_t size);
    size_t Write(FILE* file, Context& context, const void* bytes, size_t size);
    bool Encode(const unsigned char* bytes, size_t size, Family family, std::vector<unsigned char>& output);
    bool Decode(const unsigned char* bytes, size_t size, Family family, std::vector<unsigned char>& output);
    bool WrapFile(const wchar_t* input, const wchar_t* output, Family family);
    bool UnwrapFile(const wchar_t* input, const wchar_t* output, Family family);
}
