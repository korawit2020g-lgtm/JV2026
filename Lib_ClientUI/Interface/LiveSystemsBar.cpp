#include "stdafx.h"
#include "./LiveSystemsBar.h"
#include "./BasicTextButton.h"
#include "./BasicButton.h"
#include "./BasicLineBox.h"
#include "./BasicTextBox.h"
#include "./UITextControl.h"
#include "./GameTextControl.h"
#include "./InnerInterface.h"
#include "./GMConsoleCatalog.h"
#include "../../Lib_Client/G-Logic/GLServerBotMsg.h"
#include "../../Lib_Client/DxGlobalStage.h"
#include "../../Lib_Engine/DxCommon/DxFontMan.h"
#include "../../Lib_Engine/DxCommon/d3dfont.h"

CLiveSystemsBar::CLiveSystemsBar() { memset(m_buttons,0,sizeof(m_buttons)); }
void CLiveSystemsBar::CreateSubControl()
{
    static const char*anchors[]={"LIVE_BAR_BOT","LIVE_BAR_HUNT","LIVE_BAR_AFK","LIVE_BAR_SHOP","LIVE_BAR_GM","LIVE_BAR_GUILD"};
    const char*labels[]={ID2GAMEEXTEXT("TH_BAR_BOT"),ID2GAMEEXTEXT("TH_BAR_HUNT"),ID2GAMEEXTEXT("TH_BAR_AFK"),ID2GAMEEXTEXT("TH_BAR_SHOP"),ID2GAMEEXTEXT("TH_BAR_GM"),ID2GAMEEXTEXT("TH_BAR_GUILD")};
    for(int i=0;i<6;++i)
    {
        CBasicTextButton*b=new CBasicTextButton; b->CreateSub(this,"BASIC_TEXT_BUTTON22",UI_FLAG_XSIZE,LIVE_BOT+i);
        b->CreateBaseButton(anchors[i],CBasicTextButton::SIZE22,CBasicButton::CLICK_FLIP,labels[i]); RegisterControl(b); m_buttons[i]=b;
        if(i==4) b->SetVisibleSingle(GMConsole::HasPermission());
        char iconID[40]={0}; sprintf_s(iconID,"LIVE_BAR_ICON_%d",i);
        CUIControl*icon=new CUIControl; icon->CreateSub(b,iconID); b->RegisterControl(icon);
    }
}
void CLiveSystemsBar::Update(int x,int y,BYTE l,BYTE m,BYTE r,int scroll,float elapsed,BOOL first)
{
    CUIGroup::Update(x,y,l,m,r,scroll,elapsed,first);
    if(m_buttons[4]) m_buttons[4]->SetVisibleSingle(GMConsole::HasPermission());
    const bool pending=DxGlobalStage::GetInstance().IsOfflineRequestPending();
    if(m_buttons[1]) m_buttons[1]->SetOneLineText(pending?ID2GAMEEXTEXT("TH_BAR_CANCEL"):ID2GAMEEXTEXT("TH_BAR_HUNT"));
    if(m_buttons[2]) m_buttons[2]->SetOneLineText(pending?ID2GAMEEXTEXT("TH_BAR_CANCEL"):ID2GAMEEXTEXT("TH_BAR_AFK"));
}
void CLiveSystemsBar::TranslateUIMessage(UIGUID id,DWORD msg)
{
    CUIGroup::TranslateUIMessage(id,msg);
    if(id==LIVE_GM && !GMConsole::HasPermission()) return;
    if(CHECK_MOUSE_IN(msg) && id>=LIVE_BOT && id<=LIVE_GUILD)
    {
        const char*help[]={ID2GAMEEXTEXT("TH_BAR_BOT_HELP"),ID2GAMEEXTEXT("TH_BAR_HUNT_HELP"),ID2GAMEEXTEXT("TH_BAR_AFK_HELP"),ID2GAMEEXTEXT("TH_BAR_SHOP_HELP"),ID2GAMEEXTEXT("TH_BAR_GM_HELP"),ID2GAMEEXTEXT("GUILD_FIND_TITLE")};
        CInnerInterface::GetInstance().InfoDisplayShowCommonSingleLine(help[id-LIVE_BOT],NS_UITEXTCOLOR::WHITE);
    }
    if(!CHECK_MOUSEIN_LBUPLIKE(msg)) return;
    switch(id)
    {
    case LIVE_BOT:CInnerInterface::GetInstance().OpenAutoPilotWindow();break;
    case LIVE_GUILD:
        if(CInnerInterface::GetInstance().IsVisibleGroup(GUILD_FINDER_WINDOW)) CInnerInterface::GetInstance().HideGroup(GUILD_FINDER_WINDOW);
        else CInnerInterface::GetInstance().ShowGroupFocus(GUILD_FINDER_WINDOW);
        break;
    case LIVE_SHOP:CInnerInterface::GetInstance().ToggleLiveShop();break;
    case LIVE_GM:CInnerInterface::GetInstance().ToggleLiveAIConsole();break;
    case LIVE_HUNT:
    case LIVE_AFK:
        {
            DxGlobalStage::GetInstance().RequestOfflineMode(id==LIVE_HUNT?GLOFFLINE_HUNT:GLOFFLINE_AFK);
        }break;
    }
}

