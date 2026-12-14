#pragma once
#include "UIWindowEx.h"
#include "../../Lib_Client/G-Logic/GLDungeonProtocol.h"

const UIGUID DUNGEON_WINDOW_ID=0x7FFF0002;
class CBasicTextBox;
class CBasicTextButton;
class CUIControl;
class CDungeonWindow:public CUIWindowEx
{
    enum { SelectFirst=ET_CONTROL_NEXT,ActionFirst=SelectFirst+JDungeon::MaxDefinitions, CloseButtonId=ActionFirst+8 };
    CBasicTextButton* m_definitions[JDungeon::MaxDefinitions];
    CUIControl* m_tabHighlights[JDungeon::MaxDefinitions];
    CBasicTextButton* m_actions[5];
    CBasicTextButton* m_closeButton;
    CUIControl* m_bannerImages[2];
    CBasicTextBox *m_titleBar,*m_descLevel,*m_descMembers,*m_descLimit,*m_descDuration,*m_rewPoints,*m_rewPending;
    CBasicTextBox *m_phaseVal,*m_timeVal,*m_waveVal,*m_mobVal,*m_status,*m_bannerCaption;
    DWORD m_selected;float m_clickDelay;
    CBasicTextBox* Text(CD3DFontPar* font,const UIRECT& bounds,int align=-1);
    CBasicTextButton* Button(const char* label,UIGUID id,const UIRECT& bounds);
    const JDungeon::DefinitionView* Selected() const;
    bool Allowed(DWORD action) const;
    void Refresh();
public:
    CDungeonWindow();
    void CreateSubControl();
    virtual void Update(int,int,BYTE,BYTE,BYTE,int,float,BOOL);
    virtual void TranslateUIMessage(UIGUID,DWORD);
    virtual void SetVisibleSingle(BOOL visible);
};
