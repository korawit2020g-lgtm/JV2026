#pragma once

#include "./DxMaterialFile.h"
#include "../DxEffect/DxEffectMultiTex.h"
#include "../DxEffect/DxEffectNeon.h"
#include "../DxEffect/DxEffectGlow.h"
#include "../DxEffect/DxEffectSpecReflect.h"
#include "../DxEffect/DxEffectSpecular2.h"
#include <stddef.h>

// Fixed Win32 world-effect records. Native texture pointers remain runtime-only.
namespace DxMaterialFile
{
#pragma pack(push, 4)
    struct WorldMultiTexRecord
    {
        D3DMATERIALQ material;
        DWORD obsoleteTextureAddress;
        char texture[MAX_PATH];
    };
    struct WorldNeonRecord
    {
        BOOL enabled;
        D3DXVECTOR2 move;
        D3DXVECTOR2 scale;
        D3DCOLOR colour;
        DWORD obsoleteSourceAddress;
        DWORD obsoleteEffectAddress;
        char texture[MAX_PATH];
        char effectTexture[MAX_PATH];
    };
    struct WorldGlowRecord
    {
        BOOL enabled;
        BOOL colourEnabled;
        D3DCOLOR colour;
        DWORD obsoleteTextureAddress;
        char texture[MAX_PATH];
        char effectTexture[MAX_PATH];
    };
#pragma pack(pop)
    enum { WorldMultiTexSize = 332, WorldNeonSize = 552, WorldGlowSize = 536, WorldSpecularSize = 528 };
    static_assert(sizeof(WorldMultiTexRecord) == WorldMultiTexSize, "Win32 world MultiTex disk layout");
    static_assert(offsetof(WorldMultiTexRecord, texture) == 72, "Win32 world MultiTex texture offset");
    static_assert(sizeof(WorldNeonRecord) == WorldNeonSize, "Win32 world Neon disk layout");
    static_assert(offsetof(WorldNeonRecord, texture) == 32, "Win32 world Neon texture offset");
    static_assert(sizeof(WorldGlowRecord) == WorldGlowSize, "Win32 world Glow disk layout");
    static_assert(offsetof(WorldGlowRecord, texture) == 16, "Win32 world Glow texture offset");
    static_assert(sizeof(SpecularRecord) == WorldSpecularSize, "Win32 world specular disk layout");

