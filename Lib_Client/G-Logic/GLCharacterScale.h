#pragma once
#include "./GLCharData.h"
#include <cstring>

// Check the IEEE exponent by bits as Release builds use /fp:fast.
// A normal range check alone is not a reliable NaN guard under fast math.
inline bool IsFiniteCharacterScale(float value)
{
    unsigned int bits = 0;
    static_assert(sizeof(bits) == sizeof(value), "Unexpected float size");
    std::memcpy(&bits, &value, sizeof(bits));
    return (bits & 0x7f800000u) != 0x7f800000u;
}
inline bool IsValidCharacterScale(float value)
{
    return IsFiniteCharacterScale(value) && value >= SCALERANGE_MIN && value <= SCALERANGE_MAX;
}
// Preserve previously supported 75%-120% values already stored by old builds.
inline float SafeCharacterScale(float value)
{
    return IsFiniteCharacterScale(value) && value >= 0.75f && value <= 1.20f ? value : 1.0f;
}
