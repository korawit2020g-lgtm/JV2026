#pragma once

// Main-thread snapshots for GM Console selectors. The item table can contain
// millions of empty slots, so scanning is bounded and continues from the last
// cursor on successive updates. Names and IDs are copied, never live pointers.
#include <string>
#include <vector>
#include <cstring>

namespace GMConsoleData {
struct Entry {
    unsigned short mainId;
    unsigned short subId;
    std::string name;
    int kind; // Crow entries preserve the real EMCROW kind; other entries use -1.
    Entry(unsigned short mainValue,unsigned short subValue,const char* label,int dataKind=-1)
        : mainId(mainValue),subId(subValue),name(label ? label : ""),kind(dataKind) {}
};

class Cache {
    std::vector<Entry> m_maps;
    std::vector<Entry> m_items;
    std::vector<Entry> m_skills;
    std::vector<Entry> m_crow;
    unsigned long m_cursor;
    unsigned long m_skillCursor,m_crowCursor;
    unsigned m_skillMainCount;
    bool m_itemsStarted;
    bool m_itemsUnavailable;
    bool m_skillsStarted,m_crowStarted,m_crowUnavailable;
public:
    Cache() : m_cursor(0),m_skillCursor(0),m_crowCursor(0),m_skillMainCount(0),
        m_itemsStarted(false),m_itemsUnavailable(false),m_skillsStarted(false),
        m_crowStarted(false),m_crowUnavailable(false) {}

    template<class MapList> void LoadMaps(MapList& source) {
        std::vector<Entry> fresh;
        typename MapList::FIELDMAP& list=source.GetMapList();
        for(typename MapList::FIELDMAP::const_iterator it=list.begin();it!=list.end();++it) {
            const auto& node=it->second;
            if (!node.bUsed || node.strMapName.empty()) continue;
            fresh.push_back(Entry(node.sNativeID.wMainID,node.sNativeID.wSubID,node.strMapName.c_str()));
        }
        m_maps.swap(fresh);
    }
    const std::vector<Entry>& Maps() const { return m_maps; }

    void StartItems() {
        // Calling this while already scanning never restarts the scan.
        if (!m_itemsStarted) { m_items.clear();m_cursor=0;m_itemsStarted=true;m_itemsUnavailable=false; }
    }
    void ResetItems() { m_items.clear();m_cursor=0;m_itemsStarted=false;m_itemsUnavailable=false; }
    bool ItemsStarted() const {return m_itemsStarted;}
    bool ItemsUnavailable() const {return m_itemsUnavailable;}
    const std::vector<Entry>& Items() const {return m_items;}
    unsigned long ItemCursor() const {return m_cursor;}

    template<class ItemMan> bool ItemsReady() const {
        const unsigned long total=static_cast<unsigned long>(ItemMan::MAX_MID)*ItemMan::MAX_SID;
        return m_itemsStarted && !m_itemsUnavailable && m_cursor>=total;
    }
    template<class ItemMan> void UpdateItems(ItemMan& source,unsigned budget=8192) {
        if (!m_itemsStarted || ItemsReady<ItemMan>() || !budget) return;
        if (!source.ValidTable()) {m_itemsUnavailable=true;return;}
        m_itemsUnavailable=false;
        const unsigned long total=static_cast<unsigned long>(ItemMan::MAX_MID)*ItemMan::MAX_SID;
        while (budget-- && m_cursor<total) {
            const unsigned short mid=static_cast<unsigned short>(m_cursor/ItemMan::MAX_SID);
            const unsigned short sid=static_cast<unsigned short>(m_cursor%ItemMan::MAX_SID);
            ++m_cursor;
            auto* item=source.GetItem(mid,sid);
            if (!item) continue;
            const char* name=item->GetName();
            if (name && *name) m_items.push_back(Entry(mid,sid,name));
        }
    }
    template<class ItemMan> bool ResolveItem(ItemMan& source,const Entry& entry) const {
        if (!source.ValidTable()) return false;
        auto* item=source.GetItem(entry.mainId,entry.subId);
        if (!item) return false;
        const char* name=item->GetName();
        return name && *name && entry.name==name;
    }

