'use strict';
const fs=require('fs'),path=require('path'),root='D:\\Juver2010\\Source',backup=path.join(root,'_Backup','LiveSystems-20261101');
function patch(rel,fn){const file=path.join(root,rel),bytes=fs.readFileSync(file),text=bytes.toString('latin1'),updated=fn(text);if(updated===text)return;const saved=path.join(backup,rel);fs.mkdirSync(path.dirname(saved),{recursive:true});if(!fs.existsSync(saved))fs.writeFileSync(saved,bytes);fs.writeFileSync(file,Buffer.from(updated,'latin1'));}
function once(t,a,b){if(t.split(a).length!==2)throw Error('Ambiguous '+a);return t.replace(a,b.replace(/\r?\n/g,'\r\n'));}
patch('Lib_ClientUI\\Interface\\InnerInterface.h',t=>{
 if(t.includes('ToggleLiveShop'))return t;
 t=once(t,'class CAutoPilotWindow;','class CAutoPilotWindow;\nclass CGameItemShopWindow;\nclass CLiveAIConsole;\nclass CLiveSystemsBar;');
 t=once(t,'\tCAutoPilotWindow*\t\t\t\t\t\tm_pAutoPilotWindow;','\tCGameItemShopWindow* m_liveShop;\n\tCLiveAIConsole* m_liveAI;\n\tCLiveSystemsBar* m_liveBar;\n\tCAutoPilotWindow*\t\t\t\t\t\tm_pAutoPilotWindow;');
 return once(t,'\tvoid OpenAutoPilotWindow();','\tvoid ToggleLiveShop();\n\tvoid ToggleLiveAIConsole();\n\tvoid LiveAIReply(const char* text,bool success);\n\tvoid OpenAutoPilotWindow();');
});
patch('Lib_ClientUI\\Interface\\InnerInterface.cpp',t=>{
 if(t.includes('void CInnerInterface::ToggleLiveShop'))return t;
 t=once(t,'#include "./AutoPilotWindow.h"','#include "./AutoPilotWindow.h"\n#include "./GameItemShopWindow.h"\n#include "./LiveAIConsole.h"\n#include "../../Lib_Client/G-Logic/GLGameItemShopClient.h"');
 t=once(t,'\tm_pAutoPilotWindow = NULL;','\tm_pAutoPilotWindow = NULL;\n\tm_liveShop=NULL;m_liveAI=NULL;m_liveBar=NULL;');
 t=once(t,'void CInnerInterface::OpenAutoPilotWindow()',`void CInnerInterface::ToggleLiveShop()
{
    if(!m_liveShop)return;
    if(IsVisibleGroup(GAME_ITEM_SHOP_WINDOW)){HideGroup(GAME_ITEM_SHOP_WINDOW);return;}
    GLGameItemShopClient::GetInstance().OpenItemShop();ShowGroupFocus(GAME_ITEM_SHOP_WINDOW);
}
void CInnerInterface::ToggleLiveAIConsole()
{
    GLCharacter* actor=GLGaeaClient::GetInstance().GetCharacter();
    if(!m_liveAI||!actor||actor->m_dwUserLvl<USER_GM3)return;
    if(IsVisibleGroup(LIVE_SERVER_AI_CONSOLE))HideGroup(LIVE_SERVER_AI_CONSOLE);
    else ShowGroupFocus(LIVE_SERVER_AI_CONSOLE);
}
void CInnerInterface::LiveAIReply(const char* text,bool success)
{
    if(m_liveAI)m_liveAI->SetReply(text,success);
}
void CInnerInterface::OpenAutoPilotWindow()`);
 t=once(t,'if ( GLGaeaClient::GetInstance().GetActiveMap()->isUseAutoPilot() == FALSE )','if ( !GLGaeaClient::GetInstance().GetActiveMap() || GLGaeaClient::GetInstance().GetActiveMap()->isUseAutoPilot() == FALSE )');
 return t;
});
patch('Lib_ClientUI\\Interface\\InnerInterfaceSimple.cpp',t=>{
 if(t.includes('m_liveBar=new CLiveSystemsBar'))return t;
 t=once(t,'#include "./AutoPilotWindow.h"','#include "./AutoPilotWindow.h"\n#include "./GameItemShopWindow.h"\n#include "./LiveSystemsBar.h"\n#include "./LiveAIConsole.h"');
 return once(t,'\t\tHideGroup( AUTO_PILOT_WINDOW );\r\n\t}',`        HideGroup( AUTO_PILOT_WINDOW );
    }
    {
        m_liveBar=new CLiveSystemsBar;
        m_liveBar->Create(LIVE_SYSTEMS_BAR,"LIVE_SYSTEMS_BAR",UI_FLAG_CENTER_X|UI_FLAG_BOTTOM);
        m_liveBar->CreateSubControl();RegisterControl(m_liveBar);ShowGroup(LIVE_SYSTEMS_BAR);
        m_liveAI=new CLiveAIConsole;
        m_liveAI->Create(LIVE_SERVER_AI_CONSOLE,"BASIC_WINDOW",UI_FLAG_XSIZE|UI_FLAG_YSIZE);
        m_liveAI->CreateBaseWindowLightGray("LIVE_SERVER_AI_CONSOLE",NULL);
        m_liveAI->CreateSubControl();m_liveAI->SetTitleName("Server AI Console (GM)");
        m_liveAI->ResetAlignFlag();m_liveAI->SetAlignFlag(UI_FLAG_CENTER_X|UI_FLAG_CENTER_Y);
        RegisterControl(m_liveAI,true);ShowGroupFocus(LIVE_SERVER_AI_CONSOLE);HideGroup(LIVE_SERVER_AI_CONSOLE);
        m_liveShop=new CGameItemShopWindow;
        m_liveShop->Create(GAME_ITEM_SHOP_WINDOW,"BASIC_WINDOW",UI_FLAG_XSIZE|UI_FLAG_YSIZE);
        m_liveShop->CreateBaseWindowLightGray("GAME_ITEM_SHOP_WINDOW",NULL);
        m_liveShop->CreateSubControl();m_liveShop->SetTitleName("Item Shop | Top-up / Online Points");
        m_liveShop->ResetAlignFlag();m_liveShop->SetAlignFlag(UI_FLAG_CENTER_X|UI_FLAG_CENTER_Y);
        RegisterControl(m_liveShop,true);ShowGroupFocus(GAME_ITEM_SHOP_WINDOW);HideGroup(GAME_ITEM_SHOP_WINDOW);
    }`);
});
patch('Lib_Client\\G-Logic\\GLCharacterMsg.cpp',t=>t.includes('LiveAIReply(fb->message')?t:once(t,'CInnerInterface::GetInstance().PrintMsgText(NS_UITEXTCOLOR::PALEGREEN,"%s",fb->message);return S_OK;\r\n    }\r\n    case NET_MSG_GCTRL_OFFLINE_MODE_FB:', 'CInnerInterface::GetInstance().LiveAIReply(fb->message,fb->result==0);\n        CInnerInterface::GetInstance().PrintMsgText(NS_UITEXTCOLOR::PALEGREEN,"%s",fb->message);return S_OK;\n    }\n    case NET_MSG_GCTRL_OFFLINE_MODE_FB:'));
patch('Lib_Engine\\Core\\NSRParam.cpp',t=>t.replace('BOOL bUseAutoPilot = FALSE;','BOOL bUseAutoPilot = TRUE;'));
console.log('HUD, console and shop registered.');
