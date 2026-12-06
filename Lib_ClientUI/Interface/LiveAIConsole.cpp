#include "stdafx.h"
#include "./LiveAIConsole.h"
#include "./InnerInterface.h"
#include "./BasicTextButton.h"
#include "./BasicTextBox.h"
#include "./BasicLineBox.h"
#include "./UIEditBox.h"
#include "./GameTextControl.h"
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
// Never construct an arbitrary resource key: the text loader reports missing keys.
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
char KeyboardCharacter(unsigned page, int index)
{
    static const char lower[] = "abcdefghijklmnopqrstuvwxyz";
    static const char upper[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    static const char symbols[] = "0123456789-_.@!#$%&*+=?:/()[]{}'\"\\|~^";
    if (page == 0 && index < 26) return lower[index];
    if (page == 1 && index < 26) return upper[index];
    if (page == 2 && index < static_cast<int>(sizeof(symbols)-1)) return symbols[index];
    if (page == 3 && index < 47) return static_cast<char>(0xA1 + index);
    if (page == 4 && index < 44) return static_cast<char>(0xD0 + index);
    if (index == 49) return ' ';
    return 0;
}
void Erase(std::string& value)
{
    std::fill(value.begin(), value.end(), '\0');
    value.clear();
}

// Keep each description within its own row; the full explanation remains
// visible when the command is selected. Game text is loaded as Thai CP874.
CString FitDescription(CBasicTextBox* box, const CString& source)
{
    if (!box || !box->GetFont()) return source;
    CString result(source);
    SIZE size = {};
    const LONG maxWidth = static_cast<LONG>(box->GetLocalPos().sizeX) - 4;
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
}

CLiveAIConsole::CLiveAIConsole()
    : m_categories(), m_rows(), m_rowDescriptions(), m_keys(), m_previousPage(NULL), m_nextPage(NULL),
      m_back(NULL), m_input(NULL), m_skip(NULL), m_target(NULL), m_execute(NULL), m_previousTen(NULL), m_nextTen(NULL), m_keyPageButton(NULL),
      m_keyBackspace(NULL), m_keyClear(NULL), m_keyAccept(NULL), m_pageLabel(NULL),
      m_details(NULL), m_status(NULL), m_editBack(NULL), m_editBox(NULL), m_category(GMConsole::Movement), m_page(0),
      m_parameter(0), m_optionPage(0), m_selected(NULL), m_dataRefresh(0.0f), m_mode(Browse),
      m_keyboardPage(0), m_hasDisplayedTarget(false), m_displayedTargetControlID(0),
      m_displayedTargetCharacterID(0), m_cooldown(0.0f) {}

CBasicTextBox* CLiveAIConsole::CreateText(const char* anchor, CD3DFontPar* font)
{
    CBasicTextBox* text = new CBasicTextBox;
    text->CreateSub(this, anchor); text->SetFont(font); RegisterControl(text); return text;
}
CBasicTextButton* CLiveAIConsole::CreateButton(const char* anchor, const char* label, UIGUID id)
{
    CBasicTextButton* button = new CBasicTextButton;
    button->CreateSub(this, "BASIC_TEXT_BUTTON22", UI_FLAG_XSIZE, id);
    button->CreateBaseButton(anchor, CBasicTextButton::SIZE22, CBasicButton::CLICK_FLIP, label);
    RegisterControl(button); return button;
}
void CLiveAIConsole::CreateSubControl()
{
    CD3DFontPar* font = DxFontMan::GetInstance().LoadDxFont(_DEFAULT_FONT, 9, _DEFAULT_FONT_SHADOW_FLAG);
    // Dark slate background + 4 structured section frames for clear readability.
    CBasicLineBox* background = new CBasicLineBox;
    background->CreateSub(this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE);
    background->CreateBaseBoxQuestList("LIVE_AI_BACKGROUND");
    background->SetNoUpdate(TRUE);
    background->SetNoMessage(TRUE);
    RegisterControl(background);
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
    addPanel(UIRECT(10, 27, 580, 76));
    addPanel(UIRECT(10, 105, 580, 174));
    addPanel(UIRECT(10, 282, 580, 78));
    addPanel(UIRECT(10, 364, 580, 126));
    CreateText("LIVE_AI_HELP", font)->SetText(ID2GAMEEXTEXT("TH_GMC_CHOICE_HELP"), NS_UITEXTCOLOR::GOLD);
    char anchor[32];
    for (int i = 0; i < GMConsole::CategoryCount; ++i)
    {
        sprintf_s(anchor, "LIVE_AI_CATEGORY_%d", i);
        m_categories[i] = CreateButton(anchor, ID2GAMEEXTEXT(GMConsole::CategoryName(static_cast<GMConsole::Category>(i))), LIVE_CATEGORY_0 + i);
    }
    for (int i = 0; i < CommandRows; ++i)
    {
        sprintf_s(anchor, "LIVE_AI_ROW_%d", i);
        m_rows[i] = CreateButton(anchor, "", LIVE_ROW_0 + i);
        sprintf_s(anchor, "LIVE_AI_ROW_DESC_%d", i);
        m_rowDescriptions[i] = CreateText(anchor, font);
        m_rowDescriptions[i]->SetNoUpdate(TRUE);
    }
    for (int i = 0; i < KeyboardKeys; ++i)
    {
        sprintf_s(anchor, "LIVE_AI_KEY_%d", i);
        m_keys[i] = CreateButton(anchor, "", LIVE_KEY_0 + i);
    }
    m_previousPage = CreateButton("LIVE_AI_PREVIOUS", ID2GAMEEXTEXT("TH_GMC_PREVIOUS"), LIVE_PREVIOUS_PAGE);
    m_nextPage = CreateButton("LIVE_AI_NEXT", ID2GAMEEXTEXT("TH_GMC_NEXT"), LIVE_NEXT_PAGE);
    m_previousTen = CreateButton("LIVE_AI_PREVIOUS_TEN", "-10", LIVE_PREVIOUS_TEN);
    m_nextTen = CreateButton("LIVE_AI_NEXT_TEN", "+10", LIVE_NEXT_TEN);
    m_pageLabel = CreateText("LIVE_AI_PAGE", font);
    m_pageLabel->SetTextAlign(TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y);
    m_details = CreateText("LIVE_AI_DETAILS", font);
    m_back = CreateButton("LIVE_AI_USE_TEMPLATE", ID2GAMEEXTEXT("TH_GMC_CHOICE_BACK"), LIVE_BACK);
    m_execute = CreateButton("LIVE_AI_EXECUTE", ID2GAMEEXTEXT("TH_GMC_CHOICE_SEND"), LIVE_EXECUTE);
    m_execute->SetShortcutKey(DIK_RETURN, DIK_NUMPADENTER);
    m_input = CreateButton("LIVE_AI_INPUT", ID2GAMEEXTEXT("TH_GMC_CHOICE_INPUT"), LIVE_INPUT);
    m_skip = CreateButton("LIVE_AI_SKIP", ID2GAMEEXTEXT("TH_GMC_CHOICE_SKIP"), LIVE_SKIP);
    m_target = CreateButton("LIVE_AI_TARGET", ID2GAMEEXTEXT("TH_GMC_CHOICE_TARGET"), LIVE_TARGET);
    m_keyPageButton = CreateButton("LIVE_AI_KEY_PAGE", ID2GAMEEXTEXT("TH_GMC_CHOICE_KEYPAGE"), LIVE_KEY_PAGE);
    m_keyBackspace = CreateButton("LIVE_AI_KEY_DELETE", ID2GAMEEXTEXT("TH_GMC_CHOICE_DELETE"), LIVE_KEY_BACKSPACE);
    m_keyClear = CreateButton("LIVE_AI_KEY_CLEAR", ID2GAMEEXTEXT("TH_GMC_CHOICE_CLEAR"), LIVE_KEY_CLEAR);
    m_keyAccept = CreateButton("LIVE_AI_KEY_ACCEPT", ID2GAMEEXTEXT("TH_GMC_CHOICE_ACCEPT"), LIVE_KEY_ACCEPT);
    m_keyAccept->SetShortcutKey(DIK_RETURN, DIK_NUMPADENTER);

    m_editBack = new CBasicLineBox;
    m_editBack->CreateSub(this, "BASIC_LINE_BOX_EDIT", UI_FLAG_XSIZE | UI_FLAG_YSIZE);
    m_editBack->CreateBaseBoxEditBox("LIVE_AI_EDIT_BACK");
    m_editBack->SetNoMessage(TRUE);
    m_editBack->SetVisibleSingle(TRUE);
    RegisterControl(m_editBack);

    m_editBox = new CUIEditBox;
    m_editBox->CreateSub(this, "LIVE_AI_COMMAND", UI_FLAG_XSIZE | UI_FLAG_YSIZE, LIVE_EDIT_BOX);
    m_editBox->CreateCarrat("LIVE_AI_CARET", TRUE, UINT_MAX);
    m_editBox->SetLimitInput(GLSERVERBOT_COMMAND_BYTES - 1);
    m_editBox->SetFont(font);
    m_editBox->SetVisibleSingle(TRUE);
    RegisterControl(m_editBox);
    m_status = CreateText("LIVE_AI_STATUS", font);
    SetReply("\xBE\xC3\xE9\xCD\xC1\xE3\xAA\xE9\xA7\xD2\xB9\x3A\x20\xE0\xC5\xD7\xCD\xA1\xCB\xC1\xC7\xB4\xB4\xE9\xD2\xB9\xBA\xB9\x20\xE1\xC5\xE9\xC7\xA4\xC5\xD4\xA1\xA4\xD3\xCA\xD1\xE8\xA7\xB7\xD5\xE8\xB5\xE9\xCD\xA7\xA1\xD2\xC3\xE0\xBE\xD7\xE8\xCD\xB5\xD1\xE9\xA7\xA4\xE8\xD2\xE1\xC5\xD0\xC3\xD1\xB9", true);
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
    Erase(m_keyboardText);
    m_model.ClearSensitive();
    m_model = GMConsoleChoice::Model();
}
void CLiveAIConsole::SelectCategory(GMConsole::Category category)
{
    ClearSensitive(); m_mode = Browse; m_selected = NULL; m_category = category;
    m_page = 0; m_commands.clear();
    size_t count = 0; const GMConsole::Command* commands = GMConsole::Commands(count);
    for (size_t i = 0; i < count; ++i) if (commands[i].category == category) m_commands.push_back(&commands[i]);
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
    ClearSensitive(); m_selected = command;
    if (!command) { m_mode = Browse; Refresh(); return; }
    if (!m_model.Reset(command->syntax))
    {
        m_mode = Browse; m_selected = NULL;
        SetReply(ID2GAMEEXTEXT("TH_GMC_CHOICE_UNAVAILABLE"), false);
        Refresh(); return;
    }
    m_mode = ChooseParameter; m_parameter = 0; m_optionPage = 0;
    while (m_parameter < m_model.Count() && !m_model.Applicable(m_parameter)) ++m_parameter;
    PrepareCurrentParameter();
    SetReply("\xBE\xD4\xC1\xBE\xEC\xB5\xE8\xCD\xE3\xB9\xAA\xE8\xCD\xA7\xA4\xD3\xCA\xD1\xE8\xA7\xE1\xC5\xE9\xC7\xA1\xB4 Enter \xCB\xC3\xD7\xCD\xE0\xC5\xD7\xCD\xA1\xA4\xE8\xD2\xA8\xD2\xA1\xC3\xD2\xC2\xA1\xD2\xC3\xB4\xE9\xD2\xB9\xBA\xB9", true);
    Refresh();
    SyncCommandBox(m_model.Preview(), true);
}
void CLiveAIConsole::RefreshKeyboard()
{
    for (int i = 0; i < KeyboardKeys; ++i) m_keys[i]->SetVisibleSingle(FALSE);
    if (m_keyPageButton) m_keyPageButton->SetVisibleSingle(FALSE);
    if (m_keyBackspace) m_keyBackspace->SetVisibleSingle(FALSE);
    if (m_editBack) m_editBack->SetVisibleSingle(TRUE);
    if (m_editBox)
    {
        const GMConsoleChoice::Param& param = m_model.Get(m_parameter);
        m_editBox->SetVisibleSingle(TRUE);
        m_editBox->SetHide(param.secret ? TRUE : FALSE);
        m_editBox->DoUSE_NUMBER(param.numeric);
        if (!m_editBox->IsBegin()) m_editBox->BeginEdit();
    }
    CString title;
    title.Format("\xA1\xC3\xCD\xA1\x20\x25\x73\x20\x28\xBE\xD4\xC1\xBE\xEC\xB4\xE9\xC7\xC2\xA4\xD5\xC2\xEC\xBA\xCD\xC3\xEC\xB4\x20\xE1\xC5\xE9\xC7\xA1\xB4\x20\x45\x6E\x74\x65\x72\x20\xCB\xC3\xD7\xCD\xBB\xD8\xE8\xC1\x20\xC2\xD7\xB9\xC2\xD1\xB9\xA4\xE8\xD2\x29", ArgumentLabel(m_model.Get(m_parameter).label));
    m_pageLabel->SetText(title, NS_UITEXTCOLOR::GOLD);
    m_details->SetText("\xA4\xC5\xD4\xA1\xAA\xE8\xCD\xA7\xA1\xC3\xCD\xA1\xB4\xE9\xD2\xB9\xBA\xB9\x20\xBE\xD4\xC1\xBE\xEC\xA4\xE8\xD2\xB7\xD5\xE8\xB5\xE9\xCD\xA7\xA1\xD2\xC3\x20\xE1\xC5\xE9\xC7\xA1\xB4\x20\x45\x6E\x74\x65\x72\x20\xCB\xC3\xD7\xCD\xA1\xB4\xBB\xD8\xE8\xC1\x20\xC2\xD7\xB9\xC2\xD1\xB9\xA4\xE8\xD2", NS_UITEXTCOLOR::WHITE);
}
void CLiveAIConsole::Refresh()
{
    const bool browse = m_mode == Browse, keyboard = m_mode == Keyboard;
    const bool choosing = m_mode == ChooseParameter;
    const bool needValue = choosing && m_parameter < m_model.Count();
    for (int i = 0; i < GMConsole::CategoryCount; ++i)
    {
        m_categories[i]->SetVisibleSingle(!keyboard);
        if (!keyboard)
        {
            CString label(ID2GAMEEXTEXT(GMConsole::CategoryName(static_cast<GMConsole::Category>(i))));
            if (i == m_category) label = "[" + label + "]";
            m_categories[i]->ClearText();
            m_categories[i]->AddText(label, i == m_category ? NS_UITEXTCOLOR::GOLD : NS_UITEXTCOLOR::WHITE);
        }
    }
    for (int i = 0; i < KeyboardKeys; ++i) m_keys[i]->SetVisibleSingle(FALSE);
    m_keyPageButton->SetVisibleSingle(FALSE); m_keyBackspace->SetVisibleSingle(FALSE);
    m_keyClear->SetVisibleSingle(keyboard); m_keyAccept->SetVisibleSingle(keyboard);
    if (!keyboard)
    {
        if (m_editBack) m_editBack->SetVisibleSingle(TRUE);
        if (m_editBox) { m_editBox->SetVisibleSingle(TRUE); m_editBox->SetHide(FALSE); m_editBox->DoUSE_NUMBER(false); }
    }
    m_back->SetVisibleSingle(!browse || m_selected != NULL);
    m_execute->SetVisibleSingle(!keyboard);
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
                CString label; label.Format(ID2GAMEEXTEXT("TH_GMC_CHOICE_TARGET_FMT"), actor->GetName());
                m_target->SetOneLineText(label);
                m_displayedTargetControlID = target.dwID;
                m_displayedTargetCharacterID = actor->GetCharID();
                m_hasDisplayedTarget = true;
            }
        }
    }
    m_target->SetVisibleSingle(targetAvailable);
    if (keyboard)
    {
        for (int i=0; i<CommandRows; ++i) { m_rows[i]->SetVisibleSingle(FALSE); m_rowDescriptions[i]->SetVisibleSingle(FALSE); }
        m_previousPage->SetVisibleSingle(FALSE); m_nextPage->SetVisibleSingle(FALSE); m_previousTen->SetVisibleSingle(FALSE); m_nextTen->SetVisibleSingle(FALSE);
        RefreshKeyboard(); return;
    }
    const size_t start = browse ? m_page * CommandRows : m_optionPage * CommandRows;
    const DataKind dataKind = needValue ? CurrentDataKind() : NoData;
    m_dataIndices.clear();
    if (dataKind != NoData)
    {
        const std::vector<GMConsoleData::Entry>& entries = CurrentDataEntries();
        for (size_t i=0; i<entries.size(); ++i)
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
                for (size_t n=0; n<presets.size(); ++n) if (presets[n].value == options[index]) { preset = &presets[n]; break; }
                if (preset && preset->labelKey) label = ID2GAMEEXTEXT(preset->labelKey);
                else if (preset && m_model.Get(m_parameter).numeric)
                    label.Format(ID2GAMEEXTEXT("TH_GMC_DIRECT_VALUE_FMT"), ArgumentLabel(m_model.Get(m_parameter).label), options[index].c_str());
                else label = OptionLabel(options[index]);
            }
            m_rows[row]->SetOneLineText(label);
            if (browse)
                m_rowDescriptions[row]->SetOneLineText(FitDescription(m_rowDescriptions[row], CommandText(m_commands[index], "DESC")));
            else
            {
                CString description;
                if (dataKind != NoData)
                {
                    const GMConsoleData::Entry& entry = CurrentDataEntries()[m_dataIndices[index]];
                    const char* key = dataKind == MapData ? "TH_GMC_DIRECT_MAP_PICK_FMT" : dataKind == ItemData ? "TH_GMC_DIRECT_ITEM_PICK_FMT" : dataKind == SkillData ? "TH_GMC_DIRECT_SKILL_PICK_FMT" : "TH_GMC_DIRECT_CROW_PICK_FMT";
                    description.Format(ID2GAMEEXTEXT(key), static_cast<unsigned>(entry.mainId), static_cast<unsigned>(entry.subId));
                    m_rowDescriptions[row]->SetOneLineText(FitDescription(m_rowDescriptions[row], description));
                    continue;
                }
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
                m_rowDescriptions[row]->SetOneLineText(FitDescription(m_rowDescriptions[row], description));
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
        if (pages) title.Format(ID2GAMEEXTEXT("TH_GMC_PAGE_FMT"), ID2GAMEEXTEXT(GMConsole::CategoryName(m_category)), static_cast<unsigned>(m_page+1), static_cast<unsigned>(pages));
        else title.Format(ID2GAMEEXTEXT("TH_GMC_NO_COMMANDS_FMT"), ID2GAMEEXTEXT(GMConsole::CategoryName(m_category)));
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
            title.Format(ID2GAMEEXTEXT("TH_GMC_DIRECT_LIST_FMT"), ArgumentLabel(p.label), static_cast<unsigned>(m_optionPage+1), static_cast<unsigned>((count+CommandRows-1)/CommandRows));
        else title.Format(ID2GAMEEXTEXT("TH_GMC_DIRECT_PARAM_FMT"), ArgumentLabel(p.label));
        details.Format("%s\r\n%s\r\n%s", CommandText(m_selected, "NAME"), CommandText(m_selected, "DESC"), CommandText(m_selected, "USAGE"));
    }
    else
    {
        title = ID2GAMEEXTEXT("TH_GMC_CHOICE_READY");
        details.Format("%s\r\n%s\r\n%s", CommandText(m_selected, "NAME"), CommandText(m_selected, "DESC"), ID2GAMEEXTEXT("TH_GMC_CHOICE_SEND_HINT"));
    }
    m_pageLabel->SetText(title); m_details->SetText(details);
}
std::vector<std::string> CLiveAIConsole::VisibleOptions() const
{
    std::vector<std::string> result;
    if (m_parameter >= m_model.Count()) return result;
    const std::vector<GMConsoleChoice::Preset> presets = m_model.Presets(m_parameter, GLCONST_CHAR::wMAX_LEVEL);
    const std::string& label = m_model.Get(m_parameter).label;
    int selectedClass = -1;
    if (label == "school")
        for (size_t i=0; i<m_model.Count(); ++i)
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
    const bool valid = kind == MapData ? m_choiceData.ResolveMap(GLGaeaClient::GetInstance(), entry) : kind == ItemData ? m_choiceData.ResolveItem(GLItemMan::GetInstance(), entry) : kind == SkillData ? m_choiceData.ResolveSkill(GLSkillMan::GetInstance(), entry) : m_choiceData.ResolveCrow(GLCrowDataMan::GetInstance(), entry);
    if (!valid) { SetReply(ID2GAMEEXTEXT("TH_GMC_DIRECT_STALE"), false); PrepareCurrentParameter(); Refresh(); return; }
    CString mid, sid; mid.Format("%u", static_cast<unsigned>(entry.mainId)); sid.Format("%u", static_cast<unsigned>(entry.subId));
    if (!m_model.SetNativeIdPair(m_parameter, mid.GetString(), sid.GetString())) { SetReply(ID2GAMEEXTEXT("TH_GMC_CHOICE_INVALID"), false); return; }
    m_parameter += 2;
    while (m_parameter < m_model.Count() && !m_model.Applicable(m_parameter)) ++m_parameter;
    m_optionPage = 0; m_mode = ChooseParameter; Erase(m_keyboardText);
    PrepareCurrentParameter(); SetReply(ID2GAMEEXTEXT("TH_GMC_NOT_SENT"), true); Refresh();
    SyncCommandBox(m_model.Preview(), true);
}
void CLiveAIConsole::AcceptParameter(const std::string& value)
{
    if (!m_model.Set(m_parameter, value)) { SetReply(ID2GAMEEXTEXT("TH_GMC_CHOICE_INVALID"), false); return; }
    ++m_parameter; while (m_parameter < m_model.Count() && !m_model.Applicable(m_parameter)) ++m_parameter;
    m_optionPage = 0; m_mode = ChooseParameter; Erase(m_keyboardText); PrepareCurrentParameter();
    SetReply(ID2GAMEEXTEXT("TH_GMC_NOT_SENT"), true); Refresh();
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
    if (sent) { m_cooldown = 0.5f; ClearSensitive(); m_selected = NULL; m_mode = Browse; Refresh(); }
    SetReply(feedback, sent);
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
    const bool activated = CHECK_MOUSEIN_LBUPLIKE(message) || ((id == LIVE_KEY_ACCEPT || id == LIVE_EXECUTE) && CHECK_KEYFOCUSED(message));
    if (!activated) return;
    if (m_mode != Keyboard && id >= LIVE_CATEGORY_0 && id < LIVE_ROW_0)
        SelectCategory(static_cast<GMConsole::Category>(id - LIVE_CATEGORY_0));
    else if (id >= LIVE_ROW_0 && id < LIVE_ROW_0 + CommandRows)
    {
        size_t row = id - LIVE_ROW_0;
        if (m_mode == Browse) { size_t index = m_page * CommandRows + row; if (index < m_commands.size()) SelectCommand(m_commands[index]); }
        else if (m_mode == ChooseParameter && m_parameter < m_model.Count())
        { size_t index = m_optionPage*CommandRows+row; if (CurrentDataKind() != NoData) AcceptDataEntry(index); else { const std::vector<std::string> opts = VisibleOptions(); if (index < opts.size()) AcceptParameter(opts[index]); } }
    }
    else if (m_mode == Keyboard && id >= LIVE_KEY_0 && id < LIVE_KEY_0 + KeyboardKeys)
    {
        char c = KeyboardCharacter(m_keyboardPage, id - LIVE_KEY_0);
        if (c && m_keyboardText.length() < GLSERVERBOT_COMMAND_BYTES-1) m_keyboardText.push_back(c);
        RefreshKeyboard();
    }
    else if (id == LIVE_PREVIOUS_PAGE) { if (m_mode == Browse && m_page) --m_page; else if (m_mode == ChooseParameter && m_optionPage) --m_optionPage; Refresh(); }
    else if (id == LIVE_PREVIOUS_TEN && m_mode == ChooseParameter && CurrentDataKind() != NoData) { m_optionPage = m_optionPage > 10 ? m_optionPage - 10 : 0; Refresh(); }
    else if (id == LIVE_NEXT_TEN && m_mode == ChooseParameter && CurrentDataKind() != NoData) { const size_t count=m_dataIndices.size(); if(count) m_optionPage=(std::min)(m_optionPage+10,(count-1)/CommandRows); Refresh(); }
    else if (id == LIVE_NEXT_PAGE) { if (m_mode == Browse && (m_page+1)*CommandRows < m_commands.size()) ++m_page; else if (m_mode == ChooseParameter && m_parameter < m_model.Count()) { const size_t count=CurrentDataKind()!=NoData?m_dataIndices.size():VisibleOptions().size(); if ((m_optionPage+1)*CommandRows<count) ++m_optionPage; } Refresh(); }
    else if (id == LIVE_BACK) { if (m_mode == Keyboard) { if (m_editBox) { m_editBox->EndEdit(); m_editBox->ClearEdit(); } Erase(m_keyboardText); m_mode = ChooseParameter; Refresh(); } else SelectCommand(NULL); }
    else if (id == LIVE_INPUT && m_mode == ChooseParameter && m_parameter < m_model.Count() && m_model.Get(m_parameter).options.empty()) { Erase(m_keyboardText); if (m_editBox) m_editBox->ClearEdit(); m_mode = Keyboard; Refresh(); }
    else if (id == LIVE_SKIP && m_mode == ChooseParameter && m_parameter < m_model.Count() && !m_model.Required(m_parameter)) AcceptParameter("");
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
        if (actor && (arg == "character-name" || arg == "character-name|off")) AcceptParameter(actor->GetName());
        else if (actor && arg == "character-id") { CString idText; idText.Format("%u", actor->GetCharID()); AcceptParameter(idText.GetString()); }
    }
    else if (id == LIVE_EDIT_BOX && m_editBox) { m_editBox->BeginEdit(); }
    else if (id == LIVE_KEY_CLEAR && m_mode == Keyboard) { Erase(m_keyboardText); if (m_editBox) { m_editBox->ClearEdit(); m_editBox->BeginEdit(); } RefreshKeyboard(); }
    else if (id == LIVE_KEY_ACCEPT && m_mode == Keyboard)
    {
        std::string value;
        if (m_editBox) { value = m_editBox->GetEditString().GetString(); m_editBox->EndEdit(); m_editBox->ClearEdit(); }
        AcceptParameter(value);
        Erase(value);
    }
    else if (id == LIVE_EXECUTE && m_mode != Keyboard) ExecuteCommand();
}
void CLiveAIConsole::SetVisibleSingle(BOOL visible)
{
    if (visible && !GMConsole::HasPermission()) visible = FALSE;
    CUIWindowEx::SetVisibleSingle(visible);
    if (!visible) { ClearSensitive(); m_selected = NULL; m_mode = Browse; if (m_pageLabel) Refresh(); }
}
