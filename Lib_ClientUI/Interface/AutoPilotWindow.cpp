#include "StdAfx.h"
#include "../../Lib_Engine/DxCommon/d3dfont.h"
#include "../../Lib_Engine/DxCommon/DxFontMan.h"
#include "../../Lib_Engine/Core/NSRParam.h"
#include "../../Lib_Client/G-Logic/GLCharacter.h"
#include "../../Lib_Client/G-Logic/GLGaeaClient.h"
#include "../../Lib_Client/G-Logic/GLAutoPilotC.h"
#include "../../Lib_Client/G-Logic/GLSkill.h"
#include "../../Lib_Client/G-Logic/GLItemMan.h"
#include "./InnerInterface.h"
#include "./GameTextControl.h"
#include "./UITextControl.h"
#include "./BasicLineBox.h"
#include "./BasicTextBox.h"
#include "./BasicProgressBar.h"
#include "./BasicButton.h"
#include "./BasicTextButton.h"
#include "./Util/CheckBox.h"
#include "./AutoPilotWindow.h"
namespace {
GLAutoPilotC* Pilot(){GLCharacter* actor=GLGaeaClient::GetInstance().GetCharacter();return actor?actor->m_pAutoPilot:NULL;}
GLCharacter* LocalBotCharacter(){return GLGaeaClient::GetInstance().GetCharacter();}
enum SkillKind { BAD_SKILL, ATTACK_SKILL, SUPPORT_SKILL, PASSIVE_SKILL };
SkillKind Kind(PGLSKILL skill){if(!skill)return BAD_SKILL;if(skill->m_sBASIC.emROLE==SKILL::EMROLE_PASSIVE)return PASSIVE_SKILL;if(skill->m_sBASIC.emIMPACT_SIDE==SIDE_ENEMY)return ATTACK_SKILL;if(skill->m_sBASIC.emIMPACT_SIDE==SIDE_OUR&&skill->m_sBASIC.emIMPACT_TAR==TAR_SELF)return SUPPORT_SKILL;return BAD_SKILL;}
CString ItemLabel(const char* prefix,SNATIVEID id,WORD x,WORD y){SITEM* item=GLItemMan::GetInstance().GetItem(id);CString text;if(item&&x!=0xffff&&y!=0xffff)text.Format(ID2GAMEEXTEXT("TH_BOT_ITEM_FMT"),prefix,item->GetName(),x+1,y+1);else text.Format(ID2GAMEEXTEXT("TH_BOT_ITEM_NONE_FMT"),prefix);return text;}
}
CAutoPilotWindow::CAutoPilotWindow():m_pScanRangeStatic(NULL),m_pScanRangeProgressBar(NULL),m_pScanRangeDummyControl(NULL),m_pScanRangeTextBox(NULL),m_pApplyButton(NULL),m_pCloseButton(NULL),m_pToggleButton(NULL),m_follow(NULL),m_recast(NULL),m_pet(NULL),m_card(NULL),m_timeBar(NULL),m_quota(NULL),m_status(NULL),m_fRange(100),m_refreshTimer(0),m_bActive(FALSE),m_dirty(false),m_pagesInitialized(false),m_seenState(0){for(int i=0;i<4;++i){m_pages[i]=NULL;m_checks[i]=NULL;m_pageSelected[i]=false;}}
CAutoPilotWindow::~CAutoPilotWindow(){}
CBasicTextButton* CAutoPilotWindow::MakeButton(const char* xml,UIGUID id,const char* text){CBasicTextButton* button=new CBasicTextButton;button->CreateSub(this,"BASIC_TEXT_BUTTON18",UI_FLAG_XSIZE,id);button->CreateBaseButton(xml,CBasicTextButton::SIZE18,CBasicButton::CLICK_FLIP,text);RegisterControl(button);return button;}
void CAutoPilotWindow::CreateSubControl(){
 CD3DFontPar* font=DxFontMan::GetInstance().LoadDxFont(_DEFAULT_FONT,9,_DEFAULT_FONT_SHADOW_FLAG);
 CBasicLineBox* box=new CBasicLineBox;box->CreateSub(this,"BASIC_LINE_BOX_WHITE",UI_FLAG_XSIZE|UI_FLAG_YSIZE);box->CreateBaseBoxWhite("AUTO_PILOT_WINDOW_REGION");RegisterControl(box);
 CUIControl* region=new CUIControl;region->CreateSub(this,"AUTO_PILOT_WINDOW_REGION_TEXTURE",UI_FLAG_XSIZE|UI_FLAG_YSIZE);region->SetVisibleSingle(TRUE);RegisterControl(region);region->AlignToControl(box,TRUE);
 box=new CBasicLineBox;box->CreateSub(this,"BASIC_LINE_BOX_QUEST_LIST",UI_FLAG_XSIZE|UI_FLAG_YSIZE);box->CreateBaseBoxQuestList("AUTO_PILOT_WINDOW_SETTING");RegisterControl(box);
 box=new CBasicLineBox;box->CreateSub(this,"BASIC_LINE_BOX_OPTION",UI_FLAG_XSIZE|UI_FLAG_YSIZE);box->CreateBaseBoxOption("AUTO_PILOT_SCAN_RANGE_LINE");RegisterControl(box);
 m_pScanRangeStatic=new CBasicTextBox;m_pScanRangeStatic->CreateSub(this,"AUTO_PILOT_SCAN_RANGE_STATIC");m_pScanRangeStatic->SetFont(font);m_pScanRangeStatic->SetTextAlign(TEXT_ALIGN_CENTER_X|TEXT_ALIGN_CENTER_Y);m_pScanRangeStatic->SetOneLineText(ID2GAMEEXTEXT("TH_BOT_RADIUS"),NS_UITEXTCOLOR::WHITE);RegisterControl(m_pScanRangeStatic);
 m_pScanRangeProgressBar=new CBasicProgressBar;m_pScanRangeProgressBar->CreateSub(this,"AUTO_PILOT_SCAN_RANGE_PROGRESS");m_pScanRangeProgressBar->CreateOverImage("AUTO_PILOT_SCAN_RANGE_PROGRESS_OVERIMAGE");RegisterControl(m_pScanRangeProgressBar);
 m_pScanRangeDummyControl=new CUIControl;m_pScanRangeDummyControl->CreateSub(this,"AUTO_PILOT_SCAN_RANGE_PROGRESS_DUMMY",UI_FLAG_DEFAULT,AUTO_PILOT_SCAN_RANGE_PROGRESS);RegisterControl(m_pScanRangeDummyControl);
 m_pScanRangeTextBox=new CBasicTextBox;m_pScanRangeTextBox->CreateSub(this,"AUTO_PILOT_SCAN_RANGE_VALUE");m_pScanRangeTextBox->SetFont(font);m_pScanRangeTextBox->SetTextAlign(TEXT_ALIGN_CENTER_X|TEXT_ALIGN_CENTER_Y);RegisterControl(m_pScanRangeTextBox);
 auto caption=[this,font](const char* id,const char* text){CBasicTextBox* label=new CBasicTextBox;label->CreateSub(this,id);label->SetFont(font);label->SetTextAlign(TEXT_ALIGN_CENTER_X|TEXT_ALIGN_CENTER_Y);label->SetOneLineText(text,NS_UITEXTCOLOR::WHITE);RegisterControl(label);};
 caption("AUTO_PILOT_HEADING_ATTACK",ID2GAMEEXTEXT("TH_BOT_QUICK_TITLE"));caption("AUTO_PILOT_PASSIVE_INFO",ID2GAMEEXTEXT("TH_BOT_PASSIVE_INFO"));caption("AUTO_PILOT_HEADING_PARTY",ID2GAMEEXTEXT("TH_BOT_PARTY_TITLE"));caption("AUTO_PILOT_HEADING_ITEMS",ID2GAMEEXTEXT("TH_BOT_ITEMS_TITLE"));caption("AUTO_PILOT_TIME_CARD_INFO",ID2GAMEEXTEXT("TH_BOT_TIMECARD"));
 m_pApplyButton=MakeButton("AUTO_PILOT_BUTTON_APPLY",AUTO_PILOT_APPLY_BUTTON,ID2GAMEEXTEXT("TH_BOT_APPLY"));m_pCloseButton=MakeButton("AUTO_PILOT_BUTTON_CLOSE",AUTO_PILOT_CLOSE_BUTTON,ID2GAMEEXTEXT("TH_BOT_CLOSE"));m_pToggleButton=MakeButton("AUTO_PILOT_BUTTON_TOGGLE",AUTO_PILOT_TOGGLE_BUTTON,ID2GAMEEXTEXT("TH_BOT_START"));
 for(int i=0;i<4;++i){CString xml,text;xml.Format("AUTO_PILOT_PAGE_F%d",i+1);text.Format("F%d",i+1);m_pages[i]=MakeButton(xml,AUTO_PILOT_PAGE_FIRST+i,text);xml.Format("AUTO_PILOT_PAGE_CHECK_F%d",i+1);m_checks[i]=new CCheckBox;m_checks[i]->CreateSub(this,xml,UI_FLAG_DEFAULT,AUTO_PILOT_CHECK_FIRST+i);m_checks[i]->CreateSubControl("PLATINUM_CHECKBOX_OFF","PLATINUM_CHECKBOX_ON");RegisterControl(m_checks[i]);}
 m_follow=MakeButton("AUTO_PILOT_FOLLOW_LEADER",AUTO_PILOT_FOLLOW,ID2GAMEEXTEXT("TH_BOT_FOLLOW_OFF"));m_recast=MakeButton("AUTO_PILOT_AUTO_RECAST",AUTO_PILOT_RECAST,ID2GAMEEXTEXT("TH_BOT_RECAST_ON"));m_pet=MakeButton("AUTO_PILOT_PET_FOOD",AUTO_PILOT_PET,ID2GAMEEXTEXT("TH_BOT_PET_NONE"));m_card=MakeButton("AUTO_PILOT_BUFF_CARD",AUTO_PILOT_CARD,ID2GAMEEXTEXT("TH_BOT_CARD_NONE"));
 m_quota=new CBasicTextBox;m_quota->CreateSub(this,"AUTO_PILOT_QUOTA_TEXT");m_quota->SetFont(font);m_quota->SetTextAlign(TEXT_ALIGN_CENTER_X|TEXT_ALIGN_CENTER_Y);RegisterControl(m_quota);
 m_timeBar=new CBasicProgressBar;m_timeBar->CreateSub(this,"AUTO_PILOT_TIME_BAR");m_timeBar->CreateOverImage("AUTO_PILOT_TIME_FILL");RegisterControl(m_timeBar);
 m_status=new CBasicTextBox;m_status->CreateSub(this,"AUTO_PILOT_STATUS_TEXT");m_status->SetFont(font);m_status->SetTextAlign(TEXT_ALIGN_CENTER_X|TEXT_ALIGN_CENTER_Y);RegisterControl(m_status);RefreshOptions();
}
void CAutoPilotWindow::SetPageSelected(int page,bool selected){if(page<0||page>=4)return;m_pageSelected[page]=selected;m_pagesInitialized=true;m_dirty=true;RefreshOptions();}
void CAutoPilotWindow::RestoreSelectedPages(){if(m_pagesInitialized)return;for(int i=0;i<GLAUTOBOT_SKILL_SLOTS;++i)if(m_options.attackSkills[i].IsValidNativeID()||m_options.supportSkills[i].IsValidNativeID())m_pageSelected[i/10]=true;m_pagesInitialized=true;}
void CAutoPilotWindow::SnapshotSelectedPages(){
 static_assert(GLAUTOBOT_SKILL_SLOTS==40,"AutoBot page selection expects four ten-slot pages");
 GLCharacter* actor=LocalBotCharacter();
 for(int index=0;index<GLAUTOBOT_SKILL_SLOTS;++index){m_options.attackSkills[index].ResetNativeID();m_options.supportSkills[index].ResetNativeID();if(!actor||!m_pageSelected[index/10])continue;SNATIVEID id=actor->m_sSKILLQUICK[index];if(!id.IsValidNativeID()||!actor->ISLEARNED_SKILL(id))continue;SkillKind kind=Kind(GLSkillMan::GetInstance().GetData(id));if(kind==ATTACK_SKILL)m_options.attackSkills[index]=id;else if(kind==SUPPORT_SKILL)m_options.supportSkills[index]=id;}
}
void CAutoPilotWindow::RefreshOptions(){
 for(int i=0;i<4;++i)if(m_checks[i])m_checks[i]->SetCheck(m_pageSelected[i]?TRUE:FALSE);
 if(m_follow)m_follow->SetOneLineText(m_options.followLeader?ID2GAMEEXTEXT("TH_BOT_FOLLOW_ON"):ID2GAMEEXTEXT("TH_BOT_FOLLOW_OFF"));if(m_recast)m_recast->SetOneLineText(m_options.autoReskill?ID2GAMEEXTEXT("TH_BOT_RECAST_ON"):ID2GAMEEXTEXT("TH_BOT_RECAST_OFF"));if(m_pet)m_pet->SetOneLineText(ItemLabel(ID2GAMEEXTEXT("TH_BOT_PET_LABEL"),m_options.petFoodID,m_options.petFoodX,m_options.petFoodY));if(m_card)m_card->SetOneLineText(ItemLabel(ID2GAMEEXTEXT("TH_BOT_CARD_LABEL"),m_options.buffCardID,m_options.buffCardX,m_options.buffCardY));
}
void CAutoPilotWindow::Update(int x,int y,BYTE lb,BYTE mb,BYTE rb,int scroll,float elapsed,BOOL first){
 CUIWindowEx::Update(x,y,lb,mb,rb,scroll,elapsed,first);
 if(first&&m_pScanRangeProgressBar&&m_pScanRangeProgressBar->IsExclusiveSelfControl()){float size=m_pScanRangeProgressBar->GetGlobalPos().sizeX;if(size>0){float percent=(float(x)-m_pScanRangeProgressBar->GetGlobalPos().left)/size;percent=(std::max)(0.0f,(std::min)(1.0f,percent));m_pScanRangeProgressBar->SetPercent(percent);m_fRange=(std::max)(1.0f,floorf(RPARAM::fAutoPilotRangeMax*percent));m_dirty=true;}}
 CString text;if(m_pScanRangeTextBox){text.Format(ID2GAMEEXTEXT("TH_BOT_RANGE_FMT"),m_fRange);m_pScanRangeTextBox->SetOneLineText(text,NS_UITEXTCOLOR::WHITE);}
 GLAutoPilotC* bot=Pilot();if(bot&&bot->StateTick()!=m_seenState){m_seenState=bot->StateTick();if(!m_dirty){m_options=bot->m_config;RestoreSelectedPages();m_fRange=m_options.huntRadius;if(m_pScanRangeProgressBar&&RPARAM::fAutoPilotRangeMax>0)m_pScanRangeProgressBar->SetPercent(m_fRange/RPARAM::fAutoPilotRangeMax);RefreshOptions();}}m_bActive=bot?bot->m_bActive:FALSE;if(m_pToggleButton)m_pToggleButton->SetOneLineText(m_bActive?ID2GAMEEXTEXT("TH_BOT_STOP"):ID2GAMEEXTEXT("TH_BOT_START"));DWORD remain=bot?bot->RemainingSeconds():0;if(m_quota){text.Format(ID2GAMEEXTEXT("TH_BOT_QUOTA_FMT"),remain/3600,(remain/60)%60,remain%60);m_quota->SetOneLineText(text,NS_UITEXTCOLOR::WHITE);}if(m_timeBar)m_timeBar->SetPercent((std::min)(1.0f,remain/28800.0f));
 if(m_status){const char* states[]={ID2GAMEEXTEXT("TH_BOT_QUICK_HELP"),ID2GAMEEXTEXT("TH_BOT_ERR_INVALID"),ID2GAMEEXTEXT("TH_BOT_ERR_MAP"),ID2GAMEEXTEXT("TH_BOT_ERR_LIMIT"),ID2GAMEEXTEXT("TH_BOT_ERR_STORAGE"),ID2GAMEEXTEXT("TH_BOT_ERR_BUSY"),ID2GAMEEXTEXT("TH_BOT_ERR_DISABLED")};DWORD result=bot?bot->LastResult():GLAUTOBOT_DISABLED;m_status->SetOneLineText(result<7?states[result]:states[1],NS_UITEXTCOLOR::WHITE);}
 m_refreshTimer+=elapsed;if(m_refreshTimer>=1.0f){m_refreshTimer=0;RefreshOptions();}
}
void CAutoPilotWindow::TranslateUIMessage(UIGUID id,DWORD message){
 GLAutoPilotC* bot=Pilot();const bool left=CHECK_MOUSEIN_LBUPLIKE(message)!=0,right=CHECK_MOUSEIN_RBUPLIKE(message)!=0;
 if(bot){if(id>=AUTO_PILOT_CHECK_FIRST&&id<=AUTO_PILOT_CHECK_LAST&&(message&UIMSG_CHECKBOX_PUSH)){int page=id-AUTO_PILOT_CHECK_FIRST;SetPageSelected(page,m_checks[page]->IsChecked()!=FALSE);}
 else if(left||right){if(id>=AUTO_PILOT_PAGE_FIRST&&id<=AUTO_PILOT_PAGE_LAST&&left){int page=id-AUTO_PILOT_PAGE_FIRST;SetPageSelected(page,!m_pageSelected[page]);}
 else if(id==AUTO_PILOT_FOLLOW&&left){m_options.followLeader=!m_options.followLeader;m_dirty=true;RefreshOptions();}else if(id==AUTO_PILOT_RECAST&&left){m_options.autoReskill=!m_options.autoReskill;m_dirty=true;RefreshOptions();}
 else if(id==AUTO_PILOT_PET||id==AUTO_PILOT_CARD){bool pet=id==AUTO_PILOT_PET;if(right){if(pet){m_options.petFoodX=m_options.petFoodY=0xffff;m_options.petFoodID.ResetNativeID();m_options.petFoodInstance=0;}else{m_options.buffCardX=m_options.buffCardY=0xffff;m_options.buffCardID.ResetNativeID();m_options.buffCardInstance=0;}}else bot->NextItemSlot(pet,m_options);m_dirty=true;RefreshOptions();}
 else if((id==AUTO_PILOT_APPLY_BUTTON||id==AUTO_PILOT_TOGGLE_BUTTON)&&left){m_options.huntRadius=m_fRange;SnapshotSelectedPages();bot->Configure(id==AUTO_PILOT_APPLY_BUTTON?m_bActive:!m_bActive,m_options);m_dirty=false;}}}
 if(id==AUTO_PILOT_SCAN_RANGE_PROGRESS&&m_pScanRangeProgressBar){if(CHECK_MOUSE_IN(message)&&CHECK_LB_DOWN_LIKE(message))m_pScanRangeProgressBar->SetExclusiveControl();if(CHECK_LB_UP_LIKE(message))m_pScanRangeProgressBar->ResetExclusiveControl();}
 if((id==AUTO_PILOT_CLOSE_BUTTON||id==ET_CONTROL_BUTTON)&&left)CInnerInterface::GetInstance().HideGroup(GetWndID());if((id==ET_CONTROL_TITLE||id==ET_CONTROL_TITLE_F)&&(message&UIMSG_LB_DUP)&&CHECK_MOUSE_IN(message))CInnerInterface::GetInstance().SetDefaultPosInterface(GetWndID());CUIWindowEx::TranslateUIMessage(id,message);
}
void CAutoPilotWindow::SetVisibleSingle(BOOL visible){CUIGroup::SetVisibleSingle(visible);if(visible){LoadCurrentOption();GLAutoPilotC* bot=Pilot();if(bot)bot->QueryState();}}
void CAutoPilotWindow::LoadCurrentOption(){GLAutoPilotC* bot=Pilot();if(!bot)return;m_options=bot->m_config;if(bot->StateTick())RestoreSelectedPages();m_seenState=bot->StateTick();m_dirty=false;m_bActive=bot->m_bActive;m_fRange=m_options.huntRadius;if(m_pScanRangeProgressBar&&RPARAM::fAutoPilotRangeMax>0)m_pScanRangeProgressBar->SetPercent(m_fRange/RPARAM::fAutoPilotRangeMax);RefreshOptions();}
