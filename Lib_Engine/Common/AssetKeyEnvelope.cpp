#define NOMINMAX
#include <windows.h>
#include "AssetKeyEnvelope.h"
#include "../../_Private/KeyRotation20261101/KeysetIdentity.generated.h"
#include "../../_Private/KeyRotation20261101/EnvelopeKeys.generated.h"
#include <bcrypt.h>
#include <algorithm>
#include <cstring>
#include <climits>
#include <stdexcept>
#include <io.h>
#pragma comment(lib, "bcrypt.lib")

namespace AssetKeyEnvelope
{
    static const unsigned char Magic[8] = {'R','A','N','K','E','Y','2','6'};
    struct Algorithm
    {
        BCRYPT_ALG_HANDLE handle;
        Algorithm() : handle(NULL) {}
        ~Algorithm() { if (handle) BCryptCloseAlgorithmProvider(handle, 0); }
    };
    class Mac
    {
        Algorithm algorithm;
        BCRYPT_HASH_HANDLE hash;
        std::vector<unsigned char> object;
    public:
        Mac(const unsigned char* key, size_t size) : hash(NULL)
        {
            DWORD bytes = 0, result = 0;
            if (size > ULONG_MAX || BCryptOpenAlgorithmProvider(&algorithm.handle, BCRYPT_SHA256_ALGORITHM, NULL, BCRYPT_ALG_HANDLE_HMAC_FLAG) < 0 ||
                BCryptGetProperty(algorithm.handle, BCRYPT_OBJECT_LENGTH, reinterpret_cast<PUCHAR>(&bytes), sizeof(bytes), &result, 0) < 0)
                throw std::runtime_error("HMAC provider initialization failed");
            object.resize(bytes);
            if (BCryptCreateHash(algorithm.handle, &hash, object.data(), bytes, const_cast<PUCHAR>(key), static_cast<ULONG>(size), 0) < 0)
                throw std::runtime_error("HMAC initialization failed");
        }
        ~Mac() { if (hash) BCryptDestroyHash(hash); }
        void Update(const unsigned char* bytes, size_t size)
        {
            while (size)
            {
                const ULONG chunk = static_cast<ULONG>((std::min)(size, static_cast<size_t>(ULONG_MAX)));
                if (BCryptHashData(hash, const_cast<PUCHAR>(bytes), chunk, 0) < 0) throw std::runtime_error("HMAC update failed");
                bytes += chunk; size -= chunk;
            }
        }
        void Final(unsigned char* tag)
        {
            if (BCryptFinishHash(hash, tag, 32, 0) < 0) throw std::runtime_error("HMAC finalization failed");
        }
    };

    struct AesCache
    {
        Algorithm algorithm;
        BCRYPT_KEY_HANDLE key;
        std::vector<unsigned char> object;
        std::vector<unsigned char> counters;
        std::vector<unsigned char> stream;
        AesCache() : key(NULL) {}
        ~AesCache() { if (key) BCryptDestroyKey(key); }
        bool Initialize()
        {
            if (key) return true;
            DWORD bytes = 0, result = 0;
            if (!algorithm.handle && BCryptOpenAlgorithmProvider(&algorithm.handle, BCRYPT_AES_ALGORITHM, NULL, 0) < 0) return false;
            if (BCryptSetProperty(algorithm.handle, BCRYPT_CHAINING_MODE, reinterpret_cast<PUCHAR>(const_cast<wchar_t*>(BCRYPT_CHAIN_MODE_ECB)), sizeof(BCRYPT_CHAIN_MODE_ECB), 0) < 0 ||
                BCryptGetProperty(algorithm.handle, BCRYPT_OBJECT_LENGTH, reinterpret_cast<PUCHAR>(&bytes), sizeof(bytes), &result, 0) < 0) return false;
            object.resize(bytes);
            counters.resize(64 * 1024);
            stream.resize(64 * 1024);
            return BCryptGenerateSymmetricKey(algorithm.handle, &key, object.data(), bytes,
                const_cast<PUCHAR>(JuverAssetRotation20261101::EncryptionKey), 32, 0) >= 0;
        }
    };

    bool HasMagic(const void* bytes, size_t size)
    {
        return bytes && size >= sizeof(Magic) && std::memcmp(bytes, Magic, sizeof(Magic)) == 0;
    }

    static bool Equal(const unsigned char* a, const unsigned char* b, size_t size)
    {
        unsigned char difference = 0;
        for (size_t i = 0; i < size; ++i) difference |= a[i] ^ b[i];
        return difference == 0;
    }