    template<> struct Traits<DXMATERIAL_MULTITEX>
    {
        typedef WorldMultiTexRecord Record;
        static bool NamesValid(const Record& disk) { return std::memchr(disk.texture, 0, MAX_PATH) != NULL; }
        static void Decode(const Record& disk, DXMATERIAL_MULTITEX& value)
        {
            std::memcpy(&value.rgMaterial, &disk.material, sizeof(disk.material));
            value.pTexture = NULL;
            std::memcpy(value.szTexture, disk.texture, MAX_PATH);
        }
        static void Encode(const DXMATERIAL_MULTITEX& value, Record& disk)
        {
            std::memcpy(&disk.material, &value.rgMaterial, sizeof(disk.material));
            disk.obsoleteTextureAddress = 0;
            std::memcpy(disk.texture, value.szTexture, MAX_PATH);
        }
    };
    template<> struct Traits<DXMATERIAL_NEON>
    {
        typedef WorldNeonRecord Record;
        static bool NamesValid(const Record& disk) { return HasTerminatedNames(disk.texture, disk.effectTexture); }
        static void Decode(const Record& disk, DXMATERIAL_NEON& value)
        {
            value.bUse = disk.enabled;
            std::memcpy(&value.vMoveTex, &disk.move, sizeof(disk.move));
            std::memcpy(&value.vScaleUV, &disk.scale, sizeof(disk.scale));
            value.vColor = disk.colour;
            value.pSrcTex = NULL;
            value.pNeonTex = NULL;
            std::memcpy(value.szTexture, disk.texture, MAX_PATH);
            std::memcpy(value.szNeonTex, disk.effectTexture, MAX_PATH);
        }
        static void Encode(const DXMATERIAL_NEON& value, Record& disk)
        {
            disk.enabled = value.bUse;
            std::memcpy(&disk.move, &value.vMoveTex, sizeof(disk.move));
            std::memcpy(&disk.scale, &value.vScaleUV, sizeof(disk.scale));
            disk.colour = value.vColor;
            disk.obsoleteSourceAddress = 0;
            disk.obsoleteEffectAddress = 0;
            std::memcpy(disk.texture, value.szTexture, MAX_PATH);
            std::memcpy(disk.effectTexture, value.szNeonTex, MAX_PATH);
        }
    };
    template<> struct Traits<DXUSERMATERIAL>
    {
        typedef WorldGlowRecord Record;
        static bool NamesValid(const Record& disk) { return HasTerminatedNames(disk.texture, disk.effectTexture); }
        static void Decode(const Record& disk, DXUSERMATERIAL& value)
        {
            value.bGlowUse = disk.enabled;
            value.bColorUse = disk.colourEnabled;
            value.cColor = disk.colour;
            value.pGlowTex = NULL;
            std::memcpy(value.szTexture, disk.texture, MAX_PATH);
            std::memcpy(value.szGlowTex, disk.effectTexture, MAX_PATH);
        }
        static void Encode(const DXUSERMATERIAL& value, Record& disk)
        {
            disk.enabled = value.bGlowUse;
            disk.colourEnabled = value.bColorUse;
            disk.colour = value.cColor;
            disk.obsoleteTextureAddress = 0;
            std::memcpy(disk.texture, value.szTexture, MAX_PATH);
            std::memcpy(disk.effectTexture, value.szGlowTex, MAX_PATH);
        }
    };
    template<class Runtime> struct WorldSpecularTraits
    {
        typedef SpecularRecord Record;
        static bool NamesValid(const Record& disk) { return HasTerminatedNames(disk.texture, disk.effectTexture); }
        static void Decode(const Record& disk, Runtime& value)
        {
            value.bSpecUse = disk.enabled;
            value.pSpecTex = NULL;
            std::memcpy(value.szTexture, disk.texture, MAX_PATH);
            std::memcpy(value.szSpecTex, disk.effectTexture, MAX_PATH);
        }
        static void Encode(const Runtime& value, Record& disk)
        {
            disk.enabled = value.bSpecUse;
            disk.obsoleteTextureAddress = 0;
            std::memcpy(disk.texture, value.szTexture, MAX_PATH);
            std::memcpy(disk.effectTexture, value.szSpecTex, MAX_PATH);
        }
    };
    template<> struct Traits<DXMATERIAL_SPECREFLECT> : WorldSpecularTraits<DXMATERIAL_SPECREFLECT> {};
    template<> struct Traits<DXMATERIAL_SPEC2> : WorldSpecularTraits<DXMATERIAL_SPEC2> {};

    inline bool WorldRange(basestream& stream, long blockEnd, unsigned __int64 bytes)
    {
        const long start = stream.GetfTell();
        return start >= 0 && blockEnd >= start && bytes <= static_cast<unsigned __int64>(blockEnd - start);
    }

    // World buffers always use CSerialFile, whose cursor advances when writing.
    // Unlike append-only CByteStream this also detects its legacy short-write API.
    inline bool WriteWorldBuffer(basestream& stream, const void* buffer, DWORD bytes)
    {
        const long start = stream.GetfTell();
        if (start < 0 || bytes > static_cast<DWORD>(LONG_MAX - start) || (bytes && !buffer)) return false;
        if (!bytes) return true;
        return stream.WriteBuffer(buffer, bytes) && stream.GetfTell() == start + static_cast<long>(bytes);
    }

    template<class Runtime>
    inline bool WriteWorldMaterials(basestream& stream, const Runtime* values, DWORD count)
    {
        DWORD bytes = 0;
        const long start = stream.GetfTell();
        if (!ByteCount<Runtime>(count, bytes) || start < 0 || bytes > static_cast<DWORD>(LONG_MAX - start)) return false;
        return Write(stream, values, count) && stream.GetfTell() == start + static_cast<long>(bytes);
    }
    inline bool ReadWorldBlock(basestream& stream, long& blockEnd)
    {
        DWORD bytes = 0;
        if (!ReadValue(stream, bytes)) return false;
        const long start = stream.GetfTell();
        if (start < 0 || bytes > static_cast<DWORD>(LONG_MAX - start)) return false;
        blockEnd = start + static_cast<long>(bytes);
        return true;
    }
}