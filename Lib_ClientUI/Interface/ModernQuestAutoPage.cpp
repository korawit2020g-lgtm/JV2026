#include "StdAfx.h"
#include "./ModernQuestAutoPage.h"

#include "./BasicTextBox.h"
#include "./BasicTextBoxEx.h"
#include "./BasicScrollBarEx.h"
#include "./BasicScrollThumbFrame.h"
#include "./BasicTextButton.h"
#include "./UITextControl.h"

#include "../../Lib_Engine/DxCommon/DxFontMan.h"
#include "../../Lib_Engine/DxCommon/d3dfont.h"
#include "../../Lib_Client/G-Logic/GLGaeaClient.h"
#include "../../Lib_Client/G-Logic/GLCharacter.h"
#include "../../Lib_Client/G-Logic/GLAutoQuestC.h"
#include <cmath>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

namespace
{
    const char* const kAQLeftHdr   = "\xC3\xD2\xC2\xA1\xD2\xC3\xE0\xA4\xC7\xCA\xB7\xD5\xE8\xBE\xC3\xE9\xCD\xC1\xB7\xD3\x20\x28\xA4\xC5\xD4\xA1\xE0\xBE\xD4\xE8\xC1\xE0\xA2\xE9\xD2\xA4\xD4\xC7\x29";
    const char* const kAQRightHdr  = "\xA4\xD4\xC7\xCD\xCD\xE2\xB5\xE9\xE0\xA4\xC7\xCA\xB5\xE8\xCD\xE0\xB9\xD7\xE8\xCD\xA7\x20\x28\x25\x75\x2F\x31\x30\x29";
    const char* const kAQFill5     = "\xA8\xD1\xB4\xA4\xD4\xC7\x20\x35\x20\xE0\xA4\xC7\xCA";
    const char* const kAQFill10    = "\xA8\xD1\xB4\xA4\xD4\xC7\x20\x31\x30\x20\xE0\xA4\xC7\xCA";
    const char* const kAQRefresh   = "\xC3\xD5\xE0\xBF\xC3\xAA";
    const char* const kAQUp        = "\xA2\xD6\xE9\xB9";
    const char* const kAQDown      = "\xC5\xA7";
    const char* const kAQRemove    = "\xC5\xBA";
    const char* const kAQClear     = "\xC5\xE9\xD2\xA7\xA4\xD4\xC7";
    const char* const kAQStart     = "\xE0\xC3\xD4\xE8\xC1\xCD\xCD\xE2\xB5\xE9\xE0\xA4\xC7\xCA";
    const char* const kAQStop      = "\xCB\xC2\xD8\xB4\xCD\xCD\xE2\xB5\xE9\xE0\xA4\xC7\xCA";
    const char* const kAQTagProg   = "\x5B\xA1\xD3\xC5\xD1\xA7\xB7\xD3\x5D";
    const char* const kAQTagNew    = "\x5B\xBE\xC3\xE9\xCD\xC1\xC3\xD1\xBA\x5D";
    const char* const kAQStWait    = "\xC3\xCD\xB7\xD3";
    const char* const kAQStRun     = "\xA1\xD3\xC5\xD1\xA7\xB7\xD3";
    const char* const kAQStDone    = "\xCA\xD3\xE0\xC3\xE7\xA8";
    const char* const kAQStSkip    = "\xA2\xE9\xD2\xC1";
    const char* const kAQStFail    = "\xE4\xC1\xE8\xBC\xE8\xD2\xB9";
    const char* const kAQDoneCnt   = "\xB7\xD3\xE0\xA4\xC7\xCA\xCA\xD3\xE0\xC3\xE7\xA8\xE3\xB9\xC3\xCD\xBA\xB9\xD5\xE9\x3A\x20\x25\x75\x20\xE0\xA4\xC7\xCA";
    const char* const kAQEmptyCat  = "\xE4\xC1\xE8\xBE\xBA\xE0\xA4\xC7\xCA\xB7\xD5\xE8\xBE\xC3\xE9\xCD\xC1\xC3\xD1\xBA\x2F\xA1\xD3\xC5\xD1\xA7\xB7\xD3\x20\xA1\xB4\xC3\xD5\xE0\xBF\xC3\xAA\xE0\xBE\xD7\xE8\xCD\xB5\xC3\xC7\xA8\xCA\xCD\xBA\xE3\xCB\xC1\xE8";
    const char* const kAQEmptyQ    = "\xC2\xD1\xA7\xE4\xC1\xE8\xC1\xD5\xE0\xA4\xC7\xCA\xE3\xB9\xA4\xD4\xC7\x20\x28\xA4\xC5\xD4\xA1\xE0\xA4\xC7\xCA\xBD\xD1\xE8\xA7\xAB\xE9\xD2\xC2\x20\xCB\xC3\xD7\xCD\xA1\xB4\xA8\xD1\xB4\xA4\xD4\xC7\x20\x35\x20\x2F\x20\x31\x30\x20\xE0\xA4\xC7\xCA\x29";
    const char* const kAQOffHint   = "\xCA\xD2\xC1\xD2\xC3\xB6\xA1\xB4\x20\xBA\xCD\xB7\xCD\xCD\xBF\xE4\xC5\xB9\xEC\x20\xE3\xB9\xCB\xB9\xE9\xD2\xB5\xE8\xD2\xA7\xBA\xCD\xB7\xE0\xBE\xD7\xE8\xCD\xC3\xD1\xB9\xA4\xD4\xC7\xB9\xD5\xE9\xB5\xE8\xCD\xB5\xCD\xB9\xCD\xCD\xBF\xE4\xC5\xB9\xEC\xE4\xB4\xE9";

