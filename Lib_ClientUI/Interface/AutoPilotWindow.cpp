#include "StdAfx.h"
#include "../../Lib_Engine/DxCommon/d3dfont.h"
#include "../../Lib_Engine/DxCommon/DxFontMan.h"
#include "../../Lib_Engine/Core/NSRParam.h"
#include "../../Lib_Client/DxGlobalStage.h"
#include "../../Lib_Client/G-Logic/GLCharacter.h"
#include "../../Lib_Client/G-Logic/GLGaeaClient.h"
#include "../../Lib_Client/G-Logic/GLAutoPilotC.h"
#include "../../Lib_Client/G-Logic/GLAutoQuestC.h"
#include "../../Lib_Client/G-Logic/GLServerBotMsg.h"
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
const char* const kBotRadius      = "\xC3\xD0\xC2\xD0\xBA\xCD\xB7";
const char* const kBotRangeFmt    = "\x25\x2E\x30\x66\x20\xCB\xB9\xE8\xC7\xC2";
const char* const kBotQuickTitle  = "\xE0\xC5\xD7\xCD\xA1\xCB\xB9\xE9\xD2\xCA\xA1\xD4\xC5";
const char* const kBotPassiveInfo = "\xCA\xA1\xD4\xC5\xB5\xD4\xB4\xB5\xD1\xC7\xB7\xD3\xA7\xD2\xB9\xCD\xD1\xB5\xE2\xB9\xC1\xD1\xB5\xD4\x20\xE4\xC1\xE8\xB5\xE9\xCD\xA7\xE0\xC5\xD7\xCD\xA1\xAA\xE8\xCD\xA7";
const char* const kBotPartyTitle  = "\xBB\xD2\xC3\xEC\xB5\xD5\xE9\xE1\xC5\xD0\xBA\xD1\xBF";
const char* const kBotFollowOn    = "\xB5\xD2\xC1\xCB\xD1\xC7\xCB\xB9\xE9\xD2\xBB\xD2\xC3\xEC\xB5\xD5\xE9\x3A\x20\xE0\xBB\xD4\xB4";
const char* const kBotFollowOff   = "\xB5\xD2\xC1\xCB\xD1\xC7\xCB\xB9\xE9\xD2\xBB\xD2\xC3\xEC\xB5\xD5\xE9\x3A\x20\xBB\xD4\xB4";
const char* const kBotRecastOn    = "\xE3\xAA\xE9\xBA\xD1\xBF\xAB\xE9\xD3\xCD\xD1\xB5\xE2\xB9\xC1\xD1\xB5\xD4\x3A\x20\xE0\xBB\xD4\xB4";
const char* const kBotRecastOff   = "\xE3\xAA\xE9\xBA\xD1\xBF\xAB\xE9\xD3\xCD\xD1\xB5\xE2\xB9\xC1\xD1\xB5\xD4\x3A\x20\xBB\xD4\xB4";
const char* const kBotItemsTitle  = "\xE4\xCD\xE0\xB7\xE7\xC1\xE3\xAA\xE9\xCD\xD1\xB5\xE2\xB9\xC1\xD1\xB5\xD4\x20\x28\xA4\xC5\xD4\xA1\xAB\xE9\xD2\xC2\xE0\xC5\xD7\xCD\xA1\x20\x2F\x20\xA4\xC5\xD4\xA1\xA2\xC7\xD2\xC5\xE9\xD2\xA7\x29";
const char* const kBotPetLabel    = "\xCD\xD2\xCB\xD2\xC3\xCA\xD1\xB5\xC7\xEC\xE0\xC5\xD5\xE9\xC2\xA7\x20\x28\xCD\xD4\xE8\xC1\xE4\xC1\xE8\xE0\xA1\xD4\xB9\x20\x35\x25\x29";
const char* const kBotCardLabel   = "\xE3\xAA\xE9\xBA\xD1\xB5\xC3\xE0\xC1\xD7\xE8\xCD\xBA\xD1\xBF\xCB\xC1\xB4";
const char* const kBotItemFmt     = "\x25\x73\x3A\x20\x25\x73\x20\x28\xAA\xE8\xCD\xA7\x20\x25\x75\x2C\x25\x75\x29";
const char* const kBotItemNoneFmt = "\x25\x73\x3A\x20\xE4\xC1\xE8\xC1\xD5";
const char* const kBotQuotaFmt    = "\xBF\xC3\xD5\x20\x25\x30\x32\x75\x3A\x25\x30\x32\x75\x3A\x25\x30\x32\x75\x20\x2F\x20\x30\x38\x3A\x30\x30\x3A\x30\x30\x20\x20\x7C\x20\x20\xC3\xD5\xE0\xAB\xE7\xB5\x20\x30\x30\x3A\x30\x30\x20\xB9\x2E";
const char* const kBotTimeCard    = "\xBA\xD1\xB5\xC3\xE0\xB5\xD4\xC1\xE0\xC7\xC5\xD2\xBA\xCD\xB7\x3A\x20\xC3\xCD\xB4\xD3\xE0\xB9\xD4\xB9\xA1\xD2\xC3";
const char* const kBotQuickHelp   = "\xB5\xD4\xEA\xA1\xCB\xB9\xE9\xD2\xB7\xD5\xE8\xE3\xAA\xE9\x20\xE0\xBB\xC5\xD5\xE8\xC2\xB9\xCA\xA1\xD4\xC5\xE1\xC5\xE9\xC7\xA1\xB4\xBA\xD1\xB9\xB7\xD6\xA1\xE3\xCB\xC1\xE8";
const char* const kBotStart       = "\xE0\xC3\xD4\xE8\xC1\xBA\xCD\xB7";
const char* const kBotStop        = "\xCB\xC2\xD8\xB4\xBA\xCD\xB7";
const char* const kBotApply       = "\xBA\xD1\xB9\xB7\xD6\xA1";
const char* const kBotClose       = "\xBB\xD4\xB4";
const char* const kBotStates[7]   = {
    "\xB5\xD4\xEA\xA1\xCB\xB9\xE9\xD2\xB7\xD5\xE8\xE3\xAA\xE9\x20\xE0\xBB\xC5\xD5\xE8\xC2\xB9\xCA\xA1\xD4\xC5\xE1\xC5\xE9\xC7\xA1\xB4\xBA\xD1\xB9\xB7\xD6\xA1\xE3\xCB\xC1\xE8",
    "\xB5\xD1\xE9\xA7\xA4\xE8\xD2\xE4\xC1\xE8\xB6\xD9\xA1\xB5\xE9\xCD\xA7\x20\xA1\xC3\xD8\xB3\xD2\xB5\xC3\xC7\xA8\xCA\xCD\xBA\xCD\xD5\xA1\xA4\xC3\xD1\xE9\xA7",
    "\xE1\xBC\xB9\xB7\xD5\xE8\xB9\xD5\xE9\xE4\xC1\xE8\xCD\xB9\xD8\xAD\xD2\xB5\xE3\xCB\xE9\xE3\xAA\xE9\xA7\xD2\xB9\xBA\xCD\xB7",
    "\xE0\xC7\xC5\xD2\xBA\xCD\xB7\xBF\xC3\xD5\xC7\xD1\xB9\xB9\xD5\xE9\xCB\xC1\xB4\xE1\xC5\xE9\xC7",
    "\xE4\xC1\xE8\xCA\xD2\xC1\xD2\xC3\xB6\xE2\xCB\xC5\xB4\xA2\xE9\xCD\xC1\xD9\xC5\xBA\xCD\xB7\xE4\xB4\xE9",
    "\xC3\xD0\xBA\xBA\xA1\xD3\xC5\xD1\xA7\xB4\xD3\xE0\xB9\xD4\xB9\xA1\xD2\xC3\x20\xA1\xC3\xD8\xB3\xD2\xC3\xCD\xCA\xD1\xA1\xA4\xC3\xD9\xE8",
    "\xC3\xD0\xBA\xBA\xBA\xCD\xB7\xBB\xD4\xB4\xE3\xAA\xE9\xA7\xD2\xB9\xCD\xC2\xD9\xE8"
};
const char* const kBotSec1Title   = "\xC3\xD0\xC2\xD0\xBA\xCD\xB7\xE1\xC5\xD0\xCB\xB9\xE9\xD2\xCA\xA1\xD4\xC5";
const char* const kBotSec2Title   = "\xBB\xD2\xC3\xEC\xB5\xD5\xE9\xE1\xC5\xD0\xBA\xD1\xBF\xCD\xD1\xB5\xE2\xB9\xC1\xD1\xB5\xD4";
const char* const kBotSec3Title   = "\xE4\xCD\xE0\xB7\xE7\xC1\xCD\xD1\xB5\xE2\xB9\xC1\xD1\xB5\xD4\x20\x28\xAB\xE9\xD2\xC2\xE0\xC5\xD7\xCD\xA1\x2F\xA2\xC7\xD2\xC5\xE9\xD2\xA7\x29";
const char* const kBotSec4Title   = "\xE2\xA4\xC7\xB5\xE9\xD2\xE0\xC7\xC5\xD2\xBF\xC3\xD5\xE1\xC5\xD0\xCA\xB6\xD2\xB9\xD0";
const char* const kBotSec5Title   = "\xE2\xCB\xC1\xB4\xCD\xCD\xBF\xE4\xC5\xB9\xEC\x20\x28\xBA\xCD\xB7\x20\x2F\x20\xC2\xD7\xB9\x20\x41\x46\x4B\x29";
const char* const kBotOffHunt     = "\xBA\xCD\xB7\xCD\xCD\xBF\xE4\xC5\xB9\xEC";
const char* const kBotOffAfk      = "\x41\x46\x4B\x20\xCD\xCD\xBF\xE4\xC5\xB9\xEC";
const char* const kBotOffCancel   = "\xC2\xA1\xE0\xC5\xD4\xA1\xCD\xCD\xBF\xE4\xC5\xB9\xEC";
const char* const kBotOffHint     = "\xBA\xCD\xB7\xCD\xCD\xBF\xE4\xC5\xB9\xEC\xC3\xD1\xB9\xE0\xA4\xC7\xCA\xB5\xE8\xCD\xE4\xB4\xE9\x20\x7C\x20\x41\x46\x4B\x20\xCD\xCD\xBF\xE4\xC5\xB9\xEC\xE0\xA1\xE7\xBA\xE1\xB5\xE9\xC1\x20\x31\x32\x20\xAA\xC1\x2E";
const char* const kBotRadiusShort = "\xC3\xD0\xC2\xD0";
GLAutoPilotC* Pilot(){GLCharacter* actor=GLGaeaClient::GetInstance().GetCharacter();return actor?actor->m_pAutoPilot:NULL;}
GLCharacter* LocalBotCharacter(){return GLGaeaClient::GetInstance().GetCharacter();}
enum SkillKind { BAD_SKILL, ATTACK_SKILL, SUPPORT_SKILL, PASSIVE_SKILL };
SkillKind Kind(PGLSKILL skill){if(!skill)return BAD_SKILL;if(skill->m_sBASIC.emROLE==SKILL::EMROLE_PASSIVE)return PASSIVE_SKILL;if(skill->m_sBASIC.emIMPACT_SIDE==SIDE_ENEMY)return ATTACK_SKILL;if(skill->m_sBASIC.emIMPACT_SIDE==SIDE_OUR&&skill->m_sBASIC.emIMPACT_TAR==TAR_SELF)return SUPPORT_SKILL;return BAD_SKILL;}
CString ItemLabel(const char* prefix,SNATIVEID id,WORD x,WORD y){SITEM* item=GLItemMan::GetInstance().GetItem(id);CString text;if(item&&x!=0xffff&&y!=0xffff)text.Format(kBotItemFmt,prefix,item->GetName(),x+1,y+1);else text.Format(kBotItemNoneFmt,prefix);return text;}
void SetRectResize(CUIControl* ctrl,const UIRECT& rect){if(!ctrl)return;const UIRECT old=ctrl->GetLocalPos();const WORD flags=ctrl->GetAlignFlag();ctrl->SetAlignFlag(flags|UI_FLAG_XSIZE|UI_FLAG_YSIZE);ctrl->AlignSubControl(old,rect);ctrl->SetAlignFlag(flags);ctrl->SetLocalPos(rect);}
void SetProgressResize(CBasicProgressBar* bar,const UIRECT& rect){if(!bar)return;const UIRECT old=bar->GetLocalPos();bar->SetAlignFlag(UI_FLAG_XSIZE|UI_FLAG_YSIZE);bar->AlignSubControl(old,rect);bar->SetLocalPos(rect);}
CUIControl* AddSolidFill(CAutoPilotWindow* parent,const UIRECT& rect,D3DCOLOR color){
 CUIControl* fill=new CUIControl;
 fill->CreateSub(parent,"LIVE_SHOP_CART_DIVIDER",UI_FLAG_XSIZE|UI_FLAG_YSIZE);
 fill->SetLocalPos(rect);
 fill->SetDiffuse(color);
 fill->SetNoMessage(TRUE);
 parent->RegisterControl(fill);
 return fill;
}
void AddStyledCard(CAutoPilotWindow* parent,CD3DFontPar* font,const UIRECT& rect,D3DCOLOR bodyColor,D3DCOLOR headerColor,D3DCOLOR borderColor,const char* title){
 AddSolidFill(parent,rect,bodyColor);
 AddSolidFill(parent,UIRECT(rect.left,rect.top,rect.sizeX,20.0f),headerColor);
 AddSolidFill(parent,UIRECT(rect.left,rect.top,rect.sizeX,1.0f),borderColor);
 AddSolidFill(parent,UIRECT(rect.left,rect.top+rect.sizeY-1.0f,rect.sizeX,1.0f),borderColor);
 AddSolidFill(parent,UIRECT(rect.left,rect.top,1.0f,rect.sizeY),borderColor);
 AddSolidFill(parent,UIRECT(rect.left+rect.sizeX-1.0f,rect.top,1.0f,rect.sizeY),borderColor);
 AddSolidFill(parent,UIRECT(rect.left+1.0f,rect.top+20.0f,rect.sizeX-2.0f,1.0f),borderColor);
 if(title&&title[0]){
  CBasicTextBox* lbl=new CBasicTextBox;
  lbl->CreateSub(parent,"AUTO_PILOT_HEADING_PARTY");
  lbl->SetFont(font);
  lbl->SetTextAlign(TEXT_ALIGN_LEFT|TEXT_ALIGN_CENTER_Y);
  lbl->SetLocalPos(UIRECT(rect.left+8.0f,rect.top+1.0f,rect.sizeX-16.0f,18.0f));
  lbl->SetOneLineText(title,NS_UITEXTCOLOR::GOLD);
  lbl->SetNoMessage(TRUE);
  parent->RegisterControl(lbl);
 }
}
}
CAutoPilotWindow::CAutoPilotWindow():m_pScanRangeStatic(NULL),m_pScanRangeProgressBar(NULL),m_pScanRangeDummyControl(NULL),m_pScanRangeTextBox(NULL),m_pApplyButton(NULL),m_pCloseButton(NULL),m_pToggleButton(NULL),m_follow(NULL),m_recast(NULL),m_pet(NULL),m_card(NULL),m_offlineHunt(NULL),m_offlineAfk(NULL),m_timeBar(NULL),m_quota(NULL),m_status(NULL),m_offlineHint(NULL),m_fRange(100),m_refreshTimer(0),m_pendingOfflineTimer(0),m_bActive(FALSE),m_dirty(false),m_pagesInitialized(false),m_pendingOfflineHunt(false),m_seenState(0){for(int i=0;i<4;++i){m_pages[i]=NULL;m_checks[i]=NULL;m_pageSelected[i]=false;}}
CAutoPilotWindow::~CAutoPilotWindow(){}
CBasicTextButton* CAutoPilotWindow::MakeButton(const char* xml,UIGUID id,const char* text){CBasicTextButton* button=new CBasicTextButton;button->CreateSub(this,"BASIC_TEXT_BUTTON18",UI_FLAG_XSIZE,id);button->CreateBaseButton(xml,CBasicTextButton::SIZE18,CBasicButton::CLICK_FLIP,text);RegisterControl(button);return button;}
void CAutoPilotWindow::CreateSubControl(){
 // Compact width (336x490) including Offline Bot / Offline AFK controls
 const UIRECT winOld=GetLocalPos();
 const UIRECT winBounds(winOld.left,winOld.top,336.0f,490.0f);
 SetRectResize(this,winBounds);

 CD3DFontPar* font=DxFontMan::GetInstance().LoadDxFont(_DEFAULT_FONT,9,_DEFAULT_FONT_SHADOW_FLAG);

 // Main dark backdrop
 AddSolidFill(this,UIRECT(5.0f,22.0f,326.0f,462.0f),D3DCOLOR_ARGB(242,14,18,26));
 AddSolidFill(this,UIRECT(5.0f,22.0f,326.0f,1.0f),D3DCOLOR_ARGB(220,78,94,122));
 AddSolidFill(this,UIRECT(5.0f,483.0f,326.0f,1.0f),D3DCOLOR_ARGB(220,78,94,122));
 AddSolidFill(this,UIRECT(5.0f,22.0f,1.0f,462.0f),D3DCOLOR_ARGB(220,78,94,122));
 AddSolidFill(this,UIRECT(330.0f,22.0f,1.0f,462.0f),D3DCOLOR_ARGB(220,78,94,122));

 // 5 compact themed cards (X=10, W=316)
 AddStyledCard(this,font,UIRECT(10.0f,28.0f,316.0f,102.0f),
  D3DCOLOR_ARGB(235,21,27,39),D3DCOLOR_ARGB(245,30,44,66),D3DCOLOR_ARGB(200,72,102,146),kBotSec1Title);
 AddStyledCard(this,font,UIRECT(10.0f,136.0f,316.0f,74.0f),
  D3DCOLOR_ARGB(235,19,31,34),D3DCOLOR_ARGB(245,25,48,54),D3DCOLOR_ARGB(200,60,114,124),kBotSec2Title);
 AddStyledCard(this,font,UIRECT(10.0f,216.0f,316.0f,74.0f),
  D3DCOLOR_ARGB(235,33,27,21),D3DCOLOR_ARGB(245,56,42,27),D3DCOLOR_ARGB(200,132,102,64),kBotSec3Title);
 AddStyledCard(this,font,UIRECT(10.0f,296.0f,316.0f,82.0f),
  D3DCOLOR_ARGB(235,24,22,35),D3DCOLOR_ARGB(245,40,34,62),D3DCOLOR_ARGB(200,96,86,144),kBotSec4Title);
 AddStyledCard(this,font,UIRECT(10.0f,384.0f,316.0f,66.0f),
  D3DCOLOR_ARGB(235,20,30,26),D3DCOLOR_ARGB(245,26,52,44),D3DCOLOR_ARGB(200,68,140,112),kBotSec5Title);

 // Section 1: Scan range slider + value box + F1..F4 quick pages
 m_pScanRangeStatic=new CBasicTextBox;m_pScanRangeStatic->CreateSub(this,"AUTO_PILOT_SCAN_RANGE_STATIC");m_pScanRangeStatic->SetFont(font);m_pScanRangeStatic->SetTextAlign(TEXT_ALIGN_LEFT|TEXT_ALIGN_CENTER_Y);m_pScanRangeStatic->SetLocalPos(UIRECT(18.0f,54.0f,36.0f,18.0f));m_pScanRangeStatic->SetOneLineText(kBotRadiusShort,NS_UITEXTCOLOR::WHITE);RegisterControl(m_pScanRangeStatic);
 m_pScanRangeProgressBar=new CBasicProgressBar;m_pScanRangeProgressBar->CreateSub(this,"AUTO_PILOT_SCAN_RANGE_PROGRESS");m_pScanRangeProgressBar->CreateOverImage("AUTO_PILOT_SCAN_RANGE_PROGRESS_OVERIMAGE");SetProgressResize(m_pScanRangeProgressBar,UIRECT(56.0f,60.0f,176.0f,6.0f));RegisterControl(m_pScanRangeProgressBar);
 m_pScanRangeDummyControl=new CUIControl;m_pScanRangeDummyControl->CreateSub(this,"AUTO_PILOT_SCAN_RANGE_PROGRESS_DUMMY",UI_FLAG_DEFAULT,AUTO_PILOT_SCAN_RANGE_PROGRESS);m_pScanRangeDummyControl->SetLocalPos(UIRECT(54.0f,52.0f,180.0f,22.0f));RegisterControl(m_pScanRangeDummyControl);
 AddSolidFill(this,UIRECT(238.0f,53.0f,80.0f,20.0f),D3DCOLOR_ARGB(235,12,16,24));
 AddSolidFill(this,UIRECT(238.0f,53.0f,80.0f,1.0f),D3DCOLOR_ARGB(200,90,122,168));
 AddSolidFill(this,UIRECT(238.0f,72.0f,80.0f,1.0f),D3DCOLOR_ARGB(200,90,122,168));
 AddSolidFill(this,UIRECT(238.0f,53.0f,1.0f,20.0f),D3DCOLOR_ARGB(200,90,122,168));
 AddSolidFill(this,UIRECT(317.0f,53.0f,1.0f,20.0f),D3DCOLOR_ARGB(200,90,122,168));
 m_pScanRangeTextBox=new CBasicTextBox;m_pScanRangeTextBox->CreateSub(this,"AUTO_PILOT_SCAN_RANGE_VALUE");m_pScanRangeTextBox->SetFont(font);m_pScanRangeTextBox->SetTextAlign(TEXT_ALIGN_CENTER_X|TEXT_ALIGN_CENTER_Y);m_pScanRangeTextBox->SetLocalPos(UIRECT(240.0f,54.0f,76.0f,18.0f));RegisterControl(m_pScanRangeTextBox);

 auto caption=[this,font](const char* id,const UIRECT& rect,int align,const char* text,D3DCOLOR color){CBasicTextBox* label=new CBasicTextBox;label->CreateSub(this,id);label->SetFont(font);label->SetTextAlign(align);label->SetLocalPos(rect);label->SetOneLineText(text,color);label->SetNoMessage(TRUE);RegisterControl(label);};
 caption("AUTO_PILOT_PASSIVE_INFO",UIRECT(14.0f,108.0f,308.0f,16.0f),TEXT_ALIGN_CENTER_X|TEXT_ALIGN_CENTER_Y,kBotPassiveInfo,NS_UITEXTCOLOR::SILVER);

 for(int i=0;i<4;++i){
  CString xml,text;
  const float baseX=18.0f+i*76.0f;
  xml.Format("AUTO_PILOT_PAGE_CHECK_F%d",i+1);
  m_checks[i]=new CCheckBox;m_checks[i]->CreateSub(this,xml,UI_FLAG_DEFAULT,AUTO_PILOT_CHECK_FIRST+i);m_checks[i]->CreateSubControl("PLATINUM_CHECKBOX_OFF","PLATINUM_CHECKBOX_ON");m_checks[i]->SetLocalPos(UIRECT(baseX,82.0f,16.0f,16.0f));RegisterControl(m_checks[i]);
  xml.Format("AUTO_PILOT_PAGE_F%d",i+1);text.Format("F%d",i+1);
  m_pages[i]=MakeButton(xml,AUTO_PILOT_PAGE_FIRST+i,text);SetRectResize(m_pages[i],UIRECT(baseX+20.0f,81.0f,50.0f,18.0f));
 }

 // Section 2: Party & Buff (stacked cleanly)
 m_follow=MakeButton("AUTO_PILOT_FOLLOW_LEADER",AUTO_PILOT_FOLLOW,kBotFollowOff);SetRectResize(m_follow,UIRECT(18.0f,162.0f,300.0f,20.0f));
 m_recast=MakeButton("AUTO_PILOT_AUTO_RECAST",AUTO_PILOT_RECAST,kBotRecastOn);SetRectResize(m_recast,UIRECT(18.0f,185.0f,300.0f,20.0f));

 // Section 3: Auto Items
 m_pet=MakeButton("AUTO_PILOT_PET_FOOD",AUTO_PILOT_PET,ItemLabel(kBotPetLabel,NATIVEID_NULL(),0xffff,0xffff));SetRectResize(m_pet,UIRECT(18.0f,242.0f,300.0f,20.0f));
 m_card=MakeButton("AUTO_PILOT_BUFF_CARD",AUTO_PILOT_CARD,ItemLabel(kBotCardLabel,NATIVEID_NULL(),0xffff,0xffff));SetRectResize(m_card,UIRECT(18.0f,265.0f,300.0f,20.0f));

 // Section 4: Quota & Status
 m_quota=new CBasicTextBox;m_quota->CreateSub(this,"AUTO_PILOT_QUOTA_TEXT");m_quota->SetFont(font);m_quota->SetTextAlign(TEXT_ALIGN_CENTER_X|TEXT_ALIGN_CENTER_Y);m_quota->SetLocalPos(UIRECT(16.0f,320.0f,304.0f,18.0f));RegisterControl(m_quota);
 m_timeBar=new CBasicProgressBar;m_timeBar->CreateSub(this,"AUTO_PILOT_TIME_BAR");m_timeBar->CreateOverImage("AUTO_PILOT_TIME_FILL");SetProgressResize(m_timeBar,UIRECT(20.0f,342.0f,296.0f,8.0f));RegisterControl(m_timeBar);
 m_status=new CBasicTextBox;m_status->CreateSub(this,"AUTO_PILOT_STATUS_TEXT");m_status->SetFont(font);m_status->SetTextAlign(TEXT_ALIGN_CENTER_X|TEXT_ALIGN_CENTER_Y);m_status->SetLocalPos(UIRECT(16.0f,354.0f,304.0f,18.0f));RegisterControl(m_status);

 // Section 5: Offline Mode (Offline Bot / Offline AFK)
 m_offlineHunt=MakeButton("AUTO_PILOT_BUTTON_APPLY",AUTO_PILOT_OFFLINE_HUNT,kBotOffHunt);SetRectResize(m_offlineHunt,UIRECT(18.0f,409.0f,146.0f,20.0f));
 m_offlineAfk=MakeButton("AUTO_PILOT_BUTTON_APPLY",AUTO_PILOT_OFFLINE_AFK,kBotOffAfk);SetRectResize(m_offlineAfk,UIRECT(172.0f,409.0f,146.0f,20.0f));
 m_offlineHint=new CBasicTextBox;m_offlineHint->CreateSub(this,"AUTO_PILOT_STATUS_TEXT");m_offlineHint->SetFont(font);m_offlineHint->SetTextAlign(TEXT_ALIGN_CENTER_X|TEXT_ALIGN_CENTER_Y);m_offlineHint->SetLocalPos(UIRECT(14.0f,432.0f,308.0f,16.0f));m_offlineHint->SetOneLineText(kBotOffHint,NS_UITEXTCOLOR::PALEGREEN);m_offlineHint->SetNoMessage(TRUE);RegisterControl(m_offlineHint);

 // Footer buttons
 m_pToggleButton=MakeButton("AUTO_PILOT_BUTTON_TOGGLE",AUTO_PILOT_TOGGLE_BUTTON,kBotStart);SetRectResize(m_pToggleButton,UIRECT(14.0f,457.0f,98.0f,20.0f));
 m_pApplyButton=MakeButton("AUTO_PILOT_BUTTON_APPLY",AUTO_PILOT_APPLY_BUTTON,kBotApply);SetRectResize(m_pApplyButton,UIRECT(119.0f,457.0f,98.0f,20.0f));
 m_pCloseButton=MakeButton("AUTO_PILOT_BUTTON_CLOSE",AUTO_PILOT_CLOSE_BUTTON,kBotClose);SetRectResize(m_pCloseButton,UIRECT(224.0f,457.0f,98.0f,20.0f));

 RefreshOptions();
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
 if(m_follow)m_follow->SetOneLineText(m_options.followLeader?kBotFollowOn:kBotFollowOff);if(m_recast)m_recast->SetOneLineText(m_options.autoReskill?kBotRecastOn:kBotRecastOff);if(m_pet)m_pet->SetOneLineText(ItemLabel(kBotPetLabel,m_options.petFoodID,m_options.petFoodX,m_options.petFoodY));if(m_card)m_card->SetOneLineText(ItemLabel(kBotCardLabel,m_options.buffCardID,m_options.buffCardX,m_options.buffCardY));
 const bool pending = DxGlobalStage::GetInstance().IsOfflineRequestPending();
 if(m_offlineHunt)m_offlineHunt->SetOneLineText(pending?kBotOffCancel:kBotOffHunt);
 if(m_offlineAfk)m_offlineAfk->SetOneLineText(pending?kBotOffCancel:kBotOffAfk);
}
void CAutoPilotWindow::Update(int x,int y,BYTE lb,BYTE mb,BYTE rb,int scroll,float elapsed,BOOL first){
 CUIWindowEx::Update(x,y,lb,mb,rb,scroll,elapsed,first);
 if(first&&m_pScanRangeProgressBar&&m_pScanRangeProgressBar->IsExclusiveSelfControl()){float size=m_pScanRangeProgressBar->GetGlobalPos().sizeX;if(size>0){float percent=(float(x)-m_pScanRangeProgressBar->GetGlobalPos().left)/size;percent=(std::max)(0.0f,(std::min)(1.0f,percent));m_pScanRangeProgressBar->SetPercent(percent);m_fRange=(std::max)(1.0f,floorf(RPARAM::fAutoPilotRangeMax*percent));m_dirty=true;}}
 CString text;if(m_pScanRangeTextBox){text.Format(kBotRangeFmt,m_fRange);m_pScanRangeTextBox->SetOneLineText(text,NS_UITEXTCOLOR::WHITE);}
 GLAutoPilotC* bot=Pilot();if(bot&&bot->StateTick()!=m_seenState){m_seenState=bot->StateTick();if(!m_dirty){m_options=bot->m_config;RestoreSelectedPages();m_fRange=m_options.huntRadius;if(m_pScanRangeProgressBar&&RPARAM::fAutoPilotRangeMax>0)m_pScanRangeProgressBar->SetPercent(m_fRange/RPARAM::fAutoPilotRangeMax);RefreshOptions();}}m_bActive=bot?bot->m_bActive:FALSE;if(m_pToggleButton)m_pToggleButton->SetOneLineText(m_bActive?kBotStop:kBotStart);DWORD remain=bot?bot->RemainingSeconds():0;if(m_quota){text.Format(kBotQuotaFmt,remain/3600,(remain/60)%60,remain%60);m_quota->SetOneLineText(text,NS_UITEXTCOLOR::GOLD);}if(m_timeBar)m_timeBar->SetPercent((std::min)(1.0f,remain/28800.0f));
 if(m_status){DWORD result=bot?bot->LastResult():GLAUTOBOT_DISABLED;const D3DCOLOR color=m_bActive?NS_UITEXTCOLOR::PALEGREEN:(result==0?NS_UITEXTCOLOR::WHITE:NS_UITEXTCOLOR::ORANGE);m_status->SetOneLineText(result<7?kBotStates[result]:kBotStates[1],color);}
 // One-click Offline Hunt auto-arm once AutoBot activates
 if(m_pendingOfflineHunt){
  m_pendingOfflineTimer+=elapsed;
  if(m_bActive){m_pendingOfflineHunt=false;m_pendingOfflineTimer=0.0f;DxGlobalStage::GetInstance().RequestOfflineMode(GLOFFLINE_HUNT);}
  else if(m_pendingOfflineTimer>=2.5f){m_pendingOfflineHunt=false;m_pendingOfflineTimer=0.0f;}
 }
 m_refreshTimer+=elapsed;if(m_refreshTimer>=0.5f){m_refreshTimer=0;RefreshOptions();}
}
void CAutoPilotWindow::TranslateUIMessage(UIGUID id,DWORD message){
 GLAutoPilotC* bot=Pilot();const bool left=CHECK_MOUSEIN_LBUPLIKE(message)!=0,right=CHECK_MOUSEIN_RBUPLIKE(message)!=0;
 if(bot){if(id>=AUTO_PILOT_CHECK_FIRST&&id<=AUTO_PILOT_CHECK_LAST&&(message&UIMSG_CHECKBOX_PUSH)){int page=id-AUTO_PILOT_CHECK_FIRST;SetPageSelected(page,m_checks[page]->IsChecked()!=FALSE);}
 else if(left||right){if(id>=AUTO_PILOT_PAGE_FIRST&&id<=AUTO_PILOT_PAGE_LAST&&left){int page=id-AUTO_PILOT_PAGE_FIRST;SetPageSelected(page,!m_pageSelected[page]);}
 else if(id==AUTO_PILOT_FOLLOW&&left){m_options.followLeader=!m_options.followLeader;m_dirty=true;RefreshOptions();}else if(id==AUTO_PILOT_RECAST&&left){m_options.autoReskill=!m_options.autoReskill;m_dirty=true;RefreshOptions();}
 else if(id==AUTO_PILOT_PET||id==AUTO_PILOT_CARD){bool pet=id==AUTO_PILOT_PET;if(right){if(pet){m_options.petFoodX=m_options.petFoodY=0xffff;m_options.petFoodID.ResetNativeID();m_options.petFoodInstance=0;}else{m_options.buffCardX=m_options.buffCardY=0xffff;m_options.buffCardID.ResetNativeID();m_options.buffCardInstance=0;}}else bot->NextItemSlot(pet,m_options);m_dirty=true;RefreshOptions();}
 else if((id==AUTO_PILOT_APPLY_BUTTON||id==AUTO_PILOT_TOGGLE_BUTTON)&&left){m_options.huntRadius=m_fRange;SnapshotSelectedPages();bot->Configure(id==AUTO_PILOT_APPLY_BUTTON?m_bActive:!m_bActive,m_options);m_dirty=false;}
 else if(id==AUTO_PILOT_OFFLINE_HUNT&&left){
  if(DxGlobalStage::GetInstance().IsOfflineRequestPending()){m_pendingOfflineHunt=false;DxGlobalStage::GetInstance().CancelOfflineRequest();}
  else{
   GLCharacter* actor=LocalBotCharacter();
   const bool aqActive=(actor&&actor->m_pAutoQuest&&actor->m_pAutoQuest->IsActive());
   if(m_bActive||aqActive){DxGlobalStage::GetInstance().RequestOfflineMode(GLOFFLINE_HUNT);}
   else{m_options.huntRadius=m_fRange;SnapshotSelectedPages();bot->Configure(TRUE,m_options);m_dirty=false;m_pendingOfflineHunt=true;m_pendingOfflineTimer=0.0f;}
  }
  RefreshOptions();
 }
 else if(id==AUTO_PILOT_OFFLINE_AFK&&left){
  m_pendingOfflineHunt=false;
  if(DxGlobalStage::GetInstance().IsOfflineRequestPending())DxGlobalStage::GetInstance().CancelOfflineRequest();
  else DxGlobalStage::GetInstance().RequestOfflineMode(GLOFFLINE_AFK);
  RefreshOptions();
 }}}
 if(id==AUTO_PILOT_SCAN_RANGE_PROGRESS&&m_pScanRangeProgressBar){if(CHECK_MOUSE_IN(message)&&CHECK_LB_DOWN_LIKE(message))m_pScanRangeProgressBar->SetExclusiveControl();if(CHECK_LB_UP_LIKE(message))m_pScanRangeProgressBar->ResetExclusiveControl();}
 if((id==AUTO_PILOT_CLOSE_BUTTON||id==ET_CONTROL_BUTTON)&&left)CInnerInterface::GetInstance().HideGroup(GetWndID());if((id==ET_CONTROL_TITLE||id==ET_CONTROL_TITLE_F)&&(message&UIMSG_LB_DUP)&&CHECK_MOUSE_IN(message))CInnerInterface::GetInstance().SetDefaultPosInterface(GetWndID());CUIWindowEx::TranslateUIMessage(id,message);
}
void CAutoPilotWindow::SetVisibleSingle(BOOL visible){CUIGroup::SetVisibleSingle(visible);if(visible){LoadCurrentOption();GLAutoPilotC* bot=Pilot();if(bot)bot->QueryState();}}
void CAutoPilotWindow::LoadCurrentOption(){GLAutoPilotC* bot=Pilot();if(!bot)return;m_options=bot->m_config;if(bot->StateTick())RestoreSelectedPages();m_seenState=bot->StateTick();m_dirty=false;m_pendingOfflineHunt=false;m_pendingOfflineTimer=0.0f;m_bActive=bot->m_bActive;m_fRange=m_options.huntRadius;if(m_pScanRangeProgressBar&&RPARAM::fAutoPilotRangeMax>0)m_pScanRangeProgressBar->SetPercent(m_fRange/RPARAM::fAutoPilotRangeMax);RefreshOptions();}