void CBotHudButton::CreateSubControl()
{
    const UIRECT old=GetLocalPos();
    const float buttonW=54.0f, buttonH=54.0f, gap=6.0f, padX=8.0f, padY=4.0f;
    const float totalW=padX*2.0f + buttonW*5.0f + gap*4.0f;
    const float totalH=padY*2.0f + buttonH;
    SetLocalPos(UIRECT(old.left,old.top,totalW,totalH));

    CBasicLineBox* dock=new CBasicLineBox;
    dock->CreateSub(this,"BASIC_LINE_BOX_QUEST_LIST",UI_FLAG_XSIZE|UI_FLAG_YSIZE);
    dock->CreateBaseBoxQuestList("AUTO_POTION_WINDOW_SETTING");
    const UIRECT dockOld=dock->GetLocalPos(), dockBounds(0,0,totalW,totalH);
    dock->AlignSubControl(dockOld,dockBounds);
    dock->SetLocalPos(dockBounds);
    dock->SetNoMessage(TRUE);
    RegisterControl(dock);

    const char* glyphs[]={"HUD_FEATURE_ICON_BOT","HUD_FEATURE_ICON_GUILD","HUD_FEATURE_ICON_BOSS","HUD_FEATURE_ICON_POTION","HUD_FEATURE_ICON_DUNGEON"};
    const char* labels[]={"\xBA\xCD\xB7","\xA1\xD4\xC5\xB4\xEC","\xBA\xCD\xCA","\xC2\xD2","\xB4\xD1\xB9\xE0\xA8\xD5\xE9\xC2\xB9"};
    for (int i=0;i<5;++i)
    {
        CBasicButton* button=new CBasicButton;
        button->CreateSub(this,"BOT_HUD_BUTTON",UI_FLAG_DEFAULT,BOT_HUD_CLICK+i);
        button->CreateFlip("BOT_HUD_BUTTON_F",CBasicButton::CLICK_FLIP);
        button->CreateMouseOver("BOT_HUD_BUTTON_OVER");
        const UIRECT btnOld=button->GetLocalPos();
        const UIRECT btnRect(padX+i*(buttonW+gap),padY,buttonW,buttonH);
        button->AlignSubControl(btnOld,btnRect);
        button->SetLocalPos(btnRect);
        RegisterControl(button);
        for(int layer=0;layer<2;++layer)
        {
            CUIControl* back=new CUIControl;
            back->CreateSub(button,"BOT_HUD_BUTTON_BACK");
            back->SetLocalPos(UIRECT(0,0,buttonW,buttonH));
            back->SetNoMessage(TRUE);
            button->RegisterControl(back);
        }
        CUIControl* glyph=new CUIControl;
        glyph->CreateSub(button,glyphs[i]);
        glyph->SetLocalPos(UIRECT((buttonW-32.0f)*0.5f,4.0f,32.0f,32.0f));
        glyph->SetNoMessage(TRUE);
        button->RegisterControl(glyph);
        CBasicTextBox* text=new CBasicTextBox;
        text->CreateSub(button,"BOT_HUD_TEXT");
        text->SetLocalPos(UIRECT(0,37.0f,buttonW,15.0f));
        text->SetFont(DxFontMan::GetInstance().LoadDxFont(_DEFAULT_FONT,9,_DEFAULT_FONT_SHADOW_FLAG));
        text->SetTextAlign(TEXT_ALIGN_CENTER_X|TEXT_ALIGN_CENTER_Y);
        text->SetOneLineText(labels[i],NS_UITEXTCOLOR::WHITE);
        text->SetNoMessage(TRUE);
        button->RegisterControl(text);
    }
}