    GLAutoQuestC* GetAQ()
    {
        GLCharacter* pChar = GLGaeaClient::GetInstance().GetCharacter();
        return pChar ? pChar->m_pAutoQuest : NULL;
    }

    void ResizeCtrl(CUIControl* ctrl, const UIRECT& rect)
    {
        if (!ctrl) return;
        const UIRECT old = ctrl->GetLocalPos();
        const WORD flags = ctrl->GetAlignFlag();
        ctrl->SetAlignFlag(flags | UI_FLAG_XSIZE | UI_FLAG_YSIZE);
        ctrl->AlignSubControl(old, rect);
        ctrl->SetAlignFlag(flags);
        ctrl->SetLocalPos(rect);
    }

    CUIControl* AddFill(CUIGroup* parent, const UIRECT& rect, D3DCOLOR color)
    {
        CUIControl* fill = new CUIControl;
        fill->CreateSub(parent, "LIVE_SHOP_CART_DIVIDER", UI_FLAG_XSIZE | UI_FLAG_YSIZE);
        fill->SetLocalPos(rect);
        fill->SetDiffuse(color);
        fill->SetNoMessage(TRUE);
        parent->RegisterControl(fill);
        return fill;
    }

    void AddCard(CUIGroup* parent, const UIRECT& rect, D3DCOLOR body, D3DCOLOR hdr, D3DCOLOR border)
    {
        AddFill(parent, rect, body);
        AddFill(parent, UIRECT(rect.left, rect.top, rect.sizeX, 22.0f), hdr);
        AddFill(parent, UIRECT(rect.left, rect.top, rect.sizeX, 1.0f), border);
        AddFill(parent, UIRECT(rect.left, rect.top + rect.sizeY - 1.0f, rect.sizeX, 1.0f), border);
        AddFill(parent, UIRECT(rect.left, rect.top, 1.0f, rect.sizeY), border);
        AddFill(parent, UIRECT(rect.left + rect.sizeX - 1.0f, rect.top, 1.0f, rect.sizeY), border);
        AddFill(parent, UIRECT(rect.left + 1.0f, rect.top + 22.0f, rect.sizeX - 2.0f, 1.0f), border);
    }
}

