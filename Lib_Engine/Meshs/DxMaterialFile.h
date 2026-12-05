#pragma once

#include "./DxMaterial.h"
#include "../Common/basestream.h"
#include <cstring>
#include <limits.h>
#include <memory>
#include <new>

// These records were written by the Win32 tools. Texture addresses were
// included in that old format but are never meaningful in another process.
// Keep their four-byte slots on disk; keep native pointers in runtime objects.
namespace DxMaterialFile
{
#pragma pack(push, 4)
    struct CharEffRecord
    {
        BOOL enabled;
        D3DMATERIALQ material;
        DWORD obsoleteTextureAddress;
        char texture[MAX_PATH];
        char effectTexture[MAX_PATH];
    };
    struct CharEff100Record
    {
        BOOL enabled;
        float power;
        DWORD obsoleteTextureAddress;
        char texture[MAX_PATH];
        char effectTexture[MAX_PATH];
    };
    struct SpecularRecord
    {
        BOOL enabled;
        DWORD obsoleteTextureAddress;
        char texture[MAX_PATH];
        char effectTexture[MAX_PATH];
    };
#pragma pack(pop)
    enum { CharEffSize = 596, CharEff100Size = 532, SpecularSize = 528 };
    static_assert(sizeof(CharEffRecord) == CharEffSize, "Win32 material disk layout");
    static_assert(sizeof(CharEff100Record) == CharEff100Size, "Win32 material v100 disk layout");
    static_assert(sizeof(SpecularRecord) == SpecularSize, "Win32 specular disk layout");

    inline bool ReadExact(basestream& stream, void* value, DWORD bytes, long blockEnd = LONG_MAX)
    {
        const long start = stream.GetfTell();
        return start >= 0 && blockEnd >= start &&
               bytes <= static_cast<DWORD>(blockEnd - start) &&
               stream.ReadBuffer(value, bytes) &&
               stream.GetfTell() == start + static_cast<long>(bytes);
    }

    template<class Value>
    inline bool ReadValue(basestream& stream, Value& value, long blockEnd = LONG_MAX)
    {
        value = Value();
        return ReadExact(stream, &value, sizeof(value), blockEnd);
    }

    inline bool ReadHeader(basestream& stream, DWORD& version, DWORD& bytes, long& blockEnd)
    {
        if (!ReadValue(stream, version) || !ReadValue(stream, bytes)) return false;
        const long start = stream.GetfTell();
        if (start < 0 || bytes > static_cast<DWORD>(LONG_MAX - start)) return false;
        blockEnd = start + static_cast<long>(bytes);
        return true;
    }

    template<class Value>
    inline bool WriteValue(basestream& stream, const Value& value)
    {
        return stream.WriteBuffer(&value, sizeof(value)) != FALSE;
    }

    inline bool HasTerminatedNames(const char* texture, const char* effectTexture)
    {
        return std::memchr(texture, 0, MAX_PATH) != NULL &&
               std::memchr(effectTexture, 0, MAX_PATH) != NULL;
    }

