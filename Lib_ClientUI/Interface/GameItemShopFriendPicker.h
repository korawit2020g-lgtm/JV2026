#pragma once

#include "./UIWindowEx.h"
#include <vector>

class CBasicTextBox;
class CBasicTextButton;

// A separate recipient window. It never purchases or commits an order.
// The owning shop consumes its result and opens the normal name confirmation.
class CGameItemShopFriendPicker : public CUIWindowEx
{
public:
    enum { ROW_COUNT=8 };
    enum Event { EVENT_NONE, EVENT_SELECTED, EVENT_CANCELLED };
    enum
    {
        FRIEND_PREV=ET_CONTROL_NEXT,
        FRIEND_NEXT,
        FRIEND_REFRESH,
        FRIEND_SELECT,
        FRIEND_CANCEL,
        FRIEND_ROW_0=ET_CONTROL_NEXT+20
    };

    CGameItemShopFriendPicker();
    virtual ~CGameItemShopFriendPicker();
    void CreateSubControl();
    void Open();
    void Close();
    Event ConsumeEvent(CString& recipient);
    virtual void Update(int x,int y,BYTE LB,BYTE MB,BYTE RB,int scroll,float elapsed,BOOL first);
    virtual void TranslateUIMessage(UIGUID controlID,DWORD message);

private:
    std::vector<CString> m_names;
    size_t m_page;
    int m_selectedID;
    CString m_selectedName,m_result,m_notice;
    Event m_event;
    bool m_dirty;
    bool m_ignoreOpeningInput;
    float m_loadingSeconds;
    CUIGroup* m_rows[ROW_COUNT];
    CUIControl* m_selectedImages[ROW_COUNT];
    CBasicTextBox* m_rowNames[ROW_COUNT];
    CBasicTextBox* m_rowStates[ROW_COUNT];
    CBasicTextBox* m_summary;
    CBasicTextBox* m_pageText;
    CBasicTextBox* m_selectionText;
    CBasicTextButton* m_prev;
    CBasicTextButton* m_next;
    CBasicTextButton* m_select;

    CBasicTextButton* Button(const char* anchor,const char* text,UIGUID id);
    void RefreshRows();
    void PaintRows();
    void ConfirmSelection();
    void Cancel();
    void ClampToParent(bool center);
};