    static bool DistinctFiles(const wchar_t* input, const wchar_t* output)
    {
        if (!input || !output) return false;
        const DWORD inputLength = GetFullPathNameW(input, 0, NULL, NULL);
        const DWORD outputLength = GetFullPathNameW(output, 0, NULL, NULL);
        if (!inputLength || !outputLength) return false;
        std::vector<wchar_t> fullInput(inputLength), fullOutput(outputLength);
        if (!GetFullPathNameW(input, inputLength, fullInput.data(), NULL) || !GetFullPathNameW(output, outputLength, fullOutput.data(), NULL) ||
            CompareStringOrdinal(fullInput.data(), -1, fullOutput.data(), -1, TRUE) == CSTR_EQUAL) return false;
        HANDLE source = CreateFileW(input, FILE_READ_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, 0, NULL);
        if (source == INVALID_HANDLE_VALUE) return false;
        BY_HANDLE_FILE_INFORMATION first = {}, second = {};
        const BOOL sourceInfo = GetFileInformationByHandle(source, &first);
        CloseHandle(source);
        if (!sourceInfo) return false;
        HANDLE target = CreateFileW(output, FILE_READ_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, 0, NULL);
        if (target == INVALID_HANDLE_VALUE) { const DWORD error = GetLastError(); return error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND; }
        const BOOL targetInfo = GetFileInformationByHandle(target, &second);
        CloseHandle(target);
        return targetInfo && (first.dwVolumeSerialNumber != second.dwVolumeSerialNumber || first.nFileIndexHigh != second.nFileIndexHigh || first.nFileIndexLow != second.nFileIndexLow);
    }

    static bool ValidHeader(const Header& header, Family family, uint64_t actualPayload)
    {
        static const unsigned char zero[32] = {};
        return HasMagic(header.magic, 8) && header.version == 1 &&
            header.family == static_cast<uint32_t>(family) && header.headerBytes == HeaderBytes &&
            header.flags == 0 && header.payloadBytes == actualPayload &&
            Equal(header.keyId, JuverAssetRotation20261101::KeysetId, 16) &&
            Equal(header.reserved, zero, sizeof(zero));
    }

    static bool NewHeader(Header& header, Family family)
    {
        std::memset(&header, 0, sizeof(header));
        std::memcpy(header.magic, Magic, sizeof(Magic));
        header.version = 1;
        header.family = family;
        header.headerBytes = HeaderBytes;
        std::memcpy(header.keyId, JuverAssetRotation20261101::KeysetId, 16);
        return BCryptGenRandom(NULL, header.nonce, sizeof(header.nonce), BCRYPT_USE_SYSTEM_PREFERRED_RNG) >= 0;
    }

    static void StartMac(Mac& mac, const Header& header)
    {
        Header authenticated = header;
        std::memset(authenticated.authentication, 0, sizeof(authenticated.authentication));
        mac.Update(reinterpret_cast<const unsigned char*>(&authenticated), sizeof(authenticated));
    }

    static bool Transform(const Header& header, uint64_t offset, unsigned char* output, const unsigned char* input, size_t size)
    {
        try
        {
            static thread_local AesCache cache;
            if (!cache.Initialize()) return false;
            while (size)
            {
                const size_t skip = static_cast<size_t>(offset % 16);
                const size_t chunk = (std::min)(size, cache.counters.size() - skip);
                const size_t blocks = (skip + chunk + 15) / 16;
                unsigned char counter[16];
                std::memcpy(counter, header.nonce, sizeof(counter));
                uint64_t carry = offset / 16;
                for (int i = 15; i >= 0; --i) { carry += counter[i]; counter[i] = static_cast<unsigned char>(carry); carry >>= 8; }
                if (carry) return false;
                for (size_t block = 0; block < blocks; ++block)
                {
                    std::memcpy(cache.counters.data() + block * 16, counter, 16);
                    for (int i = 15; i >= 0; --i) { if (++counter[i]) break; }
                }
                ULONG written = 0;
                const ULONG counterBytes = static_cast<ULONG>(blocks * 16);
                if (BCryptEncrypt(cache.key, cache.counters.data(), counterBytes, NULL, NULL, 0,
                    cache.stream.data(), counterBytes, &written, 0) < 0 || written != counterBytes) return false;
                for (size_t i = 0; i < chunk; ++i) output[i] = input[i] ^ cache.stream[skip + i];
                input += chunk; output += chunk; offset += chunk; size -= chunk;
            }
            return true;
        }
        catch (...) { return false; }
    }

