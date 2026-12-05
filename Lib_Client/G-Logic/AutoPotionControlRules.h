#pragma once
#include <float.h>

// Start/stop ownership adapted from srcuf64bit's AutomaticPotionWindow.
// Juver keeps its server-side potion consumer, map rules and native potion tray.
namespace JuverAutoPotion
{
    inline bool Threshold(float value)
    { return _finite(value)!=0 && value>=0.f && value<=100.f; }
    inline bool Valid(float hp,float mp,float sp)
    { return Threshold(hp) && Threshold(mp) && Threshold(sp); }
}
