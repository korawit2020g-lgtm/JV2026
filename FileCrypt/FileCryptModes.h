#pragma once
#include <windows.h>
#include <cstdio>
#include <climits>
#include <vector>
#include "../Lib_Engine/Common/AssetKeyEnvelope.h"
#include "../Lib_Engine/Common/RCryptByte.h"
#include "../Lib_Engine/Common/RCryptXML.h"
#include "../Lib_Engine/Common/CompByte.h"
#include "../Lib_Engine/Common/Ran2Crypt.h"

// CPU-only implementations shared by the dialog and native regression tests.
namespace FileCryptModes
{
    enum Mode { EncryptStream, DecryptStream, DecryptRan2, DecryptOriginal, EncryptXml, DecryptXml, EncryptRccEntry, DecryptRccEntry };

    inline bool IsRccEntryEnvelope(const std::vector<unsigned char>& bytes)
    {
        if (bytes.size() < AssetKeyEnvelope::HeaderBytes) return false;
        if (!AssetKeyEnvelope::HasMagic(bytes.data(), bytes.size())) return false;
        AssetKeyEnvelope::Header header = {};
        memcpy(&header, bytes.data(), sizeof(header));
        return header.family == AssetKeyEnvelope::RccEntry;
    }

    inline bool ReadBytes(const char* path, std::vector<unsigned char>& bytes)
    {
        bytes.clear();
        if (!path) return false;
        FILE* file = fopen(path, "rb");
        if (!file) return false;
        bool ok = _fseeki64(file, 0, SEEK_END) == 0;
        const __int64 length = ok ? _ftelli64(file) : -1;
        const unsigned long long limit = static_cast<unsigned long long>(MAXDWORD) + AssetKeyEnvelope::HeaderBytes;
        ok = length >= 0 && static_cast<unsigned long long>(length) <= limit &&
             static_cast<unsigned long long>(length) <= SIZE_MAX && _fseeki64(file, 0, SEEK_SET) == 0;
        if (ok)
        {
            try
            {
                bytes.resize(static_cast<size_t>(length));
                ok = bytes.empty() || fread(bytes.data(), 1, bytes.size(), file) == bytes.size();
                if (ferror(file)) ok = false;
            }
            catch (...) { ok = false; }
        }
        if (fclose(file)) ok = false;
        if (!ok) bytes.clear();
        return ok;
    }

    inline bool WriteBytes(const char* path, const std::vector<unsigned char>& bytes)
    {
        if (!path) return false;
        FILE* file = fopen(path, "wb");
        if (!file) return false;
        bool ok = bytes.empty() || fwrite(bytes.data(), 1, bytes.size(), file) == bytes.size();
        if (fflush(file)) ok = false;
        if (fclose(file)) ok = false;
        return ok;
    }

    inline bool UnwrapSerial(const std::vector<unsigned char>& input, std::vector<unsigned char>& bytes)
    {
        if (AssetKeyEnvelope::HasMagic(input.data(), input.size()))
            return AssetKeyEnvelope::Decode(input.data(), input.size(), AssetKeyEnvelope::Serial, bytes);
        bytes = input;
        return true;
    }

    inline bool Transform(Mode mode, const std::vector<unsigned char>& input,
                          std::vector<unsigned char>& output,
                          EMRCRYPT_BYTE_TYPE type = EMRCRYPT_BYTE_TYPE_NONE,
                          size_t bypass = 0, bool convertRan2 = false)
    {
        try
        {
            std::vector<unsigned char> bytes;
            if (mode == EncryptRccEntry)
            {
                if (input.size() > static_cast<size_t>(MAXDWORD) - AssetKeyEnvelope::HeaderBytes) return false;
                if (IsRccEntryEnvelope(input)) return false;
                return AssetKeyEnvelope::Encode(input.data(), input.size(), AssetKeyEnvelope::RccEntry, output);
            }
            if (mode == DecryptRccEntry)
            {
                if (!IsRccEntryEnvelope(input)) return false;
                return AssetKeyEnvelope::Decode(input.data(), input.size(), AssetKeyEnvelope::RccEntry, output);
            }
            if (mode == EncryptXml)
            {
                if (input.size() > MAXDWORD) return false;
                bytes = input;
                return AssetKeyEnvelope::Encode(bytes.data(), bytes.size(), AssetKeyEnvelope::Xml, output);
            }
            if (mode == DecryptXml)
            {
                bytes = input;
                if (AssetKeyEnvelope::HasMagic(bytes.data(), bytes.size()))
                    return AssetKeyEnvelope::Decode(bytes.data(), bytes.size(), AssetKeyEnvelope::Xml, output);
                if (bytes.size() > MAXDWORD) return false;
                CRCryptXML legacy;
                if (!legacy.Initialize() || (!bytes.empty() && !legacy.Decrypt(bytes.data(), static_cast<DWORD>(bytes.size())))) return false;
                output.swap(bytes);
                return true;
            }
            if (mode == EncryptStream) bytes = input;
            else if (!UnwrapSerial(input, bytes)) return false;
            if (bytes.size() > MAXDWORD) return false;
            if (mode == DecryptRan2)
            {
                if (bytes.size() <= 144) return false;
                RAN2_CRYPT::byte_decode(bytes.data() + 132, static_cast<DWORD>(bytes.size() - 132));
                std::vector<unsigned char> converted(bytes.size() - 12);
                memcpy(converted.data(), bytes.data(), 132);
                memcpy(converted.data() + 132, bytes.data() + 144, bytes.size() - 144);
                if (convertRan2)
                {
                    compbyte::encode_old(converted.data() + 132, static_cast<DWORD>(converted.size() - 132));
                    return AssetKeyEnvelope::Encode(converted.data(), converted.size(), AssetKeyEnvelope::Serial, output);
                }
                output.swap(converted);
                return true;
            }
            if (bypass >= bytes.size()) return false;
            if (mode == DecryptOriginal)
            {
                compbyte::decode_old(bytes.data() + bypass, static_cast<DWORD>(bytes.size() - bypass));
                output.swap(bytes);
                return true;
            }
            if (mode != EncryptStream && mode != DecryptStream) return false;
            if (type <= EMRCRYPT_BYTE_TYPE_NONE || type >= EMRCRYPT_BYTE_TYPE_SIZE) return false;
            RCryptByte legacy;
            legacy.SetType(type);
            if (mode == EncryptStream)
            {
                if (!legacy.Encrypt(bytes.data() + bypass, static_cast<DWORD>(bytes.size() - bypass))) return false;
                return AssetKeyEnvelope::Encode(bytes.data(), bytes.size(), AssetKeyEnvelope::Serial, output);
            }
            if (!legacy.Decrypt(bytes.data() + bypass, static_cast<DWORD>(bytes.size() - bypass))) return false;
            output.swap(bytes);
            return true;
        }
        catch (...) { output.clear(); return false; }
    }

    inline bool ConvertFile(Mode mode, const char* input, const char* output,
                            EMRCRYPT_BYTE_TYPE type = EMRCRYPT_BYTE_TYPE_NONE,
                            size_t bypass = 0, bool convertRan2 = false)
    {
        std::vector<unsigned char> original, converted;
        return ReadBytes(input, original) && Transform(mode, original, converted, type, bypass, convertRan2) &&
               WriteBytes(output, converted);
    }
}
