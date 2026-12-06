// Included by dxincommand.cpp after the legacy chat dispatcher.
namespace GMConsole
{
    const char* CategoryName(Category category)
    {
        switch (category)
        {
        case Movement:  return "TH_GMC_CAT_MOVEMENT";
        case Players:   return "TH_GMC_CAT_PLAYERS";
        case Items:     return "TH_GMC_CAT_ITEMS";
        case Character: return "TH_GMC_CAT_CHARACTER";
        case World:     return "TH_GMC_CAT_WORLD";
        case Events:    return "TH_GMC_CAT_EVENTS";
        case System:    return "TH_GMC_CAT_SYSTEM";
        case FakeAI:    return "TH_GMC_CAT_FAKEAI";
        default:        return "";
        }
    }

    const Command* Commands(size_t& count)
    {
        static const Command catalog[] =
        {
            { Movement, "/move2gate <gate-id>", "TH_GMC_CMD_000" },
            { Movement, "/move2pos <map-main> <map-sub> <x> <y>", "TH_GMC_CMD_001" },
            { Movement, "/m2c <character-name>", "TH_GMC_CMD_002" },
            { Movement, "/move2char_ci <character-id>", "TH_GMC_CMD_003" },
            { Movement, "/m2mp <map-main> <map-sub> <x> <y>", "TH_GMC_CMD_004" },
            { Movement, "/genchar <character-name>", "TH_GMC_CMD_005" },
            { Movement, "/genchar_ci <character-id>", "TH_GMC_CMD_006" },
            { Movement, "/genchar_pt <party-id>", "TH_GMC_CMD_007" },

            { Players, "/charinfo_cn <character-name>", "TH_GMC_CMD_008" },
            { Players, "/charinfo_ci <character-id>", "TH_GMC_CMD_009" },
            { Players, "/visible <on|off|none>", "TH_GMC_CMD_010" },
            { Players, "/kick_cn <character-name>", "TH_GMC_CMD_011" },
            { Players, "/kick_ci <character-id>", "TH_GMC_CMD_011" },
            { Players, "/kickout <account-id> <seconds> <password>", "TH_GMC_CMD_012" },
            { Players, "/restrict <character-id> <on|off> <password>", "TH_GMC_CMD_013" },
            { Players, "/chatblock_ua <account-name> <minutes> <reason>", "TH_GMC_CMD_014" },
            { Players, "/chatblock_cn <character-name> <minutes> <reason>", "TH_GMC_CMD_015" },
            { Players, "/chatblock_ci <character-id> <minutes> <reason>", "TH_GMC_CMD_016" },
            { Players, "/spy <character-name|off>", "TH_GMC_CMD_017" },
            { Players, "/pcid <action-type> <character-id> <password>", "TH_GMC_CMD_018" },

            { Items, "/km <item-main> <item-sub> <password> <amount>", "TH_GMC_CMD_019" },
            { Items, "/get_inven_open <password>", "TH_GMC_CMD_021" },
            { Items, "/inven_clear <password>", "TH_GMC_CMD_022" },
            { Items, "/shop_info [<item-main> <item-sub>]", "TH_GMC_CMD_023" },
            { Items, "/itemhold <on|off>", "TH_GMC_CMD_024" },
            { Items, "/setvend_on", "TH_GMC_CMD_025" },
            { Items, "/setvend_off", "TH_GMC_CMD_026" },

            { Character, "/get_level <target-level> <password>", "TH_GMC_CMD_027" },
            { Character, "/get_stats [<pow|dex|int|vit|stm>] <amount> <password>", "TH_GMC_CMD_028" },
            { Character, "/get_statpoint <amount> <password>", "TH_GMC_CMD_029" },
            { Character, "/get_skillpoint <amount> <password>", "TH_GMC_CMD_030" },
            { Character, "/get_skill <skill-main> <skill-sub> <password>", "TH_GMC_CMD_031" },
            { Character, "/get_skill_all <password>", "TH_GMC_CMD_032" },
            { Character, "/bighead <on|off>", "TH_GMC_CMD_033" },
            { Character, "/bighand <on|off>", "TH_GMC_CMD_034" },

            { World, "/where_npc <crow-main> <crow-sub>", "TH_GMC_CMD_035" },
            { World, "/crow_list [<mob|npc|zone_name|gate_name>]", "TH_GMC_CMD_036" },
            { World, "/get_crow_time <crow-main> <crow-sub> [<map-main> <map-sub>] <password>", "TH_GMC_CMD_037" },
            { World, "/mob_gen <mob-main> <mob-sub> [<x> <y>]", "TH_GMC_CMD_038" },
            { World, "/mob_gen_ex <mob-main> <mob-sub> <map-main> <map-sub> <x> <y> <range> <amount> <this-channel-0-or-1>", "TH_GMC_CMD_039" },
            { World, "/mob_del [<type-0-or-1>|<mob-main> <mob-sub>]", "TH_GMC_CMD_040" },
            { World, "/mob_del_ex <mob-main> <mob-sub> <map-main> <map-sub> <ignored-channel>", "TH_GMC_CMD_041" },
            { World, "/lev_new <level-file>", "TH_GMC_CMD_042" },
            { World, "/lev_del", "TH_GMC_CMD_043" },
            { World, "/weather <clear|rain|snow|spore|leave> [<map-main> <map-sub> [<minutes>]]", "TH_GMC_CMD_044" },
            { World, "/time <hour>", "TH_GMC_CMD_045" },
            { World, "/month <month>", "TH_GMC_CMD_046" },

            { Events, "/pvp <tw|cw|emp> <register|start|end|reward>", "TH_GMC_CMD_092" },
            { Events, "/pk_mode <on|off>", "TH_GMC_CMD_047" },
            { Events, "/freepk_on <seconds> <reward-main> <reward-sub>", "TH_GMC_CMD_048" },
            { Events, "/freepk_off", "TH_GMC_CMD_049" },
#ifndef CH_PARAM_USEGAIN
            { Events, "/bonus <first-level> <last-level> <play-time> <buster-time> <exp-rate> <item-rate> [<event-minutes>]", "TH_GMC_CMD_050" },
#endif
            { Events, "/bonus_end", "TH_GMC_CMD_051" },
            { Events, "/eventexp_begin <rate>", "TH_GMC_CMD_052" },
            { Events, "/eventexp_end", "TH_GMC_CMD_053" },
            { Events, "/eventitem_begin <rate>", "TH_GMC_CMD_054" },
            { Events, "/eventitem_end", "TH_GMC_CMD_055" },
            { Events, "/eventmoney_begin <rate>", "TH_GMC_CMD_056" },
            { Events, "/eventmoney_end", "TH_GMC_CMD_057" },
            { Events, "/event_ex_begin <speed|aspeed|attack> <rate>", "TH_GMC_CMD_058" },
            { Events, "/event_ex_end <speed|aspeed|attack>", "TH_GMC_CMD_059" },
            { Events, "/contri_event_tw_start <multiplier> <password>", "TH_GMC_CMD_060" },
            { Events, "/contri_event_tw_end <password>", "TH_GMC_CMD_061" },
            { Events, "/contri_event_sw_start <multiplier> <password>", "TH_GMC_CMD_062" },
            { Events, "/contri_event_sw_end <password>", "TH_GMC_CMD_063" },
            { Events, "/contri_event_ctf_start <multiplier> <password>", "TH_GMC_CMD_064" },
            { Events, "/contri_event_ctf_end <password>", "TH_GMC_CMD_065" },

            { System, "& <message>", "TH_GMC_CMD_066" },
            { System, "/dsp <off|console|fps|gate|player|allplayer|event>", "TH_GMC_CMD_067" },
            { System, "/profile <on|off>", "TH_GMC_CMD_068" },
            { System, "/chatlog <on|off> <normal|private|party|guild|toall|alliance|system|all>", "TH_GMC_CMD_069" },
            { System, "/warning_msg <on|off>", "TH_GMC_CMD_070" },
            { System, "/setmega_on", "TH_GMC_CMD_071" },
            { System, "/setmega_off", "TH_GMC_CMD_072" },
            { System, "/cz <zoom>", "TH_GMC_CMD_073" },
            { System, "/gn_reload <password>", "TH_GMC_CMD_074" },
            { System, "/gis_reload <password>", "TH_GMC_CMD_075" },

            { FakeAI, "/ai", "RAW_AI_WINDOW" },
            { FakeAI, "bot quick <amount>", "RAW_BOT_QUICK" },
            { FakeAI, "bot help", "TH_GMC_CMD_076" },
            { FakeAI, "bot status", "TH_GMC_CMD_077" },
            { FakeAI, "bot spawn <amount> <class-index> <level> <school>", "TH_GMC_CMD_078" },
            { FakeAI, "bot point <here|map-main map-sub x y z>", "TH_GMC_CMD_079" },
            { FakeAI, "bot party <1..8>", "TH_GMC_CMD_080" },
            { FakeAI, "bot guild <name|off> [<rank>]", "TH_GMC_CMD_081" },
            { FakeAI, "bot team <0|1>", "TH_GMC_CMD_082" },
            { FakeAI, "bot item <slot> <item-main> <item-sub>", "TH_GMC_CMD_083" },
            { FakeAI, "bot skill <skill-main> <skill-sub> <zero-based-level>", "TH_GMC_CMD_084" },
            { FakeAI, "bot reset", "TH_GMC_CMD_085" },
            { FakeAI, "bot attackpoint <here|x y z>", "TH_GMC_CMD_086" },
            { FakeAI, "bot hunt", "TH_GMC_CMD_087" },
            { FakeAI, "bot pvp", "TH_GMC_CMD_088" },
            { FakeAI, "bot stand", "TH_GMC_CMD_089" },
            { FakeAI, "bot event <tyranny|schoolwars|ctf|clubdm|pbg|woe>", "TH_GMC_CMD_090" },
            { FakeAI, "bot clear", "TH_GMC_CMD_091" },
        };
        count = sizeof(catalog) / sizeof(catalog[0]);
        return catalog;
    }
}