CModernQuestAutoPage::CModernQuestAutoPage()
    : m_pLeftHeader(NULL)
    , m_pRightHeader(NULL)
    , m_pCatalogList(NULL)
    , m_pCatalogScroll(NULL)
    , m_pQueueList(NULL)
    , m_pStatusText(NULL)
    , m_pDoneCountText(NULL)
    , m_pOfflineHintText(NULL)
    , m_pBtnFill5(NULL)
    , m_pBtnFill10(NULL)
    , m_pBtnRefresh(NULL)
    , m_pBtnUp(NULL)
    , m_pBtnDown(NULL)
    , m_pBtnRemove(NULL)
    , m_pBtnClear(NULL)
    , m_pBtnStartStop(NULL)
    , m_nCatalogSel(-1)
    , m_nQueueSel(-1)
    , m_seenCatalogTick(0)
    , m_seenStateTick(0)
{
}

CModernQuestAutoPage::~CModernQuestAutoPage()
{
}

CBasicTextButton* CModernQuestAutoPage::MakeBtn(UIGUID id, const char* text, const UIRECT& rect)
{
    CBasicTextButton* btn = new CBasicTextButton;
    btn->CreateSub(this, "BASIC_TEXT_BUTTON18", UI_FLAG_XSIZE, id);
    btn->CreateBaseButton("AUTO_PILOT_BUTTON_APPLY", CBasicTextButton::SIZE18, CBasicButton::CLICK_FLIP, text);
    ResizeCtrl(btn, rect);
    RegisterControl(btn);
    return btn;
}

