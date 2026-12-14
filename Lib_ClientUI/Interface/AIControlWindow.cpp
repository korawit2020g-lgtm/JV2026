#include "stdafx.h"
#include "./AIControlWindow.h"
#include "./InnerInterface.h"
#include "./BasicTextButton.h"
#include "./BasicTextBox.h"
#include "./BasicLineBox.h"
#include "./UIEditBox.h"
#include "./GMConsoleCatalog.h"
#include "./GameTextControl.h"
#include "./UITextControl.h"
#include "../../Lib_Engine/DxCommon/DxFontMan.h"
#include <sstream>
#include <cstring>

namespace
{
    const char* kModeIds[8] = { "town", "level", "party", "vendor", "follow", "duel", "war", "guild" };
    const char* kModeLabels[8] = {
        "\xE0\xC1\xD7\xCD\xA7",
        "\xE0\xA1\xE7\xBA\xE0\xC7\xC5",
        "\xBB\xD2\xC3\xEC\xB5\xD5\xE9",
        "\xC3\xE9\xD2\xB9\xA4\xE9\xD2",
        "\xB5\xD2\xC1 GM",
        "PvP",
        "\xE0\xA2\xE9\xD2\xC7\xCD\xC3\xEC",
        "\xA1\xD4\xC5\xB4\xEC"
    };

    const char* kAmountIds[4] = { "5", "10", "20", "50" };
    const char* kLevelIds[4] = { "gm", "1-50", "51-150", "151+" };
    const char* kLevelLabels[4] = { "\xE3\xA1\xC5\xE9 GM", "1-50", "51-150", "151+" };
    const char* kClassIds[2] = { "random", "gm" };
    const char* kClassLabels[2] = { "\xCA\xD8\xE8\xC1\xCD\xD2\xAA\xD5\xBE", "\xCD\xD2\xAA\xD5\xBE GM" };

    const char* kActLabels[6] = {
        "\xB5\xD1\xE9\xA7\xA8\xD8\xB4\xB7\xD5\xE8\xB9\xD5\xE8",
        "\xC5\xE8\xD2\xC1\xCD\xB9",
        "\xE2\xCB\xC1\xB4\x20\x50\x76\x50",
        "\xC2\xD7\xB9\xB9\xD4\xE8\xA7",
        "\xC3\xD5\xE2\xCB\xC5\xB4\x20\x43\x6F\x6E\x66\x69\x67",
        "\xE0\xBB\xD4\xB4\x20\x2F\x67\x6D\x63"
    };
    const char* kActCmds[6] = {
        "bot point here",
        "bot hunt",
        "bot pvp",
        "bot stand",
        "bot reload",
        "" // opens /gmc
    };

    const char* kEventLabels[6] = {
        "\xC5\xA7\x20\x54\x79\x72\x61\x6E\x6E\x79",
        "\xC5\xA7\x20\x53\x63\x68\x6F\x6F\x6C\x57\x61\x72",
        "\xC5\xA7\x20\x43\x54\x46",
        "\xC5\xA7\x20\x43\x6C\x75\x62\x44\x4D",
        "\xC5\xA7\x20\x50\x42\x47",
        "\xC5\xA7\x20\x45\x6D\x70\x65\x72\x69\x75\x6D"
    };
    const char* kEventCmds[6] = {
        "bot event tyranny",
        "bot event schoolwars",
        "bot event ctf",
        "bot event clubdm",
        "bot event pbg",
        "bot event woe"
    };

    const char* ThaiModeName(const std::string& id)
    {
        for (int i = 0; i < 8; ++i)
            if (id == kModeIds[i]) return kModeLabels[i];
        return id.c_str();
    }

    void ResizeCtrl(CUIControl* ctrl, const UIRECT& rc)
    {
        if (!ctrl) return;
        const UIRECT old = ctrl->GetLocalPos();
        const WORD flags = ctrl->GetAlignFlag();
        ctrl->SetAlignFlag(flags | UI_FLAG_XSIZE | UI_FLAG_YSIZE);
        ctrl->AlignSubControl(old, rc);
        ctrl->SetAlignFlag(flags);
        ctrl->SetLocalPos(rc);
    }
}

