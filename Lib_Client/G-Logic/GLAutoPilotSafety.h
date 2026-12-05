#pragma once
#include <cstring>
#include <cstdint>
// Avoid floating-point optimizer assumptions under Release /fp:fast.
inline bool GLAutoPilotFinite(float value){static_assert(sizeof(value)==sizeof(std::uint32_t),"float32 required");std::uint32_t bits;std::memcpy(&bits,&value,sizeof(bits));return (bits & 0x7f800000u)!=0x7f800000u;}