void CModernQuestAutoPage::CreateSubControl()
{
    // Full interior panel: 620 x 516
    SetLocalPos(UIRECT(6.0f, 50.0f, 620.0f, 516.0f));

    CD3DFontPar* pFont9 = DxFontMan::GetInstance().LoadDxFont(_DEFAULT_FONT, 9, _DEFAULT_FONT_SHADOW_FLAG);

    // Left card (Available/In-Progress Catalog)
    AddCard(this, UIRECT(0.0f, 0.0f, 306.0f, 516.0f),
        D3DCOLOR_ARGB(236, 17, 22, 32), D3DCOLOR_ARGB(245, 28, 42, 64), D3DCOLOR_ARGB(210, 74, 108, 152));
    // Right card (Auto-Quest Queue 1..10 + Live Status)
    AddCard(this, UIRECT(314.0f, 0.0f, 306.0f, 516.0f),
        D3DCOLOR_ARGB(236, 20, 26, 28), D3DCOLOR_ARGB(245, 26, 52, 56), D3DCOLOR_ARGB(210, 68, 128, 134));

    m_pLeftHeader = new CBasicTextBox;
    m_pLeftHeader->CreateSub(this, "AUTO_PILOT_HEADING_PARTY");
    m_pLeftHeader->SetFont(pFont9);
    m_pLeftHeader->SetTextAlign(TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y);
    m_pLeftHeader->SetLocalPos(UIRECT(8.0f, 1.0f, 290.0f, 20.0f));
    m_pLeftHeader->SetOneLineText(kAQLeftHdr, NS_UITEXTCOLOR::GOLD);
    m_pLeftHeader->SetNoMessage(TRUE);
    RegisterControl(m_pLeftHeader);

    m_pRightHeader = new CBasicTextBox;
    m_pRightHeader->CreateSub(this, "AUTO_PILOT_HEADING_PARTY");
    m_pRightHeader->SetFont(pFont9);
    m_pRightHeader->SetTextAlign(TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y);
    m_pRightHeader->SetLocalPos(UIRECT(322.0f, 1.0f, 290.0f, 20.0f));
    CString hdr;
    hdr.Format(kAQRightHdr, 0);
    m_pRightHeader->SetOneLineText(hdr, NS_UITEXTCOLOR::GOLD);
    m_pRightHeader->SetNoMessage(TRUE);
    RegisterControl(m_pRightHeader);

    // Left scrollable quest catalog
    m_pCatalogList = new CBasicTextBoxEx;
    m_pCatalogList->CreateSub(this, "RAN_QUEST_WINDOW_LIST_PAGE_TEXTBOX", UI_FLAG_DEFAULT, AQ_CATALOG_LIST);
    m_pCatalogList->SetFont(pFont9);
    m_pCatalogList->SetLineInterval(4.0f);
    m_pCatalogList->SetSensitive(true);
    m_pCatalogList->SetLimitLine(200);
    m_pCatalogList->SetLocalPos(UIRECT(6.0f, 26.0f, 282.0f, 448.0f));
    RegisterControl(m_pCatalogList);

    m_pCatalogScroll = new CBasicScrollBarEx;
    m_pCatalogScroll->CreateSub(this, "BASIC_SCROLLBAR", UI_FLAG_RIGHT | UI_FLAG_YSIZE, AQ_CATALOG_SCROLL);
    m_pCatalogScroll->CreateBaseScrollBar("RAN_QUEST_WINDOW_LIST_SCROLL_LUXES");
    ResizeCtrl(m_pCatalogScroll, UIRECT(292.0f, 26.0f, 10.0f, 448.0f));
    m_pCatalogScroll->GetThumbFrame()->SetState(1, m_pCatalogList->GetVisibleLine());
    m_pCatalogScroll->GetThumbFrame()->SetUseParent(m_pCatalogList);
    RegisterControl(m_pCatalogScroll);

    // Left quick buttons
    m_pBtnFill5 = MakeBtn(AQ_BTN_FILL_5, kAQFill5, UIRECT(6.0f, 482.0f, 96.0f, 24.0f));
    m_pBtnFill10 = MakeBtn(AQ_BTN_FILL_10, kAQFill10, UIRECT(106.0f, 482.0f, 104.0f, 24.0f));
    m_pBtnRefresh = MakeBtn(AQ_BTN_REFRESH, kAQRefresh, UIRECT(214.0f, 482.0f, 86.0f, 24.0f));

    // Right queue table (10 slots)
    AddFill(this, UIRECT(320.0f, 26.0f, 294.0f, 304.0f), D3DCOLOR_ARGB(210, 12, 16, 20));
    m_pQueueList = new CBasicTextBoxEx;
    m_pQueueList->CreateSub(this, "RAN_QUEST_WINDOW_LIST_PAGE_TEXTBOX", UI_FLAG_DEFAULT, AQ_QUEUE_LIST);
    m_pQueueList->SetFont(pFont9);
    m_pQueueList->SetLineInterval(6.0f);
    m_pQueueList->SetSensitive(true);
    m_pQueueList->SetLimitLine(20);
    m_pQueueList->SetLocalPos(UIRECT(324.0f, 30.0f, 286.0f, 296.0f));
    RegisterControl(m_pQueueList);

    // Queue controls toolbar
    m_pBtnUp = MakeBtn(AQ_BTN_UP, kAQUp, UIRECT(320.0f, 336.0f, 68.0f, 22.0f));
    m_pBtnDown = MakeBtn(AQ_BTN_DOWN, kAQDown, UIRECT(392.0f, 336.0f, 68.0f, 22.0f));
    m_pBtnRemove = MakeBtn(AQ_BTN_REMOVE, kAQRemove, UIRECT(464.0f, 336.0f, 68.0f, 22.0f));
    m_pBtnClear = MakeBtn(AQ_BTN_CLEAR, kAQClear, UIRECT(536.0f, 336.0f, 78.0f, 22.0f));

    // Live status card
    AddFill(this, UIRECT(320.0f, 365.0f, 294.0f, 108.0f), D3DCOLOR_ARGB(225, 14, 20, 28));
    AddFill(this, UIRECT(320.0f, 365.0f, 294.0f, 1.0f), D3DCOLOR_ARGB(200, 82, 130, 146));
    AddFill(this, UIRECT(320.0f, 472.0f, 294.0f, 1.0f), D3DCOLOR_ARGB(200, 82, 130, 146));

    m_pStatusText = new CBasicTextBox;
    m_pStatusText->CreateSub(this, "AUTO_PILOT_STATUS_TEXT");
    m_pStatusText->SetFont(pFont9);
    m_pStatusText->SetTextAlign(TEXT_ALIGN_LEFT);
    m_pStatusText->SetLineInterval(3.0f);
    m_pStatusText->SetLocalPos(UIRECT(328.0f, 372.0f, 278.0f, 42.0f));
    m_pStatusText->SetNoMessage(TRUE);
    RegisterControl(m_pStatusText);

    m_pDoneCountText = new CBasicTextBox;
    m_pDoneCountText->CreateSub(this, "AUTO_PILOT_STATUS_TEXT");
    m_pDoneCountText->SetFont(pFont9);
    m_pDoneCountText->SetTextAlign(TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y);
    m_pDoneCountText->SetLocalPos(UIRECT(328.0f, 418.0f, 278.0f, 18.0f));
    m_pDoneCountText->SetNoMessage(TRUE);
    RegisterControl(m_pDoneCountText);

    m_pOfflineHintText = new CBasicTextBox;
    m_pOfflineHintText->CreateSub(this, "AUTO_PILOT_STATUS_TEXT");
    m_pOfflineHintText->SetFont(pFont9);
    m_pOfflineHintText->SetTextAlign(TEXT_ALIGN_LEFT);
    m_pOfflineHintText->SetLineInterval(2.0f);
    m_pOfflineHintText->SetLocalPos(UIRECT(328.0f, 440.0f, 278.0f, 30.0f));
    m_pOfflineHintText->SetText(kAQOffHint, NS_UITEXTCOLOR::SILVER);
    m_pOfflineHintText->SetNoMessage(TRUE);
    RegisterControl(m_pOfflineHintText);

    // Main Start / Stop toggle button
    m_pBtnStartStop = MakeBtn(AQ_BTN_START_STOP, kAQStart, UIRECT(320.0f, 480.0f, 294.0f, 26.0f));
}