CAIControlWindow::CAIControlWindow()
    : m_modeBtns(), m_amountBtns(), m_levelBtns(), m_classBtns(),
      m_actBtns(), m_eventBtns(),
      m_spawnBtn(NULL), m_quickCloneBtn(NULL), m_refreshBtn(NULL),
      m_delBtns(), m_groupColId(), m_groupColMode(), m_groupColCnt(), m_groupColMap(),
      m_sceneEditBack(NULL), m_sceneEdit(NULL),
      m_saveSceneBtn(NULL), m_loadSceneBtn(NULL), m_clearAllBtn(NULL), m_closeBtn(NULL),
      m_previewText(NULL), m_groupsHeader(NULL), m_statusText(NULL),
      m_selectedMode(0), m_selectedAmount(1), m_selectedLevel(0), m_selectedClass(0),
      m_cooldown(0.0f), m_pendingRefresh(0.0f) {}

CBasicTextButton* CAIControlWindow::MakeButton(const UIRECT& rect, const char* label, UIGUID id)
{
    CBasicTextButton* btn = new CBasicTextButton;
    btn->CreateSub(this, "BASIC_TEXT_BUTTON18", UI_FLAG_XSIZE, id);
    btn->CreateBaseButton("AUTO_POTION_BUTTON_APPLY", CBasicTextButton::SIZE18, CBasicButton::CLICK_FLIP, label);
    const UIRECT oldR = btn->GetLocalPos();
    btn->AlignSubControl(oldR, rect);
    btn->SetLocalPos(rect);
    RegisterControl(btn);
    return btn;
}

CBasicTextBox* CAIControlWindow::MakeText(const UIRECT& rect, CD3DFontPar* font, int align)
{
    CBasicTextBox* tb = new CBasicTextBox;
    tb->CreateSub(this, "LIVE_AI_HELP");
    tb->SetFont(font);
    tb->SetTextAlign(align < 0 ? (TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y) : align);
    tb->SetLocalPos(rect);
    tb->SetNoMessage(TRUE);
    RegisterControl(tb);
    return tb;
}

