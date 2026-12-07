#pragma once

#include "./UIWindowEx.h"
#include <string>
#include <vector>

class CBasicTextBox;
class CBasicTextButton;
class CBasicLineBox;
class CUIEditBox;

class CAIControlWindow : public CUIWindowEx
{
public:
    CAIControlWindow();
    void CreateSubControl();
    void SetReply(const char* text, bool success);
    virtual void Update(int x, int y, BYTE left, BYTE middle, BYTE right, int scroll, float elapsed, BOOL first);
    virtual void TranslateUIMessage(UIGUID id, DWORD message);
    virtual void SetVisibleSingle(BOOL visible);

private:
    enum
    {
        ModeCount = 8,
        AmountCount = 4,
        LevelCount = 4,
        ClassCount = 2,
        GroupRows = 6,

        AI_MODE_0 = ET_CONTROL_NEXT,
        AI_AMOUNT_0 = AI_MODE_0 + ModeCount,
        AI_LEVEL_0 = AI_AMOUNT_0 + AmountCount,
        AI_CLASS_0 = AI_LEVEL_0 + LevelCount,
        AI_SPAWN = AI_CLASS_0 + ClassCount,
        AI_RELOAD,
        AI_REFRESH,
        AI_DEL_GROUP_0,
        AI_SCENE_EDIT = AI_DEL_GROUP_0 + GroupRows,
        AI_SCENE_SAVE,
        AI_SCENE_LOAD,
        AI_CLEAR_ALL
    };

    struct GroupEntry
    {
        DWORD id;
        std::string mode;
        unsigned count;
        std::string map;
        GroupEntry() : id(0), count(0) {}
    };

    CBasicTextButton* MakeButton(const UIRECT& rect, const char* label, UIGUID id);
    CBasicTextBox* MakeText(const UIRECT& rect, CD3DFontPar* font);
    void SendBotCommand(const std::string& cmd);
    void RefreshSelections();
    void RefreshGroupsUI();
    void ParseGroups(const char* payload);

    CBasicTextButton* m_modeBtns[ModeCount];
    CBasicTextButton* m_amountBtns[AmountCount];
    CBasicTextButton* m_levelBtns[LevelCount];
    CBasicTextButton* m_classBtns[ClassCount];
    CBasicTextButton* m_spawnBtn;
    CBasicTextButton* m_reloadBtn;
    CBasicTextButton* m_refreshBtn;
    CBasicTextButton* m_delBtns[GroupRows];
    CBasicTextBox* m_groupLabels[GroupRows];
    CBasicLineBox* m_sceneEditBack;
    CUIEditBox* m_sceneEdit;
    CBasicTextButton* m_saveSceneBtn;
    CBasicTextButton* m_loadSceneBtn;
    CBasicTextButton* m_clearAllBtn;
    CBasicTextBox* m_previewText;
    CBasicTextBox* m_groupsHeader;
    CBasicTextBox* m_statusText;

    int m_selectedMode;
    int m_selectedAmount;
    int m_selectedLevel;
    int m_selectedClass;
    std::vector<GroupEntry> m_groups;
    float m_cooldown;
    float m_pendingRefresh;
};
