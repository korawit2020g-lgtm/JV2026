#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <climits>

namespace GMItemValidate
{
    const std::uint32_t KmExtension = 0x4b4d0001;
    const std::uint32_t KmExtension2 = 0x4b4d0002;
    enum PacketKind { Invalid, Legacy, KM, KM2 };

    inline PacketKind Decode(const void* packet, size_t size, size_t extensionOffset)
    {
        if (!packet || size < extensionOffset) return Invalid;
        if (size == extensionOffset) return Legacy;
        if (size < extensionOffset + sizeof(std::uint32_t)) return Invalid;
        std::uint32_t marker = 0;
        std::memcpy(&marker, static_cast<const unsigned char*>(packet) + extensionOffset, sizeof(marker));
        if (marker == 0) return Legacy;
        if (marker == KmExtension) return KM;
        if (marker == KmExtension2 && size >= extensionOffset + 2 * sizeof(std::uint32_t)) return KM2;
        return Invalid;
    }

    inline bool Authorized(PacketKind kind, unsigned level, unsigned master,
                           const char* supplied, const char* configured)
    {
        if (!supplied || !configured || kind == Invalid) return false;
        if (kind == KM || kind == KM2) return level == master && std::strcmp(supplied, "2") == 0;
        return std::strcmp(supplied, configured) == 0;
    }

    inline bool ValidLegacyCount(PacketKind kind, unsigned legacyCount)
    {
        return kind != Invalid && (kind != KM2 || legacyCount == 0);
    }

    inline bool ParseDword(const char* text, std::uint32_t& result)
    {
        if (!text || !*text) return false;
        std::uint64_t value = 0;
        for (const unsigned char* p = reinterpret_cast<const unsigned char*>(text); *p; ++p)
        {
            if (*p < '0' || *p > '9') return false;
            value = value * 10 + (*p - '0');
            if (value > 0xffffffffULL) return false;
        }
        result = static_cast<std::uint32_t>(value);
        return true;
    }

    inline bool PileAmount(unsigned amount, unsigned multiplier, unsigned short& result)
    {
        const std::uint64_t total = static_cast<std::uint64_t>(amount) * multiplier;
        if (amount == 0 || total == 0 || total > USHRT_MAX) return false;
        result = static_cast<unsigned short>(total);
        return true;
    }
}