void CAIControlWindow::CreateSubControl()
{
    // Clean, spacious 640x534 AI Control Dashboard
    const UIRECT curWin = GetLocalPos();
    ResizeCtrl(this, UIRECT(curWin.left, curWin.top, 640.0f, 534.0f));

    CD3DFontPar* font = DxFontMan::GetInstance().LoadDxFont(_DEFAULT_FONT, 9, _DEFAULT_FONT_SHADOW_FLAG);

    auto addFill = [this](const UIRECT& rc, D3DCOLOR col) {
        CUIControl* p = new CUIControl;
        p->CreateSub(this, "LIVE_SHOP_CART_DIVIDER", UI_FLAG_XSIZE | UI_FLAG_YSIZE);
        p->SetLocalPos(rc);
        p->SetDiffuse(col);
        p->SetNoMessage(TRUE);
        RegisterControl(p);
    };
    auto addBorder = [&addFill](const UIRECT& rc, D3DCOLOR col) {
        addFill(UIRECT(rc.left, rc.top, rc.sizeX, 1.0f), col);
        addFill(UIRECT(rc.left, rc.top + rc.sizeY - 1.0f, rc.sizeX, 1.0f), col);
        addFill(UIRECT(rc.left, rc.top, 1.0f, rc.sizeY), col);
        addFill(UIRECT(rc.left + rc.sizeX - 1.0f, rc.top, 1.0f, rc.sizeY), col);
    };
    auto addCard = [&](const UIRECT& rc, D3DCOLOR bodyCol, D3DCOLOR hdrCol, D3DCOLOR brdCol, const char* title) -> CBasicTextBox* {
        addFill(rc, bodyCol);
        addFill(UIRECT(rc.left, rc.top, rc.sizeX, 22.0f), hdrCol);
        addBorder(rc, brdCol);
        addFill(UIRECT(rc.left + 1.0f, rc.top + 22.0f, rc.sizeX - 2.0f, 1.0f), brdCol);
        if (title && title[0])
        {
            CBasicTextBox* t = MakeText(UIRECT(rc.left + 10.0f, rc.top + 2.0f, rc.sizeX - 20.0f, 18.0f), font);
            t->SetOneLineText(title, NS_UITEXTCOLOR::GOLD);
            return t;
        }
        return NULL;
    };

    // Main backdrop
    addFill(UIRECT(5.0f, 22.0f, 630.0f, 506.0f), D3DCOLOR_ARGB(244, 13, 17, 25));
    addBorder(UIRECT(5.0f, 22.0f, 630.0f, 506.0f), D3DCOLOR_ARGB(220, 74, 92, 122));

    // =========================================================================
    // SECTION 1: One-Click AI Spawn (Y=28, H=146)
    // =========================================================================
    addCard(UIRECT(10.0f, 28.0f, 620.0f, 146.0f),
        D3DCOLOR_ARGB(236, 19, 26, 38), D3DCOLOR_ARGB(248, 28, 43, 66), D3DCOLOR_ARGB(205, 68, 102, 148),
        "\x31\x2E\x20\xCA\xC3\xE9\xD2\xA7\xA1\xC5\xD8\xE8\xC1\x20\x41\x49\x20\xE1\xBA\xBA\xA4\xC5\xD4\xA1\xE0\xB4\xD5\xC2\xC7\x20\x28\x4F\x6E\x65\x2D\x43\x6C\x69\x63\x6B\x29");

    MakeText(UIRECT(18.0f, 56.0f, 44.0f, 20.0f), font)->SetOneLineText("\xE2\xCB\xC1\xB4\x3A", NS_UITEXTCOLOR::SILVER);
    for (int i = 0; i < ModeCount; ++i)
    {
        const int row = i / 4;
        const int col = i % 4;
        m_modeBtns[i] = MakeButton(UIRECT(64.0f + col * 140.0f, 56.0f + row * 24.0f, 134.0f, 20.0f), kModeLabels[i], AI_MODE_0 + i);
    }

    MakeText(UIRECT(18.0f, 106.0f, 44.0f, 20.0f), font)->SetOneLineText("\xA8\xD3\xB9\xC7\xB9\x3A", NS_UITEXTCOLOR::SILVER);
    for (int i = 0; i < AmountCount; ++i)
        m_amountBtns[i] = MakeButton(UIRECT(64.0f + i * 54.0f, 106.0f, 50.0f, 20.0f), kAmountIds[i], AI_AMOUNT_0 + i);

    MakeText(UIRECT(286.0f, 106.0f, 44.0f, 20.0f), font)->SetOneLineText("\xE0\xC5\xE0\xC7\xC5\x3A", NS_UITEXTCOLOR::SILVER);
    for (int i = 0; i < LevelCount; ++i)
        m_levelBtns[i] = MakeButton(UIRECT(332.0f + i * 73.0f, 106.0f, 69.0f, 20.0f), kLevelLabels[i], AI_LEVEL_0 + i);

    MakeText(UIRECT(18.0f, 130.0f, 44.0f, 20.0f), font)->SetOneLineText("\xCD\xD2\xAA\xD5\xBE\x3A", NS_UITEXTCOLOR::SILVER);
    for (int i = 0; i < ClassCount; ++i)
        m_classBtns[i] = MakeButton(UIRECT(64.0f + i * 108.0f, 130.0f, 102.0f, 20.0f), kClassLabels[i], AI_CLASS_0 + i);

    m_spawnBtn = MakeButton(UIRECT(286.0f, 130.0f, 212.0f, 20.0f), "\x2B\x20\xE0\xCA\xA1\xBA\xCD\xB7\xE0\xC5\xC2", AI_SPAWN);
    m_quickCloneBtn = MakeButton(UIRECT(504.0f, 130.0f, 118.0f, 20.0f), "\xE2\xA4\xC5\xB9\x20\x47\x4D\x20\x78\x35", AI_QUICK_CLONE);
    m_previewText = MakeText(UIRECT(18.0f, 153.0f, 604.0f, 18.0f), font);

    // =========================================================================
    // SECTION 2: Quick Actions & Event Dispatch (Y=180, H=76)
    // =========================================================================
    addCard(UIRECT(10.0f, 180.0f, 620.0f, 76.0f),
        D3DCOLOR_ARGB(236, 17, 30, 32), D3DCOLOR_ARGB(248, 22, 48, 52), D3DCOLOR_ARGB(205, 56, 116, 124),
        "\x32\x2E\x20\xCA\xD1\xE8\xA7\xA7\xD2\xB9\xB4\xE8\xC7\xB9\x20\x26\x20\xCA\xE8\xA7\xC5\xA7\xA1\xD4\xA8\xA1\xC3\xC3\xC1");

    for (int i = 0; i < QuickActCount; ++i)
        m_actBtns[i] = MakeButton(UIRECT(18.0f + i * 101.0f, 207.0f, 97.0f, 20.0f), kActLabels[i], AI_ACT_0 + i);
    for (int i = 0; i < EventBtnCount; ++i)
        m_eventBtns[i] = MakeButton(UIRECT(18.0f + i * 101.0f, 231.0f, 97.0f, 20.0f), kEventLabels[i], AI_EVENT_0 + i);

    // =========================================================================
    // SECTION 3: Active AI Groups Table (Y=262, H=176)
    // =========================================================================
    m_groupsHeader = addCard(UIRECT(10.0f, 262.0f, 620.0f, 176.0f),
        D3DCOLOR_ARGB(236, 22, 20, 34), D3DCOLOR_ARGB(248, 39, 33, 62), D3DCOLOR_ARGB(205, 96, 86, 144),
        "\x33\x2E\x20\xA1\xC5\xD8\xE8\xC1\x20\x41\x49\x20\xB7\xD5\xE8\xA1\xD3\xC5\xD1\xA7\xB7\xD3\xA7\xD2\xB9");
    if (m_groupsHeader) m_groupsHeader->SetLocalPos(UIRECT(20.0f, 264.0f, 410.0f, 18.0f));

    m_refreshBtn = MakeButton(UIRECT(440.0f, 263.0f, 88.0f, 19.0f), "\xC3\xD5\xE0\xBF\xC3\xAA", AI_REFRESH);
    m_clearAllBtn = MakeButton(UIRECT(534.0f, 263.0f, 90.0f, 19.0f), "\xC5\xBA\xB7\xD1\xE9\xA7\xCB\xC1\xB4", AI_CLEAR_ALL);
    if (m_clearAllBtn) { m_clearAllBtn->ClearText(); m_clearAllBtn->AddText("\xC5\xBA\xB7\xD1\xE9\xA7\xCB\xC1\xB4", NS_UITEXTCOLOR::ORNAGERED); }

    // Table column header bar
    addFill(UIRECT(16.0f, 288.0f, 608.0f, 20.0f), D3DCOLOR_ARGB(240, 28, 26, 46));
    addFill(UIRECT(16.0f, 307.0f, 608.0f, 1.0f), D3DCOLOR_ARGB(190, 96, 86, 144));
    MakeText(UIRECT(20.0f, 289.0f, 56.0f, 18.0f), font, TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y)->SetOneLineText("#ID", NS_UITEXTCOLOR::GOLD);
    MakeText(UIRECT(80.0f, 289.0f, 118.0f, 18.0f), font)->SetOneLineText("\xE2\xCB\xC1\xB4", NS_UITEXTCOLOR::GOLD);
    MakeText(UIRECT(202.0f, 289.0f, 76.0f, 18.0f), font, TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y)->SetOneLineText("\xA8\xD3\xB9\xC7\xB9", NS_UITEXTCOLOR::GOLD);
    MakeText(UIRECT(282.0f, 289.0f, 240.0f, 18.0f), font)->SetOneLineText("\xE1\xBC\xB9\xB7\xD5\xE8", NS_UITEXTCOLOR::GOLD);
    MakeText(UIRECT(526.0f, 289.0f, 94.0f, 18.0f), font, TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y)->SetOneLineText("\xA8\xD1\xB4\xA1\xD2\xC3", NS_UITEXTCOLOR::GOLD);

    for (int i = 0; i < GroupRows; ++i)
    {
        const float y = 310.0f + i * 24.0f;
        addFill(UIRECT(16.0f, y, 608.0f, 23.0f), (i % 2) ? D3DCOLOR_ARGB(215, 28, 25, 44) : D3DCOLOR_ARGB(215, 20, 18, 32));
        m_groupColId[i] = MakeText(UIRECT(20.0f, y + 2.0f, 56.0f, 18.0f), font, TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y);
        m_groupColMode[i] = MakeText(UIRECT(80.0f, y + 2.0f, 118.0f, 18.0f), font);
        m_groupColCnt[i] = MakeText(UIRECT(202.0f, y + 2.0f, 76.0f, 18.0f), font, TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y);
        m_groupColMap[i] = MakeText(UIRECT(282.0f, y + 2.0f, 240.0f, 18.0f), font);
        m_delBtns[i] = MakeButton(UIRECT(534.0f, y + 2.0f, 82.0f, 19.0f), "\xC5\xBA\xA1\xC5\xD8\xE8\xC1", AI_DEL_GROUP_0 + i);
        m_delBtns[i]->SetVisibleSingle(FALSE);
    }

    // =========================================================================
    // SECTION 4: Scene Save / Load & Status Log (Y=444, H=78)
    // =========================================================================
    addCard(UIRECT(10.0f, 444.0f, 620.0f, 78.0f),
        D3DCOLOR_ARGB(236, 32, 26, 20), D3DCOLOR_ARGB(248, 56, 42, 27), D3DCOLOR_ARGB(205, 132, 102, 64),
        "\x34\x2E\x20\xBA\xD1\xB9\xB7\xD6\xA1\x2F\xE2\xCB\xC5\xB4\xA9\xD2\xA1\x20\x28\x53\x63\x65\x6E\x65\x29\x20\xE1\xC5\xD0\xCA\xB6\xD2\xB9\xD0");

    MakeText(UIRECT(18.0f, 471.0f, 52.0f, 20.0f), font)->SetOneLineText("\xAA\xD7\xE8\xCD\xA9\xD2\xA1\x3A", NS_UITEXTCOLOR::SILVER);

    m_sceneEditBack = new CBasicLineBox;
    m_sceneEditBack->CreateSub(this, "BASIC_LINE_BOX_EDIT", UI_FLAG_XSIZE | UI_FLAG_YSIZE);
    m_sceneEditBack->CreateBaseBoxEditBox("LIVE_AI_EDIT_BACK");
    ResizeCtrl(m_sceneEditBack, UIRECT(72.0f, 470.0f, 178.0f, 22.0f));
    m_sceneEditBack->SetNoMessage(TRUE);
    RegisterControl(m_sceneEditBack);

    m_sceneEdit = new CUIEditBox;
    m_sceneEdit->CreateSub(this, "LIVE_AI_COMMAND", UI_FLAG_XSIZE | UI_FLAG_YSIZE, AI_SCENE_EDIT);
    m_sceneEdit->CreateCarrat("LIVE_AI_CARET", TRUE, UINT_MAX);
    m_sceneEdit->SetLocalPos(UIRECT(78.0f, 473.0f, 166.0f, 18.0f));
    m_sceneEdit->SetLimitInput(24);
    m_sceneEdit->SetFont(font);
    m_sceneEdit->SetEditString("scene1");
    RegisterControl(m_sceneEdit);

    m_saveSceneBtn = MakeButton(UIRECT(258.0f, 471.0f, 114.0f, 20.0f), "\xBA\xD1\xB9\xB7\xD6\xA1\xA9\xD2\xA1", AI_SCENE_SAVE);
    m_loadSceneBtn = MakeButton(UIRECT(378.0f, 471.0f, 114.0f, 20.0f), "\xE2\xCB\xC5\xB4\xA9\xD2\xA1", AI_SCENE_LOAD);
    m_closeBtn = MakeButton(UIRECT(498.0f, 471.0f, 124.0f, 20.0f), "\xBB\xD4\xB4", AI_CLOSE);

    m_statusText = MakeText(UIRECT(18.0f, 496.0f, 604.0f, 22.0f), font);
    SetReply("\xBE\xC3\xE9\xCD\xC1\xE3\xAA\xE9\xA7\xD2\xB9: \xE0\xC5\xD7\xCD\xA1\xE2\xCB\xC1\xB4 + \xA8\xD3\xB9\xC7\xB9 \xE1\xC5\xE9\xC7\xA1\xB4 '+ \xE0\xCA\xA1\xBA\xCD\xB7\xE0\xC5\xC2' \xCB\xC3\xD7\xCD\xCA\xD1\xE8\xA7\xA7\xD2\xB9\xB4\xE8\xC7\xB9\xE4\xB4\xE9\xB7\xD1\xB9\xB7\xD5", true);

    RefreshSelections();
    RefreshGroupsUI();
}

