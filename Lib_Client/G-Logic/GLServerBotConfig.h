#pragma once

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>
#include "./GLCharDefine.h"
#include "../../Lib_Engine/Core/NSRPath.h"

struct SBotEquipSet
{
    std::map<unsigned, SNATIVEID> items;
};

struct SBotPresetBucket
{
    unsigned classIndex;
    unsigned minLevel;
    unsigned maxLevel;
    std::vector<SBotEquipSet> sets;
    SBotPresetBucket() : classIndex(0), minLevel(1), maxLevel(999) {}
};

struct SBotShopEntry
{
    SNATIVEID itemID;
    LONGLONG price;
    unsigned stock; // 0 = unlimited
    SBotShopEntry() : itemID(NATIVEID_NULL()), price(0), stock(0) {}
};

class GLServerBotConfig
{
public:
    unsigned maxBots;
    float spawnRadius;
    float leashRadius;
    float reviveDelayMin;
    float reviveDelayMax;
    std::vector<std::string> names;
    std::vector<SBotPresetBucket> presets;
    std::vector<std::string> shopTitles;
    std::vector<SBotShopEntry> shopItems;

    static GLServerBotConfig& GetInstance()
    {
        static GLServerBotConfig inst;
        return inst;
    }

    void EnsureLoaded()
    {
        if (!m_loaded) Reload();
    }

    void Reload()
    {
        m_loaded = true;
        maxBots = 100;
        spawnRadius = 30.0f;
        leashRadius = 60.0f;
        reviveDelayMin = 3.0f;
        reviveDelayMax = 5.0f;
        names.clear();
        presets.clear();
        shopTitles.clear();
        shopItems.clear();

        const std::string base = BaseDir();
        LoadNames(base + "bot_names.txt");
        LoadPresets(base + "bot_presets.ini");
        LoadShop(base + "bot_shop.ini");

        if (names.empty()) FillDefaultNames();
        if (shopTitles.empty())
        {
            shopTitles.push_back("Bot Shop");
            shopTitles.push_back("Supply Store");
            shopTitles.push_back("Potion & Scroll");
        }
    }

    std::string BaseDir() const
    {
        std::string dir = RPATH::getDataGLogicServerPath();
        if (!dir.empty() && dir.back() != '\\' && dir.back() != '/') dir.push_back('\\');
        return dir;
    }

    std::string PickUniqueName(const std::set<std::string>& used) const
    {
        if (!names.empty())
        {
            const size_t start = static_cast<size_t>(rand()) % names.size();
            for (size_t i = 0; i < names.size(); ++i)
            {
                const std::string& cand = names[(start + i) % names.size()];
                if (used.find(cand) == used.end()) return cand;
            }
            const std::string& base = names[start];
            for (unsigned suffix = 10; suffix < 9999; ++suffix)
            {
                char buf[32] = {0};
                _snprintf_s(buf, sizeof(buf), _TRUNCATE, "%.11s%u", base.c_str(), suffix);
                std::string cand(buf);
                if (used.find(cand) == used.end()) return cand;
            }
        }
        for (unsigned n = 1; n < 99999; ++n)
        {
            char buf[32] = {0};
            _snprintf_s(buf, sizeof(buf), _TRUNCATE, "Player%04u", n);
            std::string cand(buf);
            if (used.find(cand) == used.end()) return cand;
        }
        return "Player9999";
    }

    const SBotEquipSet* PickEquipSet(unsigned classIndex, unsigned level) const
    {
        std::vector<const SBotEquipSet*> matches;
        for (size_t i = 0; i < presets.size(); ++i)
        {
            const SBotPresetBucket& b = presets[i];
            if (b.classIndex == classIndex && level >= b.minLevel && level <= b.maxLevel)
            {
                for (size_t s = 0; s < b.sets.size(); ++s) matches.push_back(&b.sets[s]);
            }
        }
        if (matches.empty()) return NULL;
        return matches[static_cast<size_t>(rand()) % matches.size()];
    }

    bool IsUnlimitedShopItem(SNATIVEID id) const
    {
        for (size_t i = 0; i < shopItems.size(); ++i)
            if (shopItems[i].itemID == id && shopItems[i].stock == 0) return true;
        return false;
    }

private:
    bool m_loaded;
    GLServerBotConfig()
        : maxBots(100), spawnRadius(30.0f), leashRadius(60.0f),
          reviveDelayMin(3.0f), reviveDelayMax(5.0f), m_loaded(false) {}

