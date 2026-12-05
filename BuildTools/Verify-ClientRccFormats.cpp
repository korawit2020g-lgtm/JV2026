#include "stdafx.h"
#include "G-Logic/GLItemMan.h"
#include "G-Logic/GLSkill.h"
#include "G-Logic/GLMapList.h"
#include "G-Logic/GLQuestMan.h"
#include "G-Logic/GLLevelHead.h"
#include "G-Logic/GLCrowData.h"
#include "NpcTalk/NpcDialogueSet.h"
#include "../Lib_Engine/Common/SerialMemory.h"
#include "../Lib_Engine/Common/Unzipper.h"
#include "../Lib_Engine/Common/GLTexFile.h"
#include "../Lib_Engine/G-Logic/GLogic.h"
#include "../Lib_Engine/GUInterface/InterfaceCfgXml.h"
#include "Verify-ClientRccEngineConsumers.h"
#include <algorithm>
#include <fstream>
#include <iomanip>
#include <memory>
#include <set>
#include <sstream>
#include <stdexcept>
#include <vector>
#include <bcrypt.h>
#pragma comment(lib,"bcrypt.lib")

static CWinApp application;
namespace
{
    void Need(bool good,const char* text) { if (!good) throw std::runtime_error(text); }
    std::string Quote(const std::string& text)
    {
        std::ostringstream out;out<<'"';
        for (unsigned char c:text) { if(c=='"'||c=='\\')out<<'\\'<<c;else if(c<32)out<<"\\u00"<<std::hex<<std::setw(2)<<std::setfill('0')<<unsigned(c)<<std::dec;else out<<c; }
        out<<'"';return out.str();
    }
    std::vector<std::string> Lines(const std::string& file)
    {
        std::ifstream input(file);Need(input.good(),"Fixture input list is missing");
        std::vector<std::string> rows;std::string row;
        while(std::getline(input,row)){if(!row.empty()&&row.back()=='\r')row.pop_back();if(!row.empty())rows.push_back(row);}
        return rows;
    }
    struct Fingerprint
    {
        std::vector<unsigned char> bytes;
        template<class T> void Add(T value) { const unsigned char* p=reinterpret_cast<const unsigned char*>(&value);bytes.insert(bytes.end(),p,p+sizeof(value)); }
        void Text(const std::string& value) { Add(static_cast<DWORD>(value.size()));bytes.insert(bytes.end(),value.begin(),value.end()); }
        std::string Finish() const
        {
            BCRYPT_ALG_HANDLE algorithm=NULL;BCRYPT_HASH_HANDLE hash=NULL;DWORD objectSize=0,used=0;
            Need(BCryptOpenAlgorithmProvider(&algorithm,BCRYPT_SHA256_ALGORITHM,NULL,0)>=0,"SHA256 provider failed");
            Need(BCryptGetProperty(algorithm,BCRYPT_OBJECT_LENGTH,reinterpret_cast<PUCHAR>(&objectSize),sizeof(objectSize),&used,0)>=0,"SHA256 object size failed");
            std::vector<unsigned char> object(objectSize);unsigned char digest[32];
            Need(BCryptCreateHash(algorithm,&hash,object.data(),objectSize,NULL,0,0)>=0,"SHA256 initialization failed");
            Need(bytes.size()<=ULONG_MAX && BCryptHashData(hash,const_cast<PUCHAR>(bytes.data()),static_cast<ULONG>(bytes.size()),0)>=0 && BCryptFinishHash(hash,digest,sizeof(digest),0)>=0,"SHA256 metadata hash failed");
            BCryptDestroyHash(hash);BCryptCloseAlgorithmProvider(algorithm,0);
            std::ostringstream result;for(unsigned char c:digest)result<<std::hex<<std::setw(2)<<std::setfill('0')<<unsigned(c);return result.str();
        }
    };
    struct AuditedText:gltexfile
    {
        void HashFlags(Fingerprint& hash) const { for(MAPFLAG::const_iterator i=m_mapFlags.begin();i!=m_mapFlags.end();++i){hash.Text(i->first);hash.Add(static_cast<DWORD>(i->second->size()));for(const std::string& value:*i->second)hash.Text(value);} }
    };
    void Separators(gltexfile& file){for(char c:std::string("\t ,{}[]()|"))file.reg_sep(c);}
    void LevelEncoding(basestream& stream,DWORD version)
    {
        if(version>=GLLevelFile::VERSION_BEFORE_ENCODE)stream.SetEncodeType(EMRCRYPT_BYTE_TYPE_OLD);
        if(version>=GLLevelFile::VERSION_ENCODE_BYTE_CRYPT)stream.SetEncodeType(EMRCRYPT_BYTE_TYPE_LEVEL_VER_1);
        if(version>=GLLevelFile::VERSION_ENCODE_BYTE_CRYPT2)stream.SetEncodeType(EMRCRYPT_BYTE_TYPE_LEVEL_VER_2);
        if(version>=GLLevelFile::VERSION_ENCODE_BYTE_CRYPT3)stream.SetEncodeType(EMRCRYPT_BYTE_TYPE_LEVEL_VER_3);
        if(version>=GLLevelFile::ENCODE_VER_BYTE_CRYPT_2021_LEVEL_V1)stream.SetEncodeType(EMRCRYPT_BYTE_TYPE_2021_LEVEL_V1);
    }
    bool SafeLevelHeaderBody(basestream& stream,DWORD version,DWORD bytes)
    {
        std::vector<unsigned char> body(bytes);if(bytes&&!stream.ReadBuffer(body.data(),bytes))return false;
        size_t offset=0;const unsigned strings=version==0x103?3:2;
        for(unsigned n=0;n<strings;++n){if(offset>body.size()||body.size()-offset<4)return false;DWORD size=0;memcpy(&size,body.data()+offset,4);offset+=4;if(size<1||size>body.size()-offset||body[offset+size-1]!=0)return false;offset+=size;}
        return offset<=body.size()&&body.size()-offset==8;
    }
}