void CAIControlWindow::SendBotCommand(const std::string& cmd)
{
    if (!GMConsole::HasPermission()) return;
    CString fb;
    const bool sent = GMConsole::Execute(cmd.c_str(), fb);
    if (!sent) SetReply(fb.GetString(), false);
}

void CAIControlWindow::RefreshSelections()
{
    for (int i = 0; i < ModeCount; ++i)
    {
        CString lbl(kModeLabels[i]);
        if (i == m_selectedMode) lbl = "[" + lbl + "]";
        m_modeBtns[i]->ClearText();
        m_modeBtns[i]->AddText(lbl, i == m_selectedMode ? NS_UITEXTCOLOR::GOLD : NS_UITEXTCOLOR::WHITE);
    }
    for (int i = 0; i < AmountCount; ++i)
    {
        CString lbl(kAmountIds[i]);
        if (i == m_selectedAmount) lbl = "[" + lbl + "]";
        m_amountBtns[i]->ClearText();
        m_amountBtns[i]->AddText(lbl, i == m_selectedAmount ? NS_UITEXTCOLOR::GOLD : NS_UITEXTCOLOR::WHITE);
    }
    for (int i = 0; i < LevelCount; ++i)
    {
        CString lbl(kLevelLabels[i]);
        if (i == m_selectedLevel) lbl = "[" + lbl + "]";
        m_levelBtns[i]->ClearText();
        m_levelBtns[i]->AddText(lbl, i == m_selectedLevel ? NS_UITEXTCOLOR::GOLD : NS_UITEXTCOLOR::WHITE);
    }
    for (int i = 0; i < ClassCount; ++i)
    {
        CString lbl(kClassLabels[i]);
        if (i == m_selectedClass) lbl = "[" + lbl + "]";
        m_classBtns[i]->ClearText();
        m_classBtns[i]->AddText(lbl, i == m_selectedClass ? NS_UITEXTCOLOR::GOLD : NS_UITEXTCOLOR::WHITE);
    }
    if (m_spawnBtn)
    {
        m_spawnBtn->ClearText();
        m_spawnBtn->AddText("\x2B\x20\xE0\xCA\xA1\xBA\xCD\xB7\xE0\xC5\xC2", NS_UITEXTCOLOR::BRIGHTGREEN);
    }
    if (m_quickCloneBtn)
    {
        m_quickCloneBtn->ClearText();
        m_quickCloneBtn->AddText("\xE2\xA4\xC5\xB9\x20\x47\x4D\x20\x78\x35", NS_UITEXTCOLOR::PALEGREEN);
    }
    if (m_previewText)
    {
        CString txt;
        txt.Format("\xA4\xD3\xCA\xD1\xE8\xA7: bot mode %s %s %s %s (\xE0\xA1\xD4\xB4\xC3\xCD\xBA GM 30 \xC1.)",
            kModeIds[m_selectedMode], kAmountIds[m_selectedAmount], kLevelIds[m_selectedLevel], kClassIds[m_selectedClass]);
        m_previewText->SetOneLineText(txt, NS_UITEXTCOLOR::PALEGREEN);
    }
}

