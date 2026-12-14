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

CDungeonWindow::CDungeonWindow()
    : m_closeButton(NULL), m_titleBar(NULL), m_descLevel(NULL), m_descMembers(NULL), m_descLimit(NULL),
      m_descDuration(NULL), m_rewPoints(NULL), m_rewPending(NULL), m_phaseVal(NULL), m_timeVal(NULL),
      m_waveVal(NULL), m_mobVal(NULL), m_status(NULL), m_bannerCaption(NULL), m_selected(0), m_clickDelay(0)
{
    memset(m_definitions,0,sizeof(m_definitions));
    memset(m_tabHighlights,0,sizeof(m_tabHighlights));
    memset(m_actions,0,sizeof(m_actions));
    memset(m_bannerImages,0,sizeof(m_bannerImages));
}
CBasicTextBox* CDungeonWindow::Text(CD3DFontPar* font,const UIRECT& bounds,int align)
{
    CBasicTextBox* text=new CBasicTextBox;
    text->CreateSub(this,"AUTO_POTION_HP_STATIC");text->SetFont(font);text->SetLocalPos(bounds);
    text->SetTextAlign(align<0?(TEXT_ALIGN_LEFT|TEXT_ALIGN_CENTER_Y):align);text->SetNoMessage(TRUE);RegisterControl(text);return text;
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
    const UIRECT old=GetLocalPos(),bounds(old.left,old.top,560.0f,438.0f);
    const WORD flags=GetAlignFlag();SetAlignFlag(flags|UI_FLAG_XSIZE|UI_FLAG_YSIZE);
    AlignSubControl(old,bounds);SetAlignFlag(flags);SetLocalPos(bounds);

    auto addFill=[this](const UIRECT& rc,D3DCOLOR col){
        CUIControl* p=new CUIControl;
        p->CreateSub(this,"LIVE_SHOP_CART_DIVIDER",UI_FLAG_XSIZE|UI_FLAG_YSIZE);
        p->SetLocalPos(rc);p->SetDiffuse(col);p->SetNoMessage(TRUE);RegisterControl(p);return p;
    };
    auto addBox=[&addFill](const UIRECT& rc,D3DCOLOR fillCol,D3DCOLOR borderCol){
        addFill(rc,fillCol);
        addFill(UIRECT(rc.left,rc.top,rc.sizeX,1.0f),borderCol);
        addFill(UIRECT(rc.left,rc.top+rc.sizeY-1.0f,rc.sizeX,1.0f),borderCol);
        addFill(UIRECT(rc.left,rc.top,1.0f,rc.sizeY),borderCol);
        addFill(UIRECT(rc.left+rc.sizeX-1.0f,rc.top,1.0f,rc.sizeY),borderCol);
    };

    CD3DFontPar* font=DxFontMan::GetInstance().LoadDxFont(_DEFAULT_FONT,9,_DEFAULT_FONT_SHADOW_FLAG);

    // Top tabs (styled like Competition: Tyranny / PartyBattle / Emperium)
    for(DWORD i=0;i<JDungeon::MaxDefinitions;++i)
    {
        const float tabX=10.0f+i*136.0f;
        m_definitions[i]=Button("",SelectFirst+i,UIRECT(tabX,25.0f,130.0f,22.0f));
        m_tabHighlights[i]=addFill(UIRECT(tabX+2.0f,46.0f,126.0f,2.0f),D3DCOLOR_ARGB(255,245,190,72));
        m_tabHighlights[i]->SetVisibleSingle(FALSE);
    }

    // Main outer competition-style frame
    addBox(UIRECT(8.0f,48.0f,544.0f,350.0f),D3DCOLOR_ARGB(236,20,23,30),D3DCOLOR_ARGB(230,175,182,195));

    // Title banner bar inside frame (like "War of Emperium")
    addBox(UIRECT(14.0f,54.0f,532.0f,24.0f),D3DCOLOR_ARGB(245,12,14,19),D3DCOLOR_ARGB(210,130,138,152));
    m_titleBar=Text(font,UIRECT(24.0f,56.0f,512.0f,20.0f),TEXT_ALIGN_LEFT|TEXT_ALIGN_CENTER_Y);

    // Upper info panel (left description + right banner card)
    addBox(UIRECT(14.0f,82.0f,532.0f,146.0f),D3DCOLOR_ARGB(220,26,30,38),D3DCOLOR_ARGB(200,130,138,152));

    Text(font,UIRECT(24.0f,88.0f,340.0f,18.0f))->SetOneLineText("\x3C\xC3\xD2\xC2\xC5\xD0\xE0\xCD\xD5\xC2\xB4\xB4\xD1\xB9\xE0\xA8\xD5\xE9\xC2\xB9\x3E",NS_UITEXTCOLOR::GREENYELLOW);
    m_descLevel=Text(font,UIRECT(24.0f,107.0f,344.0f,17.0f));
    m_descMembers=Text(font,UIRECT(24.0f,124.0f,344.0f,17.0f));
    m_descLimit=Text(font,UIRECT(24.0f,141.0f,344.0f,17.0f));
    m_descDuration=Text(font,UIRECT(24.0f,158.0f,344.0f,17.0f));

    Text(font,UIRECT(24.0f,179.0f,340.0f,17.0f))->SetOneLineText("\x3C\xC3\xD2\xA7\xC7\xD1\xC5\x3E",NS_UITEXTCOLOR::GREENYELLOW);
    m_rewPoints=Text(font,UIRECT(24.0f,196.0f,344.0f,15.0f));
    m_rewPending=Text(font,UIRECT(24.0f,211.0f,344.0f,15.0f));

    // Right preview artwork box (matches Tyranny/Emperium map thumbnail box)
    addBox(UIRECT(384.0f,88.0f,154.0f,134.0f),D3DCOLOR_ARGB(245,10,12,16),D3DCOLOR_ARGB(220,210,216,226));
    const char* bannerIds[2]={"COMPETITION_CTF_PAGE_INFO_MAP","COMPETITION_WOE_PAGE_INFO_MAP"};
    for(int b=0;b<2;++b)
    {
        CUIControl* img=new CUIControl;
        img->CreateSub(this,bannerIds[b],UI_FLAG_XSIZE|UI_FLAG_YSIZE);
        img->SetLocalPos(UIRECT(386.0f,90.0f,150.0f,130.0f));
        img->SetVisibleSingle(b==0?TRUE:FALSE);
        img->SetNoMessage(TRUE);
        RegisterControl(img);
        m_bannerImages[b]=img;
    }
    addFill(UIRECT(386.0f,198.0f,150.0f,22.0f),D3DCOLOR_ARGB(205,8,10,16));
    m_bannerCaption=Text(font,UIRECT(388.0f,199.0f,146.0f,20.0f),TEXT_ALIGN_CENTER_X|TEXT_ALIGN_CENTER_Y);
    m_bannerCaption->SetOneLineText("\xB4\xD1\xB9\xE0\xA8\xD5\xE9\xC2\xB9\xBB\xC3\xD0\xA8\xD3\xC7\xD1\xB9",NS_UITEXTCOLOR::GOLD);

    // Middle panel: Room status + Enter button (mirrors "<การต่อสู้ครั้งถัดไป>")
    Text(font,UIRECT(16.0f,234.0f,300.0f,18.0f))->SetOneLineText("\x3C\xCA\xB6\xD2\xB9\xD0\xCB\xE9\xCD\xA7\xBB\xD1\xA8\xA8\xD8\xBA\xD1\xB9\x3E",NS_UITEXTCOLOR::WHITE);
    addBox(UIRECT(14.0f,254.0f,532.0f,56.0f),D3DCOLOR_ARGB(240,14,16,22),D3DCOLOR_ARGB(210,150,158,172));

    Text(font,UIRECT(20.0f,260.0f,132.0f,18.0f),TEXT_ALIGN_CENTER_X|TEXT_ALIGN_CENTER_Y)->SetOneLineText("\xCA\xB6\xD2\xB9\xD0\xCB\xE9\xCD\xA7",NS_UITEXTCOLOR::SILVER);
    Text(font,UIRECT(156.0f,260.0f,88.0f,18.0f),TEXT_ALIGN_CENTER_X|TEXT_ALIGN_CENTER_Y)->SetOneLineText("\xE0\xC7\xC5\xD2\xA4\xA7\xE0\xCB\xC5\xD7\xCD",NS_UITEXTCOLOR::SILVER);
    Text(font,UIRECT(248.0f,260.0f,66.0f,18.0f),TEXT_ALIGN_CENTER_X|TEXT_ALIGN_CENTER_Y)->SetOneLineText("\xE0\xC7\xBF",NS_UITEXTCOLOR::SILVER);
    Text(font,UIRECT(318.0f,260.0f,102.0f,18.0f),TEXT_ALIGN_CENTER_X|TEXT_ALIGN_CENTER_Y)->SetOneLineText("\xC1\xCD\xB9\xCA\xE0\xB5\xCD\xC3\xEC\xE0\xCB\xC5\xD7\xCD",NS_UITEXTCOLOR::SILVER);

    m_phaseVal=Text(font,UIRECT(20.0f,282.0f,132.0f,20.0f),TEXT_ALIGN_CENTER_X|TEXT_ALIGN_CENTER_Y);
    m_timeVal=Text(font,UIRECT(156.0f,282.0f,88.0f,20.0f),TEXT_ALIGN_CENTER_X|TEXT_ALIGN_CENTER_Y);
    m_waveVal=Text(font,UIRECT(248.0f,282.0f,66.0f,20.0f),TEXT_ALIGN_CENTER_X|TEXT_ALIGN_CENTER_Y);
    m_mobVal=Text(font,UIRECT(318.0f,282.0f,102.0f,20.0f),TEXT_ALIGN_CENTER_X|TEXT_ALIGN_CENTER_Y);
    m_actions[JDungeon::Enter]=Button(actions[JDungeon::Enter],ActionFirst+JDungeon::Enter,UIRECT(430.0f,270.0f,106.0f,24.0f));

    // Bottom panel: Controls & live message (mirrors "<บันทึกก่อนหน้า>")
    Text(font,UIRECT(16.0f,316.0f,300.0f,18.0f))->SetOneLineText("\x3C\xA1\xD2\xC3\xB4\xD3\xE0\xB9\xD4\xB9\xA1\xD2\xC3\xE1\xC5\xD0\xCA\xB6\xD2\xB9\xD0\xC3\xD0\xBA\xBA\x3E",NS_UITEXTCOLOR::WHITE);
    addBox(UIRECT(14.0f,336.0f,532.0f,54.0f),D3DCOLOR_ARGB(240,14,16,22),D3DCOLOR_ARGB(210,150,158,172));
    m_status=Text(font,UIRECT(22.0f,340.0f,516.0f,18.0f),TEXT_ALIGN_CENTER_X|TEXT_ALIGN_CENTER_Y);

    static const DWORD subOrder[]={JDungeon::Rejoin,JDungeon::Leave,JDungeon::Claim,JDungeon::Info};
    for(DWORD i=0;i<4;++i)
        m_actions[subOrder[i]]=Button(actions[subOrder[i]],ActionFirst+subOrder[i],UIRECT(26.0f+i*128.0f,362.0f,118.0f,22.0f));

    // Bottom-right Close button (like Competition window)
    m_closeButton=Button("\xBB\xD4\xB4",CloseButtonId,UIRECT(440.0f,406.0f,112.0f,22.0f));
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
    DWORD selectedIdx=0;
    for(DWORD i=0;i<JDungeon::MaxDefinitions;++i)
    {
        CBasicTextButton* button=m_definitions[i];if(!button) continue;
        const bool visible=i<state.count;
        const bool isSel=visible && state.definitions[i].id==m_selected;
        if(isSel) selectedIdx=i;
        button->SetVisibleSingle(visible);button->ClearText();
        if(visible) button->AddText(state.definitions[i].name,isSel?NS_UITEXTCOLOR::GOLD:NS_UITEXTCOLOR::WHITE);
        if(m_tabHighlights[i]) m_tabHighlights[i]->SetVisibleSingle(isSel?TRUE:FALSE);
    }
    for(int b=0;b<2;++b)
        if(m_bannerImages[b]) m_bannerImages[b]->SetVisibleSingle((selectedIdx%2)==(DWORD)b?TRUE:FALSE);

    CString text;const JDungeon::DefinitionView* definition=Selected();
    if(definition)
    {
        if(m_titleBar) m_titleBar->SetOneLineText(definition->name,NS_UITEXTCOLOR::ORANGE);
        if(m_bannerCaption) m_bannerCaption->SetOneLineText(definition->name,NS_UITEXTCOLOR::GOLD);
        const DWORD remaining=definition->used<definition->dailyLimit?definition->dailyLimit-definition->used:0;
        text.Format("\x2A\x20\xE0\xC5\xE0\xC7\xC5\xA2\xD1\xE9\xB9\xB5\xE8\xD3\x20\x3A\x20\xE0\xC5\xE0\xC7\xC5\x20\x25\x75\x20\xA2\xD6\xE9\xB9\xE4\xBB",definition->minLevel);
        if(m_descLevel) m_descLevel->SetOneLineText(text,NS_UITEXTCOLOR::WHITE);
        text.Format("\x2A\x20\xCA\xC1\xD2\xAA\xD4\xA1\xBB\xD2\xC3\xEC\xB5\xD5\xE9\x20\x3A\x20\xCA\xD9\xA7\xCA\xD8\xB4\x20\x25\x75\x20\xA4\xB9",definition->memberLimit);
        if(m_descMembers) m_descMembers->SetOneLineText(text,NS_UITEXTCOLOR::WHITE);
        text.Format("\x2A\x20\xCA\xD4\xB7\xB8\xD4\xEC\xE0\xA2\xE9\xD2\xE0\xC5\xE8\xB9\xC7\xD1\xB9\xB9\xD5\xE9\x20\x3A\x20\xE0\xCB\xC5\xD7\xCD\x20\x25\x75\x20\x2F\x20\x25\x75\x20\xA4\xC3\xD1\xE9\xA7",remaining,definition->dailyLimit);
        if(m_descLimit) m_descLimit->SetOneLineText(text,remaining>0?NS_UITEXTCOLOR::PALEGREEN:NS_UITEXTCOLOR::RED);
        text.Format("\x2A\x20\xC3\xD0\xC2\xD0\xE0\xC7\xC5\xD2\xB5\xE8\xCD\xC3\xCD\xBA\x20\x3A\x20\x25\x75\x20\xB9\xD2\xB7\xD5",definition->duration/60);
        if(m_descDuration) m_descDuration->SetOneLineText(text,NS_UITEXTCOLOR::WHITE);
        text.Format("\x2D\x20\xBC\xE8\xD2\xB9\xB4\xD1\xB9\xE0\xA8\xD5\xE9\xC2\xB9\x20\x3A\x20\x25\x75\x20\xBE\xE9\xCD\xC2\xCD\xCD\xB9\xE4\xC5\xB9\xEC",definition->rewardPoints);
        if(m_rewPoints) m_rewPoints->SetOneLineText(text,NS_UITEXTCOLOR::GOLD);
        text.Format("\x2D\x20\xC3\xD2\xA7\xC7\xD1\xC5\xA4\xE9\xD2\xA7\xC3\xD1\xBA\x20\x3A\x20\x25\x75\x20\xA4\xC3\xD1\xE9\xA7",definition->pendingRewards);
        if(m_rewPending) m_rewPending->SetOneLineText(text,definition->pendingRewards>0?NS_UITEXTCOLOR::BRIGHTGREEN:NS_UITEXTCOLOR::SILVER);
    }
    else
    {
        if(m_titleBar) m_titleBar->SetOneLineText("\xB4\xD1\xB9\xE0\xA8\xD5\xE9\xC2\xB9\xBB\xC3\xD0\xA8\xD3\xC7\xD1\xB9",NS_UITEXTCOLOR::ORANGE);
        if(m_descLevel) m_descLevel->SetOneLineText("\xC2\xD1\xA7\xE4\xC1\xE8\xC1\xD5\xA2\xE9\xCD\xC1\xD9\xC5\xB4\xD1\xB9\xE0\xA8\xD5\xE9\xC2\xB9\xA8\xD2\xA1\xE0\xAB\xD4\xC3\xEC\xBF\xE0\xC7\xCD\xC3\xEC",NS_UITEXTCOLOR::SILVER);
        if(m_descMembers) m_descMembers->SetOneLineText("\xA1\xB4\xC3\xD5\xE0\xBF\xC3\xAA\xE0\xBE\xD7\xE8\xCD\xCD\xE8\xD2\xB9\xE0\xA7\xD7\xE8\xCD\xB9\xE4\xA2\xE1\xC5\xD0\xCA\xD4\xB7\xB8\xD4\xEC\xC5\xE8\xD2\xCA\xD8\xB4",NS_UITEXTCOLOR::SILVER);
        if(m_descLimit) m_descLimit->ClearText();
        if(m_descDuration) m_descDuration->ClearText();
        if(m_rewPoints) m_rewPoints->ClearText();
        if(m_rewPending) m_rewPending->ClearText();
    }
    const DWORD phaseIdx=state.phase<=JDungeon::Closed?state.phase:0;
    if(m_phaseVal) m_phaseVal->SetOneLineText(phases[phaseIdx],phaseIdx==JDungeon::Running?NS_UITEXTCOLOR::BRIGHTGREEN:NS_UITEXTCOLOR::YELLOW);
    const DWORD seconds=client.RemainingSeconds();
    text.Format("%02u:%02u",seconds/60,seconds%60);
    if(m_timeVal) m_timeVal->SetOneLineText(text,seconds>0&&seconds<120?NS_UITEXTCOLOR::RED:NS_UITEXTCOLOR::WHITE);
    text.Format("%u / %u",state.wave,state.waves);
    if(m_waveVal) m_waveVal->SetOneLineText(text,NS_UITEXTCOLOR::WHITE);
    text.Format("\x25\x75\x20\xB5\xD1\xC7",state.alive);
    if(m_mobVal) m_mobVal->SetOneLineText(text,state.alive>0?NS_UITEXTCOLOR::ORANGE:NS_UITEXTCOLOR::WHITE);

    const char* status=results[state.result<=JDungeon::Denied?state.result:JDungeon::Invalid];
    if(!client.HasState()) status="\xA1\xD3\xC5\xD1\xA7\xC3\xCD\xA2\xE9\xCD\xC1\xD9\xC5\xB4\xD1\xB9\xE0\xA8\xD5\xE9\xC2\xB9\xA8\xD2\xA1\xE0\xAB\xD4\xC3\xEC\xBF\xE0\xC7\xCD\xC3\xEC";
    if(client.Waiting()) status="\xA1\xD3\xC5\xD1\xA7\xB4\xD3\xE0\xB9\xD4\xB9\xA1\xD2\xC3\x20\xA1\xC3\xD8\xB3\xD2\xC3\xCD\xCA\xD1\xA1\xA4\xC3\xD9\xE8";
    if(client.TimedOut()) status="\xE0\xAB\xD4\xC3\xEC\xBF\xE0\xC7\xCD\xC3\xEC\xC2\xD1\xA7\xE4\xC1\xE8\xB5\xCD\xBA\x20\xA1\xC3\xD8\xB3\xD2\xA1\xB4\xC3\xD5\xE0\xBF\xC3\xAA\xE0\xBE\xD7\xE8\xCD\xB5\xC3\xC7\xA8\xCA\xB6\xD2\xB9\xD0\xC5\xE8\xD2\xCA\xD8\xB4";
    if(client.BadProtocol()) status="\xA2\xE9\xCD\xC1\xD9\xC5\xB4\xD1\xB9\xE0\xA8\xD5\xE9\xC2\xB9\xE4\xC1\xE8\xB5\xC3\xA7\xA1\xD1\xBA\xBA\xD4\xC5\xB4\xEC\xB9\xD5\xE9\x20\xA1\xC3\xD8\xB3\xD2\xCD\xD1\xBB\xE0\xB4\xB5\x20\x43\x6C\x69\x65\x6E\x74\x20\xE1\xC5\xD0\x20\x53\x65\x72\x76\x65\x72\x20\xE3\xCB\xE9\xB5\xC3\xA7\xA1\xD1\xB9";
    m_status->SetOneLineText(status,state.result==0&&client.HasState()?NS_UITEXTCOLOR::PALEGREEN:NS_UITEXTCOLOR::ORANGE);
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
    if(!CHECK_MOUSEIN_LBUPLIKE(message)) return;
    if(id==CloseButtonId) { CInnerInterface::GetInstance().HideGroup(GetWndID()); return; }
    if(m_clickDelay>0) return;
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