int main(int argc,char** argv)
{
    try
    {
        Need(argc==6,"Expected runtimeRoot packedRoot loose|packed outputDirectory emptyFallbackRoot");
        Need(AfxWinInit(GetModuleHandle(NULL),NULL,GetCommandLine(),0)!=FALSE,"MFC initialization failed");
        CDebugSet::SetErrorParam_Version(FALSE,FALSE,"");
        CDebugSet::SetErrorParam_File(FALSE,FALSE,FALSE,FALSE,"");
        CDebugSet::SetErrorParam_Code(FALSE,FALSE,"");
        const std::string runtime=argv[1],stage=argv[2],mode=argv[3],outDir=argv[4],empty=argv[5];
        Need(mode=="loose"||mode=="packed","Unknown verification mode");const bool packed=mode=="packed";
        const std::string logic=(packed?empty:runtime)+"\\data\\glogic\\";
        const std::string archive=stage+"\\data\\glogic\\glogic.rcc";
        GLOGIC::SetPath(logic.c_str());GLOGIC::SetServerPath(((packed?empty:runtime)+"\\data\\glogic\\genitem\\").c_str());
        GLOGIC::bGLOGIC_ZIPFILE=packed?TRUE:FALSE;GLOGIC::bGLOGIC_PACKFILE=FALSE;GLOGIC::bENGLIB_ZIPFILE=packed?TRUE:FALSE;
        GLOGIC::strGLOGIC_ZIPFILE=archive;
        GLOGIC::strQUEST_ZIPFILE=stage+"\\data\\glogic\\quest\\Quest.rcc";
        GLOGIC::strLEVEL_ZIPFILE=stage+"\\data\\glogic\\level\\Level.rcc";
        GLOGIC::strNPCTALK_ZIPFILE=stage+"\\data\\glogic\\npctalk\\NpcTalk.rcc";
        GLOGIC::strGLOGIC_SERVER_ZIPFILE=stage+"\\data\\glogicserver\\GLogicServer.rcc";
        if(packed)for(const std::string& file:std::vector<std::string>{archive,GLOGIC::strQUEST_ZIPFILE,GLOGIC::strLEVEL_ZIPFILE,GLOGIC::strNPCTALK_ZIPFILE,GLOGIC::strGLOGIC_SERVER_ZIPFILE})
            Need(CUnzipper::LOADFILE_RCC(file)!=FALSE,"Required staged RCC cannot be indexed");
        Need(!packed || GetFileAttributesA((logic+"skill.ssf").c_str())==INVALID_FILE_ATTRIBUTES,"Strict packed fixture has an accidental loose skill fallback");

        Need(SUCCEEDED(GLItemMan::GetInstance().LoadFile("item.isf",FALSE,false)),"Native item manager load failed");
        unsigned items=0;Fingerprint itemHash;
        for(WORD main=0;main<GLItemMan::MAX_MID;++main)for(WORD sub=0;sub<GLItemMan::MAX_SID;++sub)
        {
            SITEM* item=GLItemMan::GetInstance().GetItem(main,sub);if(!item)continue;
            ++items;itemHash.Add(item->sBasicOp.sNativeID.dwID);itemHash.Add(static_cast<DWORD>(item->sBasicOp.emItemType));
            itemHash.Add(item->sBasicOp.wInvenSizeX);itemHash.Add(item->sBasicOp.wInvenSizeY);
        }
        Need(items>0,"Native item registry is empty");
        Need(SUCCEEDED(GLSkillMan::GetInstance().LoadFile("skill.ssf",false)),"Native skill manager load failed");
        unsigned skills=0,assassin=0;Fingerprint skillHash;WORD maxClass=0,maxSkill=0;
        GLSkillMan::GetInstance().GetMaxSkill(maxClass,maxSkill);
        for(WORD main=0;main<maxClass;++main)for(WORD sub=0;sub<maxSkill;++sub)
        {
            PGLSKILL skill=GLSkillMan::GetInstance().GetData(main,sub);if(!skill)continue;
            ++skills;if(main>=43&&main<=46)++assassin;
            skillHash.Add(skill->m_sBASIC.sNATIVEID.dwID);skillHash.Add(skill->m_sBASIC.dwMAXLEVEL);
            skillHash.Add(skill->m_sLEARN.dwCLASS);skillHash.Add(static_cast<DWORD>(skill->m_sBASIC.emROLE));skillHash.Add(skill->m_sEXT_DATA.idMultiTargetSkill.dwID);
        }
        Need(skills==991 && assassin==79,"Current skill/Assassin registry differs from required 991/79");
        GLMapList maps;Need(SUCCEEDED(maps.LoadMapsListFile("mapslist.mst",NULL,0,TRUE)),"Native maps list load failed");
        std::vector<DWORD> mapIDs;std::set<std::string> activeLevels;unsigned autoMaps=0;
        for(GLMapList::FIELDMAP_ITER i=maps.GetMapList().begin();i!=maps.GetMapList().end();++i)mapIDs.push_back(i->first);
        std::sort(mapIDs.begin(),mapIDs.end());Fingerprint mapHash;
        for(DWORD id:mapIDs){SMAPNODE* node=maps.FindMapNode(SNATIVEID(static_cast<WORD>(id&0xffff),static_cast<WORD>(id>>16)));Need(node!=NULL,"Native map lookup failed");mapHash.Add(id);mapHash.Text(node->strFile);mapHash.Add(static_cast<BYTE>(node->bUseAutoPilot));if(node->bUseAutoPilot)++autoMaps;std::string file=node->strFile;std::transform(file.begin(),file.end(),file.begin(),[](unsigned char c){return static_cast<char>(tolower(c));});activeLevels.insert(file);}
        Need(mapIDs.size()==137,"Current native maps list must contain137 records");

        GLQuestMan& quests=GLQuestMan::GetInstance();quests.SetPath((logic+"quest\\").c_str());
        Need(quests.LoadFile("quest.lst",false),"Native quest index failed");Fingerprint questHash;unsigned questBodies=0,questMissing=0;
        for(GLQuestMan::MAPQUEST_ITER i=quests.GetMap().begin();i!=quests.GetMap().end();++i){questHash.Add(i->first);questHash.Text(i->second.strFILE);}
        for(DWORD id:std::vector<DWORD>{26,601,602,603,3001,3002,3003})Need(quests.Find(id)!=NULL,"Critical starter quest body missing");
        std::ofstream questIssues(outDir+"\\quest-issues-"+mode+".jsonl");
        for(GLQuestMan::MAPQUEST_ITER i=quests.GetMap().begin();i!=quests.GetMap().end();++i){GLQUEST* quest=quests.Find(i->first);questHash.Add(i->first);questHash.Add(static_cast<BYTE>(quest!=NULL));if(quest)++questBodies;else{++questMissing;questIssues<<"{\"ID\":"<<i->first<<",\"file\":"<<Quote(i->second.strFILE)<<"}\n";}}

        Fingerprint starterHash;unsigned starters=0;
        for(unsigned school=0;school<3;++school)for(unsigned index:std::vector<unsigned>{4,5,10,11,12,13})
        {
            char name[64];sprintf_s(name,"class%u%X.charset",school,index);std::unique_ptr<SCHARDATA2> data(new SCHARDATA2);
            Need(data->LOADFILE(name)!=FALSE,"Native starter charset failed");Need(data->m_wSchool==school&&static_cast<unsigned>(data->m_emClass)==(1u<<index),"Starter class/school mismatch");
            ++starters;starterHash.Text(name);starterHash.Add(data->m_emClass);starterHash.Add(data->m_wLevel);starterHash.Add(data->m_wSchool);starterHash.Add(data->m_sStartMapID.dwID);starterHash.Add(data->m_dwStartGate);
            std::vector<DWORD> ids;for(SCHARDATA2::SKILL_MAP_CITER i=data->m_ExpSkills.begin();i!=data->m_ExpSkills.end();++i)ids.push_back(i->first);std::sort(ids.begin(),ids.end());
            for(DWORD id:ids){starterHash.Add(id);starterHash.Add(data->m_ExpSkills[id].wLevel);}
        }

        Fingerprint npcHash;unsigned npcs=0,dialogs=0;std::string npcPath=logic+"npctalk\\";CNpcDialogueSet::SetPath(&npcPath[0]);
        for(const std::string& file:Lines(outDir+"\\npc-files.txt"))
        {
            std::unique_ptr<CNpcDialogueSet> npc(new CNpcDialogueSet);Need(npc->Load(file.c_str())!=FALSE,"Native NPC talk parser failed");
            ++npcs;const size_t count=npc->GetDialogueMap()->size();dialogs+=static_cast<unsigned>(count);npcHash.Text(file);npcHash.Add(static_cast<DWORD>(count));
        }
        Fingerprint genHash;unsigned genitems=0,genStructured=0,genNativeParsed=0;std::vector<std::string> opaque,genInvalid;
        std::ofstream genIssues(outDir+"\\genitem-issues-"+mode+".jsonl");Need(genIssues.good(),"Genitem diagnostics open failed");
        for(const std::string& file:Lines(outDir+"\\genitem-files.txt"))
        {
            AuditedText text;Separators(text);if(packed)text.SetZipFile(GLOGIC::strGLOGIC_SERVER_ZIPFILE);
            Need(text.open(std::string(GLOGIC::GetServerPath())+file,true,FALSE),"Native genitem text transport failed");
            WORD version=0;const bool structured=text.getflag("VERSION",1,1,version)!=FALSE||text.getflagnum("GENRATE")||text.getflagnum("GENNUM")||text.getflagnum("ITEMSPEC")||text.getflagnum("ITEMID")||text.getflagnum("ITEMSPECSKILLFACT");
            const DWORD nums=text.getflagnum("GENNUM"),specs=text.getflagnum("ITEMSPEC");
            std::string invalid;const DWORD ids=text.getflagnum("ITEMID"),skillSpecs=text.getflagnum("ITEMSPECSKILLFACT");
            if(nums>SGENITEM::EMGNUM||specs+ids>SGENITEM::EMGSPEC||skillSpecs>SGENITEM::EMGSPEC)invalid="native fixed-array capacity";
            for(DWORD n=0;n<specs;++n){DWORD id=0;if(!text.getflag(n,"ITEMSPEC",1,2,id)||id>=GLItemMan::SPECID_NUM)invalid="ITEMSPEC outside native registry";}
            for(DWORD n=0;n<skillSpecs;++n){DWORD id=0;if(!text.getflag(n,"ITEMSPECSKILLFACT",3,4,id)||id>=GLItemMan::SPECID_NUM)invalid="ITEMSPECSKILLFACT outside native registry";}
            for(DWORD n=0;n<ids;++n){WORD main=0,sub=0;if(!text.getflag(n,"ITEMID",1,3,main)||!text.getflag(n,"ITEMID",2,3,sub)||(main==0xffff&&sub==0xffff))invalid="ITEMID invalid native ID";}
            SGENITEM gen;
            if(invalid.empty()){Need(gen.LOADFILE(file.c_str())!=FALSE,"Actual SGENITEM parser failed");++genNativeParsed;}
            else {genInvalid.push_back(file);genIssues<<"{\"file\":"<<Quote(file)<<",\"issue\":"<<Quote(invalid)<<",\"nativeSemanticParse\":false,\"nativeTextTokenEqualityTested\":true}\n";}
            ++genitems;if(structured)++genStructured;else opaque.push_back(file);
            genHash.Text(file);text.HashFlags(genHash);genHash.Text(invalid);genHash.Add(static_cast<BYTE>(structured));genHash.Add(version);genHash.Add(nums);genHash.Add(specs);genHash.Add(gen.m_fGenRate);
            for(unsigned n=0;n<SGENITEM::EMGNUM;++n){genHash.Add(gen.m_sGenNum[n].wNum);genHash.Add(gen.m_sGenNum[n].fRateL);genHash.Add(gen.m_sGenNum[n].fRateH);}
        }
        Need(genitems==572,"Public canonical genitem set must contain572 files");

        Fingerprint levelHash;unsigned levels=0,nestedActiveWorlds=0,activeLevelHeaders=0,opaqueInactiveLevels=0;std::ofstream levelRows(outDir+"\\levels-"+mode+".private.tsv");Need(levelRows.good(),"Level reference report failed");
        std::ofstream levelIssues(outDir+"\\level-issues-"+mode+".jsonl");
        for(const std::string& file:Lines(outDir+"\\level-files.txt"))
        {
            std::string lower=file;std::transform(lower.begin(),lower.end(),lower.begin(),[](unsigned char c){return static_cast<char>(tolower(c));});const bool active=activeLevels.count(lower)!=0;
            std::unique_ptr<basestream> stream(GLOGIC::openfile_basestream(packed?TRUE:FALSE,GLOGIC::strLEVEL_ZIPFILE.c_str(),(logic+"level\\"+file).c_str(),file.c_str(),EMRCRYPT_BYTE_TYPE_NONE,FALSE));Need(stream.get()!=NULL,"Native level transport failed");
            char type[128]={0};DWORD version=0;stream->GetFileType(type,128,version);if(version>GLLevelFile::VERSION){if(active)throw std::runtime_error("Active level has unsupported native schema: "+file);++levels;++opaqueInactiveLevels;levelHash.Text(file);levelHash.Add(version);levelIssues<<"{\"file\":"<<Quote(file)<<",\"active\":false,\"issue\":\"legacy file header unsupported\"}\n";continue;}LevelEncoding(*stream,version);
            SLEVEL_HEAD head;
            if(version==0){DWORD old=0;*stream>>old;Need(old==0x100,"Unsupported old level head");SLEVEL_HEAD_100 data;Need(stream->ReadBuffer(&data,sizeof(data))!=FALSE,"Old level header read failed");head.Assign(data);}
            else
            {
                const long start=stream->GetfTell();DWORD headVersion=0,bytes=0;*stream>>headVersion;*stream>>bytes;
                if(!(headVersion>=0x101&&headVersion<=0x103&&bytes<1024*1024)||!SafeLevelHeaderBody(*stream,headVersion,bytes)){std::ostringstream error;error<<"Level header schema/bounds invalid: "<<file<<" version="<<version<<" headVersion="<<headVersion<<" bytes="<<bytes;if(active)throw std::runtime_error(error.str());++levels;++opaqueInactiveLevels;levelHash.Text(file);levelHash.Add(version);levelHash.Add(headVersion);levelHash.Add(bytes);levelIssues<<"{\"file\":"<<Quote(file)<<",\"active\":false,\"issue\":\"legacy decoded header unsupported\"}\n";continue;}Need(stream->SetOffSet(start)!=FALSE,"Level header rewind failed");Need(head.LOAD(*stream)!=FALSE,"Actual SLEVEL_HEAD parser failed");Need(stream->GetfTell()==start+8+static_cast<long>(bytes),"Actual level header consumed a different wire size");
            }
            if(active)++activeLevelHeaders;
            if(active&&head.m_strWldFile.find_first_of("\\/")!=std::string::npos)++nestedActiveWorlds;
            levelRows<<mode<<'\t'<<file<<'\t'<<(active?1:0)<<'\t'<<head.m_strWldFile<<'\t'<<head.m_strNaviFile<<'\t'<<version<<'\n';
            ++levels;levelHash.Text(file);levelHash.Text(head.m_strWldFile);levelHash.Text(head.m_strNaviFile);levelHash.Add(version);
        }

        Need(activeLevelHeaders==activeLevels.size()&&activeLevelHeaders==137,"An active maps-list LEV is absent or has no validated native header");

        // GUI XML is intentionally a loose/native route in this release; it is
        // checked explicitly and is never presented as proof of an RCC read.
        MAP_UI_CFG ui;CInterfaceCfgXml gui(CString("Common"));Need(gui.Parse_XML(ui,((packed?stage:runtime)+"\\data\\gui\\uiinnercfg06.xml").c_str())!=FALSE,"Native latest GUI XML parse failed");
        unsigned guiControls=0;Fingerprint guiHash;
        for(const std::string& id:Lines(outDir+"\\gui-feature-ids.txt"))
        {
            MAP_UI_CFG::iterator i=ui.find(CString(id.c_str()).GetString());Need(i!=ui.end()&&i->second,"Latest feature GUI control is missing");const UIRECT& r=i->second->rcControlPos;
            Need(r.sizeX>0&&r.sizeY>0,"Latest feature GUI rectangle is invalid");++guiControls;guiHash.Text(id);guiHash.Add(r.left);guiHash.Add(r.top);guiHash.Add(r.sizeX);guiHash.Add(r.sizeY);
        }
        for(MAP_UI_CFG::iterator i=ui.begin();i!=ui.end();++i)delete i->second;
        Need(guiControls==110,"Expected 110 source-declared AutoBot/shop/GM controls");
        printf("CORE PASS %s: items=%u skills=%u Assassin=%u maps=%zu quests=%u/%zu starters=%u NPC=%u genitems=%u native=%u invalid=%zu opaque=%zu activeLEV=%u nestedActiveWorlds=%u GUI=%u\n",mode.c_str(),items,skills,assassin,mapIDs.size(),questBodies,quests.GetMap().size(),starters,npcs,genitems,genNativeParsed,genInvalid.size(),opaque.size(),activeLevelHeaders,nestedActiveWorlds,guiControls);fflush(stdout);
        std::ostringstream engine;const bool engineOK=VerifyClientRccEngineConsumers(runtime,stage,packed,engine);
        std::ofstream report(outDir+"\\native-"+mode+".json");Need(report.good(),"Native JSON report open failed");
        report<<"{\"mode\":"<<Quote(mode)<<",\"strictPacked\":"<<(packed?"true":"false")<<",\"items\":"<<items<<",\"itemMetadataSHA256\":"<<Quote(itemHash.Finish())<<",\"skills\":"<<skills<<",\"assassin\":"<<assassin<<",\"skillMetadataSHA256\":"<<Quote(skillHash.Finish())<<",\"maps\":"<<mapIDs.size()<<",\"autoPilotMaps\":"<<autoMaps<<",\"mapMetadataSHA256\":"<<Quote(mapHash.Finish())<<",\"questIndexEntries\":"<<quests.GetMap().size()<<",\"questBodies\":"<<questBodies<<",\"questMissing\":"<<questMissing<<",\"questMetadataSHA256\":"<<Quote(questHash.Finish())<<",\"starters\":"<<starters<<",\"starterMetadataSHA256\":"<<Quote(starterHash.Finish())<<",\"npcFiles\":"<<npcs<<",\"npcDialogs\":"<<dialogs<<",\"npcMetadataSHA256\":"<<Quote(npcHash.Finish())<<",\"genitems\":"<<genitems<<",\"genitemStructured\":"<<genStructured<<",\"genitemNativeParsed\":"<<genNativeParsed<<",\"genitemInvalid\":"<<genInvalid.size()<<",\"genitemOpaque\":"<<opaque.size()<<",\"genitemMetadataSHA256\":"<<Quote(genHash.Finish())<<",\"levels\":"<<levels<<",\"activeLevelHeaders\":"<<activeLevelHeaders<<",\"opaqueInactiveLevels\":"<<opaqueInactiveLevels<<",\"nestedActiveWorldRefs\":"<<nestedActiveWorlds<<",\"levelMetadataSHA256\":"<<Quote(levelHash.Finish())<<",\"guiRoute\":\"explicit-loose-XML\",\"guiFeatureControls\":"<<guiControls<<",\"guiMetadataSHA256\":"<<Quote(guiHash.Finish())<<",\"engineOK\":"<<(engineOK?"true":"false")<<",\"engine\":"<<engine.str()<<"}\n";
        report.close();Need(report.good(),"Native JSON report write failed");Need(engineOK,"Engine native RCC consumer check failed");
        printf("PASS %s native format gate: items=%u skills=%u Assassin=%u maps=%zu starters=%u NPC=%u genitems=%u(%u opaque) levels=%u GUI=%u explicitly loose; no GPU/SQL/game launch.\n",mode.c_str(),items,skills,assassin,mapIDs.size(),starters,npcs,genitems,static_cast<unsigned>(opaque.size()),levels,guiControls);
        return 0;
    }
    catch(CException* error){error->Delete();fprintf(stderr,"Native RCC format fixture MFC exception\n");return 2;}
    catch(const std::exception& error){fprintf(stderr,"Native RCC format fixture failed: %s\n",error.what());return 1;}
}