    // Skill tables are initialized by the game's static manager and bounded by
    // the actual EMSKILLCLASS_NSIZE supplied by the caller.
    void StartSkills(unsigned mainCount) {
        if (!m_skillsStarted && mainCount && mainCount<=65535u) {
            m_skills.clear();m_skillCursor=0;m_skillMainCount=mainCount;m_skillsStarted=true;
        }
    }
    void ResetSkills() {m_skills.clear();m_skillCursor=0;m_skillMainCount=0;m_skillsStarted=false;}
    bool SkillsStarted() const {return m_skillsStarted;}
    unsigned long SkillCursor() const {return m_skillCursor;}
    const std::vector<Entry>& Skills() const {return m_skills;}
    template<class SkillMan> bool SkillsReady() const {
        return m_skillsStarted && m_skillCursor>=static_cast<unsigned long>(m_skillMainCount)*SkillMan::MAX_CLASSSKILL;
    }
    template<class SkillMan> void UpdateSkills(SkillMan& source,unsigned budget=8192) {
        if(!m_skillsStarted || SkillsReady<SkillMan>() || !budget) return;
        const unsigned long total=static_cast<unsigned long>(m_skillMainCount)*SkillMan::MAX_CLASSSKILL;
        while(budget-- && m_skillCursor<total) {
            const unsigned short mid=static_cast<unsigned short>(m_skillCursor/SkillMan::MAX_CLASSSKILL);
            const unsigned short sid=static_cast<unsigned short>(m_skillCursor%SkillMan::MAX_CLASSSKILL);
            ++m_skillCursor;
            auto* skill=source.GetData(mid,sid);
            if(!skill) continue;
            const char* name=skill->GetName();
            if(name && *name) m_skills.push_back(Entry(mid,sid,name));
        }
    }
    template<class SkillMan> bool ResolveSkill(SkillMan& source,const Entry& entry) const {
        if(!m_skillsStarted || entry.mainId>=m_skillMainCount || entry.subId>=SkillMan::MAX_CLASSSKILL) return false;
        auto* skill=source.GetData(entry.mainId,entry.subId);
        if(!skill) return false;
        const char* name=skill->GetName();
        return name && *name && entry.name==name;
    }

    void StartCrow() {if(!m_crowStarted){m_crow.clear();m_crowCursor=0;m_crowStarted=true;m_crowUnavailable=false;}}
    void ResetCrow() {m_crow.clear();m_crowCursor=0;m_crowStarted=false;m_crowUnavailable=false;}
    bool CrowStarted() const {return m_crowStarted;}
    bool CrowUnavailable() const {return m_crowUnavailable;}
    unsigned long CrowCursor() const {return m_crowCursor;}
    const std::vector<Entry>& Crow() const {return m_crow;}
    template<class CrowMan> bool CrowReady() const {
        return m_crowStarted && !m_crowUnavailable &&
            m_crowCursor>=static_cast<unsigned long>(CrowMan::MAX_CROW_MID)*CrowMan::MAX_CROW_SID;
    }
    template<class CrowMan> void UpdateCrow(CrowMan& source,unsigned budget=8192) {
        if(!m_crowStarted || CrowReady<CrowMan>() || !budget) return;
        // GetCrowData dereferences its backing array without a null check.
        if(!source.ValidTable()) {m_crowUnavailable=true;return;}
        m_crowUnavailable=false;
        const unsigned long total=static_cast<unsigned long>(CrowMan::MAX_CROW_MID)*CrowMan::MAX_CROW_SID;
        while(budget-- && m_crowCursor<total) {
            const unsigned short mid=static_cast<unsigned short>(m_crowCursor/CrowMan::MAX_CROW_SID);
            const unsigned short sid=static_cast<unsigned short>(m_crowCursor%CrowMan::MAX_CROW_SID);
            ++m_crowCursor;
            auto* crow=source.GetCrowData(mid,sid);
            if(!crow) continue;
            const char* name=crow->GetName();
            if(name && *name) m_crow.push_back(Entry(mid,sid,name,static_cast<int>(crow->m_sBasic.m_emCrow)));
        }
    }
    template<class CrowMan> bool ResolveCrow(CrowMan& source,const Entry& entry) const {
        if(!source.ValidTable()) return false;
        auto* crow=source.GetCrowData(entry.mainId,entry.subId);
        if(!crow) return false;
        const char* name=crow->GetName();
        return name && *name && entry.name==name && entry.kind==static_cast<int>(crow->m_sBasic.m_emCrow);
    }
    template<class MapList> bool ResolveMap(MapList& source,const Entry& entry) const {
        typename MapList::FIELDMAP& list=source.GetMapList();
        for(typename MapList::FIELDMAP::const_iterator it=list.begin();it!=list.end();++it) {
            const auto& node=it->second;
            if (node.bUsed && node.sNativeID.wMainID==entry.mainId && node.sNativeID.wSubID==entry.subId &&
                node.strMapName==entry.name) return true;
        }
        return false;
    }
};
}