void CAIControlWindow::RefreshGroupsUI()
{
    unsigned totalBots = 0;
    for (size_t i = 0; i < m_groups.size(); ++i)
        totalBots += m_groups[i].count;

    if (m_groupsHeader)
    {
        CString hdr;
        hdr.Format("\x33\x2E\x20\xA1\xC5\xD8\xE8\xC1\x20\x41\x49\x20\xB7\xD5\xE8\xA1\xD3\xC5\xD1\xA7\xB7\xD3\xA7\xD2\xB9\x20\x28\x25\x75\x20\xA1\xC5\xD8\xE8\xC1\x20\x2F\x20\xC3\xC7\xC1\x20\x25\x75\x20\xB5\xD1\xC7\x29",
            static_cast<unsigned>(m_groups.size()), totalBots);
        m_groupsHeader->SetOneLineText(hdr, NS_UITEXTCOLOR::GOLD);
    }

    for (int i = 0; i < GroupRows; ++i)
    {
        if (i < static_cast<int>(m_groups.size()))
        {
            const GroupEntry& g = m_groups[i];
            CString tmp;
            tmp.Format("#%u", g.id);
            if (m_groupColId[i]) m_groupColId[i]->SetOneLineText(tmp, NS_UITEXTCOLOR::GOLD);
            if (m_groupColMode[i]) m_groupColMode[i]->SetOneLineText(ThaiModeName(g.mode), NS_UITEXTCOLOR::WHITE);
            tmp.Format("%u \xB5\xD1\xC7", g.count);
            if (m_groupColCnt[i]) m_groupColCnt[i]->SetOneLineText(tmp, NS_UITEXTCOLOR::PALEGREEN);
            if (m_groupColMap[i]) m_groupColMap[i]->SetOneLineText(g.map.c_str(), NS_UITEXTCOLOR::SILVER);
            if (m_delBtns[i]) m_delBtns[i]->SetVisibleSingle(TRUE);
        }
        else
        {
            if (m_groupColId[i]) m_groupColId[i]->ClearText();
            if (m_groupColMode[i])
            {
                if (i == 0 && m_groups.empty())
                    m_groupColMode[i]->SetOneLineText("(\xC2\xD1\xA7\xE4\xC1\xE8\xC1\xD5\xA1\xC5\xD8\xE8\xC1\xBA\xCD\xB7)", NS_UITEXTCOLOR::DARKGRAY);
                else
                    m_groupColMode[i]->ClearText();
            }
            if (m_groupColCnt[i]) m_groupColCnt[i]->ClearText();
            if (m_groupColMap[i]) m_groupColMap[i]->ClearText();
            if (m_delBtns[i]) m_delBtns[i]->SetVisibleSingle(FALSE);
        }
    }
}