void CModernQuestAutoPage::RefreshData()
{
    GLAutoQuestC* aq = GetAQ();
    if (aq) aq->QueryCatalog();
    RebuildCatalogUI();
    RebuildQueueUI();
}

void CModernQuestAutoPage::RebuildCatalogUI()
{
    if (!m_pCatalogList) return;
    m_pCatalogList->ClearText();
    m_nCatalogSel = -1;

    GLAutoQuestC* aq = GetAQ();
    if (!aq || aq->Catalog().empty())
    {
        m_pCatalogList->AddText(kAQEmptyCat, NS_UITEXTCOLOR::SILVER);
        return;
    }

    const std::vector<GLAutoQuestCatalogEntry>& cat = aq->Catalog();
    for (size_t i = 0; i < cat.size(); ++i)
    {
        const GLAutoQuestCatalogEntry& e = cat[i];
        const bool inProg = (e.flags & GLAQ_CAT_IN_PROGRESS) != 0;
        const bool queued = aq->IsInQueue(e.questID);

        CString line;
        if (e.reqLevel > 0)
            line.Format("%s Lv.%u %s", inProg ? kAQTagProg : kAQTagNew, e.reqLevel, e.title);
        else
            line.Format("%s %s", inProg ? kAQTagProg : kAQTagNew, e.title);

        D3DCOLOR col = queued ? NS_UITEXTCOLOR::GOLD : (inProg ? NS_UITEXTCOLOR::PALEGREEN : NS_UITEXTCOLOR::WHITE);
        const int idx = m_pCatalogList->AddText(line.GetString(), col);
        m_pCatalogList->SetTextData(idx, e.questID);
    }
}

