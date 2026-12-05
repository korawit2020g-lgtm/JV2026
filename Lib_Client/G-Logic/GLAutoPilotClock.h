#pragma once
#include <windows.h>
namespace GLAutoBotClock {
inline ULONGLONG Milliseconds() {
 LARGE_INTEGER counter,frequency;
 QueryPerformanceCounter(&counter);QueryPerformanceFrequency(&frequency);
 const ULONGLONG count=static_cast<ULONGLONG>(counter.QuadPart),rate=static_cast<ULONGLONG>(frequency.QuadPart);
 return (count/rate)*1000+(count%rate)*1000/rate;
}
}
