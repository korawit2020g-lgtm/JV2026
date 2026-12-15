#pragma once

#include "../../Lib_Engine/GUInterface/UIGroup.h"

class CBasicTextBox;
class CBasicTextBoxEx;
class CBasicScrollBarEx;
class CBasicTextButton;

class CModernQuestAutoPage : public CUIGroup
{
private:
    enum
    {
        AQ_CATALOG_LIST = NO_ID + 1,
        AQ_CATALOG_SCROLL,
        AQ_QUEUE_LIST,
        AQ_BTN_FILL_5,
        AQ_BTN_FILL_10,
        AQ_BTN_REFRESH,
        AQ_BTN_UP,
        AQ_BTN_DOWN,
        AQ_BTN_REMOVE,
        AQ_BTN_CLEAR,
        AQ_BTN_START_STOP,
    };

public:
    CModernQuestAutoPage();
    virtual ~CModernQuestAutoPage();

    void CreateSubControl();
    virtual void Update(int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl);
    virtual void TranslateUIMessage(UIGUID ControlID, DWORD dwMsg);
    virtual void SetVisibleSingle(BOOL bVisible);

    void RefreshData();

private:
    void RebuildCatalogUI();
    void RebuildQueueUI();
    CBasicTextButton* MakeBtn(UIGUID id, const char* text, const UIRECT& rect);

private:
    CBasicTextBox* m_pLeftHeader;
    CBasicTextBox* m_pRightHeader;
    CBasicTextBoxEx* m_pCatalogList;
    CBasicScrollBarEx* m_pCatalogScroll;
    CBasicTextBoxEx* m_pQueueList;
    CBasicTextBox* m_pStatusText;
    CBasicTextBox* m_pDoneCountText;
    CBasicTextBox* m_pOfflineHintText;

    CBasicTextButton* m_pBtnFill5;
    CBasicTextButton* m_pBtnFill10;
    CBasicTextButton* m_pBtnRefresh;
    CBasicTextButton* m_pBtnUp;
    CBasicTextButton* m_pBtnDown;
    CBasicTextButton* m_pBtnRemove;
    CBasicTextButton* m_pBtnClear;
    CBasicTextButton* m_pBtnStartStop;

    int m_nCatalogSel;
    int m_nQueueSel;
    ULONGLONG m_seenCatalogTick;
    ULONGLONG m_seenStateTick;
};