    template<class Runtime> struct Traits;
    template<> struct Traits<DXMATERIAL_CHAR_EFF>
    {
        typedef CharEffRecord Record;
        static bool NamesValid(const Record& disk) { return HasTerminatedNames(disk.texture, disk.effectTexture); }
        static void Decode(const Record& disk, DXMATERIAL_CHAR_EFF& value)
        {
            value.bEffUse = disk.enabled;
            value.d3dMaterial = disk.material;
            value.pEffTex = NULL;
            std::memcpy(value.szTexture, disk.texture, MAX_PATH);
            std::memcpy(value.szEffTex, disk.effectTexture, MAX_PATH);
        }
        static void Encode(const DXMATERIAL_CHAR_EFF& value, Record& disk)
        {
            disk.enabled = value.bEffUse;
            disk.material = value.d3dMaterial;
            disk.obsoleteTextureAddress = 0;
            std::memcpy(disk.texture, value.szTexture, MAX_PATH);
            std::memcpy(disk.effectTexture, value.szEffTex, MAX_PATH);
        }
    };
    template<> struct Traits<DXMATERIAL_CHAR_EFF_100>
    {
        typedef CharEff100Record Record;
        static bool NamesValid(const Record& disk) { return HasTerminatedNames(disk.texture, disk.effectTexture); }
        static void Decode(const Record& disk, DXMATERIAL_CHAR_EFF_100& value)
        {
            value.bEffUse = disk.enabled;
            value.fMaterial_Power = disk.power;
            value.pEffTex = NULL;
            std::memcpy(value.szTexture, disk.texture, MAX_PATH);
            std::memcpy(value.szEffTex, disk.effectTexture, MAX_PATH);
        }
        static void Encode(const DXMATERIAL_CHAR_EFF_100& value, Record& disk)
        {
            disk.enabled = value.bEffUse;
            disk.power = value.fMaterial_Power;
            disk.obsoleteTextureAddress = 0;
            std::memcpy(disk.texture, value.szTexture, MAX_PATH);
            std::memcpy(disk.effectTexture, value.szEffTex, MAX_PATH);
        }
    };
    template<> struct Traits<DXMATERIAL_SPECULAR>
    {
        typedef SpecularRecord Record;
        static bool NamesValid(const Record& disk) { return HasTerminatedNames(disk.texture, disk.effectTexture); }
        static void Decode(const Record& disk, DXMATERIAL_SPECULAR& value)
        {
            value.bSpecUse = disk.enabled;
            value.pSpecTex = NULL;
            std::memcpy(value.szTexture, disk.texture, MAX_PATH);
            std::memcpy(value.szSpecTex, disk.effectTexture, MAX_PATH);
        }
        static void Encode(const DXMATERIAL_SPECULAR& value, Record& disk)
        {
            disk.enabled = value.bSpecUse;
            disk.obsoleteTextureAddress = 0;
            std::memcpy(disk.texture, value.szTexture, MAX_PATH);
            std::memcpy(disk.effectTexture, value.szSpecTex, MAX_PATH);
        }
    };

    template<class Runtime>
    inline bool ByteCount(DWORD count, DWORD& bytes)
    {
        const DWORD stride = sizeof(typename Traits<Runtime>::Record);
        if (count > static_cast<DWORD>(LONG_MAX) / stride) return false;
        bytes = count * stride;
        return true;
    }

    // Replaces allocation as well as reading, so malformed counts are checked
    // against the enclosing effect block before allocating a runtime array.
    template<class Runtime>
    inline bool Read(basestream& stream, Runtime*& values, DWORD count, long blockEnd)
    {
        typedef typename Traits<Runtime>::Record Record;
        values = NULL;
        DWORD bytes = 0;
        const long start = stream.GetfTell();
        if (!ByteCount<Runtime>(count, bytes) || start < 0 || blockEnd < start ||
            bytes > static_cast<DWORD>(blockEnd - start)) return false;
        if (count == 0) return true;
        std::unique_ptr<Record[]> disk(new (std::nothrow) Record[count]);
        if (!disk.get()) return false;
        // Preserve one bulk read: byte-encrypted files restart their key for
        // each ReadBuffer call, so individual record reads would change it.
        if (!ReadExact(stream, disk.get(), bytes, blockEnd)) return false;
        for (DWORD i = 0; i < count; ++i)
            if (!Traits<Runtime>::NamesValid(disk[i])) return false;
        std::unique_ptr<Runtime[]> loaded(new (std::nothrow) Runtime[count]);
        if (!loaded.get()) return false;
        for (DWORD i = 0; i < count; ++i) Traits<Runtime>::Decode(disk[i], loaded[i]);
        values = loaded.release();
        return true;
    }

    template<class Runtime>
    inline bool Write(basestream& stream, const Runtime* values, DWORD count)
    {
        typedef typename Traits<Runtime>::Record Record;
        DWORD bytes = 0;
        if (!ByteCount<Runtime>(count, bytes) || (count && !values)) return false;
        if (count == 0) return true;
        std::unique_ptr<Record[]> disk(new (std::nothrow) Record[count]);
        if (!disk.get()) return false;
        for (DWORD i = 0; i < count; ++i)
        {
            Traits<Runtime>::Encode(values[i], disk[i]);
            if (!Traits<Runtime>::NamesValid(disk[i])) return false;
        }
        // CByteStream appends without advancing its read cursor, whereas
        // CSerialFile advances a file position. Use the common write contract.
        return stream.WriteBuffer(disk.get(), bytes) != FALSE;
    }
}
