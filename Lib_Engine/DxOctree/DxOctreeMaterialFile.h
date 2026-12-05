#pragma once

#include "./DxOctreeMesh.h"
#include "../Meshs/DxMaterialFile.h"
#include "../Common/SerialFile.h"
#include "../DxCommon/DebugSet.h"
#include <stddef.h>

// Old world files contain the Win32 structure, including an obsolete pointer
// slot. That address is never imported or persisted by the native runtime.
namespace DxOctreeMaterialFile
{
#pragma pack(push, 4)
    struct Record
    {
        D3DMATERIALQ material;
        DWORD obsoleteTextureAddress;
        char texture[MAX_PATH];
    };
#pragma pack(pop)
    static_assert(sizeof(Record) == 332, "Win32 octree material disk stride");
    static_assert(offsetof(Record, obsoleteTextureAddress) == 68, "Win32 pointer slot");
    static_assert(offsetof(Record, texture) == 72, "Win32 texture name offset");
}

namespace DxMaterialFile
{
    template<> struct Traits<DXOCMATERIAL>
    {
        typedef DxOctreeMaterialFile::Record Record;
        static bool NamesValid(const Record& disk) { return std::memchr(disk.texture, 0, MAX_PATH) != NULL; }
        static void Decode(const Record& disk, DXOCMATERIAL& value)
        {
            std::memcpy(&value.rgMaterial, &disk.material, sizeof(disk.material));
            value.pTexture = NULL;
            std::memcpy(value.szTexture, disk.texture, MAX_PATH);
        }
        static void Encode(const DXOCMATERIAL& value, Record& disk)
        {
            std::memcpy(&disk.material, &value.rgMaterial, sizeof(disk.material));
            disk.obsoleteTextureAddress = 0;
            std::memcpy(disk.texture, value.szTexture, MAX_PATH);
        }
    };
}

namespace DxOctreeMaterialFile
{
    // Bound allocations even if an enclosing length is forged. The physical
    // file is a conservative upper bound (128 extra bytes for an envelope);
    // the checked read also requires every requested byte to actually exist.
    inline bool ClampFileEnd(CSerialFile& stream, long& blockEnd)
    {
        WIN32_FILE_ATTRIBUTE_DATA info = {};
        if (!GetFileAttributesExA(stream.GetFileName(), GetFileExInfoStandard, &info)) return false;
        const unsigned __int64 physical = (static_cast<unsigned __int64>(info.nFileSizeHigh) << 32) | info.nFileSizeLow;
        if (physical < stream.GetDefaltOffSet()) return false;
        const unsigned __int64 bytes = physical - stream.GetDefaltOffSet();
        if (bytes < static_cast<unsigned __int64>(LONG_MAX) && blockEnd > static_cast<long>(bytes))
            blockEnd = static_cast<long>(bytes);
        return blockEnd >= 0 && stream.GetfTell() >= 0 && stream.GetfTell() <= blockEnd;
    }

    inline BOOL Failure(CSerialFile& stream, const char* stage, const char* reason,
                        DWORD count, long blockEnd, HRESULT hr = S_OK)
    {
        char type[FILETYPESIZE] = {};
        DWORD version = 0;
        stream.GetFileType(type, FILETYPESIZE, version);
        char line[1024] = {};
        StringCchPrintfA(line, sizeof(line),
            "Asset load failure: stage=%s file=%s type=%s fileVersion=0x%08lX offset=%ld blockEnd=%ld count=%lu hr=0x%08lX reason=%s",
            stage, stream.GetFileName(), type, version, stream.GetfTell(), blockEnd, count,
            static_cast<DWORD>(hr), reason);
        // The variadic logger truncates at 256 bytes; retain the complete context.
        std::string message(line);
        CDebugSet::ToLogFileSTR(message);
        return FALSE;
    }

    inline bool Rejected(const char** reason, const char* value)
    {
        if (reason) *reason = value;
        return false;
    }

    inline bool Read(basestream& stream, DXOCMATERIAL*& values, DWORD count,
                     long blockEnd = LONG_MAX, const char** reason = NULL)
    {
        values = NULL;
        if (reason) *reason = NULL;
        DWORD bytes = 0;
        if (!DxMaterialFile::ByteCount<DXOCMATERIAL>(count, bytes))
            return Rejected(reason, "material byte count overflow");
        const long start = stream.GetfTell();
        if (start < 0 || blockEnd < start || bytes > static_cast<DWORD>(blockEnd - start))
            return Rejected(reason, "material array exceeds block bounds");
        if (count == 0) return true;
        std::unique_ptr<Record[]> disk(new (std::nothrow) Record[count]);
        if (!disk.get()) return Rejected(reason, "material disk allocation failed");
        // Retain one bulk call: the legacy byte cipher restarts for each call.
        if (!DxMaterialFile::ReadExact(stream, disk.get(), bytes, blockEnd))
            return Rejected(reason, "material array truncated or read failed");
        for (DWORD i = 0; i < count; ++i)
            if (!DxMaterialFile::Traits<DXOCMATERIAL>::NamesValid(disk[i]))
                return Rejected(reason, "material texture name is not terminated");
        std::unique_ptr<DXOCMATERIAL[]> loaded(new (std::nothrow) DXOCMATERIAL[count]);
        if (!loaded.get()) return Rejected(reason, "material runtime allocation failed");
        for (DWORD i = 0; i < count; ++i)
            DxMaterialFile::Traits<DXOCMATERIAL>::Decode(disk[i], loaded[i]);
        values = loaded.release();
        return true;
    }

    inline bool Write(basestream& stream, const DXOCMATERIAL* values, DWORD count, const char** reason = NULL)
    {
        if (reason) *reason = NULL;
        DWORD bytes = 0;
        if (!DxMaterialFile::ByteCount<DXOCMATERIAL>(count, bytes))
            return Rejected(reason, "material byte count overflow");
        if (count && !values) return Rejected(reason, "material array is null");
        if (count == 0) return true;
        std::unique_ptr<Record[]> disk(new (std::nothrow) Record[count]);
        if (!disk.get()) return Rejected(reason, "material write allocation failed");
        for (DWORD i = 0; i < count; ++i)
        {
            DxMaterialFile::Traits<DXOCMATERIAL>::Encode(values[i], disk[i]);
            if (!DxMaterialFile::Traits<DXOCMATERIAL>::NamesValid(disk[i]))
                return Rejected(reason, "material texture name is not terminated");
        }
        return stream.WriteBuffer(disk.get(), bytes) != FALSE ||
            Rejected(reason, "material array write failed");
    }
}
