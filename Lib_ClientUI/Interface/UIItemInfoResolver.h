#pragma once
#include <cstddef>
#include <cstdint>
#include <string>

namespace UIItemInfoResolver
{
    class DiagnosticThrottle
    {
        std::uint32_t m_last;
        bool m_seen;
    public:
        DiagnosticThrottle():m_last(0),m_seen(false) {}
        bool Admit(std::uint32_t now)
        {
            if (m_seen && static_cast<std::uint32_t>(now-m_last)<5000U) return false;
            m_seen=true;m_last=now;return true;
        }
    };
    inline bool ShouldLog(std::uint32_t now)
    {
        static DiagnosticThrottle throttle;
        return throttle.Admit(now);
    }

    // Resolve a display copy only. Neither a missing catalog row nor a broken
    // wrapper may change the caller's inventory item or expose a null item.
    template<class Item,class Custom,class Wrapped,class NativeID,class Lookup,class Missing>
    Item* Resolve(const Custom& input,Custom& display,Wrapped& wrapped,std::string& wrapperName,
        const NativeID& nullID,int wrapperType,Lookup lookup,Missing missing,
        bool unwrapWrapper=true,Item** originalBase=NULL)
    {
        display=input;wrapped=false;wrapperName.clear();
        if (originalBase) *originalBase=NULL;
        Item* base=input.sNativeID==nullID?NULL:lookup(input.sNativeID);
        if (!base)
        {
            missing("base",input.sNativeID,input.nidDISGUISE);
            return NULL;
        }
        if (originalBase) *originalBase=base;
        if (input.nidDISGUISE==nullID) return base;
        Item* disguise=lookup(input.nidDISGUISE);
        if (!disguise)
        {
            missing("disguise",input.sNativeID,input.nidDISGUISE);
            // Keep the original base item. Suppress only the invalid display
            // decoration so later costume text cannot dereference it again.
            display.nidDISGUISE=nullID;display.tDISGUISE=0;
            return base;
        }
        if (unwrapWrapper && base->sBasicOp.emItemType==wrapperType)
        {
            const char* name=base->GetName();wrapperName=name?name:"";
            display.sNativeID=input.nidDISGUISE;
            display.nidDISGUISE=nullID;display.tDISGUISE=0;
            wrapped=true;
            return disguise;
        }
        return base;
    }
}