void CModernQuestAutoPage::RebuildQueueUI()
{
    GLAutoQuestC* aq = GetAQ();
    const size_t qCount = aq ? aq->Queue().size() : 0;

    if (m_pRightHeader)
    {
        CString hdr;
        hdr.Format(kAQRightHdr, static_cast<unsigned>(qCount));
        m_pRightHeader->SetOneLineText(hdr, NS_UITEXTCOLOR::GOLD);
    }

    if (m_pQueueList)
    {
        m_pQueueList->ClearText();
        if (!aq || qCount == 0)
        {
            m_nQueueSel = -1;
            m_pQueueList->AddText(kAQEmptyQ, NS_UITEXTCOLOR::SILVER);
        }
        else
        {
            const std::vector<GLAutoQuestC::QueueSlot>& q = aq->Queue();
            for (size_t i = 0; i < q.size(); ++i)
            {
                const char* tag = kAQStWait;
                D3DCOLOR col = NS_UITEXTCOLOR::WHITE;
                switch (q[i].status)
                {
                case GLAQ_SLOT_RUNNING: tag = kAQStRun;  col = NS_UITEXTCOLOR::GOLD;      break;
                case GLAQ_SLOT_DONE:    tag = kAQStDone; col = NS_UITEXTCOLOR::PALEGREEN; break;
                case GLAQ_SLOT_SKIPPED: tag = kAQStSkip; col = NS_UITEXTCOLOR::SILVER;    break;
                case GLAQ_SLOT_FAILED:  tag = kAQStFail; col = NS_UITEXTCOLOR::ORANGE;    break;
                default:                tag = kAQStWait; col = NS_UITEXTCOLOR::WHITE;     break;
                }
                const std::string title = aq->GetQuestTitle(q[i].questID);
                CString line;
                line.Format("%u. [%s] %s", static_cast<unsigned>(i + 1), tag, title.c_str());
                const int idx = m_pQueueList->AddText(line.GetString(), col);
                m_pQueueList->SetTextData(idx, static_cast<DWORD>(i));
            }
            if (m_nQueueSel >= static_cast<int>(qCount)) m_nQueueSel = static_cast<int>(qCount) - 1;
        }
    }

    if (m_pStatusText)
    {
        m_pStatusText->ClearText();
        if (aq)
        {
            const D3DCOLOR col = aq->IsActive() ? NS_UITEXTCOLOR::PALEGREEN :
                (aq->LastError() == GLAQ_ERR_OK || aq->LastError() == GLAQ_ERR_ALL_DONE ? NS_UITEXTCOLOR::WHITE : NS_UITEXTCOLOR::ORANGE);
            m_pStatusText->SetText(aq->StatusText().c_str(), col);
        }
    }

    if (m_pDoneCountText && aq)
    {
        CString cnt;
        cnt.Format(kAQDoneCnt, aq->CompletedCount());
        m_pDoneCountText->SetOneLineText(cnt, NS_UITEXTCOLOR::GOLD);
    }

    if (m_pBtnStartStop)
    {
        m_pBtnStartStop->SetOneLineText((aq && aq->IsActive()) ? kAQStop : kAQStart);
    }
}

void CModernQuestAutoPage::SetVisibleSingle(BOOL bVisible)
{
    CUIGroup::SetVisibleSingle(bVisible);
    if (bVisible)
    {
        RefreshData();
    }
}

void CModernQuestAutoPage::Update(int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl)
{
    GLAutoQuestC* aq = GetAQ();
    if (aq)
    {
        bool needCatalog = (m_seenCatalogTick != aq->CatalogTick());
        bool needState = (m_seenStateTick != aq->StateTick());
        if (needCatalog || needState)
        {
            m_seenCatalogTick = aq->CatalogTick();
            m_seenStateTick = aq->StateTick();
            RebuildCatalogUI();
            RebuildQueueUI();
        }
    }

    if (m_pQueueList && m_pQueueList->GetCount() > 0 && m_nQueueSel >= 0 && m_nQueueSel < m_pQueueList->GetCount())
        m_pQueueList->SetUseTextColor(m_nQueueSel, FALSE);

    CUIGroup::Update(x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl);

    if (m_pQueueList && m_pQueueList->GetCount() > 0 && m_nQueueSel >= 0 && m_nQueueSel < m_pQueueList->GetCount())
    {
        m_pQueueList->SetUseTextColor(m_nQueueSel, TRUE);
        m_pQueueList->SetTextColor(m_nQueueSel, NS_UITEXTCOLOR::LIGHTSKYBLUE);
    }

    if (m_pCatalogScroll && m_pCatalogList)
    {
        CBasicScrollThumbFrame* const pThumb = m_pCatalogScroll->GetThumbFrame();
        const int totalLine = m_pCatalogList->GetTotalLine();
        const int visibleLine = m_pCatalogList->GetVisibleLine();
        pThumb->SetState(totalLine, visibleLine);
        if (visibleLine < totalLine)
        {
            const int movable = totalLine - visibleLine;
            const int pos = static_cast<int>(floor(pThumb->GetPercent() * movable));
            m_pCatalogList->SetCurLine(pos);
        }
    }
}

