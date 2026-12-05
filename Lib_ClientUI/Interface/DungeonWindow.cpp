#include "stdafx.h"
#include "DungeonWindow.h"
#include "BasicTextBox.h"
#include "BasicTextButton.h"
#include "BasicButton.h"
#include "BasicLineBox.h"
#include "InnerInterface.h"
#include "UITextControl.h"
#include "../../Lib_Client/G-Logic/GLDungeonClient.h"
#include "../../Lib_Client/G-Logic/GLGaeaClient.h"
#include "../../Lib_Engine/DxCommon/DxFontMan.h"
#include "../../Lib_Engine/DxCommon/d3dfont.h"
#include <float.h>

namespace
{
    const char* const actions[]={"\xC3\xD5\xE0\xBF\xC3\xAA","\xE0\xA2\xE9\xD2\xE0\xC5\xE8\xB9","\xA1\xC5\xD1\xBA\xE0\xA2\xE9\xD2\xCB\xE9\xCD\xA7","\xCD\xCD\xA1\xA8\xD2\xA1\xCB\xE9\xCD\xA7","\xC3\xD1\xBA\xC3\xD2\xA7\xC7\xD1\xC5"};
    const char* const phases[]={"\xC2\xD1\xA7\xE4\xC1\xE8\xE4\xB4\xE9\xE0\xA2\xE9\xD2\xCB\xE9\xCD\xA7","\xA1\xD3\xC5\xD1\xA7\xA8\xCD\xA7\xCA\xD4\xB7\xB8\xD4\xEC","\xA1\xD3\xC5\xD1\xA7\xCA\xC3\xE9\xD2\xA7\xCB\xE9\xCD\xA7","\xA1\xD3\xC5\xD1\xA7\xE2\xCB\xC5\xB4\xE0\xA2\xE9\xD2\xCB\xE9\xCD\xA7","\xA1\xD3\xC5\xD1\xA7\xB5\xE8\xCD\xCA\xD9\xE9","\xBC\xE8\xD2\xB9\xB4\xD1\xB9\xE0\xA8\xD5\xE9\xC2\xB9\xE1\xC5\xE9\xC7","\xCB\xE9\xCD\xA7\xCA\xD4\xE9\xB9\xCA\xD8\xB4\xE1\xC5\xE9\xC7"};
    const char* const results[]={"\xBE\xC3\xE9\xCD\xC1\xE3\xAA\xE9\xA7\xD2\xB9","\xB4\xD1\xB9\xE0\xA8\xD5\xE9\xC2\xB9\xC2\xD1\xA7\xE4\xC1\xE8\xE0\xBB\xD4\xB4\xE3\xAA\xE9\xA7\xD2\xB9","\xA2\xE9\xCD\xC1\xD9\xC5\xE4\xC1\xE8\xB6\xD9\xA1\xB5\xE9\xCD\xA7\x20\xA1\xC3\xD8\xB3\xD2\xC3\xD5\xE0\xBF\xC3\xAA","\xE0\xC5\xE0\xC7\xC5\xE4\xC1\xE8\xB6\xD6\xA7\xE0\xA7\xD7\xE8\xCD\xB9\xE4\xA2","\xA8\xD3\xB9\xC7\xB9\xCA\xC1\xD2\xAA\xD4\xA1\xCB\xC3\xD7\xCD\xCA\xB6\xD2\xB9\xD0\xBB\xD2\xC3\xEC\xB5\xD5\xE9\xE4\xC1\xE8\xB6\xD9\xA1\xB5\xE9\xCD\xA7","\xC1\xD5\xCB\xE9\xCD\xA7\xCD\xC2\xD9\xE8\xE1\xC5\xE9\xC7\x20\xCB\xC3\xD7\xCD\xC3\xD0\xBA\xBA\xA1\xD3\xC5\xD1\xA7\xB4\xD3\xE0\xB9\xD4\xB9\xA1\xD2\xC3","\xCA\xD4\xB7\xB8\xD4\xEC\xE0\xA2\xE9\xD2\xE0\xC5\xE8\xB9\xC7\xD1\xB9\xB9\xD5\xE9\xCB\xC1\xB4\xE1\xC5\xE9\xC7","\xB0\xD2\xB9\xA2\xE9\xCD\xC1\xD9\xC5\xE4\xC1\xE8\xBE\xC3\xE9\xCD\xC1\x20\xA1\xC3\xD8\xB3\xD2\xC5\xCD\xA7\xE3\xCB\xC1\xE8","\xE1\xBC\xB9\xB7\xD5\xE8\xE4\xC1\xE8\xBE\xC3\xE9\xCD\xC1\xE3\xAA\xE9\xA7\xD2\xB9","\xE2\xCB\xC5\xB4\xE1\xBC\xB9\xB7\xD5\xE8\xE4\xC1\xE8\xCA\xD3\xE0\xC3\xE7\xA8","\xCB\xC1\xB4\xE0\xC7\xC5\xD2\xC3\xCD\x20\xA1\xC3\xD8\xB3\xD2\xC3\xD5\xE0\xBF\xC3\xAA","\xE4\xC1\xE8\xC1\xD5\xC3\xD2\xA7\xC7\xD1\xC5\xA4\xE9\xD2\xA7\xC3\xD1\xBA","\xE4\xC1\xE8\xCD\xB9\xD8\xAD\xD2\xB5\xE3\xCB\xE9\xB7\xD3\xC3\xD2\xC2\xA1\xD2\xC3\xB9\xD5\xE9"};
}

