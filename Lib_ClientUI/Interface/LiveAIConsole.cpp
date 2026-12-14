#include "stdafx.h"
#include "./LiveAIConsole.h"
#include "./InnerInterface.h"
#include "./BasicTextButton.h"
#include "./BasicTextBox.h"
#include "./BasicLineBox.h"
#include "./UIEditBox.h"
#include "./GameTextControl.h"
#include "./UITextControl.h"
#include "../../Lib_Engine/DxCommon/DxFontMan.h"
#include "../../Lib_Client/G-Logic/GLServerBotMsg.h"
#include "../../Lib_Client/G-Logic/GLGaeaClient.h"
#include "../../Lib_Client/G-Logic/GLogicData.h"
#include "../../Lib_Client/G-Logic/GLItemMan.h"
#include "../../Lib_Client/G-Logic/GLSkill.h"
#include "../../Lib_Client/G-Logic/GLCrowData.h"
#include <cstring>

namespace
{
const char* kCategoryLabels[GMConsole::CategoryCount] = {
    "\xC7\xD2\xC3\xEC\xBB\x20\x2F\x20\xE0\xA4\xC5\xD7\xE8\xCD\xB9\xB7\xD5\xE8",
    "\xA8\xD1\xB4\xA1\xD2\xC3\xBC\xD9\xE9\xE0\xC5\xE8\xB9",
    "\xE4\xCD\xE0\xB7\xE7\xC1\x20\x2F\x20\xC3\xE9\xD2\xB9\xA4\xE9\xD2",
    "\xB5\xD1\xC7\xC5\xD0\xA4\xC3\x20\x47\x4D",
    "\xC1\xCD\xB9\xCA\xE0\xB5\xCD\xC3\xEC\x20\x2F\x20\xE1\xC1\xBE",
    "\xA1\xD4\xA8\xA1\xC3\xC3\xC1\x20\x2F\x20\xA4\xD9\xB3",
    "\xC3\xD0\xBA\xBA\x20\x2F\x20\xBB\xC3\xD0\xA1\xD2\xC8",
    "\xC3\xD0\xBA\xBA\xBA\xCD\xB7\x20\x41\x49"
};

const char* kQuickLabels[8] = {
    "\xE0\xBB\xD4\xB4\x20\x2F\x61\x69",
    "\xCB\xD2\xC2\xB5\xD1\xC7",
    "\xE1\xCA\xB4\xA7\xB5\xD1\xC7",
    "\xC5\xBA\xBA\xCD\xB7\xCB\xC1\xB4",
    "\xE0\xBB\xD4\xB4\xC3\xE9\xD2\xB9",
    "\xC3\xD5\xE2\xCB\xC5\xB4\x20\x53\x68\x6F\x70",
    "\xCA\xB6\xD2\xB9\xD0\xBA\xCD\xB7",
    "\xBB\xD4\xB4"
};

const char* CommandText(const GMConsole::Command* command, const char* part)
{
    if (command && command->textKey && strcmp(command->textKey, "RAW_AI_WINDOW") == 0)
    {
        if (strcmp(part, "NAME") == 0) return "AI Control (/ai)";
        if (strcmp(part, "DESC") == 0) return "\xE0\xBB\xD4\xB4\xCB\xB9\xE9\xD2\xB5\xE8\xD2\xA7 AI Control \xE1\xBA\xBA One-Click";
        return "/ai";
    }
    if (command && command->textKey && strcmp(command->textKey, "RAW_BOT_QUICK") == 0)
    {
        if (strcmp(part, "NAME") == 0) return "Quick AI (Clone GM)";
        if (strcmp(part, "DESC") == 0) return "\xE0\xCA\xA1\xBA\xCD\xB7\xA1\xE7\xCD\xBB\xAA\xD8\xB4/\xCA\xA1\xD4\xC5 GM \xCD\xCD\xA1\xC5\xE8\xD2\xB7\xD1\xB9\xB7\xD5";
        return "bot quick <1..100>";
    }
    if (command && command->syntax && strcmp(part, "NAME") == 0)
    {
        if (strncmp(command->syntax, "/kick_cn ", 9) == 0) return "\xE0\xB5\xD0\xBC\xD9\xE9\xE0\xC5\xE8\xB9 (\xAA\xD7\xE8\xCD)";
        if (strncmp(command->syntax, "/kick_ci ", 9) == 0) return "\xE0\xB5\xD0\xBC\xD9\xE9\xE0\xC5\xE8\xB9 (ChaNum)";
    }
    CString key;
    key.Format("%s_%s", command->textKey, part);
    return ID2GAMEEXTEXT(key.GetString());
}

const char* ArgumentLabel(const std::string& name)
{
    if (name == "account-id") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_000");
    if (name == "account-name") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_001");
    if (name == "action-type") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_002");
    if (name == "amount") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_003");
    if (name == "buster-time") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_004");
    if (name == "character-id") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_005");
    if (name == "character-name") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_006");
    if (name == "character-name|off") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_007");
    if (name == "class-index") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_008");
    if (name == "crow-main") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_009");
    if (name == "crow-sub") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_010");
    if (name == "event-minutes") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_011");
    if (name == "exp-rate") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_012");
    if (name == "first-level") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_013");
    if (name == "gate-id") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_014");
    if (name == "hour") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_015");
    if (name == "ignored-channel") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_016");
    if (name == "item-main") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_017");
    if (name == "item-rate") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_018");
    if (name == "item-sub") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_019");
    if (name == "last-level") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_020");
    if (name == "level") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_021");
    if (name == "level-file") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_022");
    if (name == "map-main") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_023");
    if (name == "map-sub") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_024");
    if (name == "message") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_025");
    if (name == "minutes") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_026");
    if (name == "mob-main") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_027");
    if (name == "mob-sub") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_028");
    if (name == "month") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_029");
    if (name == "multiplier") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_030");
    if (name == "name|off") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_031");
    if (name == "party-id") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_032");
    if (name == "password") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_033");
    if (name == "play-time") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_034");
    if (name == "range") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_035");
    if (name == "rank") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_036");
    if (name == "rate") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_037");
    if (name == "reason") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_038");
    if (name == "reward-main") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_039");
    if (name == "reward-sub") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_040");
    if (name == "school") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_041");
    if (name == "seconds") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_042");
    if (name == "skill-main") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_043");
    if (name == "skill-sub") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_044");
    if (name == "slot") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_045");
    if (name == "target-level") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_046");
    if (name == "x") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_047");
    if (name == "y") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_048");
    if (name == "z") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_049");
    if (name == "zero-based-level") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_050");
    if (name == "zoom") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_051");
    if (name == "1..8") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_052");
    if (name == "0|1") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_053");
    if (name == "type-0-or-1") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_054");
    if (name == "this-channel-0-or-1") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_055");
    if (name == "clear|rain|snow|spore|leave") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_056");
    if (name == "mob|npc|zone_name|gate_name") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_057");
    if (name == "normal|private|party|guild|toall|alliance|system|all") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_058");
    if (name == "off|console|fps|gate|player|allplayer|event") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_059");
    if (name == "on|off") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_060");
    if (name == "on|off|none") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_061");
    if (name == "pow|dex|int|vit|stm") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_062");
    if (name == "speed|aspeed|attack") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_063");
    if (name == "tyranny|schoolwars|ctf|clubdm|pbg|woe") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_064");
    if (name == "point-mode") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_065");
    if (name == "mob-delete-mode") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_066");
    if (name == "all-channels") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_067");
    if (name == "tw|cw|emp") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_068");
    if (name == "register|start|end|reward") return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_069");
    return ID2GAMEEXTEXT("TH_GMC_CHOICE_ARG_UNKNOWN");
}

const char* OptionLabel(const std::string& value)
{
    if (value == "here") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_000");
    if (value == "coordinates") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_001");
    if (value == "all") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_002");
    if (value == "specific") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_003");
    if (value == "on") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_004");
    if (value == "off") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_005");
    if (value == "none") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_006");
    if (value == "clear") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_007");
    if (value == "rain") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_008");
    if (value == "snow") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_009");
    if (value == "spore") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_010");
    if (value == "leave") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_011");
    if (value == "mob") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_012");
    if (value == "npc") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_013");
    if (value == "zone_name") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_014");
    if (value == "gate_name") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_015");
    if (value == "normal") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_016");
    if (value == "private") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_017");
    if (value == "party") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_018");
    if (value == "guild") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_019");
    if (value == "toall") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_020");
    if (value == "alliance") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_021");
    if (value == "system") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_022");
    if (value == "console") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_023");
    if (value == "fps") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_024");
    if (value == "gate") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_025");
    if (value == "player") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_026");
    if (value == "allplayer") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_027");
    if (value == "event") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_028");
    if (value == "pow") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_029");
    if (value == "dex") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_030");
    if (value == "int") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_031");
    if (value == "vit") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_032");
    if (value == "stm") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_033");
    if (value == "speed") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_034");
    if (value == "aspeed") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_035");
    if (value == "attack") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_036");
    if (value == "tyranny") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_037");
    if (value == "schoolwars") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_038");
    if (value == "ctf") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_039");
    if (value == "clubdm") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_040");
    if (value == "pbg") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_041");
    if (value == "woe") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_042");
    if (value == "tw") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_043");
    if (value == "cw") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_044");
    if (value == "emp") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_045");
    if (value == "register") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_046");
    if (value == "start") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_047");
    if (value == "end") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_048");
    if (value == "reward") return ID2GAMEEXTEXT("TH_GMC_CHOICE_OPT_049");
    return value.c_str();
}

void Erase(std::string& value)
{
    std::fill(value.begin(), value.end(), '\0');
    value.clear();
}

CString FitDescription(CBasicTextBox* box, const CString& source)
{
    if (!box || !box->GetFont()) return source;
    CString result(source);
    SIZE size = {};
    const LONG maxWidth = static_cast<LONG>(box->GetLocalPos().sizeX) - 6;
    box->GetFont()->GetTextExtent(result.GetString(), size);
    if (size.cx <= maxWidth) return result;
    while (!result.IsEmpty())
    {
        result = result.Left(result.GetLength() - 1);
        CString candidate(result + "...");
        box->GetFont()->GetTextExtent(candidate.GetString(), size);
        if (size.cx <= maxWidth) return candidate;
    }
    return "...";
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

CLiveAIConsole::CLiveAIConsole()
    : m_quickBtns(), m_categories(), m_rows(), m_rowDescriptions(),
      m_previousPage(NULL), m_nextPage(NULL), m_previousTen(NULL), m_nextTen(NULL),
      m_back(NULL), m_input(NULL), m_skip(NULL), m_target(NULL), m_execute(NULL), m_clearCmd(NULL),
      m_pageLabel(NULL), m_details(NULL), m_status(NULL), m_editBack(NULL), m_editBox(NULL),
      m_category(GMConsole::Movement), m_page(0), m_parameter(0), m_optionPage(0),
      m_selected(NULL), m_dataRefresh(0.0f), m_mode(Browse),
      m_hasDisplayedTarget(false), m_displayedTargetControlID(0),
      m_displayedTargetCharacterID(0), m_cooldown(0.0f) {}

CBasicTextBox* CLiveAIConsole::MakeText(const UIRECT& rect, CD3DFontPar* font, int align)
{
    CBasicTextBox* text = new CBasicTextBox;
    text->CreateSub(this, "LIVE_AI_HELP");
    text->SetFont(font);
    text->SetTextAlign(align < 0 ? (TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y) : align);
    text->SetLocalPos(rect);
    text->SetNoMessage(TRUE);
    RegisterControl(text);
    return text;
}

CBasicTextButton* CLiveAIConsole::MakeButton(const UIRECT& rect, const char* label, UIGUID id)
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

void CLiveAIConsole::CreateSubControl()
{
    // Modern 2-column GM Command Center (680x534)
    const UIRECT curWin = GetLocalPos();
    ResizeCtrl(this, UIRECT(curWin.left, curWin.top, 680.0f, 534.0f));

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

    // Main dark slate backdrop
    addFill(UIRECT(5.0f, 22.0f, 670.0f, 506.0f), D3DCOLOR_ARGB(244, 13, 17, 25));
    addBorder(UIRECT(5.0f, 22.0f, 670.0f, 506.0f), D3DCOLOR_ARGB(220, 74, 92, 122));

    // =========================================================================
    // TOP QUICK BAR (Y=27, H=28): 1-click common GM tools
    // =========================================================================
    addFill(UIRECT(10.0f, 27.0f, 660.0f, 28.0f), D3DCOLOR_ARGB(242, 22, 32, 48));
    addBorder(UIRECT(10.0f, 27.0f, 660.0f, 28.0f), D3DCOLOR_ARGB(200, 72, 102, 146));
    for (int i = 0; i < QuickButtons; ++i)
    {
        m_quickBtns[i] = MakeButton(UIRECT(15.0f + i * 81.5f, 31.0f, 78.0f, 20.0f), kQuickLabels[i], LIVE_QUICK_0 + i);
        if (i == 0) { m_quickBtns[i]->ClearText(); m_quickBtns[i]->AddText(kQuickLabels[i], NS_UITEXTCOLOR::BRIGHTGREEN); }
        if (i == 3) { m_quickBtns[i]->ClearText(); m_quickBtns[i]->AddText(kQuickLabels[i], NS_UITEXTCOLOR::ORNAGERED); }
    }

    // =========================================================================
    // LEFT SIDEBAR: 8 Categories (X=10, Y=61, W=142, H=374)
    // =========================================================================
    addFill(UIRECT(10.0f, 61.0f, 142.0f, 374.0f), D3DCOLOR_ARGB(236, 17, 23, 35));
    addFill(UIRECT(10.0f, 61.0f, 142.0f, 24.0f), D3DCOLOR_ARGB(248, 28, 43, 66));
    addBorder(UIRECT(10.0f, 61.0f, 142.0f, 374.0f), D3DCOLOR_ARGB(200, 68, 98, 140));
    addFill(UIRECT(11.0f, 85.0f, 140.0f, 1.0f), D3DCOLOR_ARGB(200, 68, 98, 140));
    MakeText(UIRECT(16.0f, 63.0f, 130.0f, 20.0f), font, TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y)
        ->SetOneLineText("\xCB\xC1\xC7\xB4\xCB\xC1\xD9\xE8\xA4\xD3\xCA\xD1\xE8\xA7", NS_UITEXTCOLOR::GOLD);

    for (int i = 0; i < GMConsole::CategoryCount; ++i)
    {
        m_categories[i] = MakeButton(UIRECT(16.0f, 94.0f + i * 41.0f, 130.0f, 30.0f), kCategoryLabels[i], LIVE_CATEGORY_0 + i);
    }

    // =========================================================================
    // RIGHT WORKSPACE: Commands / Parameter Picker (X=158, Y=61, W=512, H=374)
    // =========================================================================
    addFill(UIRECT(158.0f, 61.0f, 512.0f, 374.0f), D3DCOLOR_ARGB(236, 16, 20, 30));
    addFill(UIRECT(158.0f, 61.0f, 512.0f, 24.0f), D3DCOLOR_ARGB(248, 28, 43, 66));
    addBorder(UIRECT(158.0f, 61.0f, 512.0f, 374.0f), D3DCOLOR_ARGB(200, 68, 98, 140));
    addFill(UIRECT(159.0f, 85.0f, 510.0f, 1.0f), D3DCOLOR_ARGB(200, 68, 98, 140));

    m_pageLabel = MakeText(UIRECT(166.0f, 63.0f, 260.0f, 20.0f), font);
    m_back = MakeButton(UIRECT(430.0f, 63.0f, 84.0f, 19.0f), "\xA1\xC5\xD1\xBA\xC3\xD2\xC2\xA1\xD2\xC3", LIVE_BACK);
    m_previousTen = MakeButton(UIRECT(518.0f, 63.0f, 34.0f, 19.0f), "-10", LIVE_PREVIOUS_TEN);
    m_previousPage = MakeButton(UIRECT(554.0f, 63.0f, 34.0f, 19.0f), "<", LIVE_PREVIOUS_PAGE);
    m_nextPage = MakeButton(UIRECT(590.0f, 63.0f, 34.0f, 19.0f), ">", LIVE_NEXT_PAGE);
    m_nextTen = MakeButton(UIRECT(626.0f, 63.0f, 38.0f, 19.0f), "+10", LIVE_NEXT_TEN);

    // 8 zebra-striped command/option rows (Y=90..314)
    for (int i = 0; i < CommandRows; ++i)
    {
        const float y = 90.0f + i * 28.0f;
        addFill(UIRECT(164.0f, y, 500.0f, 26.0f), (i % 2) ? D3DCOLOR_ARGB(215, 23, 30, 44) : D3DCOLOR_ARGB(215, 17, 22, 34));
        m_rows[i] = MakeButton(UIRECT(168.0f, y + 3.0f, 174.0f, 20.0f), "", LIVE_ROW_0 + i);
        m_rowDescriptions[i] = MakeText(UIRECT(348.0f, y + 3.0f, 312.0f, 20.0f), font);
        m_rowDescriptions[i]->SetNoUpdate(TRUE);
    }

    // Details + Parameter helper panel inside right column (Y=320..429)
    addFill(UIRECT(164.0f, 320.0f, 500.0f, 108.0f), D3DCOLOR_ARGB(235, 22, 26, 38));
    addBorder(UIRECT(164.0f, 320.0f, 500.0f, 108.0f), D3DCOLOR_ARGB(180, 74, 96, 132));
    m_details = MakeText(UIRECT(172.0f, 326.0f, 484.0f, 70.0f), font, TEXT_ALIGN_LEFT | TEXT_ALIGN_TOP);

    m_input = MakeButton(UIRECT(172.0f, 402.0f, 134.0f, 20.0f), ID2GAMEEXTEXT("TH_GMC_CHOICE_INPUT"), LIVE_INPUT);
    m_skip = MakeButton(UIRECT(312.0f, 402.0f, 108.0f, 20.0f), ID2GAMEEXTEXT("TH_GMC_CHOICE_SKIP"), LIVE_SKIP);
    m_target = MakeButton(UIRECT(426.0f, 402.0f, 230.0f, 20.0f), ID2GAMEEXTEXT("TH_GMC_CHOICE_TARGET"), LIVE_TARGET);

    // =========================================================================
    // BOTTOM TERMINAL BAR & STATUS (X=10, Y=441, W=660, H=81)
    // =========================================================================
    addFill(UIRECT(10.0f, 441.0f, 660.0f, 81.0f), D3DCOLOR_ARGB(240, 18, 22, 33));
    addBorder(UIRECT(10.0f, 441.0f, 660.0f, 81.0f), D3DCOLOR_ARGB(205, 80, 114, 160));

    MakeText(UIRECT(18.0f, 449.0f, 52.0f, 22.0f), font)->SetOneLineText("\xA4\xD3\xCA\xD1\xE8\xA7\x3A", NS_UITEXTCOLOR::GOLD);

    m_editBack = new CBasicLineBox;
    m_editBack->CreateSub(this, "BASIC_LINE_BOX_EDIT", UI_FLAG_XSIZE | UI_FLAG_YSIZE);
    m_editBack->CreateBaseBoxEditBox("LIVE_AI_EDIT_BACK");
    ResizeCtrl(m_editBack, UIRECT(72.0f, 449.0f, 424.0f, 24.0f));
    m_editBack->SetNoMessage(TRUE);
    RegisterControl(m_editBack);

    m_editBox = new CUIEditBox;
    m_editBox->CreateSub(this, "LIVE_AI_COMMAND", UI_FLAG_XSIZE | UI_FLAG_YSIZE, LIVE_EDIT_BOX);
    m_editBox->CreateCarrat("LIVE_AI_CARET", TRUE, UINT_MAX);
    m_editBox->SetLocalPos(UIRECT(78.0f, 453.0f, 412.0f, 18.0f));
    m_editBox->SetLimitInput(GLSERVERBOT_COMMAND_BYTES - 1);
    m_editBox->SetFont(font);
    m_editBox->SetVisibleSingle(TRUE);
    RegisterControl(m_editBox);

    m_execute = MakeButton(UIRECT(502.0f, 450.0f, 94.0f, 22.0f), "\xCA\xE8\xA7\xA4\xD3\xCA\xD1\xE8\xA7", LIVE_EXECUTE);
    m_execute->SetShortcutKey(DIK_RETURN, DIK_NUMPADENTER);
    m_execute->ClearText();
    m_execute->AddText("\xCA\xE8\xA7\xA4\xD3\xCA\xD1\xE8\xA7", NS_UITEXTCOLOR::BRIGHTGREEN);

    m_clearCmd = MakeButton(UIRECT(600.0f, 450.0f, 62.0f, 22.0f), "\xC5\xE9\xD2\xA7", LIVE_CLEAR_CMD);

    m_status = MakeText(UIRECT(18.0f, 479.0f, 644.0f, 36.0f), font, TEXT_ALIGN_LEFT | TEXT_ALIGN_TOP);
    SetReply("\xE0\xC5\xD7\xCD\xA1\xCB\xC1\xC7\xB4\xBD\xD1\xE8\xA7\xAB\xE9\xD2\xC2\x20\xA4\xC5\xD4\xA1\xA4\xD3\xCA\xD1\xE8\xA7\x20\xCB\xC3\xD7\xCD\xBE\xD4\xC1\xBE\xEC\xA4\xD3\xCA\xD1\xE8\xA7\xE3\xB9\xAA\xE8\xCD\xA7\xB4\xE9\xD2\xB9\xC5\xE8\xD2\xA7\xE1\xC5\xE9\xC7\xA1\xB4\x20\x45\x6E\x74\x65\x72\x20\xE4\xB4\xE9\xB7\xD1\xB9\xB7\xD5", true);
    SelectCategory(GMConsole::Movement);
}

void CLiveAIConsole::SetReply(const char* text, bool success)
{
    if (!m_status) return;
    m_status->ClearText();
    m_status->AddText(text ? text : "", success ? NS_UITEXTCOLOR::BRIGHTGREEN : NS_UITEXTCOLOR::ORANGE);
}

void CLiveAIConsole::ClearSensitive()
{
    if (m_editBox) { m_editBox->EndEdit(); m_editBox->ClearEdit(); }
    m_model.ClearSensitive();
    m_model = GMConsoleChoice::Model();
}

void CLiveAIConsole::SelectCategory(GMConsole::Category category)
{
    ClearSensitive();
    m_mode = Browse;
    m_selected = NULL;
    m_category = category;
    m_page = 0;
    m_commands.clear();
    size_t count = 0;
    const GMConsole::Command* commands = GMConsole::Commands(count);
    for (size_t i = 0; i < count; ++i)
        if (commands[i].category == category)
            m_commands.push_back(&commands[i]);
    Refresh();
}

void CLiveAIConsole::SyncCommandBox(const std::string& text, bool focusEdit)
{
    if (!m_editBox) return;
    m_editBox->SetVisibleSingle(TRUE);
    m_editBox->SetHide(FALSE);
    m_editBox->DoUSE_NUMBER(false);
    m_editBox->ClearEdit();
    if (!text.empty()) m_editBox->SetEditString(text.c_str());
    if (focusEdit) m_editBox->BeginEdit();
}

void CLiveAIConsole::SelectCommand(const GMConsole::Command* command)
{
    if (command && command->textKey && strcmp(command->textKey, "RAW_AI_WINDOW") == 0)
    {
        CInnerInterface::GetInstance().ToggleAIControl();
        return;
    }
    ClearSensitive();
    m_selected = command;
    if (!command) { m_mode = Browse; Refresh(); return; }
    if (!m_model.Reset(command->syntax))
    {
        m_mode = Browse;
        m_selected = NULL;
        SetReply(ID2GAMEEXTEXT("TH_GMC_CHOICE_UNAVAILABLE"), false);
        Refresh();
        return;
    }
    m_mode = ChooseParameter;
    m_parameter = 0;
    m_optionPage = 0;
    while (m_parameter < m_model.Count() && !m_model.Applicable(m_parameter)) ++m_parameter;
    PrepareCurrentParameter();
    SetReply("\xBE\xD4\xC1\xBE\xEC\xB5\xE8\xCD\xE3\xB9\xAA\xE8\xCD\xA7\xA4\xD3\xCA\xD1\xE8\xA7\xE1\xC5\xE9\xC7\xA1\xB4 Enter \xCB\xC3\xD7\xCD\xE0\xC5\xD7\xCD\xA1\xA4\xE8\xD2\xA8\xD2\xA1\xC3\xD2\xC2\xA1\xD2\xC3\xB4\xE9\xD2\xB9\xBA\xB9", true);
    Refresh();
    SyncCommandBox(m_model.Preview(), true);
}

void CLiveAIConsole::Refresh()
{
    const bool browse = m_mode == Browse;
    const bool choosing = m_mode == ChooseParameter;
    const bool needValue = choosing && m_parameter < m_model.Count();

    for (int i = 0; i < GMConsole::CategoryCount; ++i)
    {
        CString label(kCategoryLabels[i]);
        if (i == m_category) label = "> " + label;
        m_categories[i]->ClearText();
        m_categories[i]->AddText(label, i == m_category ? NS_UITEXTCOLOR::GOLD : NS_UITEXTCOLOR::WHITE);
    }

    m_back->SetVisibleSingle(!browse || m_selected != NULL);
    m_input->SetVisibleSingle(needValue && m_model.Get(m_parameter).options.empty());
    m_skip->SetVisibleSingle(needValue && !m_model.Required(m_parameter));

    bool targetAvailable = false;
    m_hasDisplayedTarget = false;
    if (needValue)
    {
        const std::string& arg = m_model.Get(m_parameter).label;
        if (arg == "character-name" || arg == "character-id" || arg == "character-name|off")
        {
            const STARGETID target = GLGaeaClient::GetInstance().GetCharacter()->GetTargetID();
            GLCOPY* actor = target.emCrow == CROW_PC ? GLGaeaClient::GetInstance().GetCopyActor(target) : NULL;
            targetAvailable = actor != NULL;
            if (actor)
            {
                CString label;
                label.Format(ID2GAMEEXTEXT("TH_GMC_CHOICE_TARGET_FMT"), actor->GetName());
                m_target->SetOneLineText(label);
                m_displayedTargetControlID = target.dwID;
                m_displayedTargetCharacterID = actor->GetCharID();
                m_hasDisplayedTarget = true;
            }
        }
    }
    m_target->SetVisibleSingle(targetAvailable);

    const size_t start = browse ? m_page * CommandRows : m_optionPage * CommandRows;
    const DataKind dataKind = needValue ? CurrentDataKind() : NoData;
    m_dataIndices.clear();
    if (dataKind != NoData)
    {
        const std::vector<GMConsoleData::Entry>& entries = CurrentDataEntries();
        for (size_t i = 0; i < entries.size(); ++i)
        {
            if (dataKind == CrowData && m_model.Get(m_parameter).label == "mob-main" && entries[i].kind != CROW_MOB) continue;
            if (dataKind == CrowData && m_selected && !strcmp(m_selected->textKey, "TH_GMC_CMD_035") && entries[i].kind != CROW_NPC) continue;
            m_dataIndices.push_back(i);
        }
    }

    const std::vector<std::string> options = needValue && dataKind == NoData ? VisibleOptions() : std::vector<std::string>();
    const std::vector<GMConsoleChoice::Preset> presets = needValue ? m_model.Presets(m_parameter, GLCONST_CHAR::wMAX_LEVEL) : std::vector<GMConsoleChoice::Preset>();
    const size_t count = browse ? m_commands.size() : (dataKind != NoData ? m_dataIndices.size() : options.size());

    for (size_t row = 0; row < CommandRows; ++row)
    {
        const size_t index = start + row;
        m_rows[row]->SetVisibleSingle(index < count);
        m_rowDescriptions[row]->SetVisibleSingle(index < count);
        if (index < count)
        {
            CString label;
            if (browse) label = CommandText(m_commands[index], "NAME");
            else if (dataKind != NoData) label = CurrentDataEntries()[m_dataIndices[index]].name.c_str();
            else if (m_model.Get(m_parameter).label == "all-channels" && options[index] == "all") label = ID2GAMEEXTEXT("TH_GMC_CHOICE_ALL_CHANNELS");
            else if (m_model.Get(m_parameter).label == "mob-delete-mode" && options[index] == "0") label = ID2GAMEEXTEXT("TH_GMC_CHOICE_CROWS");
            else if (m_model.Get(m_parameter).label == "mob-delete-mode" && options[index] == "1") label = ID2GAMEEXTEXT("TH_GMC_CHOICE_MATERIALS");
            else if (m_model.Get(m_parameter).label == "this-channel-0-or-1" && options[index] == "0") label = ID2GAMEEXTEXT("TH_GMC_CHOICE_ALL_CHANNELS_SHORT");
            else if (m_model.Get(m_parameter).label == "this-channel-0-or-1" && options[index] == "1") label = ID2GAMEEXTEXT("TH_GMC_CHOICE_THIS_CHANNEL");
            else if (m_model.Get(m_parameter).label == "0|1" && options[index] == "0") label = ID2GAMEEXTEXT("TH_GMC_CHOICE_TEAM_0");
            else if (m_model.Get(m_parameter).label == "0|1" && options[index] == "1") label = ID2GAMEEXTEXT("TH_GMC_CHOICE_TEAM_1");
            else if (!strcmp(m_selected->textKey, "TH_GMC_CMD_010") && options[index] == "on") label = ID2GAMEEXTEXT("TH_GMC_DIRECT_VISIBLE_ON");
            else if (!strcmp(m_selected->textKey, "TH_GMC_CMD_010") && options[index] == "off") label = ID2GAMEEXTEXT("TH_GMC_DIRECT_VISIBLE_OFF");
            else if (!strcmp(m_selected->textKey, "TH_GMC_CMD_010") && options[index] == "none") label = ID2GAMEEXTEXT("TH_GMC_DIRECT_VISIBLE_NONE");
            else
            {
                const GMConsoleChoice::Preset* preset = NULL;
                for (size_t n = 0; n < presets.size(); ++n)
                    if (presets[n].value == options[index]) { preset = &presets[n]; break; }
                if (preset && preset->labelKey) label = ID2GAMEEXTEXT(preset->labelKey);
                else if (preset && m_model.Get(m_parameter).numeric)
                    label.Format(ID2GAMEEXTEXT("TH_GMC_DIRECT_VALUE_FMT"), ArgumentLabel(m_model.Get(m_parameter).label), options[index].c_str());
                else label = OptionLabel(options[index]);
            }
            m_rows[row]->SetOneLineText(label);
            if (browse)
            {
                m_rowDescriptions[row]->SetOneLineText(FitDescription(m_rowDescriptions[row], CommandText(m_commands[index], "DESC")), NS_UITEXTCOLOR::SILVER);
            }
            else if (dataKind != NoData)
            {
                const GMConsoleData::Entry& entry = CurrentDataEntries()[m_dataIndices[index]];
                const char* key = dataKind == MapData ? "TH_GMC_DIRECT_MAP_PICK_FMT" : dataKind == ItemData ? "TH_GMC_DIRECT_ITEM_PICK_FMT" : dataKind == SkillData ? "TH_GMC_DIRECT_SKILL_PICK_FMT" : "TH_GMC_DIRECT_CROW_PICK_FMT";
                CString description;
                description.Format(ID2GAMEEXTEXT(key), static_cast<unsigned>(entry.mainId), static_cast<unsigned>(entry.subId));
                m_rowDescriptions[row]->SetOneLineText(FitDescription(m_rowDescriptions[row], description), NS_UITEXTCOLOR::PALEGREEN);
            }
            else
            {
                CString description;
                const std::string& option = options[index];
                const std::string& argument = m_model.Get(m_parameter).label;
                if (!strcmp(m_selected->textKey, "TH_GMC_CMD_078") && argument == "amount")
                    description.Format(ID2GAMEEXTEXT("TH_GMC_DIRECT_SPAWN_AMOUNT_FMT"), option.c_str());
                else if (!strcmp(m_selected->textKey, "TH_GMC_CMD_092") && argument == "register|start|end|reward")
                {
                    if (option == "register") description = ID2GAMEEXTEXT("TH_GMC_DIRECT_PVP_REGISTER");
                    else if (option == "start") description = ID2GAMEEXTEXT("TH_GMC_DIRECT_PVP_START");
                    else if (option == "end" && m_model.Get(0).value == "cw") description = ID2GAMEEXTEXT("TH_GMC_DIRECT_PVP_CW_END");
                    else if (option == "end") description = ID2GAMEEXTEXT("TH_GMC_DIRECT_PVP_END");
                    else description = ID2GAMEEXTEXT("TH_GMC_DIRECT_PVP_REWARD");
                }
                else description.Format(ID2GAMEEXTEXT("TH_GMC_DIRECT_PICK_FMT"), label.GetString());
                m_rowDescriptions[row]->SetOneLineText(FitDescription(m_rowDescriptions[row], description), NS_UITEXTCOLOR::SILVER);
            }
        }
    }

    m_previousPage->SetVisibleSingle(start > 0);
    m_nextPage->SetVisibleSingle(start + CommandRows < count);
    m_previousTen->SetVisibleSingle(!browse && dataKind != NoData && m_optionPage > 0);
    m_nextTen->SetVisibleSingle(!browse && dataKind != NoData && start + CommandRows < count);

    CString title, details;
    if (browse)
    {
        size_t pages = (count + CommandRows - 1) / CommandRows;
        if (pages) title.Format("%s  (%u / %u)", kCategoryLabels[m_category], static_cast<unsigned>(m_page + 1), static_cast<unsigned>(pages));
        else title.Format("%s (0)", kCategoryLabels[m_category]);
        details = ID2GAMEEXTEXT("TH_GMC_SELECT_COMMAND");
    }
    else if (needValue)
    {
        const GMConsoleChoice::Param& p = m_model.Get(m_parameter);
        if (dataKind == ItemData && !m_choiceData.ItemsReady<GLItemMan>() && !m_choiceData.ItemsUnavailable())
        {
            const unsigned total = static_cast<unsigned>(GLItemMan::MAX_MID) * GLItemMan::MAX_SID;
            title.Format(ID2GAMEEXTEXT("TH_GMC_DIRECT_ITEM_LOADING_FMT"), static_cast<unsigned>(m_choiceData.ItemCursor() * 100ULL / total));
        }
        else if (dataKind == SkillData && !m_choiceData.SkillsReady<GLSkillMan>())
        {
            const unsigned total = static_cast<unsigned>(EMSKILLCLASS_NSIZE) * GLSkillMan::MAX_CLASSSKILL;
            title.Format(ID2GAMEEXTEXT("TH_GMC_DIRECT_SKILL_LOADING_FMT"), static_cast<unsigned>(m_choiceData.SkillCursor() * 100ULL / total));
        }
        else if (dataKind == CrowData && !m_choiceData.CrowReady<GLCrowDataMan>() && !m_choiceData.CrowUnavailable())
        {
            const unsigned total = static_cast<unsigned>(GLCrowDataMan::MAX_CROW_MID) * GLCrowDataMan::MAX_CROW_SID;
            title.Format(ID2GAMEEXTEXT("TH_GMC_DIRECT_CROW_LOADING_FMT"), static_cast<unsigned>(m_choiceData.CrowCursor() * 100ULL / total));
        }
        else if (dataKind != NoData && count == 0)
            title = ID2GAMEEXTEXT(dataKind == MapData ? "TH_GMC_DIRECT_MAP_EMPTY" : dataKind == ItemData ? "TH_GMC_DIRECT_ITEM_EMPTY" : dataKind == SkillData ? "TH_GMC_DIRECT_SKILL_EMPTY" : "TH_GMC_DIRECT_CROW_EMPTY");
        else if (dataKind != NoData)
            title.Format(ID2GAMEEXTEXT("TH_GMC_DIRECT_LIST_FMT"), ArgumentLabel(p.label), static_cast<unsigned>(m_optionPage + 1), static_cast<unsigned>((count + CommandRows - 1) / CommandRows));
        else title.Format(ID2GAMEEXTEXT("TH_GMC_DIRECT_PARAM_FMT"), ArgumentLabel(p.label));
        details.Format("%s\r\n%s\r\n%s", CommandText(m_selected, "NAME"), CommandText(m_selected, "DESC"), CommandText(m_selected, "USAGE"));
    }
    else
    {
        title = ID2GAMEEXTEXT("TH_GMC_CHOICE_READY");
        details.Format("%s\r\n%s\r\n%s", CommandText(m_selected, "NAME"), CommandText(m_selected, "DESC"), ID2GAMEEXTEXT("TH_GMC_CHOICE_SEND_HINT"));
    }
    m_pageLabel->SetOneLineText(title, NS_UITEXTCOLOR::GOLD);
    m_details->ClearText();
    m_details->AddText(details, NS_UITEXTCOLOR::WHITE);
}

std::vector<std::string> CLiveAIConsole::VisibleOptions() const
{
    std::vector<std::string> result;
    if (m_parameter >= m_model.Count()) return result;
    const std::vector<GMConsoleChoice::Preset> presets = m_model.Presets(m_parameter, GLCONST_CHAR::wMAX_LEVEL);
    const std::string& label = m_model.Get(m_parameter).label;
    int selectedClass = -1;
    if (label == "school")
        for (size_t i = 0; i < m_model.Count(); ++i)
            if (m_model.Get(i).label == "class-index" && !m_model.Get(i).value.empty())
                selectedClass = atoi(m_model.Get(i).value.c_str());
    for (size_t i = 0; i < presets.size(); ++i)
    {
        if (selectedClass >= 0 && selectedClass < 16 &&
            !GLCONST_CHAR::VAID_CHAR_DATA2(static_cast<WORD>(atoi(presets[i].value.c_str())), static_cast<EMCHARINDEX>(selectedClass))) continue;
        result.push_back(presets[i].value);
    }
    return result;
}

CLiveAIConsole::DataKind CLiveAIConsole::CurrentDataKind() const
{
    if (m_parameter + 1 >= m_model.Count()) return NoData;
    const std::string& first = m_model.Get(m_parameter).label;
    const std::string& second = m_model.Get(m_parameter + 1).label;
    if (first == "map-main" && second == "map-sub") return MapData;
    if (first == "item-main" && second == "item-sub") return ItemData;
    if (first == "skill-main" && second == "skill-sub") return SkillData;
    if ((first == "mob-main" && second == "mob-sub") || (first == "crow-main" && second == "crow-sub")) return CrowData;
    return NoData;
}

const std::vector<GMConsoleData::Entry>& CLiveAIConsole::CurrentDataEntries() const
{
    const DataKind kind = CurrentDataKind();
    if (kind == MapData) return m_choiceData.Maps();
    if (kind == ItemData) return m_choiceData.Items();
    if (kind == SkillData) return m_choiceData.Skills();
    return m_choiceData.Crow();
}

void CLiveAIConsole::PrepareCurrentParameter()
{
    const DataKind kind = CurrentDataKind();
    if (kind == MapData) m_choiceData.LoadMaps(GLGaeaClient::GetInstance());
    else if (kind == ItemData) m_choiceData.StartItems();
    else if (kind == SkillData) m_choiceData.StartSkills(EMSKILLCLASS_NSIZE);
    else if (kind == CrowData) m_choiceData.StartCrow();
    m_dataRefresh = 0.0f;
}

void CLiveAIConsole::AcceptDataEntry(size_t index)
{
    const DataKind kind = CurrentDataKind();
    if (kind == NoData) return;
    const std::vector<GMConsoleData::Entry>& entries = CurrentDataEntries();
    if (index >= m_dataIndices.size() || m_dataIndices[index] >= entries.size()) return;
    const GMConsoleData::Entry entry = entries[m_dataIndices[index]];
    const bool valid = kind == MapData ? m_choiceData.ResolveMap(GLGaeaClient::GetInstance(), entry)
        : kind == ItemData ? m_choiceData.ResolveItem(GLItemMan::GetInstance(), entry)
        : kind == SkillData ? m_choiceData.ResolveSkill(GLSkillMan::GetInstance(), entry)
        : m_choiceData.ResolveCrow(GLCrowDataMan::GetInstance(), entry);
    if (!valid) { SetReply(ID2GAMEEXTEXT("TH_GMC_DIRECT_STALE"), false); PrepareCurrentParameter(); Refresh(); return; }
    CString mid, sid;
    mid.Format("%u", static_cast<unsigned>(entry.mainId));
    sid.Format("%u", static_cast<unsigned>(entry.subId));
    if (!m_model.SetNativeIdPair(m_parameter, mid.GetString(), sid.GetString()))
    { SetReply(ID2GAMEEXTEXT("TH_GMC_CHOICE_INVALID"), false); return; }
    m_parameter += 2;
    while (m_parameter < m_model.Count() && !m_model.Applicable(m_parameter)) ++m_parameter;
    m_optionPage = 0;
    m_mode = ChooseParameter;
    PrepareCurrentParameter();
    SetReply(ID2GAMEEXTEXT("TH_GMC_NOT_SENT"), true);
    Refresh();
    SyncCommandBox(m_model.Preview(), true);
}

void CLiveAIConsole::AcceptParameter(const std::string& value)
{
    if (!m_model.Set(m_parameter, value)) { SetReply(ID2GAMEEXTEXT("TH_GMC_CHOICE_INVALID"), false); return; }
    ++m_parameter;
    while (m_parameter < m_model.Count() && !m_model.Applicable(m_parameter)) ++m_parameter;
    m_optionPage = 0;
    m_mode = ChooseParameter;
    PrepareCurrentParameter();
    SetReply(ID2GAMEEXTEXT("TH_GMC_NOT_SENT"), true);
    Refresh();
    SyncCommandBox(m_model.Preview(), true);
}

void CLiveAIConsole::ExecuteCommand()
{
    if (!GMConsole::HasPermission()) { SetReply(ID2GAMEEXTEXT("TH_GMC_REQUIRE30"), false); return; }
    if (m_cooldown > 0.0f) return;
    std::string command;
    if (m_editBox)
    {
        command = m_editBox->GetEditString().GetString();
        while (!command.empty() && (command.front() == ' ' || command.front() == '\t')) command.erase(command.begin());
        while (!command.empty() && (command.back() == ' ' || command.back() == '\t')) command.pop_back();
    }
    if (command.empty())
    {
        if (m_mode != ChooseParameter || m_parameter != m_model.Count() || !m_model.Build(command))
        {
            SetReply(ID2GAMEEXTEXT("TH_GMC_CHOICE_INVALID"), false);
            return;
        }
    }
    CString feedback;
    const bool sent = GMConsole::Execute(command.c_str(), feedback);
    Erase(command);
    if (sent) { m_cooldown = 0.4f; ClearSensitive(); m_selected = NULL; m_mode = Browse; Refresh(); }
    SetReply(feedback, sent);
}

void CLiveAIConsole::ExecuteQuick(int index)
{
    if (!GMConsole::HasPermission()) return;
    if (index == 0) { CInnerInterface::GetInstance().ToggleAIControl(); return; }
    if (index == 7) { CInnerInterface::GetInstance().HideGroup(GetWndID()); return; }
    if (m_cooldown > 0.0f) return;

    const char* cmd = NULL;
    switch (index)
    {
    case 1: cmd = "/visible off"; break;
    case 2: cmd = "/visible on"; break;
    case 3: cmd = "bot clear"; break;
    case 4: cmd = "/setvend_on"; break;
    case 5: SyncCommandBox("/gis_reload ", true); SetReply("\xBE\xD4\xC1\xBE\xEC\xC3\xCB\xD1\xCA\xBC\xE8\xD2\xB9\xB5\xE8\xCD\xB7\xE9\xD2\xC2\xE1\xC5\xE9\xC7\xA1\xB4 Enter", true); return;
    case 6: cmd = "bot status"; break;
    default: return;
    }
    CString fb;
    const bool sent = GMConsole::Execute(cmd, fb);
    if (sent) m_cooldown = 0.4f;
    SetReply(fb, sent);
}

void CLiveAIConsole::Update(int x, int y, BYTE left, BYTE middle, BYTE right, int scroll, float elapsed, BOOL first)
{
    if (!GMConsole::HasPermission()) { if (IsVisible()) SetVisibleSingle(FALSE); return; }
    CUIWindowEx::Update(x, y, left, middle, right, scroll, elapsed, first);
    if (m_mode == ChooseParameter && CurrentDataKind() != NoData)
    {
        const DataKind kind = CurrentDataKind();
        if (kind == ItemData && !m_choiceData.ItemsReady<GLItemMan>()) m_choiceData.UpdateItems(GLItemMan::GetInstance(), 8192);
        else if (kind == SkillData && !m_choiceData.SkillsReady<GLSkillMan>()) m_choiceData.UpdateSkills(GLSkillMan::GetInstance(), 8192);
        else if (kind == CrowData && !m_choiceData.CrowReady<GLCrowDataMan>()) m_choiceData.UpdateCrow(GLCrowDataMan::GetInstance(), 8192);
        m_dataRefresh += elapsed;
        if (kind != MapData && m_dataRefresh >= 0.5f) { m_dataRefresh = 0.0f; Refresh(); }
    }
    if (m_cooldown > 0.0f) m_cooldown = (std::max)(0.0f, m_cooldown - elapsed);
}

void CLiveAIConsole::TranslateUIMessage(UIGUID id, DWORD message)
{
    if (!GMConsole::HasPermission()) return;
    CUIWindowEx::TranslateUIMessage(id, message);
    const bool activated = CHECK_MOUSEIN_LBUPLIKE(message) || (id == LIVE_EXECUTE && CHECK_KEYFOCUSED(message));
    if (!activated) return;

    if (id >= LIVE_QUICK_0 && id < LIVE_QUICK_0 + QuickButtons)
    {
        ExecuteQuick(id - LIVE_QUICK_0);
        return;
    }
    if (id >= LIVE_CATEGORY_0 && id < LIVE_CATEGORY_0 + GMConsole::CategoryCount)
    {
        SelectCategory(static_cast<GMConsole::Category>(id - LIVE_CATEGORY_0));
        return;
    }
    if (id >= LIVE_ROW_0 && id < LIVE_ROW_0 + CommandRows)
    {
        size_t row = id - LIVE_ROW_0;
        if (m_mode == Browse)
        {
            size_t index = m_page * CommandRows + row;
            if (index < m_commands.size()) SelectCommand(m_commands[index]);
        }
        else if (m_mode == ChooseParameter && m_parameter < m_model.Count())
        {
            size_t index = m_optionPage * CommandRows + row;
            if (CurrentDataKind() != NoData) AcceptDataEntry(index);
            else
            {
                const std::vector<std::string> opts = VisibleOptions();
                if (index < opts.size()) AcceptParameter(opts[index]);
            }
        }
        return;
    }
    if (id == LIVE_PREVIOUS_PAGE)
    {
        if (m_mode == Browse && m_page) --m_page;
        else if (m_mode == ChooseParameter && m_optionPage) --m_optionPage;
        Refresh();
    }
    else if (id == LIVE_NEXT_PAGE)
    {
        if (m_mode == Browse && (m_page + 1) * CommandRows < m_commands.size()) ++m_page;
        else if (m_mode == ChooseParameter && m_parameter < m_model.Count())
        {
            const size_t count = CurrentDataKind() != NoData ? m_dataIndices.size() : VisibleOptions().size();
            if ((m_optionPage + 1) * CommandRows < count) ++m_optionPage;
        }
        Refresh();
    }
    else if (id == LIVE_PREVIOUS_TEN && m_mode == ChooseParameter && CurrentDataKind() != NoData)
    {
        m_optionPage = m_optionPage > 10 ? m_optionPage - 10 : 0;
        Refresh();
    }
    else if (id == LIVE_NEXT_TEN && m_mode == ChooseParameter && CurrentDataKind() != NoData)
    {
        const size_t count = m_dataIndices.size();
        if (count) m_optionPage = (std::min)(m_optionPage + 10, (count - 1) / CommandRows);
        Refresh();
    }
    else if (id == LIVE_BACK)
    {
        SelectCommand(NULL);
    }
    else if (id == LIVE_INPUT && m_editBox)
    {
        m_editBox->BeginEdit();
    }
    else if (id == LIVE_SKIP && m_mode == ChooseParameter && m_parameter < m_model.Count() && !m_model.Required(m_parameter))
    {
        AcceptParameter("");
    }
    else if (id == LIVE_TARGET && m_mode == ChooseParameter && m_parameter < m_model.Count())
    {
        const std::string& arg = m_model.Get(m_parameter).label;
        const STARGETID target = GLGaeaClient::GetInstance().GetCharacter()->GetTargetID();
        GLCOPY* actor = target.emCrow == CROW_PC ? GLGaeaClient::GetInstance().GetCopyActor(target) : NULL;
        if (!m_hasDisplayedTarget || !actor || target.dwID != m_displayedTargetControlID ||
            actor->GetCharID() != m_displayedTargetCharacterID)
        {
            SetReply(ID2GAMEEXTEXT("TH_GMC_CHOICE_TARGET_CHANGED"), false);
            Refresh();
            return;
        }
        if (arg == "character-name" || arg == "character-name|off") AcceptParameter(actor->GetName());
        else if (arg == "character-id") { CString idText; idText.Format("%u", actor->GetCharID()); AcceptParameter(idText.GetString()); }
    }
    else if (id == LIVE_EDIT_BOX && m_editBox)
    {
        m_editBox->BeginEdit();
    }
    else if (id == LIVE_CLEAR_CMD && m_editBox)
    {
        m_editBox->ClearEdit();
        m_editBox->BeginEdit();
    }
    else if (id == LIVE_EXECUTE)
    {
        ExecuteCommand();
    }
}

void CLiveAIConsole::SetVisibleSingle(BOOL visible)
{
    if (visible && !GMConsole::HasPermission()) visible = FALSE;
    CUIWindowEx::SetVisibleSingle(visible);
    if (!visible)
    {
        ClearSensitive();
        m_selected = NULL;
        m_mode = Browse;
        if (m_pageLabel) Refresh();
    }
}
