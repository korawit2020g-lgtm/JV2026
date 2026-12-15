#pragma once
#include "../../Lib_Engine/G-Logic/GLDefine.h"
#include "../../Lib_Client/G-Logic/GLAutoPilotMsg.h"
#include "./UIWindowEx.h"
class CBasicTextBox;class CBasicProgressBar;class CBasicTextButton;class CCheckBox;
class CAutoPilotWindow:public CUIWindowEx {
 enum {AUTO_PILOT_SCAN_RANGE_PROGRESS=ET_CONTROL_NEXT,AUTO_PILOT_APPLY_BUTTON,AUTO_PILOT_CLOSE_BUTTON,AUTO_PILOT_TOGGLE_BUTTON,
 AUTO_PILOT_PAGE_FIRST,AUTO_PILOT_PAGE_LAST=AUTO_PILOT_PAGE_FIRST+3,
 AUTO_PILOT_CHECK_FIRST,AUTO_PILOT_CHECK_LAST=AUTO_PILOT_CHECK_FIRST+3,
 AUTO_PILOT_FOLLOW,AUTO_PILOT_RECAST,AUTO_PILOT_PET,AUTO_PILOT_CARD,
 AUTO_PILOT_OFFLINE_HUNT,AUTO_PILOT_OFFLINE_AFK};
public:
 CAutoPilotWindow();virtual ~CAutoPilotWindow();
 void CreateSubControl();
 virtual void Update(int,int,BYTE,BYTE,BYTE,int,float,BOOL);
 virtual void TranslateUIMessage(UIGUID,DWORD);virtual void SetVisibleSingle(BOOL);
 void LoadCurrentOption();void RefreshOptions();void SetPageSelected(int,bool);void RestoreSelectedPages();void SnapshotSelectedPages();
 CBasicTextButton* MakeButton(const char*,UIGUID,const char*);
 CBasicTextBox* m_pScanRangeStatic;CBasicProgressBar* m_pScanRangeProgressBar;CUIControl* m_pScanRangeDummyControl;CBasicTextBox* m_pScanRangeTextBox;
 CBasicTextButton *m_pApplyButton,*m_pCloseButton,*m_pToggleButton,*m_pages[4],*m_follow,*m_recast,*m_pet,*m_card,*m_offlineHunt,*m_offlineAfk;
 CCheckBox* m_checks[4];CBasicProgressBar* m_timeBar;
 CBasicTextBox *m_quota,*m_status,*m_offlineHint;
 float m_fRange,m_refreshTimer,m_pendingOfflineTimer;BOOL m_bActive;bool m_dirty,m_pagesInitialized,m_pageSelected[4],m_pendingOfflineHunt;ULONGLONG m_seenState;GLAutoPilotConfig m_options;
};
