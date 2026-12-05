#pragma once
#include <map>
#include "./GLAutoPilotClock.h"

// UI-only cache; server broadcasts authoritative state. Entries expire to avoid
// stale labels when an actor leaves view without a corresponding stop packet.
namespace GLAutoBotMarker {
struct Entry { DWORD character,map;ULONGLONG observed;Entry():character(0),map(0),observed(0){} };
inline std::map<DWORD,Entry>& Entries(){static std::map<DWORD,Entry> entries;return entries;}
inline void Forget(DWORD actor){Entries().erase(actor);}
inline void Clear(){Entries().clear();}
inline void Observe(DWORD actor,DWORD character,DWORD map,bool active){
 if(!character)return;if(!active){Forget(actor);return;}
 const ULONGLONG now=GLAutoBotClock::Milliseconds();auto& entries=Entries();
 for(auto i=entries.begin();i!=entries.end();){if(now-i->second.observed>12000)i=entries.erase(i);else ++i;}
 if(entries.size()>=4096&&entries.find(actor)==entries.end())return;
 Entry& entry=entries[actor];entry.character=character;entry.map=map;entry.observed=now;
}
inline bool Active(DWORD actor,DWORD character,DWORD map){
 auto& entries=Entries();auto it=entries.find(actor);if(it==entries.end())return false;
 if(GLAutoBotClock::Milliseconds()-it->second.observed>12000){entries.erase(it);return false;}
 return it->second.character==character&&it->second.map==map;
}
}
