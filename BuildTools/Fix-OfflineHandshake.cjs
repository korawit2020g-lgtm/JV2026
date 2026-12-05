'use strict';
const fs=require('fs'),p=require('path'),root='D:\\Juver2010\\Source';
function patch(rel,fn){const f=p.join(root,rel),b=fs.readFileSync(f),t=b.toString('latin1').replace(/\r+\n/g,'\n').replace(/\n/g,'\r\n'),u=fn(t);if(u===t)return;const save=p.join(root,'_Backup','LiveSystems-20261101',rel);fs.mkdirSync(p.dirname(save),{recursive:true});if(!fs.existsSync(save))fs.writeFileSync(save,b);fs.writeFileSync(f,Buffer.from(u,'latin1'));}
function once(t,a,b){if(t.split(a).length!==2)throw Error('Ambiguous '+a);return t.replace(a,b.replace(/\r?\n/g,'\r\n'));}
patch('Lib_Network\\s_NetMsgDefine.h',t=>t.includes('NET_MSG_GCTRL_OFFLINE_FIELD_ARMED')?t:once(t,'\t// Vacant 2830 - 3193','\tNET_MSG_GCTRL_OFFLINE_FIELD_ARMED = (NET_MSG_GCTRL + 2830),\n\t// Vacant 2831 - 3193'));
patch('Lib_Client\\G-Logic\\GLCharMsg.cpp',t=>{
 if(t.includes('// Wait for the Agent'))return t;
 return once(t,'fb.result=ok?0:1;StringCchCopyA(fb.message,GLSERVERBOT_REPLY_BYTES,reply.c_str());','// Wait for the Agent to reserve the transport before telling the client it may exit.\n        if(ok&&req->mode!=GLOFFLINE_DISABLED)return S_OK;\n        fb.result=ok?0:1;StringCchCopyA(fb.message,GLSERVERBOT_REPLY_BYTES,reply.c_str());');
});
patch('Lib_Network\\s_CAgentServerMsg.cpp',t=>{
 if(t.includes('armed.nmg.nType=NET_MSG_GCTRL_OFFLINE_FIELD_ARMED'))return t;
 t=once(t,'if(!GLAgentOfflineState::Arm(state))return NET_ERROR;','if(!GLAgentOfflineState::Arm(state))return NET_ERROR;\n            GLMSG::SNET_OFFLINE_AGENT_STATE armed=*update;armed.nmg.nType=NET_MSG_GCTRL_OFFLINE_FIELD_ARMED;\n            m_pClientManager->SendField(dwClient,&armed);');
 t=once(t,'m_pClientManager->CloseClient(previous.client);m_pClientManager->CloseField(previous.client);\r\n                DecreaseChannelUser(m_pClientManager->GetChannel(previous.client));','const int oldChannel=m_pClientManager->GetChannel(previous.client);\n                m_pClientManager->CloseClient(previous.client);m_pClientManager->CloseField(previous.client);\n                DecreaseChannelUser(oldChannel);');
 return t;
});
patch('Lib_Network\\s_CFieldServerMsg.cpp',t=>t.replace('nmg->nType==NET_MSG_GCTRL_OFFLINE_FIELD_DETACH &&','(nmg->nType==NET_MSG_GCTRL_OFFLINE_FIELD_DETACH||nmg->nType==NET_MSG_GCTRL_OFFLINE_FIELD_ARMED) &&'));
patch('Lib_Client\\G-Logic\\GLGaeaServerMsg.cpp',t=>{
 if(t.includes('case NET_MSG_GCTRL_OFFLINE_FIELD_ARMED:'))return t;
 return once(t,'    case NET_MSG_GCTRL_OFFLINE_FIELD_DETACH:',`    case NET_MSG_GCTRL_OFFLINE_FIELD_ARMED:
    {
        if(nmg->dwSize!=sizeof(GLMSG::SNET_OFFLINE_AGENT_STATE))return E_INVALIDARG;
        const auto* update=reinterpret_cast<const GLMSG::SNET_OFFLINE_AGENT_STATE*>(nmg);
        PGLCHAR actor=GetChar(update->dwGaeaID);
        if(!actor||actor->GetUserID()!=update->dwUserID||actor->m_dwCharID!=update->dwCharID)return E_FAIL;
        GLMSG::SNETPC_OFFLINE_MODE_FB fb;fb.result=0;fb.mode=update->mode==1?GLOFFLINE_HUNT:GLOFFLINE_AFK;
        StringCchCopyA(fb.message,GLSERVERBOT_REPLY_BYTES,"Offline mode ready. You may close the game. Log in again to stop.");
        SENDTOCLIENT(actor->m_dwClientID,&fb);return S_OK;
    }
    case NET_MSG_GCTRL_OFFLINE_FIELD_DETACH:`);
});
console.log('Offline ready response now follows Agent reservation acknowledgement.');
