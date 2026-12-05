#pragma once
#include "UIWindowEx.h"
#include "../../Lib_Client/G-Logic/GLDungeonProtocol.h"

const UIGUID DUNGEON_WINDOW_ID=0x7FFF0002;
class CBasicTextBox;
class CBasicTextButton;
class CDungeonWindow:public CUIWindowEx
{
    enum { SelectFirst=ET_CONTROL_NEXT,ActionFirst=SelectFirst+JDungeon::MaxDefinitions };
    CBasicTextButton* m_definitions[JDungeon::MaxDefinitions];
    CBasicTextButton* m_actions[5];
    CBasicTextBox *m_requirements,*m_reward,*m_phase,*m_progress,*m_status;
    DWORD m_selected;float m_clickDelay;
    CBasicTextBox* Text(CD3DFontPar* font,const UIRECT& bounds);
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
