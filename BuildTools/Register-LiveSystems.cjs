'use strict';
const fs=require('fs'),p=require('path'),root='D:\\Juver2010\\Source';
const groups={
 'Lib_Client\\Lib_Client.vcxproj':{
  ClCompile:['G-Logic\\GLGameItemShopDef.cpp','G-Logic\\GLGameItemShopClient.cpp','G-Logic\\GLGameItemShopServer.cpp','G-Logic\\GLGameItemShopTransport.cpp','DbActionLiveShop.cpp','G-Logic\\GLAgentOfflineState.cpp','G-Logic\\GLServerBots.cpp','G-Logic\\GLServerBotEvents.cpp','G-Logic\\GLBotCombatDriver.cpp','G-Logic\\GLCharBotActions.cpp','G-Logic\\GLGaeaServerBots.cpp'],
  ClInclude:['G-Logic\\GLGameItemShopDef.h','G-Logic\\GLGameItemShopClient.h','G-Logic\\GLGameItemShopServer.h','G-Logic\\GLGameItemShopMsg.h','DbActionLiveShop.h','G-Logic\\GLAgentOfflineState.h','G-Logic\\GLServerBots.h','G-Logic\\GLServerBotEvents.h','G-Logic\\GLServerBotMsg.h','G-Logic\\GLBotCombatDriver.h','G-Logic\\GLAutoPilotMsg.h','G-Logic\\GLAutoPilotQuota.h','G-Logic\\GLAutoPilotClock.h']},
 'Lib_ClientUI\\Lib_ClientUI.vcxproj':{
  ClCompile:['Interface\\GameItemShopWindow.cpp','Interface\\GameItemShopPage.cpp','Interface\\GameItemShopPageItemSlot.cpp','Interface\\GameItemShopPageType.cpp','Interface\\GameItemShopPageTypeBase.cpp','Interface\\LiveSystemsBar.cpp','Interface\\LiveAIConsole.cpp'],
  ClInclude:['Interface\\GameItemShopWindow.h','Interface\\GameItemShopPage.h','Interface\\GameItemShopPageItemSlot.h','Interface\\GameItemShopPageType.h','Interface\\GameItemShopPageTypeBase.h','Interface\\LiveSystemsBar.h','Interface\\LiveAIConsole.h']}
};
for(const [rel,types] of Object.entries(groups)){
 const file=p.join(root,rel),bytes=fs.readFileSync(file);let text=bytes.toString('utf8'),entries=[];
 for(const [type,files]of Object.entries(types))for(const entry of files)if(!text.includes(`<${type} Include="${entry}"`))entries.push(`    <${type} Include="${entry}" />`);
 if(entries.length){const backup=p.join(root,'_Backup','LiveSystems-20261101',rel);fs.mkdirSync(p.dirname(backup),{recursive:true});if(!fs.existsSync(backup))fs.writeFileSync(backup,bytes);const end=text.lastIndexOf('</Project>');if(end<0)throw Error('Missing project root');text=text.slice(0,end)+`  <ItemGroup>\r\n${entries.join('\r\n')}\r\n  </ItemGroup>\r\n`+text.slice(end);fs.writeFileSync(file,text);}
 console.log(rel+': '+entries.length+' project entries added');
}
