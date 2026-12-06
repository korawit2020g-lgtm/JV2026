#pragma once
// Builds only existing catalog commands from explicit choices. No game or network dependencies.
#include <string>
#include <vector>
#include <cctype>
#include <cstdlib>
#include <cmath>
#include <limits>

namespace GMConsoleChoice {
struct Param {
    std::string label;
    std::vector<std::string> options;
    bool optional, secret, numeric, touched;
    std::string value;
    unsigned group;
    Param() : optional(false), secret(false), numeric(false), touched(false), group(0) {}
};
// A suggestion is a choice, not a default: it is never applied until clicked.
// The UI can use labelKey for translated named choices; a null key means the
// numeric value should be shown with the name/unit of the current parameter.
struct Preset {
    std::string value;
    const char* labelKey;
    const char* descriptionKey;
    Preset(const char* v, const char* label = NULL, const char* desc = NULL)
        : value(v), labelKey(label), descriptionKey(desc) {}
};
class Model {
    std::string m_prefix;
    std::vector<Param> m_params;
    bool m_valid;
    enum Special { Normal, Point, AttackPoint, MobDel, Weather, MobDelEx } m_special;
    static bool Clean(const std::string& s, bool allowSpace) {
        if (s.empty() || s.size()>128) return false;
        for(size_t i=0;i<s.size();++i) {
            unsigned char c=(unsigned char)s[i];
            if(c<32 || c==127 || c=='"' || c==',' || c=='<' || c=='>' || (!allowSpace && std::isspace(c))) return false;
        }
        return true;
    }
    static bool IsNumeric(const std::string& s) {
        if(s.empty() || s.size()>20) return false;
        size_t i=0; if(s[i]=='-' || s[i]=='+') { if(++i==s.size()) return false; }
        bool digit=false,dot=false;
        for(;i<s.size();++i) { if(s[i]>='0' && s[i]<='9') digit=true; else if(s[i]=='.'&&!dot) dot=true; else return false; }
        if(!digit) return false;
        double n=std::strtod(s.c_str(),NULL);
        return n>=-2147483647.0 && n<=4294967295.0;
    }
    bool ValidNumber(const Param& p, const std::string& value) const {
        if (!IsNumeric(value)) return false;
        if (m_prefix=="/km" && (p.label=="amount" || p.label=="item-main" || p.label=="item-sub")) for(size_t k=0;k<value.size();++k) if(value[k]<'0' || value[k]>'9') return false;
        const bool coordinates=(m_special==Point || m_special==AttackPoint) && (p.label=="x" || p.label=="y" || p.label=="z");
        const bool floating=coordinates || p.label=="multiplier" || p.label=="zoom" ||
            ((p.label=="rate" || p.label=="exp-rate" || p.label=="item-rate") && m_prefix!="/event_ex_begin");
        if (!floating && value.find('.')!=std::string::npos) return false;
        double n=std::strtod(value.c_str(),NULL);
        if (!coordinates && n<0) return false;
        if (!(m_prefix=="/km" && p.label=="amount") && n>2147483647.0) return false;
        if ((p.label.find("-main")!=std::string::npos || p.label.find("-sub")!=std::string::npos ||
             p.label=="target-level" || p.label=="first-level" || p.label=="last-level" ||
             p.label=="level" || (p.label=="amount" && m_prefix!="/km") || p.label=="range") && n>65535) return false;
        if ((m_prefix=="/m2mp" || m_prefix=="/mob_gen" || m_prefix=="/mob_gen_ex") && (p.label=="x" || p.label=="y") && n>65535) return false;
        if (p.label=="hour" && n>23) return false;
        if (p.label=="month" && (n<1 || n>12)) return false;
        if (m_prefix=="/km" && p.label=="amount" && n<1) return false;
        if ((m_prefix=="bot spawn" || m_prefix=="bot quick") && p.label=="amount" && (n<1 || n>100)) return false;
        if (m_prefix=="bot spawn" && p.label=="class-index" && n>15) return false;
        if (m_prefix=="/event_ex_begin" && p.label=="rate" && (n<1 || n>50)) return false;
        return true;
    }
    static bool TextArg(const std::string& label) {
        return label=="password" || label=="character-name" || label=="account-name" || label=="reason" || label=="message" || label=="level-file" || label=="name|off" || label=="character-name|off";
    }
    void Add(const std::string& label,bool optional,unsigned group) {
        Param p; p.label=label; p.optional=optional; p.group=group; p.secret=label=="password";
        p.numeric=!TextArg(label);
        if(label=="character-name|off" || label=="name|off") { p.numeric=false; }
        else if(label=="type-0-or-1" || label=="this-channel-0-or-1") { p.options.push_back("0"); p.options.push_back("1"); p.numeric=false; }
        else if(label=="1..8") { for(char c='1';c<='8';++c) p.options.push_back(std::string(1,c)); p.numeric=false; }
        else if(label.find('|')!=std::string::npos) {
            size_t pos=0; while(pos<label.size()) {size_t end=label.find('|',pos); p.options.push_back(label.substr(pos,end==std::string::npos?std::string::npos:end-pos)); if(end==std::string::npos) break; pos=end+1;} p.numeric=false;
        }
        m_params.push_back(p);
    }
    void Choice(const char* label,const char* a,const char* b) { Add(label,false,0); Param& p=m_params.back(); p.numeric=false; p.options.push_back(a); p.options.push_back(b); }
public:
    Model():m_valid(false),m_special(Normal) {}
    ~Model() { ClearSensitive(); }
    void ClearSensitive() {
        for(size_t i=0;i<m_params.size();++i) if(m_params[i].secret) {
            std::string& v=m_params[i].value;
            if(!v.empty()) {volatile char* b=&v[0];for(size_t j=0;j<v.size();++j)b[j]=0;}
            v.clear();m_params[i].touched=false;
        }
    }
    bool Reset(const char* syntax) {
        ClearSensitive(); m_params.clear(); m_prefix.clear(); m_valid=false; m_special=Normal;
        if(!syntax || !*syntax) return false;
        std::string s(syntax);
        size_t first=s.find_first_of("<[");
        m_prefix=s.substr(0,first);
        while(!m_prefix.empty() && m_prefix[m_prefix.size()-1]==' ') m_prefix.erase(m_prefix.size()-1);
        if(m_prefix.empty()) return false;
        if(m_prefix=="bot point" || m_prefix=="bot attackpoint") {
            m_special=m_prefix=="bot point"?Point:AttackPoint;
            Choice("point-mode","here","coordinates");
            if(m_special==Point) {Add("map-main",true,1); Add("map-sub",true,1);}
            Add("x",true,1); Add("y",true,1); Add("z",true,1);
            m_valid=true; return true;
        }
        if(m_prefix=="/mob_del") {
            m_special=MobDel; Add("mob-delete-mode",false,0); Param& p=m_params.back(); p.numeric=false;
            p.options.push_back("all");p.options.push_back("0");p.options.push_back("1");p.options.push_back("specific");
            Add("mob-main",true,1);Add("mob-sub",true,1);m_valid=true;return true;
        }
        if(m_prefix=="/weather") m_special=Weather;
        if(m_prefix=="/mob_del_ex") m_special=MobDelEx;
        if(first==std::string::npos) { m_valid=true; return true; }
        unsigned depth=0,nextGroup=0,currentGroup=0;
        for(size_t i=first;i<s.size();) {
            if(s[i]==' ') {++i;continue;}
            if(s[i]=='[') {if(depth++==0) currentGroup=++nextGroup; ++i;continue;}
            if(s[i]==']') {if(depth==0) return false; --depth; ++i;continue;}
            if(s[i]!='<') return false;
            size_t end=s.find('>',i+1); if(end==std::string::npos || end==i+1) return false;
            Add(s.substr(i+1,end-i-1),depth>0,depth>0?currentGroup:0); i=end+1;
        }
        if(depth!=0) return false;
        if(m_special==MobDelEx && m_params.size()==5) {
            Param& p=m_params[4]; p.label="all-channels";p.numeric=false;p.options.clear();p.options.push_back("all");
        }
        if(m_prefix=="/km") for(size_t i=0;i<m_params.size();++i) if(m_params[i].secret) {m_params[i].value="2";m_params[i].touched=true;}
        m_valid=true; return true;
    }
    size_t Count() const {return m_params.size();}
    const Param& Get(size_t i) const {return m_params.at(i);}
    std::vector<Preset> Presets(size_t i, unsigned maxLevel = 0) const {
        std::vector<Preset> out;
        if (!m_valid || i>=m_params.size() || !Applicable(i)) return out;
        const Param& p=m_params[i];
        // Special named values are offered alongside free entry, not added to
        // Param::options, which would accidentally restrict custom values.
        if(p.label=="name|off" || p.label=="character-name|off") {
            out.push_back(Preset("off", "TH_GMC_CHOICE_OPT_005")); return out;
        }
        if(!p.options.empty()) {
            for(size_t n=0;n<p.options.size();++n)
                if(IsOptionAllowed(i,p.options[n])) out.push_back(Preset(p.options[n].c_str()));
            return out;
        }
        if(m_prefix=="bot spawn" && p.label=="class-index") {
            static const char* values[]={"0","1","2","3","4","5","6","7","8","9","10","11","12","13","14","15"};
            static const char* labels[]={"TH_GMC_PRESET_CLASS_00","TH_GMC_PRESET_CLASS_01","TH_GMC_PRESET_CLASS_02","TH_GMC_PRESET_CLASS_03",
                "TH_GMC_PRESET_CLASS_04","TH_GMC_PRESET_CLASS_05","TH_GMC_PRESET_CLASS_06","TH_GMC_PRESET_CLASS_07",
                "TH_GMC_PRESET_CLASS_08","TH_GMC_PRESET_CLASS_09","TH_GMC_PRESET_CLASS_10","TH_GMC_PRESET_CLASS_11",
                "TH_GMC_PRESET_CLASS_12","TH_GMC_PRESET_CLASS_13","TH_GMC_PRESET_CLASS_14","TH_GMC_PRESET_CLASS_15"};
            for(size_t n=0;n<16;++n) out.push_back(Preset(values[n],labels[n]));
            return out;
        }
        if(m_prefix=="bot spawn" && p.label=="school") {
            out.push_back(Preset("0","TH_GMC_PRESET_SCHOOL_00"));
            out.push_back(Preset("1","TH_GMC_PRESET_SCHOOL_01"));
            out.push_back(Preset("2","TH_GMC_PRESET_SCHOOL_02"));
            return out;
        }
        if(!p.numeric || p.secret) return out;
        const char* const* values=NULL; size_t count=0;
        static const char* amount[]={"1","2","5","10","20","50","100"};
        static const char* statAmount[]={"1","5","10"};
        static const char* itemAmount[]={"1","5","10","50","100","999","1000"};
        static const char* levels[]={"1","7","10","30","50","100","150","200","250","300"};
        static const char* rates[]={"1","2","3","5","10","20","50"};
        static const char* multipliers[]={"1","1.5","2","3","5","10"};
        static const char* minutes[]={"1","5","10","15","30","60","120"};
        static const char* seconds[]={"10","30","60","300","600","1800","3600"};
        static const char* hours[]={"0","6","12","18","23"};
        static const char* months[]={"1","2","3","4","5","6","7","8","9","10","11","12"};
        static const char* ranges[]={"0","10","50","100","200","500"};
#define GMC_PRESET_ARRAY(a) do { values=(a); count=sizeof(a)/sizeof((a)[0]); } while (0)
        if(p.label=="amount") {
            if(m_prefix=="/km") GMC_PRESET_ARRAY(itemAmount);
            else if(m_prefix=="/get_stats" || m_prefix=="/get_statpoint" || m_prefix=="/get_skillpoint") GMC_PRESET_ARRAY(statAmount);
            else GMC_PRESET_ARRAY(amount);
        }
        else if(p.label=="level" || p.label=="target-level" || p.label=="first-level" || p.label=="last-level") GMC_PRESET_ARRAY(levels);
        else if(p.label=="rate" && (m_prefix=="/eventexp_begin" || m_prefix=="/eventitem_begin" || m_prefix=="/eventmoney_begin")) GMC_PRESET_ARRAY(multipliers);
        else if(p.label=="rate" || p.label=="exp-rate" || p.label=="item-rate") GMC_PRESET_ARRAY(rates);
        else if(p.label=="multiplier") GMC_PRESET_ARRAY(multipliers);
        else if(p.label=="minutes" || p.label=="event-minutes") GMC_PRESET_ARRAY(minutes);
        else if(p.label=="seconds") GMC_PRESET_ARRAY(seconds);
        else if(p.label=="hour") GMC_PRESET_ARRAY(hours);
        else if(p.label=="month") GMC_PRESET_ARRAY(months);
        else if(p.label=="range") GMC_PRESET_ARRAY(ranges);
#undef GMC_PRESET_ARRAY
        for(size_t n=0;n<count;++n) {
            if((p.label=="level" || p.label=="target-level" || p.label=="first-level" || p.label=="last-level") &&
               std::strtoul(values[n],NULL,10) > (maxLevel ? maxLevel : 1u)) continue;
            if(ValidNumber(p,values[n])) out.push_back(Preset(values[n]));
        }
        return out;
    }
    bool Applicable(size_t i) const {
        if (!m_valid || i>=m_params.size()) return false;
        if (m_prefix=="/km" && m_params[i].secret) return false;
        if ((m_special==Point || m_special==AttackPoint) && i>0) return m_params[0].value=="coordinates";
        if (m_special==MobDel && i>0) return m_params[0].value=="specific";
        if (m_special==Weather && i==3 && m_params[0].value=="clear") return false;
        const Param& p=m_params[i];
        if(p.optional && p.group) for(size_t j=0;j<i;++j)
            if(m_params[j].optional && m_params[j].group==p.group && m_params[j].touched && m_params[j].value.empty()) return false;
        return true;
    }
    bool Required(size_t i) const {
        if(!Applicable(i)) return false;
        if(!m_params[i].optional) return true;
        if((m_special==Point || m_special==AttackPoint || m_special==MobDel) && i>0) return true;
        const Param& p=m_params[i];
        if(p.group) for(size_t j=0;j<i;++j)
            if(m_params[j].optional && m_params[j].group==p.group && !m_params[j].value.empty()) return true;
        return false;
    }
    bool IsOptionAllowed(size_t i,const std::string& value) const {
        if(!m_valid || i>=m_params.size()) return false;
        if(m_prefix=="/pvp" && i==1 && m_params[0].value=="cw" && (value=="register" || value=="reward")) return false;
        return true;
    }
    bool Set(size_t i,const std::string& value) {
        if(!m_valid || i>=m_params.size()) return false;
        Param& p=m_params[i];
        if(value.empty()) {
            if(Required(i)) return false;
            p.value.clear(); p.touched=true;
            if(p.group) for(size_t j=i+1;j<m_params.size();++j) if(m_params[j].group==p.group) {m_params[j].value.clear();m_params[j].touched=false;}
            return true;
        }
        if(!Applicable(i) || !IsOptionAllowed(i,value)) return false;
        bool spaced=p.label=="message" || p.label=="reason";
        if(!Clean(value,spaced)) return false;
        if(!p.options.empty()) {bool found=false;for(size_t n=0;n<p.options.size();++n) if(p.options[n]==value) found=true; if(!found) return false;}
        else if(p.numeric && !ValidNumber(p,value)) return false;
        p.value=value;p.touched=true;
        if(i==0 && (((m_special==Point || m_special==AttackPoint) && value=="here") || (m_special==MobDel && value!="specific")))
            for(size_t j=1;j<m_params.size();++j) {m_params[j].value.clear();m_params[j].touched=false;}
        if(i==0 && m_special==Weather && value=="clear" && m_params.size()==4) {m_params[3].value.clear();m_params[3].touched=false;}
        if(i==0 && m_prefix=="/pvp" && value=="cw" && m_params.size()==2 && !IsOptionAllowed(1,m_params[1].value)) {m_params[1].value.clear();m_params[1].touched=false;}
        return true;
    }
    // A selected real map/item consists of both native-ID halves. Validate on
    // a temporary model so a failure never leaves a mismatched pair behind.
    bool SetNativeIdPair(size_t first,const std::string& mainId,const std::string& subId) {
        if (!m_valid || first+1>=m_params.size()) return false;
        const std::string& a=m_params[first].label;
        const std::string& b=m_params[first+1].label;
        if (!((a=="map-main" && b=="map-sub") || (a=="item-main" && b=="item-sub") ||
              (a=="mob-main" && b=="mob-sub") || (a=="crow-main" && b=="crow-sub") ||
              (a=="skill-main" && b=="skill-sub") || (a=="reward-main" && b=="reward-sub"))) return false;
        Model candidate(*this);
        if (!candidate.Set(first,mainId) || !candidate.Set(first+1,subId)) return false;
        m_params.swap(candidate.m_params);
        return true;
    }
    bool Build(std::string& command) const {
        command.clear(); if(!m_valid) return false;
        if(m_prefix=="/pvp" && m_params.size()==2 && m_params[0].value=="cw" && (m_params[1].value=="register" || m_params[1].value=="reward")) return false;
        for(size_t i=0;i<m_params.size();++i) if(!m_params[i].optional && m_params[i].value.empty()) return false;
        if(m_special==Point || m_special==AttackPoint) {
            bool here=m_params[0].value=="here";
            for(size_t i=1;i<m_params.size();++i) if(here?!m_params[i].value.empty():m_params[i].value.empty()) return false;
        } else if(m_special==MobDel) {
            bool specific=m_params[0].value=="specific";
            if(specific?(m_params[1].value.empty()||m_params[2].value.empty()):(!m_params[1].value.empty()||!m_params[2].value.empty())) return false;
        } else if(m_special==Weather) {
            if(m_params.size()!=4) return false;
            bool a=!m_params[1].value.empty(),b=!m_params[2].value.empty(),c=!m_params[3].value.empty();
            if(a!=b || (c&&!a)) return false;
            if(a && ((m_params[0].value=="clear") ? c : !c)) return false;
        } else {
            for(size_t i=0;i<m_params.size();++i) if(m_params[i].optional && m_params[i].group) {
                bool present=!m_params[i].value.empty();
                for(size_t j=i+1;j<m_params.size();++j) if(m_params[j].optional && m_params[j].group==m_params[i].group && present!=!m_params[j].value.empty()) return false;
            }
        }
        command=m_prefix;
        for(size_t i=0;i<m_params.size();++i) {
            std::string val=m_params[i].value;
            if(val.empty()) continue;
            if(m_special==Point || m_special==AttackPoint) {if(i==0 && val=="coordinates") continue;}
            if(m_special==MobDel && i==0) {if(val=="all" || val=="specific") continue;}
            if(m_special==MobDelEx && i==4) val="0"; // Legacy server ignores this value: UI must say ALL channels.
            command+=' ';
            if(m_params[i].label=="reason" && val.find(' ')!=std::string::npos) command+='"'+val+'"';
            else command+=val;
        }
        if(command.size()>=256) {command.clear();return false;}
        return true;
    }
    std::string Preview() const {
        if (!m_valid) return "";
        std::string cmd = m_prefix;
        for (size_t i = 0; i < m_params.size(); ++i) {
            const std::string& val = m_params[i].value;
            if (val.empty()) continue;
            if ((m_special == Point || m_special == AttackPoint) && i == 0 && val == "coordinates") continue;
            if (m_special == MobDel && i == 0 && (val == "all" || val == "specific")) continue;
            cmd += ' ';
            if (m_params[i].label == "reason" && val.find(' ') != std::string::npos) cmd += '"' + val + '"';
            else cmd += val;
        }
        if (!m_params.empty() && cmd.size() + 1 < 256) cmd += ' ';
        return cmd;
    }
};
}
