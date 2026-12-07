#include "stdafx.h"
#include "./AIControlWindow.h"
#include "./BasicTextButton.h"
#include "./BasicTextBox.h"
#include "./BasicLineBox.h"
#include "./UIEditBox.h"
#include "./GMConsoleCatalog.h"
#include "./GameTextControl.h"
#include "../../Lib_Engine/DxCommon/DxFontMan.h"
#include <sstream>
#include <cstring>

namespace
{
    const char* kModeIds[8] = { "town", "level", "party", "vendor", "follow", "duel", "war", "guild" };
    // TIS-620 Thai labels: Town, Level, Party, Vendor, Follow GM, PvP, War, Guild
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

    const char* ThaiModeName(const std::string& id)
    {
        for (int i = 0; i < 8; ++i)
            if (id == kModeIds[i]) return kModeLabels[i];
        return id.c_str();
    }
}

CAIControlWindow::CAIControlWindow()
    : m_modeBtns(), m_amountBtns(), m_levelBtns(), m_classBtns(),
      m_spawnBtn(NULL), m_reloadBtn(NULL), m_refreshBtn(NULL),
      m_delBtns(), m_groupLabels(), m_sceneEditBack(NULL), m_sceneEdit(NULL),
      m_saveSceneBtn(NULL), m_loadSceneBtn(NULL), m_clearAllBtn(NULL),
      m_previewText(NULL), m_groupsHeader(NULL), m_statusText(NULL),
      m_selectedMode(0), m_selectedAmount(1), m_selectedLevel(0), m_selectedClass(0),
      m_cooldown(0.0f), m_pendingRefresh(0.0f) {}

CBasicTextButton* CAIControlWindow::MakeButton(const UIRECT& rect, const char* label, UIGUID id)
{
    CBasicTextButton* btn = new CBasicTextButton;
    btn->CreateSub(this, "BASIC_TEXT_BUTTON22", UI_FLAG_XSIZE, id);
    btn->CreateBaseButton("LIVE_AI_EXECUTE", CBasicTextButton::SIZE22, CBasicButton::CLICK_FLIP, label);
    const UIRECT oldR = btn->GetLocalPos();
    btn->AlignSubControl(oldR, rect);
    btn->SetLocalPos(rect);
    RegisterControl(btn);
    return btn;
}

CBasicTextBox* CAIControlWindow::MakeText(const UIRECT& rect, CD3DFontPar* font)
{
    CBasicTextBox* tb = new CBasicTextBox;
    tb->CreateSub(this, "LIVE_AI_HELP");
    tb->SetFont(font);
    tb->SetLocalPos(rect);
    RegisterControl(tb);
    return tb;
}