    bool OpenRead(FILE* file, Context& context, Family family)
    {
        context = Context();
        if (!file || _fseeki64(file, 0, SEEK_SET)) return false;
        unsigned char prefix[8] = {};
        const size_t prefixRead = fread(prefix, 1, sizeof(prefix), file);
        if (!HasMagic(prefix, prefixRead)) return _fseeki64(file, 0, SEEK_SET) == 0;
        if (_fseeki64(file, 0, SEEK_END)) return false;
        const __int64 fileBytes = _ftelli64(file);
        if (fileBytes < HeaderBytes || _fseeki64(file, 0, SEEK_SET) ||
            fread(&context.header, 1, sizeof(Header), file) != sizeof(Header) ||
            !ValidHeader(context.header, family, static_cast<uint64_t>(fileBytes - HeaderBytes))) return false;
        try
        {
            Mac mac(JuverAssetRotation20261101::AuthenticationKey, 32);
            StartMac(mac, context.header);
            unsigned char buffer[64 * 1024];
            uint64_t remaining = context.header.payloadBytes;
            while (remaining)
            {
                const size_t chunk = static_cast<size_t>((std::min)(remaining, static_cast<uint64_t>(sizeof(buffer))));
                if (fread(buffer, 1, chunk, file) != chunk) return false;
                mac.Update(buffer, chunk);
                remaining -= chunk;
            }
            unsigned char tag[32];
            mac.Final(tag);
            if (!Equal(tag, context.header.authentication, sizeof(tag))) return false;
        }
        catch (...) { return false; }
        context.active = true;
        return _fseeki64(file, HeaderBytes, SEEK_SET) == 0;
    }

    bool OpenWrite(FILE* file, Context& context, Family family)
    {
        context = Context();
        if (!file || !NewHeader(context.header, family) || _fseeki64(file, 0, SEEK_SET) ||
            fwrite(&context.header, 1, sizeof(Header), file) != sizeof(Header)) return false;
        context.active = context.writing = true;
        return true;
    }

    bool FinishWrite(FILE* file, Context& context)
    {
        if (!context.active || !context.writing) return !context.failed;
        if (!file || context.failed || fflush(file) || _fseeki64(file, 0, SEEK_END)) return false;
        const __int64 end = _ftelli64(file);
        if (end < HeaderBytes) return false;
        context.header.payloadBytes = static_cast<uint64_t>(end - HeaderBytes);
        try
        {
            Mac mac(JuverAssetRotation20261101::AuthenticationKey, 32);
            StartMac(mac, context.header);
            if (_fseeki64(file, HeaderBytes, SEEK_SET)) return false;
            unsigned char buffer[64 * 1024];
            uint64_t remaining = context.header.payloadBytes;
            while (remaining)
            {
                const size_t chunk = static_cast<size_t>((std::min)(remaining, static_cast<uint64_t>(sizeof(buffer))));
                if (fread(buffer, 1, chunk, file) != chunk) return false;
                mac.Update(buffer, chunk);
                remaining -= chunk;
            }
            mac.Final(context.header.authentication);
            if (_fseeki64(file, 0, SEEK_SET) || fwrite(&context.header, 1, sizeof(Header), file) != sizeof(Header) || fflush(file)) return false;
            context.writing = false;
            return _fseeki64(file, end, SEEK_SET) == 0;
        }
        catch (...) { return false; }
    }

    size_t Read(FILE* file, Context& context, void* bytes, size_t size)
    {
        if (!size) return 1;
        if (!file || !bytes || context.failed) return 0;
        const __int64 position = _ftelli64(file);
        if (position < 0 || (context.active && (position < HeaderBytes ||
            (!context.writing && (static_cast<uint64_t>(position - HeaderBytes) > context.header.payloadBytes ||
            size > context.header.payloadBytes - static_cast<uint64_t>(position - HeaderBytes)))))) return 0;
        if (fread(bytes, size, 1, file) != 1) return 0;
        if (context.active && !Transform(context.header, position - HeaderBytes,
            static_cast<unsigned char*>(bytes), static_cast<const unsigned char*>(bytes), size)) return 0;
        return 1;
    }