void CAIControlWindow::ParseGroups(const char* payload)
{
    m_groups.clear();
    if (!payload || strcmp(payload, "NONE") == 0)
    {
        RefreshGroupsUI();
        return;
    }
    std::istringstream ss(payload);
    std::string token;
    while (std::getline(ss, token, '|'))
    {
        std::istringstream row(token);
        std::string f0, f1, f2, f3;
        if (std::getline(row, f0, ',') && std::getline(row, f1, ',') &&
            std::getline(row, f2, ',') && std::getline(row, f3, ','))
        {
            GroupEntry g;
            g.id = static_cast<DWORD>(atoi(f0.c_str()));
            g.mode = f1;
            g.count = static_cast<unsigned>(atoi(f2.c_str()));
            g.map = f3;
            if (g.id) m_groups.push_back(g);
        }
    }
    RefreshGroupsUI();
}

void CAIControlWindow::SetReply(const char* text, bool success)
{
    if (!text) return;
    if (strncmp(text, "GROUPS:", 7) == 0)
    {
        ParseGroups(text + 7);
        return;
    }
    if (!m_statusText) return;
    m_statusText->ClearText();
    m_statusText->AddText(text, success ? NS_UITEXTCOLOR::BRIGHTGREEN : NS_UITEXTCOLOR::ORANGE);
}

