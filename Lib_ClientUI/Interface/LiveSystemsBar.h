#pragma once
#include "../../Lib_Engine/GUInterface/UIGroup.h"

// Non-modal shortcut ID shared by creation and message routing.
const UIGUID BOT_HUD_ROOT_ID = 0x7FFF0001;
class CBasicTextButton;
class CLiveSystemsBar : public CUIGroup
{
    enum { LIVE_BOT=NO_ID+1,LIVE_HUNT,LIVE_AFK,LIVE_SHOP,LIVE_GM,LIVE_GUILD };
    CBasicTextButton* m_buttons[6];
public:
    CLiveSystemsBar();
    void CreateSubControl();
    virtual void Update(int,int,BYTE,BYTE,BYTE,int,float,BOOL);
    virtual void TranslateUIMessage(UIGUID,DWORD);
};

// A compact, separately registered shortcut that stays visible on the HUD.
class CBotHudButton : public CUIGroup
{
    enum { BOT_HUD_CLICK = NO_ID + 1, GUILD_HUD_CLICK, BOSS_HUD_CLICK, POTION_HUD_CLICK, DUNGEON_HUD_CLICK };
public:
    void CreateSubControl();
    virtual void Update(int,int,BYTE,BYTE,BYTE,int,float,BOOL);
    virtual void TranslateUIMessage(UIGUID,DWORD);
};
