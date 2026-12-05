'use strict';
const fs=require('fs'),path=require('path');
const root='D:\\Juver2010\\Source',backup=path.join(root,'_Backup','LiveSystems-20261101');
function patch(relative,change){const file=path.join(root,relative),bytes=fs.readFileSync(file),text=bytes.toString('latin1'),updated=change(text);if(updated===text)return;const saved=path.join(backup,relative);fs.mkdirSync(path.dirname(saved),{recursive:true});if(!fs.existsSync(saved))fs.writeFileSync(saved,bytes,{flag:'wx'});fs.writeFileSync(file,Buffer.from(updated,'latin1'));}
function once(text,old,replacement){if(text.split(old).length!==2)throw Error('Expected one integration anchor: '+old.slice(0,90));return text.replace(old,replacement);}
patch('Lib_Network\\s_NetMsgDefine.h',text=>{
 if(text.includes('NET_MSG_GCTRL_AUTOBOT_CONFIG'))return text;
 const entries=[['AUTOBOT_CONFIG',2815],['AUTOBOT_STATE',2816],['OFFLINE_MODE_REQ',2817],['OFFLINE_MODE_FB',2818],['FAKEAI_COMMAND',2819],['FAKEAI_FB',2820],['LIVESHOP_OPEN',2821],['LIVESHOP_QUOTE',2822],['LIVESHOP_COMMIT',2823],['LIVESHOP_CATALOG',2824],['LIVESHOP_QUOTE_FB',2825],['LIVESHOP_COMMIT_FB',2826],['LIVESHOP_DB_RESULT',2827],['OFFLINE_AGENT_STATE',2828]];
 return once(text,'\t// Vacant 2815 - 3193',entries.map(([name,id])=>'\tNET_MSG_GCTRL_'+name+' = (NET_MSG_GCTRL + '+id+'),').join('\r\n')+'\r\n\r\n\t// Vacant 2829 - 3193');
});
patch('Lib_ClientUI\\Interface\\InnerInterfaceGuid.h',text=>text.includes('LIVE_SYSTEMS_BAR')?text:once(text,'\tMODAL_WINDOW,','\tLIVE_SYSTEMS_BAR,\r\n\tLIVE_SERVER_AI_CONSOLE,\r\n\tGAME_ITEM_SHOP_WINDOW,\r\n\tMODAL_WINDOW,'));
patch('Lib_Client\\G-Logic\\GLCharMsg.cpp',text=>text.includes('case NET_MSG_GCTRL_AUTOBOT_CONFIG:')?text:once(text,'\tcase NET_MSG_GCTRL_REQ_AUTO_PILOT_SET:\r\n','\tcase NET_MSG_GCTRL_AUTOBOT_CONFIG:\r\n\tcase NET_MSG_GCTRL_REQ_AUTO_PILOT_SET:\r\n'));
patch('Lib_Client\\G-Logic\\GLCharacterMsg.cpp',text=>text.includes('case NET_MSG_GCTRL_AUTOBOT_STATE:')?text:once(text,'\tcase NET_MSG_GCTRL_REQ_AUTO_PILOT_SET_FB:\r\n','\tcase NET_MSG_GCTRL_AUTOBOT_STATE:\r\n\tcase NET_MSG_GCTRL_REQ_AUTO_PILOT_SET_FB:\r\n'));
console.log('LiveSystems protocol and AutoPilot central routes integrated.');