void CAIControlWindow::Update(int x, int y, BYTE left, BYTE middle, BYTE right, int scroll, float elapsed, BOOL first)
{
    if (!GMConsole::HasPermission()) { if (IsVisible()) SetVisibleSingle(FALSE); return; }
    CUIWindowEx::Update(x, y, left, middle, right, scroll, elapsed, first);
    if (m_cooldown > 0.0f) m_cooldown = (std::max)(0.0f, m_cooldown - elapsed);
    if (m_pendingRefresh > 0.0f)
    {
        m_pendingRefresh -= elapsed;
        if (m_pendingRefresh <= 0.0f) SendBotCommand("bot groups");
    }
}

void CAIControlWindow::TranslateUIMessage(UIGUID id, DWORD message)
{
    if (!GMConsole::HasPermission()) return;
    CUIWindowEx::TranslateUIMessage(id, message);
    if (!CHECK_MOUSEIN_LBUPLIKE(message)) return;

    if (id == AI_CLOSE)
    {
        CInnerInterface::GetInstance().HideGroup(GetWndID());
        return;
    }
    if (id >= AI_MODE_0 && id < AI_MODE_0 + ModeCount)
    {
        m_selectedMode = id - AI_MODE_0;
        RefreshSelections();
    }
    else if (id >= AI_AMOUNT_0 && id < AI_AMOUNT_0 + AmountCount)
    {
        m_selectedAmount = id - AI_AMOUNT_0;
        RefreshSelections();
    }
    else if (id >= AI_LEVEL_0 && id < AI_LEVEL_0 + LevelCount)
    {
        m_selectedLevel = id - AI_LEVEL_0;
        RefreshSelections();
    }
    else if (id >= AI_CLASS_0 && id < AI_CLASS_0 + ClassCount)
    {
        m_selectedClass = id - AI_CLASS_0;
        RefreshSelections();
    }
    else if (id == AI_SPAWN && m_cooldown <= 0.0f)
    {
        std::ostringstream cmd;
        cmd << "bot mode " << kModeIds[m_selectedMode] << " " << kAmountIds[m_selectedAmount]
            << " " << kLevelIds[m_selectedLevel] << " " << kClassIds[m_selectedClass];
        SendBotCommand(cmd.str());
        m_cooldown = 0.5f;
        m_pendingRefresh = 0.4f;
    }
    else if (id == AI_QUICK_CLONE && m_cooldown <= 0.0f)
    {
        SendBotCommand("bot quick 5");
        m_cooldown = 0.5f;
        m_pendingRefresh = 0.4f;
    }
    else if (id >= AI_ACT_0 && id < AI_ACT_0 + QuickActCount && m_cooldown <= 0.0f)
    {
        const int idx = id - AI_ACT_0;
        if (idx == 5)
        {
            CInnerInterface::GetInstance().ToggleLiveAIConsole();
        }
        else if (kActCmds[idx][0])
        {
            SendBotCommand(kActCmds[idx]);
            m_cooldown = 0.4f;
        }
    }
    else if (id >= AI_EVENT_0 && id < AI_EVENT_0 + EventBtnCount && m_cooldown <= 0.0f)
    {
        const int idx = id - AI_EVENT_0;
        SendBotCommand(kEventCmds[idx]);
        m_cooldown = 0.5f;
    }
    else if (id == AI_REFRESH)
    {
        SendBotCommand("bot groups");
    }
    else if (id >= AI_DEL_GROUP_0 && id < AI_DEL_GROUP_0 + GroupRows && m_cooldown <= 0.0f)
    {
        const size_t idx = static_cast<size_t>(id - AI_DEL_GROUP_0);
        if (idx < m_groups.size())
        {
            std::ostringstream cmd;
            cmd << "bot remove " << m_groups[idx].id;
            SendBotCommand(cmd.str());
            m_cooldown = 0.4f;
            m_pendingRefresh = 0.4f;
        }
    }
    else if (id == AI_SCENE_EDIT && m_sceneEdit)
    {
        m_sceneEdit->BeginEdit();
    }
    else if (id == AI_SCENE_SAVE && m_cooldown <= 0.0f)
    {
        std::string name = m_sceneEdit ? m_sceneEdit->GetEditString().GetString() : "scene1";
        if (name.empty()) name = "scene1";
        SendBotCommand("bot scene save " + name);
        m_cooldown = 0.5f;
    }
    else if (id == AI_SCENE_LOAD && m_cooldown <= 0.0f)
    {
        std::string name = m_sceneEdit ? m_sceneEdit->GetEditString().GetString() : "scene1";
        if (name.empty()) name = "scene1";
        SendBotCommand("bot scene load " + name);
        m_cooldown = 0.5f;
        m_pendingRefresh = 0.5f;
    }
    else if (id == AI_CLEAR_ALL && m_cooldown <= 0.0f)
    {
        SendBotCommand("bot clear");
        m_cooldown = 0.5f;
        m_pendingRefresh = 0.4f;
    }
}

void CAIControlWindow::SetVisibleSingle(BOOL visible)
{
    if (visible && !GMConsole::HasPermission()) visible = FALSE;
    CUIWindowEx::SetVisibleSingle(visible);
    if (visible)
    {
        m_pendingRefresh = 0.1f;
    }
    else if (m_sceneEdit)
    {
        m_sceneEdit->EndEdit();
    }
}