    size_t Write(FILE* file, Context& context, const void* bytes, size_t size)
    {
        if (!size) return 1;
        if (!file || !bytes || context.failed) return 0;
        if (!context.active) return fwrite(bytes, size, 1, file);
        const __int64 position = _ftelli64(file);
        if (!context.writing || position < HeaderBytes || size > static_cast<uint64_t>(LLONG_MAX - position)) { context.failed = true; return 0; }
        try
        {
            // fseek beyond EOF means zero-filled logical bytes in a legacy
            // stream. Store encrypted zeros instead of raw ciphertext holes.
            const uint64_t offset = static_cast<uint64_t>(position - HeaderBytes);
            if (offset > context.header.payloadBytes)
            {
                if (_fseeki64(file, HeaderBytes + context.header.payloadBytes, SEEK_SET)) { context.failed = true; return 0; }
                unsigned char zeros[64 * 1024] = {}, fill[64 * 1024];
                while (context.header.payloadBytes < offset)
                {
                    const size_t count = static_cast<size_t>((std::min)(offset - context.header.payloadBytes, static_cast<uint64_t>(sizeof(zeros))));
                    if (!Transform(context.header, context.header.payloadBytes, fill, zeros, count) || fwrite(fill, 1, count, file) != count) { context.failed = true; return 0; }
                    context.header.payloadBytes += count;
                }
            }
            std::vector<unsigned char> encrypted(size);
            if (!Transform(context.header, position - HeaderBytes, encrypted.data(),
                static_cast<const unsigned char*>(bytes), size) || fwrite(encrypted.data(), size, 1, file) != 1)
            { context.failed = true; return 0; }
            context.header.payloadBytes = (std::max)(context.header.payloadBytes, offset + size);
        }
        catch (...) { context.failed = true; return 0; }
        return 1;
    }

    bool Encode(const unsigned char* bytes, size_t size, Family family, std::vector<unsigned char>& output)
    {
        output.clear();
        if ((!bytes && size) || size > SIZE_MAX - HeaderBytes) return false;
        try
        {
            Header header;
            if (!NewHeader(header, family)) return false;
            header.payloadBytes = size;
            output.resize(HeaderBytes + size);
            if (size && !Transform(header, 0, output.data() + HeaderBytes, bytes, size)) { output.clear(); return false; }
            Mac mac(JuverAssetRotation20261101::AuthenticationKey, 32);
            StartMac(mac, header);
            if (size) mac.Update(output.data() + HeaderBytes, size);
            mac.Final(header.authentication);
            std::memcpy(output.data(), &header, HeaderBytes);
            return true;
        }
        catch (...) { output.clear(); return false; }
    }

    bool Decode(const unsigned char* bytes, size_t size, Family family, std::vector<unsigned char>& output)
    {
        output.clear();
        if (!bytes || size < HeaderBytes) return false;
        Header header;
        std::memcpy(&header, bytes, HeaderBytes);
        if (!ValidHeader(header, family, size - HeaderBytes)) return false;
        try
        {
            Mac mac(JuverAssetRotation20261101::AuthenticationKey, 32);
            StartMac(mac, header);
            if (header.payloadBytes) mac.Update(bytes + HeaderBytes, size - HeaderBytes);
            unsigned char tag[32];
            mac.Final(tag);
            if (!Equal(tag, header.authentication, sizeof(tag))) return false;
            output.resize(size - HeaderBytes);
            if (!output.empty() && !Transform(header, 0, output.data(), bytes + HeaderBytes, output.size())) { output.clear(); return false; }
            return true;
        }
        catch (...) { output.clear(); return false; }
    }

    bool WrapFile(const wchar_t* input, const wchar_t* output, Family family)
    {
        if (!DistinctFiles(input, output)) return false;
        FILE* source = _wfopen(input, L"rb");
        if (!source) return false;
        FILE* target = _wfopen(output, L"w+b");
        if (!target) { fclose(source); return false; }
        Context context;
        bool ok = OpenWrite(target, context, family);
        unsigned char buffer[64 * 1024];
        while (ok)
        {
            const size_t count = fread(buffer, 1, sizeof(buffer), source);
            if (count && Write(target, context, buffer, count) != 1) { ok = false; break; }
            if (count < sizeof(buffer)) { ok = !ferror(source); break; }
        }
        if (ok) ok = FinishWrite(target, context);
        if (fclose(target)) ok = false;
        fclose(source);
        return ok;
    }

    bool UnwrapFile(const wchar_t* input, const wchar_t* output, Family family)
    {
        if (!DistinctFiles(input, output)) return false;
        FILE* source = _wfopen(input, L"rb");
        if (!source) return false;
        Context context;
        if (!OpenRead(source, context, family) || !context.active) { fclose(source); return false; }
        FILE* target = _wfopen(output, L"wb");
        if (!target) { fclose(source); return false; }
        unsigned char buffer[64 * 1024];
        uint64_t remaining = context.header.payloadBytes;
        bool ok = true;
        while (remaining)
        {
            const size_t chunk = static_cast<size_t>((std::min)(remaining, static_cast<uint64_t>(sizeof(buffer))));
            if (Read(source, context, buffer, chunk) != 1 || fwrite(buffer, 1, chunk, target) != chunk) { ok = false; break; }
            remaining -= chunk;
        }
        if (fclose(target)) ok = false;
        fclose(source);
        return ok;
    }
}