void CAIControlWindow::CreateSubControl()
{
    CD3DFontPar* font = DxFontMan::GetInstance().LoadDxFont(_DEFAULT_FONT, 9, _DEFAULT_FONT_SHADOW_FLAG);

    CBasicLineBox* bg = new CBasicLineBox;
    bg->CreateSub(this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE);
    bg->CreateBaseBoxQuestList("LIVE_AI_BACKGROUND");
    bg->SetNoUpdate(TRUE);
    bg->SetNoMessage(TRUE);
    RegisterControl(bg);

    auto addPanel = [this](const UIRECT& rect) {
        CBasicLineBox* panel = new CBasicLineBox;
        panel->CreateSub(this, "BASIC_LINE_BOX_OPTION", UI_FLAG_XSIZE | UI_FLAG_YSIZE);
        panel->CreateBaseBoxOption("AUTO_POTION_HP_LINE");
        const UIRECT pOld = panel->GetLocalPos();
        panel->AlignSubControl(pOld, rect);
        panel->SetLocalPos(rect);
        panel->SetNoUpdate(TRUE);
        panel->SetNoMessage(TRUE);
        RegisterControl(panel);
    };
    addPanel(UIRECT(10, 28, 580, 130));
    addPanel(UIRECT(10, 164, 580, 214));
    addPanel(UIRECT(10, 384, 580, 106));

    // Row 1: 8 Mode buttons
    for (int i = 0; i < ModeCount; ++i)
        m_modeBtns[i] = MakeButton(UIRECT(16.0f + i * 71.5f, 36.0f, 68.0f, 22.0f), kModeLabels[i], AI_MODE_0 + i);

    // Row 2: Amount (4) + Level (4)
    for (int i = 0; i < AmountCount; ++i)
        m_amountBtns[i] = MakeButton(UIRECT(16.0f + i * 52.0f, 66.0f, 48.0f, 22.0f), kAmountIds[i], AI_AMOUNT_0 + i);
    for (int i = 0; i < LevelCount; ++i)
        m_levelBtns[i] = MakeButton(UIRECT(240.0f + i * 86.0f, 66.0f, 82.0f, 22.0f), kLevelLabels[i], AI_LEVEL_0 + i);

    // Row 3: Class (2) + Spawn + Reload
    for (int i = 0; i < ClassCount; ++i)
        m_classBtns[i] = MakeButton(UIRECT(16.0f + i * 104.0f, 96.0f, 100.0f, 22.0f), kClassLabels[i], AI_CLASS_0 + i);

    m_spawnBtn = MakeButton(UIRECT(240.0f, 96.0f, 195.0f, 22.0f), ">> \xE0\xCA\xA1\xBA\xCD\xB7\xE0\xC5\xC2 <<", AI_SPAWN);
    m_reloadBtn = MakeButton(UIRECT(445.0f, 96.0f, 138.0f, 22.0f), "\xC3\xD5\xE2\xCB\xC5\xB4 Config", AI_RELOAD);

    m_previewText = MakeText(UIRECT(18.0f, 128.0f, 564.0f, 22.0f), font);

    // Section 2: Active groups
    m_groupsHeader = MakeText(UIRECT(18.0f, 172.0f, 440.0f, 20.0f), font);
    m_groupsHeader->SetText("\xA1\xC5\xD8\xE8\xC1\xBA\xCD\xB7\xB7\xD5\xE8\xA1\xD3\xC5\xD1\xA7\xB7\xD3\xA7\xD2\xB9", NS_UITEXTCOLOR::GOLD);
    m_refreshBtn = MakeButton(UIRECT(485.0f, 170.0f, 98.0f, 22.0f), "\xC3\xD5\xE0\xBF\xC3\xAA", AI_REFRESH);

    for (int i = 0; i < GroupRows; ++i)
    {
        const float y = 198.0f + i * 28.0f;
        m_groupLabels[i] = MakeText(UIRECT(20.0f, y + 3.0f, 460.0f, 20.0f), font);
        m_delBtns[i] = MakeButton(UIRECT(495.0f, y, 88.0f, 22.0f), "\xC5\xBA\xA1\xC5\xD8\xE8\xC1", AI_DEL_GROUP_0 + i);
        m_delBtns[i]->SetVisibleSingle(FALSE);
    }

    // Section 3: Scene Save / Load / Clear All + Status
    m_sceneEditBack = new CBasicLineBox;
    m_sceneEditBack->CreateSub(this, "BASIC_LINE_BOX_EDIT", UI_FLAG_XSIZE | UI_FLAG_YSIZE);
    m_sceneEditBack->CreateBaseBoxEditBox("LIVE_AI_EDIT_BACK");
    {
        const UIRECT oldR = m_sceneEditBack->GetLocalPos(), newR(18.0f, 392.0f, 190.0f, 24.0f);
        m_sceneEditBack->AlignSubControl(oldR, newR);
        m_sceneEditBack->SetLocalPos(newR);
        m_sceneEditBack->SetNoMessage(TRUE);
    }
    RegisterControl(m_sceneEditBack);

    m_sceneEdit = new CUIEditBox;
    m_sceneEdit->CreateSub(this, "LIVE_AI_COMMAND", UI_FLAG_XSIZE | UI_FLAG_YSIZE, AI_SCENE_EDIT);
    m_sceneEdit->CreateCarrat("LIVE_AI_CARET", TRUE, UINT_MAX);
    m_sceneEdit->SetLocalPos(UIRECT(24.0f, 396.0f, 178.0f, 18.0f));
    m_sceneEdit->SetLimitInput(24);
    m_sceneEdit->SetFont(font);
    m_sceneEdit->SetEditString("scene1");
    RegisterControl(m_sceneEdit);

    m_saveSceneBtn = MakeButton(UIRECT(216.0f, 393.0f, 118.0f, 22.0f), "\xBA\xD1\xB9\xB7\xD6\xA1\xA9\xD2\xA1", AI_SCENE_SAVE);
    m_loadSceneBtn = MakeButton(UIRECT(340.0f, 393.0f, 118.0f, 22.0f), "\xE2\xCB\xC5\xB4\xA9\xD2\xA1", AI_SCENE_LOAD);
    m_clearAllBtn = MakeButton(UIRECT(464.0f, 393.0f, 118.0f, 22.0f), "\xC5\xBA\xB7\xD1\xE9\xA7\xCB\xC1\xB4", AI_CLEAR_ALL);

    m_statusText = MakeText(UIRECT(18.0f, 424.0f, 564.0f, 58.0f), font);
    SetReply("\xBE\xC3\xE9\xCD\xC1\xE3\xAA\xE9\xA7\xD2\xB9: \xE0\xC5\xD7\xCD\xA1\xE2\xCB\xC1\xB4 + \xA8\xD3\xB9\xC7\xB9 \xE1\xC5\xE9\xC7\xA1\xB4 '\xE0\xCA\xA1\xBA\xCD\xB7\xE0\xC5\xC2'", true);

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
        m_spawnBtn->AddText(">> \xE0\xCA\xA1\xBA\xCD\xB7\xE0\xC5\xC2 <<", NS_UITEXTCOLOR::BRIGHTGREEN);
    }
    if (m_previewText)
    {
        CString txt;
        txt.Format("\xA4\xD3\xCA\xD1\xE8\xA7: bot mode %s %s %s %s (\xE0\xA1\xD4\xB4\xC3\xCD\xBA GM 30 \xC1.)",
            kModeIds[m_selectedMode], kAmountIds[m_selectedAmount], kLevelIds[m_selectedLevel], kClassIds[m_selectedClass]);
        m_previewText->SetText(txt, NS_UITEXTCOLOR::PALEGREEN);
    }
}

void CAIControlWindow::RefreshGroupsUI()
{
    for (int i = 0; i < GroupRows; ++i)
    {
        if (i < static_cast<int>(m_groups.size()))
        {
            const GroupEntry& g = m_groups[i];
            CString line;
            line.Format("#%u   %s   %u \xB5\xD1\xC7   \xE1\xC1\xBE %s", g.id, ThaiModeName(g.mode), g.count, g.map.c_str());
            m_groupLabels[i]->SetText(line, NS_UITEXTCOLOR::WHITE);
            m_delBtns[i]->SetVisibleSingle(TRUE);
        }
        else
        {
            if (i == 0 && m_groups.empty())
                m_groupLabels[i]->SetText("(\xC2\xD1\xA7\xE4\xC1\xE8\xC1\xD5\xA1\xC5\xD8\xE8\xC1\xBA\xCD\xB7\xB7\xD5\xE8\xB7\xD3\xA7\xD2\xB9)", NS_UITEXTCOLOR::DARKGRAY);
            else
                m_groupLabels[i]->ClearText();
            m_delBtns[i]->SetVisibleSingle(FALSE);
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
    else if (id == AI_RELOAD && m_cooldown <= 0.0f)
    {
        SendBotCommand("bot reload");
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
