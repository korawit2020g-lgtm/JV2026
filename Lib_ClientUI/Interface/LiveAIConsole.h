#pragma once
#include "./UIWindowEx.h"
#include "./GMConsoleCatalog.h"
#include "./GMConsoleChoice.h"
#include "./GMConsoleData.h"

class CBasicTextBox;
class CBasicTextButton;
class CBasicLineBox;
class CUIEditBox;

class CLiveAIConsole : public CUIWindowEx
{
public:
    CLiveAIConsole();
    void CreateSubControl();
    void SetReply(const char* text, bool success);
    virtual void Update(int x, int y, BYTE left, BYTE middle, BYTE right, int scroll, float elapsed, BOOL first);
    virtual void TranslateUIMessage(UIGUID id, DWORD message);
    virtual void SetVisibleSingle(BOOL visible);
private:
    enum { CommandRows = 6, KeyboardKeys = 50,
        LIVE_EXECUTE = ET_CONTROL_NEXT, LIVE_BACK, LIVE_PREVIOUS_PAGE, LIVE_NEXT_PAGE,
        LIVE_INPUT, LIVE_SKIP, LIVE_TARGET, LIVE_KEY_PAGE, LIVE_KEY_BACKSPACE, LIVE_KEY_CLEAR, LIVE_KEY_ACCEPT, LIVE_PREVIOUS_TEN, LIVE_NEXT_TEN, LIVE_EDIT_BOX,
        LIVE_CATEGORY_0, LIVE_ROW_0 = LIVE_CATEGORY_0 + GMConsole::CategoryCount,
        LIVE_KEY_0 = LIVE_ROW_0 + CommandRows };
    enum Mode { Browse, ChooseParameter, Keyboard };
    CBasicTextBox* CreateText(const char* anchor, CD3DFontPar* font);
    CBasicTextButton* CreateButton(const char* anchor, const char* label, UIGUID id);
    void SelectCategory(GMConsole::Category category);
    void SelectCommand(const GMConsole::Command* command);
    void Refresh();
    void RefreshKeyboard();
    std::vector<std::string> VisibleOptions() const;
    enum DataKind { NoData, MapData, ItemData, SkillData, CrowData };
    DataKind CurrentDataKind() const;
    const std::vector<GMConsoleData::Entry>& CurrentDataEntries() const;
    void PrepareCurrentParameter();
    void AcceptDataEntry(size_t index);
    void AcceptParameter(const std::string& value);
    void SyncCommandBox(const std::string& text, bool focusEdit);
    void ExecuteCommand();
    void ClearSensitive();
    CBasicTextButton* m_categories[GMConsole::CategoryCount];
    CBasicTextButton* m_rows[CommandRows];
    CBasicTextBox* m_rowDescriptions[CommandRows];
    CBasicTextButton* m_keys[KeyboardKeys];
    CBasicTextButton *m_previousPage, *m_nextPage, *m_back, *m_input, *m_skip, *m_target, *m_execute;
    CBasicTextButton *m_previousTen, *m_nextTen;
    CBasicTextButton *m_keyPageButton, *m_keyBackspace, *m_keyClear, *m_keyAccept;
    CBasicTextBox *m_pageLabel, *m_details, *m_status;
    CBasicLineBox* m_editBack;
    CUIEditBox* m_editBox;
    GMConsole::Category m_category;
    std::vector<const GMConsole::Command*> m_commands;
    size_t m_page, m_parameter, m_optionPage;
    const GMConsole::Command* m_selected;
    GMConsoleChoice::Model m_model;
    GMConsoleData::Cache m_choiceData;
    std::vector<size_t> m_dataIndices;
    float m_dataRefresh;
    Mode m_mode;
    unsigned m_keyboardPage;
    std::string m_keyboardText;
    bool m_hasDisplayedTarget;
    DWORD m_displayedTargetControlID, m_displayedTargetCharacterID;
    float m_cooldown;
};