    static std::string Trim(const std::string& s)
    {
        size_t a = 0;
        while (a < s.size() && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r' || s[a] == '\n')) ++a;
        size_t b = s.size();
        while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r' || s[b - 1] == '\n')) --b;
        return s.substr(a, b - a);
    }

    static std::string Upper(std::string s)
    {
        for (size_t i = 0; i < s.size(); ++i) s[i] = static_cast<char>(toupper(static_cast<unsigned char>(s[i])));
        return s;
    }

    static bool ParseSlot(const std::string& token, unsigned& slot)
    {
        const std::string u = Upper(Trim(token));
        if (u.empty()) return false;
        if (u == "HEAD" || u == "HEADGEAR") { slot = SLOT_HEADGEAR; return true; }
        if (u == "UPPER") { slot = SLOT_UPPER; return true; }
        if (u == "LOWER") { slot = SLOT_LOWER; return true; }
        if (u == "HAND") { slot = SLOT_HAND; return true; }
        if (u == "FOOT") { slot = SLOT_FOOT; return true; }
        if (u == "WEAPON" || u == "RHAND") { slot = SLOT_RHAND; return true; }
        if (u == "LHAND") { slot = SLOT_LHAND; return true; }
        if (u == "NECK") { slot = SLOT_NECK; return true; }
        if (u == "WRIST") { slot = SLOT_WRIST; return true; }
        if (u == "RFINGER") { slot = SLOT_RFINGER; return true; }
        if (u == "LFINGER") { slot = SLOT_LFINGER; return true; }
        if (u == "VEHICLE") { slot = SLOT_VEHICLE; return true; }
        if (u == "WING") { slot = SLOT_WING; return true; }
        char* end = NULL;
        const unsigned long n = strtoul(u.c_str(), &end, 10);
        if (end && !*end && n < SLOT_NSIZE_S_2) { slot = static_cast<unsigned>(n); return true; }
        return false;
    }

    static bool ParsePair(const std::string& text, WORD& mid, WORD& sid)
    {
        const size_t comma = text.find(',');
        if (comma == std::string::npos) return false;
        const int a = atoi(Trim(text.substr(0, comma)).c_str());
        const int b = atoi(Trim(text.substr(comma + 1)).c_str());
        if (a < 0 || a > 65534 || b < 0 || b > 65534) return false;
        mid = static_cast<WORD>(a);
        sid = static_cast<WORD>(b);
        return true;
    }

    void FillDefaultNames()
    {
        static const char* defaults[] = {
            "KiraKun", "NekoChan", "SoraTH", "ZedMaster", "MomoXD",
            "DarkBlade", "IceQueen", "ShadowRun", "PoomZaa", "MintyCute",
            "BankKung", "FirstStep", "BossKiller", "NoobPro", "LuckyStar",
            "RedPhoenix", "BlueWolf", "SkyWalker", "RainDrop", "SunShine",
            "TeeZaa", "AomSin", "NongMay", "PeeKeng", "JameBond",
            "FuryX", "Valkyrie", "TitanTH", "ZeroCool", "LunaMoon"
        };
        for (size_t i = 0; i < _countof(defaults); ++i) names.push_back(defaults[i]);
    }

    void LoadNames(const std::string& path)
    {
        std::ifstream in(path.c_str());
        if (!in.is_open()) return;
        std::string line;
        while (std::getline(in, line))
        {
            if (line.size() >= 3 && (unsigned char)line[0] == 0xEF && (unsigned char)line[1] == 0xBB && (unsigned char)line[2] == 0xBF)
                line.erase(0, 3);
            line = Trim(line);
            if (line.empty() || line[0] == '#' || line[0] == ';') continue;
            if (line.size() > 16) line.resize(16);
            names.push_back(line);
        }
    }

    void LoadPresets(const std::string& path)
    {
        std::ifstream in(path.c_str());
        if (!in.is_open()) return;
        std::string line, section;
        SBotPresetBucket* currentBucket = NULL;
        while (std::getline(in, line))
        {
            const size_t comment = line.find('#');
            if (comment != std::string::npos) line.erase(comment);
            line = Trim(line);
            if (line.empty() || line[0] == ';') continue;
            if (line.front() == '[' && line.back() == ']')
            {
                section = Upper(Trim(line.substr(1, line.size() - 2)));
                currentBucket = NULL;
                if (section.compare(0, 6, "CLASS_") == 0)
                {
                    unsigned cls = 0, minLv = 1, maxLv = 999;
                    if (sscanf_s(section.c_str(), "CLASS_%u_%u_%u", &cls, &minLv, &maxLv) == 3 &&
                        cls < GLCI_NUM_8CLASS && minLv <= maxLv)
                    {
                        SBotPresetBucket bucket;
                        bucket.classIndex = cls;
                        bucket.minLevel = minLv;
                        bucket.maxLevel = maxLv;
                        presets.push_back(bucket);
                        currentBucket = &presets.back();
                    }
                }
                continue;
            }
            const size_t eq = line.find('=');
            if (eq == std::string::npos) continue;
            const std::string key = Upper(Trim(line.substr(0, eq)));
            const std::string val = Trim(line.substr(eq + 1));
            if (section == "GENERAL")
            {
                if (key == "MAXBOTS") { int v = atoi(val.c_str()); if (v >= 1 && v <= 100) maxBots = static_cast<unsigned>(v); else if (v > 100) maxBots = 100; }
                else if (key == "SPAWNRADIUS") { float v = static_cast<float>(atof(val.c_str())); if (v >= 5.0f && v <= 150.0f) spawnRadius = v; }
                else if (key == "LEASHRADIUS") { float v = static_cast<float>(atof(val.c_str())); if (v >= 15.0f && v <= 300.0f) leashRadius = v; }
                else if (key == "REVIVEDELAYMIN") { float v = static_cast<float>(atof(val.c_str())); if (v >= 1.0f && v <= 60.0f) reviveDelayMin = v; }
                else if (key == "REVIVEDELAYMAX") { float v = static_cast<float>(atof(val.c_str())); if (v >= 1.0f && v <= 60.0f) reviveDelayMax = v; }
            }
            else if (currentBucket && key.compare(0, 3, "SET") == 0)
            {
                SBotEquipSet set;
                std::istringstream ss(val);
                std::string part;
                while (std::getline(ss, part, ';'))
                {
                    part = Trim(part);
                    const size_t colon = part.find(':');
                    if (colon == std::string::npos) continue;
                    unsigned slot = 0;
                    WORD mid = 0, sid = 0;
                    if (ParseSlot(part.substr(0, colon), slot) && ParsePair(part.substr(colon + 1), mid, sid))
                        set.items[slot] = SNATIVEID(mid, sid);
                }
                if (!set.items.empty()) currentBucket->sets.push_back(set);
            }
        }
        if (reviveDelayMax < reviveDelayMin) reviveDelayMax = reviveDelayMin;
    }

    void LoadShop(const std::string& path)
    {
        std::ifstream in(path.c_str());
        if (!in.is_open()) return;
        std::string line;
        while (std::getline(in, line))
        {
            const size_t comment = line.find('#');
            if (comment != std::string::npos) line.erase(comment);
            line = Trim(line);
            if (line.empty() || line[0] == ';' || line[0] == '[') continue;
            const size_t eq = line.find('=');
            if (eq == std::string::npos) continue;
            const std::string key = Upper(Trim(line.substr(0, eq)));
            const std::string val = Trim(line.substr(eq + 1));
            if (key == "TITLES")
            {
                std::istringstream ss(val);
                std::string t;
                while (std::getline(ss, t, '|'))
                {
                    t = Trim(t);
                    if (!t.empty()) shopTitles.push_back(t);
                }
            }
            else if (key.compare(0, 4, "ITEM") == 0)
            {
                SBotShopEntry entry;
                std::istringstream ss(val);
                std::string part;
                bool first = true;
                while (std::getline(ss, part, ';'))
                {
                    part = Trim(part);
                    if (first)
                    {
                        first = false;
                        WORD mid = 0, sid = 0;
                        if (!ParsePair(part, mid, sid)) { entry.itemID = NATIVEID_NULL(); break; }
                        entry.itemID = SNATIVEID(mid, sid);
                        continue;
                    }
                    const size_t peq = part.find('=');
                    if (peq == std::string::npos) continue;
                    const std::string pk = Upper(Trim(part.substr(0, peq)));
                    const std::string pv = Trim(part.substr(peq + 1));
                    if (pk == "PRICE") entry.price = _atoi64(pv.c_str());
                    else if (pk == "STOCK") { int sv = atoi(pv.c_str()); entry.stock = (sv > 0) ? static_cast<unsigned>(sv) : 0u; }
                }
                if (entry.itemID.IsValidNativeID() && entry.price > 0) shopItems.push_back(entry);
            }
        }
    }
};