CDungeonWindow::CDungeonWindow():m_requirements(NULL),m_reward(NULL),m_phase(NULL),m_progress(NULL),m_status(NULL),m_selected(0),m_clickDelay(0)
{memset(m_definitions,0,sizeof(m_definitions));memset(m_actions,0,sizeof(m_actions));}
CBasicTextBox* CDungeonWindow::Text(CD3DFontPar* font,const UIRECT& bounds)
{
    CBasicTextBox* text=new CBasicTextBox;
    text->CreateSub(this,"AUTO_POTION_HP_STATIC");text->SetFont(font);text->SetLocalPos(bounds);
    text->SetTextAlign(TEXT_ALIGN_LEFT|TEXT_ALIGN_CENTER_Y);text->SetNoMessage(TRUE);RegisterControl(text);return text;
}
CBasicTextButton* CDungeonWindow::Button(const char* label,UIGUID id,const UIRECT& bounds)
{
    CBasicTextButton* button=new CBasicTextButton;
    button->CreateSub(this,"BASIC_TEXT_BUTTON18",UI_FLAG_XSIZE,id);
    button->CreateBaseButton("AUTO_POTION_BUTTON_APPLY",CBasicTextButton::SIZE18,CBasicButton::CLICK_FLIP,label);
    const UIRECT old=button->GetLocalPos();button->AlignSubControl(old,bounds);button->SetLocalPos(bounds);
    RegisterControl(button);return button;
}
void CDungeonWindow::CreateSubControl()
{
    const UIRECT old=GetLocalPos(),bounds(old.left,old.top,600,392);
    const WORD flags=GetAlignFlag();SetAlignFlag(flags|UI_FLAG_XSIZE|UI_FLAG_YSIZE);
    AlignSubControl(old,bounds);SetAlignFlag(flags);SetLocalPos(bounds);
    auto addPanel=[this](const UIRECT& rect){
        CBasicLineBox* box=new CBasicLineBox;
        box->CreateSub(this,"BASIC_LINE_BOX_OPTION",UI_FLAG_XSIZE|UI_FLAG_YSIZE);
        box->CreateBaseBoxOption("AUTO_POTION_HP_LINE");
        const UIRECT bOld=box->GetLocalPos();box->AlignSubControl(bOld,rect);box->SetLocalPos(rect);
        box->SetNoMessage(TRUE);RegisterControl(box);
    };
    addPanel(UIRECT(10,26,580,60));
    addPanel(UIRECT(10,90,580,56));
    addPanel(UIRECT(10,152,580,108));
    addPanel(UIRECT(10,266,580,100));
    CD3DFontPar* font=DxFontMan::GetInstance().LoadDxFont(_DEFAULT_FONT,9,_DEFAULT_FONT_SHADOW_FLAG);
    Text(font,UIRECT(18,31,564,18))->SetOneLineText("\xE0\xC5\xD7\xCD\xA1\xB4\xD1\xB9\xE0\xA8\xD5\xE9\xC2\xB9\x20\xE1\xC5\xE9\xC7\xA1\xB4\xBB\xD8\xE8\xC1\xB4\xE9\xD2\xB9\xC5\xE8\xD2\xA7\xE0\xBE\xD7\xE8\xCD\xB4\xD3\xE0\xB9\xD4\xB9\xA1\xD2\xC3",NS_UITEXTCOLOR::GOLD);
    for(DWORD i=0;i<JDungeon::MaxDefinitions;++i) m_definitions[i]=Button("",SelectFirst+i,UIRECT(18+i*288.0f,54,276,24));
    m_requirements=Text(font,UIRECT(18,95,564,22));m_reward=Text(font,UIRECT(18,120,564,22));
    m_phase=Text(font,UIRECT(18,158,564,22));m_progress=Text(font,UIRECT(18,184,564,22));
    m_status=Text(font,UIRECT(18,214,564,38));
    Text(font,UIRECT(18,272,564,20))->SetOneLineText("\xE0\xA2\xE9\xD2\xE0\xC5\xE8\xB9\x3A\x20\xA8\xCD\xA7\xCA\xD4\xB7\xB8\xD4\xEC\xC7\xD1\xB9\xB9\xD5\xE9\x20\x7C\x20\xA1\xC5\xD1\xBA\xE0\xA2\xE9\xD2\xCB\xE9\xCD\xA7\x3A\x20\xE0\xA2\xE9\xD2\xCB\xE9\xCD\xA7\xE0\xB4\xD4\xC1\xCB\xC5\xD1\xA7\xCB\xC5\xD8\xB4",NS_UITEXTCOLOR::SILVER);
    Text(font,UIRECT(18,294,564,20))->SetOneLineText("\xCD\xCD\xA1\xA8\xD2\xA1\xCB\xE9\xCD\xA7\x3A\x20\xA1\xC5\xD1\xBA\xE1\xBC\xB9\xB7\xD5\xE8\xBB\xC5\xCD\xB4\xC0\xD1\xC2\x20\x7C\x20\xC3\xD1\xBA\xC3\xD2\xA7\xC7\xD1\xC5\x3A\x20\xC3\xD1\xBA\xBE\xE9\xCD\xC2\xCD\xCD\xB9\xE4\xC5\xB9\xEC\xB7\xD5\xE8\xA4\xE9\xD2\xA7\xC3\xD1\xBA",NS_UITEXTCOLOR::SILVER);
    static const DWORD order[]={JDungeon::Enter,JDungeon::Rejoin,JDungeon::Leave,JDungeon::Claim,JDungeon::Info};
    for(DWORD i=0;i<5;++i) m_actions[order[i]]=Button(actions[order[i]],ActionFirst+order[i],UIRECT(18+i*114.0f,330,106,24));
    Refresh();
}
const JDungeon::DefinitionView* CDungeonWindow::Selected() const
{
    const GLMSG::SNET_JDUNGEON_STATE& state=GLDungeonClient::Get().State();
    for(DWORD i=0;i<state.count && i<JDungeon::MaxDefinitions;++i) if(state.definitions[i].id==m_selected) return &state.definitions[i];
    return NULL;
}
bool CDungeonWindow::Allowed(DWORD action) const
{
    const GLDungeonClient& client=GLDungeonClient::Get();
    if(action==JDungeon::Info) return !client.Waiting();
    if(!client.HasState() || client.BadProtocol() || client.Waiting()) return false;
    const JDungeon::DefinitionView* definition=Selected();if(!definition) return false;
    const GLMSG::SNET_JDUNGEON_STATE& state=client.State();
    const bool sameRoom=state.dungeon==m_selected && JDungeon::Nonzero(state.room);
    if(action==JDungeon::Enter) return (state.phase==JDungeon::None || state.phase==JDungeon::Closed) &&
        definition->used<definition->dailyLimit && GLGaeaClient::GetInstance().GetCharacterLogic().m_wLevel>=definition->minLevel;
    if(action==JDungeon::Rejoin) return sameRoom && (state.phase==JDungeon::Entering || state.phase==JDungeon::Running);
    if(action==JDungeon::Leave) return sameRoom && state.phase>=JDungeon::Creating && state.phase<=JDungeon::Reward;
    if(action==JDungeon::Claim) return definition->pendingRewards>0;
    return false;
}
void CDungeonWindow::Refresh()
{
    if(!m_status) return;
    GLDungeonClient& client=GLDungeonClient::Get();const GLMSG::SNET_JDUNGEON_STATE& state=client.State();
    if(!Selected() && state.count) {m_selected=state.definitions[0].id;for(DWORD i=0;i<state.count;++i) if(state.definitions[i].id==state.dungeon) m_selected=state.dungeon;}
    for(DWORD i=0;i<JDungeon::MaxDefinitions;++i)
    {
        CBasicTextButton* button=m_definitions[i];if(!button) continue;
        button->SetVisibleSingle(i<state.count);button->ClearText();
        if(i<state.count) button->AddText(state.definitions[i].name,state.definitions[i].id==m_selected?NS_UITEXTCOLOR::YELLOW:NS_UITEXTCOLOR::WHITE);
    }
    CString text;const JDungeon::DefinitionView* definition=Selected();
    if(definition)
    {
        const DWORD remaining=definition->used<definition->dailyLimit?definition->dailyLimit-definition->used:0;
        text.Format("\xE0\xC5\xE0\xC7\xC5\xA2\xD1\xE9\xB9\xB5\xE8\xD3\x20\x25\x75\x20\x7C\x20\xCA\xC1\xD2\xAA\xD4\xA1\xE4\xC1\xE8\xE0\xA1\xD4\xB9\x20\x25\x75\x20\xA4\xB9\x20\x7C\x20\xCA\xD4\xB7\xB8\xD4\xEC\xC7\xD1\xB9\xB9\xD5\xE9\xE0\xCB\xC5\xD7\xCD\x20\x25\x75\x20\x2F\x20\x25\x75\x20\xA4\xC3\xD1\xE9\xA7",definition->minLevel,definition->memberLimit,remaining,definition->dailyLimit);
        m_requirements->SetOneLineText(text,NS_UITEXTCOLOR::WHITE);
        text.Format("\xC3\xD2\xA7\xC7\xD1\xC5\x20\x25\x75\x20\xBE\xE9\xCD\xC2\xCD\xCD\xB9\xE4\xC5\xB9\xEC\x20\x7C\x20\xE0\xC7\xC5\xD2\x20\x25\x75\x20\xB9\xD2\xB7\xD5\x20\x7C\x20\xC3\xD2\xA7\xC7\xD1\xC5\xA4\xE9\xD2\xA7\xC3\xD1\xBA\x20\x25\x75\x20\xA4\xC3\xD1\xE9\xA7",definition->rewardPoints,definition->duration/60,definition->pendingRewards);
        m_reward->SetOneLineText(text,NS_UITEXTCOLOR::WHITE);
    }
    else
    {
        m_requirements->SetOneLineText("\xC2\xD1\xA7\xE4\xC1\xE8\xC1\xD5\xA2\xE9\xCD\xC1\xD9\xC5\xB4\xD1\xB9\xE0\xA8\xD5\xE9\xC2\xB9\xA8\xD2\xA1\xE0\xAB\xD4\xC3\xEC\xBF\xE0\xC7\xCD\xC3\xEC",NS_UITEXTCOLOR::WHITE);
        m_reward->SetOneLineText("\xA1\xB4\xC3\xD5\xE0\xBF\xC3\xAA\xE0\xBE\xD7\xE8\xCD\xCD\xE8\xD2\xB9\xE0\xA7\xD7\xE8\xCD\xB9\xE4\xA2\xE1\xC5\xD0\xCA\xD4\xB7\xB8\xD4\xEC\xC5\xE8\xD2\xCA\xD8\xB4",NS_UITEXTCOLOR::WHITE);
    }
    text.Format("\xCA\xB6\xD2\xB9\xD0\xCB\xE9\xCD\xA7\x3A\x20\x25\x73",phases[state.phase<=JDungeon::Closed?state.phase:0]);m_phase->SetOneLineText(text,NS_UITEXTCOLOR::YELLOW);
    const DWORD seconds=client.RemainingSeconds();
    text.Format("\xE0\xC7\xC5\xD2\xA4\xA7\xE0\xCB\xC5\xD7\xCD\x20\x25\x30\x32\x75\x3A\x25\x30\x32\x75\x20\x7C\x20\xE0\xC7\xBF\x20\x25\x75\x20\x2F\x20\x25\x75\x20\x7C\x20\xC1\xCD\xB9\xCA\xE0\xB5\xCD\xC3\xEC\xE0\xCB\xC5\xD7\xCD\x20\x25\x75\x20\xB5\xD1\xC7",seconds/60,seconds%60,state.wave,state.waves,state.alive);
    m_progress->SetOneLineText(text,NS_UITEXTCOLOR::WHITE);
    const char* status=results[state.result<=JDungeon::Denied?state.result:JDungeon::Invalid];
    if(!client.HasState()) status="\xA1\xD3\xC5\xD1\xA7\xC3\xCD\xA2\xE9\xCD\xC1\xD9\xC5\xB4\xD1\xB9\xE0\xA8\xD5\xE9\xC2\xB9\xA8\xD2\xA1\xE0\xAB\xD4\xC3\xEC\xBF\xE0\xC7\xCD\xC3\xEC";
    if(client.Waiting()) status="\xA1\xD3\xC5\xD1\xA7\xB4\xD3\xE0\xB9\xD4\xB9\xA1\xD2\xC3\x20\xA1\xC3\xD8\xB3\xD2\xC3\xCD\xCA\xD1\xA1\xA4\xC3\xD9\xE8";
    if(client.TimedOut()) status="\xE0\xAB\xD4\xC3\xEC\xBF\xE0\xC7\xCD\xC3\xEC\xC2\xD1\xA7\xE4\xC1\xE8\xB5\xCD\xBA\x20\xA1\xC3\xD8\xB3\xD2\xA1\xB4\xC3\xD5\xE0\xBF\xC3\xAA\xE0\xBE\xD7\xE8\xCD\xB5\xC3\xC7\xA8\xCA\xB6\xD2\xB9\xD0\xC5\xE8\xD2\xCA\xD8\xB4";
    if(client.BadProtocol()) status="\xA2\xE9\xCD\xC1\xD9\xC5\xB4\xD1\xB9\xE0\xA8\xD5\xE9\xC2\xB9\xE4\xC1\xE8\xB5\xC3\xA7\xA1\xD1\xBA\xBA\xD4\xC5\xB4\xEC\xB9\xD5\xE9\x20\xA1\xC3\xD8\xB3\xD2\xCD\xD1\xBB\xE0\xB4\xB5\x20\x43\x6C\x69\x65\x6E\x74\x20\xE1\xC5\xD0\x20\x53\x65\x72\x76\x65\x72\x20\xE3\xCB\xE9\xB5\xC3\xA7\xA1\xD1\xB9";
    m_status->SetOneLineText(status,NS_UITEXTCOLOR::WHITE);
    for(DWORD action=0;action<5;++action) if(m_actions[action])
    {m_actions[action]->ClearText();m_actions[action]->AddText(actions[action],Allowed(action)?NS_UITEXTCOLOR::WHITE:NS_UITEXTCOLOR::DARKGRAY);}
}
void CDungeonWindow::Update(int x,int y,BYTE l,BYTE m,BYTE r,int scroll,float elapsed,BOOL first)
{
    CUIWindowEx::Update(x,y,l,m,r,scroll,elapsed,first);
    if(_finite(elapsed) && elapsed>=0) m_clickDelay=m_clickDelay>elapsed?m_clickDelay-elapsed:0;
    Refresh();
}
void CDungeonWindow::SetVisibleSingle(BOOL visible)
{CUIWindowEx::SetVisibleSingle(visible);if(visible) Refresh();}
void CDungeonWindow::TranslateUIMessage(UIGUID id,DWORD message)
{
    CUIWindowEx::TranslateUIMessage(id,message);
    if(!CHECK_MOUSEIN_LBUPLIKE(message) || m_clickDelay>0) return;
    const GLMSG::SNET_JDUNGEON_STATE& state=GLDungeonClient::Get().State();
    if(id>=SelectFirst && id<SelectFirst+JDungeon::MaxDefinitions)
    {
        const DWORD index=id-SelectFirst;if(index<state.count) {m_selected=state.definitions[index].id;Refresh();}return;
    }
    if(id>=ActionFirst && id<ActionFirst+5)
    {
        const DWORD action=id-ActionFirst;if(!Allowed(action)) return;
        GLDungeonClient::Get().Send(m_selected,action);m_clickDelay=0.75f;Refresh();
    }
}