void CBotHudButton::Update(int x,int y,BYTE l,BYTE m,BYTE r,int scroll,float elapsed,BOOL first)
{
    // Keep the default centered position, but avoid covering the chat on narrow screens.
    const long resolution = CUIMan::GetResolution();
    const UIRECT& current = GetGlobalPos();
    const float desiredX = (std::max)(0.0f,(static_cast<float>(HIWORD(resolution))-current.sizeX)/2.0f);
    float desiredY = (std::max)(0.0f,static_cast<float>(LOWORD(resolution))-current.sizeY-26.0f);
    CUIControl* chat = CInnerInterface::GetInstance().FindControl(BASIC_CHAT_BOX);
    if (chat && chat->IsVisible())
    {
        const UIRECT& rect = chat->GetGlobalPos();
        if (desiredX < rect.right && desiredX+current.sizeX > rect.left &&
            desiredY < rect.bottom && desiredY+current.sizeY > rect.top)
            desiredY = (std::max)(0.0f,rect.top-current.sizeY-4.0f);
    }
    if (current.left != desiredX || current.top != desiredY)
        SetGlobalPos(D3DXVECTOR2(desiredX,desiredY));
    CUIGroup::Update(x,y,l,m,r,scroll,elapsed,first);
}

void CBotHudButton::TranslateUIMessage(UIGUID id,DWORD msg)
{
    CUIGroup::TranslateUIMessage(id,msg);
    if (id<BOT_HUD_CLICK || id>DUNGEON_HUD_CLICK) return;
    const char* help[]={ID2GAMEEXTEXT("TH_BAR_BOT_HELP"),ID2GAMEEXTEXT("GUILD_FIND_TITLE"),"\xB4\xD9\xBA\xCD\xCA\x3A\x20\xE0\xC5\xD7\xCD\xA1\xE1\xBC\xB9\xB7\xD5\xE8\xE0\xBE\xD7\xE8\xCD\xB5\xC3\xC7\xA8\xCA\xB6\xD2\xB9\xD0\xE1\xC5\xD0\xE0\xC7\xC5\xD2\xE0\xA1\xD4\xB4","\xB5\xD1\xE9\xA7\xA4\xE8\xD2\xBB\xD1\xEA\xC1\xC2\xD2\x20\x48\x50\x2F\x4D\x50\x2F\x53\x50\x20\xE1\xC5\xD0\xA1\xB4\xE0\xC3\xD4\xE8\xC1\xCB\xC3\xD7\xCD\xCB\xC2\xD8\xB4","\xB4\xD1\xB9\xE0\xA8\xD5\xE9\xC2\xB9\x3A\x20\xE0\xC5\xD7\xCD\xA1\xCB\xE9\xCD\xA7\x20\xB4\xD9\xCA\xD4\xB7\xB8\xD4\xEC\xBB\xC3\xD0\xA8\xD3\xC7\xD1\xB9\x20\xA1\xC5\xD1\xBA\xE0\xA2\xE9\xD2\xCB\xE9\xCD\xA7\xE0\xB4\xD4\xC1\x20\xE1\xC5\xD0\xC3\xD1\xBA\xBE\xE9\xCD\xC2\xCD\xCD\xB9\xE4\xC5\xB9\xEC"};
    CInnerInterface& ui=CInnerInterface::GetInstance();
    if (CHECK_MOUSE_IN(msg)) ui.InfoDisplayShowCommonSingleLine(help[id-BOT_HUD_CLICK],NS_UITEXTCOLOR::WHITE);
    if (!CHECK_MOUSEIN_LBUPLIKE(msg)) return;
    switch (id)
    {
    case BOT_HUD_CLICK:ui.OpenAutoPilotWindow();break;
    case POTION_HUD_CLICK:ui.OpenAutoPotionWindow();break;
    case DUNGEON_HUD_CLICK:ui.OpenDungeonWindow();break;
    case GUILD_HUD_CLICK:
        if (ui.IsVisibleGroup(GUILD_FINDER_WINDOW)) ui.HideGroup(GUILD_FINDER_WINDOW);
        else ui.ShowGroupFocus(GUILD_FINDER_WINDOW);
        break;
    case BOSS_HUD_CLICK:
        if (ui.IsVisibleGroup(BOSS_DETAILS_WINDOW)) ui.HideGroup(BOSS_DETAILS_WINDOW);
        else ui.ShowGroupFocus(BOSS_DETAILS_WINDOW);
        break;
    }
}