void CModernQuestAutoPage::TranslateUIMessage(UIGUID ControlID, DWORD dwMsg)
{
    CUIGroup::TranslateUIMessage(ControlID, dwMsg);

    GLAutoQuestC* aq = GetAQ();
    if (!aq) return;

    switch (ControlID)
    {
    case AQ_CATALOG_LIST:
        if (CHECK_MOUSE_IN(dwMsg) && (UIMSG_LB_UP & dwMsg))
        {
            const int idx = m_pCatalogList->GetSelectPos();
            if (idx >= 0 && idx < m_pCatalogList->GetCount() && !aq->Catalog().empty())
            {
                const DWORD qid = m_pCatalogList->GetTextData(idx);
                if (qid != UINT_MAX && aq->AddToQueue(qid))
                {
                    RebuildCatalogUI();
                    RebuildQueueUI();
                }
            }
        }
        break;

    case AQ_QUEUE_LIST:
        if (CHECK_MOUSE_IN(dwMsg) && (UIMSG_LB_UP & dwMsg))
        {
            const int idx = m_pQueueList->GetSelectPos();
            if (idx >= 0 && idx < static_cast<int>(aq->Queue().size()))
                m_nQueueSel = idx;
        }
        break;

    case AQ_BTN_FILL_5:
        if (CHECK_MOUSEIN_LBUPLIKE(dwMsg)) aq->AutoFill(5);
        break;

    case AQ_BTN_FILL_10:
        if (CHECK_MOUSEIN_LBUPLIKE(dwMsg)) aq->AutoFill(10);
        break;

    case AQ_BTN_REFRESH:
        if (CHECK_MOUSEIN_LBUPLIKE(dwMsg)) aq->QueryCatalog();
        break;

    case AQ_BTN_UP:
        if (CHECK_MOUSEIN_LBUPLIKE(dwMsg) && m_nQueueSel > 0)
        {
            if (aq->MoveQueueItem(static_cast<size_t>(m_nQueueSel), -1))
            {
                --m_nQueueSel;
                RebuildQueueUI();
            }
        }
        break;

    case AQ_BTN_DOWN:
        if (CHECK_MOUSEIN_LBUPLIKE(dwMsg) && m_nQueueSel >= 0)
        {
            if (aq->MoveQueueItem(static_cast<size_t>(m_nQueueSel), 1))
            {
                ++m_nQueueSel;
                RebuildQueueUI();
            }
        }
        break;

    case AQ_BTN_REMOVE:
        if (CHECK_MOUSEIN_LBUPLIKE(dwMsg) && m_nQueueSel >= 0)
        {
            if (aq->RemoveFromQueue(static_cast<size_t>(m_nQueueSel)))
            {
                RebuildCatalogUI();
                RebuildQueueUI();
            }
        }
        break;

    case AQ_BTN_CLEAR:
        if (CHECK_MOUSEIN_LBUPLIKE(dwMsg))
        {
            aq->ClearQueue();
            m_nQueueSel = -1;
            RebuildCatalogUI();
            RebuildQueueUI();
        }
        break;

    case AQ_BTN_START_STOP:
        if (CHECK_MOUSEIN_LBUPLIKE(dwMsg))
        {
            if (aq->IsActive()) aq->Stop();
            else aq->Start();
        }
        break;
    }
}
