'use strict';
const fs=require('fs'),path=require('path');
const root='D:\\Juver2010\\Source',backup=path.join(root,'_Backup','LiveSystems-20261101');
function patch(relative,change){let file=path.join(root,relative),bytes=fs.readFileSync(file),text=bytes.toString('latin1'),updated=change(text);if(updated===text)return;let saved=path.join(backup,relative);fs.mkdirSync(path.dirname(saved),{recursive:true});if(!fs.existsSync(saved))fs.writeFileSync(saved,bytes,{flag:'wx'});fs.writeFileSync(file,Buffer.from(updated,'latin1'));}
function once(t,a,b){if(t.split(a).length!==2)throw Error('Ambiguous anchor '+a.slice(0,100));return t.replace(a,b.replace(/\r?\n/g,'\r\n'));}
function includes(t,anchor,extra){return t.includes(extra.split('\n')[0])?t:once(t,anchor,anchor+'\n'+extra);}
patch('Lib_Network\\s_NetMsgDefine.h',t=>t.includes('NET_MSG_GCTRL_OFFLINE_FIELD_DETACH')?t:once(t,'\t// Vacant 2829 - 3193','\tNET_MSG_GCTRL_OFFLINE_FIELD_DETACH = (NET_MSG_GCTRL + 2829),\r\n\t// Vacant 2830 - 3193'));
patch('Lib_Client\\G-Logic\\GLChar.h',t=>t.includes('ServerBotAction(')?t:once(t,'\tHRESULT MsgProcess ( NET_MSG_GENERIC* nmg );','\tHRESULT ServerBotAction(NET_MSG_GENERIC* message);\n\tHRESULT MsgProcess ( NET_MSG_GENERIC* nmg );'));
patch('Lib_Client\\G-Logic\\GLCharacter.h',t=>t.includes('AutoBotSupportSkill(')?t:once(t,'\tvoid AutoPilotScanTarget(bool bcontinue, BOOL &bMove, D3DXVECTOR3 &vMoveTo);','\tbool AutoBotSupportSkill(SNATIVEID id);\n\tvoid AutoPilotScanTarget(bool bcontinue, BOOL &bMove, D3DXVECTOR3 &vMoveTo);'));
patch('Lib_Client\\G-Logic\\GLCharacter.cpp',t=>{
 if(t.includes('bool GLCharacter::AutoBotSupportSkill'))return t;
 t=includes(t,'#include "stdafx.h"','#include "GLGameItemShopClient.h"');
 t=once(t,'void GLCharacter::AutoPilotScanTarget(bool bcontinue, BOOL &bMove, D3DXVECTOR3 &vMoveTo)',`bool GLCharacter::AutoBotSupportSkill(SNATIVEID id)
{
    PGLSKILL skill=GLSkillMan::GetInstance().GetData(id);
    if(!skill || !ISLEARNED_SKILL(id) || skill->m_sBASIC.emROLE==SKILL::EMROLE_PASSIVE ||
        skill->m_sBASIC.emIMPACT_SIDE==SKILL::SIDE_ENEMY || IsACTION(GLAT_SKILL) || IsACTION(GLAT_ATTACK))return false;
    if(CHECHSKILL(id,1,false,GetCurRHand(),GetCurLHand())!=EMSKILL_OK)return false;
    m_sRunSkill=id;
    ReqSkillReaction(STARGETID(CROW_PC,m_dwGaeaID,GetPosition()));
    return IsACTION(GLAT_SKILL)!=FALSE;
}

void GLCharacter::AutoPilotScanTarget(bool bcontinue, BOOL &bMove, D3DXVECTOR3 &vMoveTo)`);
 t=once(t,'\tif ( m_pAutoPilot->m_bValidTarget == FALSE )','\tif (m_pAutoPilot->IsFollowing()) return;\n\tif ( m_pAutoPilot->m_bValidTarget == FALSE )');
 t=once(t,'\tif ( m_pAutoPilot->m_sSkillRun.IsValidNativeID() == FALSE )\r\n\t\treturn;','\tif ( m_pAutoPilot->m_sSkillRun.IsValidNativeID() == FALSE )\n\t{\n\t\tMobReaction(m_pAutoPilot->m_sTargetID,0,bcontinue,bMove,vMoveTo);\n\t\treturn;\n\t}');
 t=t.replace(/(\s*)m_pAutoPilot->FrameMove\s*\(\s*fElapsedTime\s*\)\s*;/,'$1GLGameItemShopClient::GetInstance().FrameMove(fTime,fElapsedTime);$1m_pAutoPilot->FrameMove(fElapsedTime);');
 return t;
});
patch('Lib_Client\\G-Logic\\GLChar.cpp',t=>{
 if(t.includes('// LiveSystems quota tick'))return t;
 return once(t,'HRESULT GLChar::FrameMove ( float fTime, float fElapsedTime )\r\n{','HRESULT GLChar::FrameMove ( float fTime, float fElapsedTime )\n{\n\t// LiveSystems quota tick runs on the authoritative Field thread.\n\tif(m_pAutoPilot)m_pAutoPilot->FrameMove(fElapsedTime);');
});
patch('Lib_Client\\G-Logic\\GLCharMsg.cpp',t=>{
 if(t.includes('case NET_MSG_GCTRL_FAKEAI_COMMAND:'))return t;
 t=includes(t,'#include "stdafx.h"','#include "GLServerBots.h"\n#include "GLServerBotMsg.h"');
 return once(t,'HRESULT GLChar::MsgProcess ( NET_MSG_GENERIC* nmg )\r\n{\r\n\tswitch ( nmg->nType )\r\n\t{',`HRESULT GLChar::MsgProcess ( NET_MSG_GENERIC* nmg )
{
    if(!nmg)return E_INVALIDARG;
    switch ( nmg->nType )
    {
    case NET_MSG_GCTRL_FAKEAI_COMMAND:
    {
        if(nmg->dwSize!=sizeof(GLMSG::SNETPC_FAKEAI_COMMAND))return E_INVALIDARG;
        const auto* req=reinterpret_cast<const GLMSG::SNETPC_FAKEAI_COMMAND*>(nmg);
        if(req->version!=GLSERVERBOT_WIRE_VERSION||!memchr(req->command,0,sizeof(req->command)))return E_INVALIDARG;
        GLMSG::SNETPC_FAKEAI_FB fb;std::string reply;
        fb.result=GLServerBots::GetInstance().ExecuteAdminCommand(this,req->command,reply)?0:1;
        StringCchCopyA(fb.message,GLSERVERBOT_REPLY_BYTES,reply.c_str());
        m_pGLGaeaServer->SENDTOCLIENT(m_dwClientID,&fb);return S_OK;
    }
    case NET_MSG_GCTRL_OFFLINE_MODE_REQ:
    {
        if(nmg->dwSize!=sizeof(GLMSG::SNETPC_OFFLINE_MODE_REQ))return E_INVALIDARG;
        const auto* req=reinterpret_cast<const GLMSG::SNETPC_OFFLINE_MODE_REQ*>(nmg);
        if(req->version!=GLSERVERBOT_WIRE_VERSION||req->mode>GLOFFLINE_HUNT)return E_INVALIDARG;
        GLMSG::SNETPC_OFFLINE_MODE_FB fb;fb.mode=req->mode;std::string reply;
        bool ok=false;
        if(req->mode==GLOFFLINE_DISABLED){ok=GLServerBots::GetInstance().CancelOffline(this);reply="Offline mode disabled.";}
        else {ok=GLServerBots::GetInstance().ArmOffline(this,req->mode==GLOFFLINE_HUNT,reply);if(ok)reply="Offline mode ready. You may close the game. Log in again to stop.";}
        fb.result=ok?0:1;StringCchCopyA(fb.message,GLSERVERBOT_REPLY_BYTES,reply.c_str());
        m_pGLGaeaServer->SENDTOCLIENT(m_dwClientID,&fb);return S_OK;
    }`);
});
patch('Lib_Client\\G-Logic\\GLGaeaServerMsg.cpp',t=>{
 if(t.includes('case NET_MSG_GCTRL_OFFLINE_FIELD_DETACH:'))return t;
 t=includes(t,'#include "stdafx.h"','#include "GLServerBots.h"\n#include "GLServerBotMsg.h"');
 t=once(t,'void GLGaeaServer::SENDTOCLIENT ( DWORD dwClientID, LPVOID nmg )\r\n{','void GLGaeaServer::SENDTOCLIENT ( DWORD dwClientID, LPVOID nmg )\n{\n\tif(GLServerBots::IsDetachedClientID(dwClientID))return;');
 t=once(t,'\tif ( pChar->m_bOffVend )\t\t\t\treturn;','\tif ( pChar->m_bOffVend || GLServerBots::GetInstance().IsOffline(pChar->m_dwGaeaID)) return;');
 t=once(t,'\tcase NET_MSG_GCTRL_REQ_AUTO_PILOT_SET:','\tcase NET_MSG_GCTRL_AUTOBOT_CONFIG:\n\tcase NET_MSG_GCTRL_OFFLINE_MODE_REQ:\n\tcase NET_MSG_GCTRL_FAKEAI_COMMAND:\n\tcase NET_MSG_GCTRL_REQ_AUTO_PILOT_SET:');
 t=once(t,'HRESULT GLGaeaServer::MsgProcess ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )\r\n{\r\n\tswitch ( nmg->nType )\r\n\t{',`HRESULT GLGaeaServer::MsgProcess ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
    if(!nmg)return E_INVALIDARG;
    switch ( nmg->nType )
    {
    case NET_MSG_GCTRL_OFFLINE_FIELD_DETACH:
    {
        if(nmg->dwSize!=sizeof(GLMSG::SNET_OFFLINE_AGENT_STATE))return E_INVALIDARG;
        const auto* update=reinterpret_cast<const GLMSG::SNET_OFFLINE_AGENT_STATE*>(nmg);
        PGLCHAR actor=GetChar(update->dwGaeaID);
        if(!actor||actor->m_dwUserID!=update->dwUserID||actor->m_dwCharID!=update->dwCharID)return E_FAIL;
        return GLServerBots::GetInstance().OnClientDisconnected(actor)?S_OK:E_FAIL;
    }`);
 t=once(t,'BOOL GLGaeaServer::ServerCtrlCharDropOutForced ( GLMSG::SNET_DROP_OUT_FORCED *pNetMsg )\r\n{\r\n\tPGLCHAR pPC = GetCharID ( pNetMsg->dwCharID );\r\n\tif ( !pPC )\t\t\t\t\t\t\treturn FALSE;','BOOL GLGaeaServer::ServerCtrlCharDropOutForced ( GLMSG::SNET_DROP_OUT_FORCED *pNetMsg )\n{\n\tPGLCHAR pPC = GetCharID ( pNetMsg->dwCharID );\n\tif ( !pPC ) return FALSE;\n\tGLServerBots::GetInstance().CancelOffline(pPC);');
 return t;
});
patch('Lib_Network\\s_CFieldServerMsg.cpp',t=>{
 if(t.includes('// Internal offline detach'))return t;
 return once(t,'\t\t\tDWORD dwClient = pMsg->dwClient;','\t\t\tDWORD dwClient = pMsg->dwClient;\n\t\t\t// Internal offline detach is accepted from the authenticated Agent connection only.\n\t\t\tif(nmg->nType==NET_MSG_GCTRL_OFFLINE_FIELD_DETACH && !m_pClientManager->IsAgentSlot(dwClient))return NET_ERROR;');
});
patch('Lib_Client\\G-Logic\\GLCharacter.cpp',t=>t.replace('\tif ( m_pAutoPilot )\r\n\t\tGLGameItemShopClient::GetInstance().FrameMove(fTime,fElapsedTime);\r\n\t\tm_pAutoPilot->FrameMove(fElapsedTime);','\tGLGameItemShopClient::GetInstance().FrameMove(fTime,fElapsedTime);\r\n\tif (m_pAutoPilot)m_pAutoPilot->FrameMove(fElapsedTime);'));
patch('Lib_Client\\G-Logic\\GLCharacterMsg.cpp',t=>{
 if(t.includes('case NET_MSG_GCTRL_LIVESHOP_CATALOG:'))return t;
 t=includes(t,'#include "stdafx.h"','#include "GLGameItemShopClient.h"\n#include "GLServerBotMsg.h"');
 return once(t,'\tcase NET_MSG_GCTRL_AUTOBOT_STATE:',`    case NET_MSG_GCTRL_LIVESHOP_CATALOG:
    case NET_MSG_GCTRL_LIVESHOP_QUOTE_FB:
    case NET_MSG_GCTRL_LIVESHOP_COMMIT_FB:
        return GLGameItemShopClient::GetInstance().MsgProcess(nmg);
    case NET_MSG_GCTRL_FAKEAI_FB:
    {
        if(nmg->dwSize!=sizeof(GLMSG::SNETPC_FAKEAI_FB))return E_INVALIDARG;
        const auto* fb=reinterpret_cast<const GLMSG::SNETPC_FAKEAI_FB*>(nmg);
        if(fb->version!=GLSERVERBOT_WIRE_VERSION||!memchr(fb->message,0,sizeof(fb->message)))return E_INVALIDARG;
        CInnerInterface::GetInstance().PrintMsgText(NS_UITEXTCOLOR::PALEGREEN,"%s",fb->message);return S_OK;
    }
    case NET_MSG_GCTRL_OFFLINE_MODE_FB:
    {
        if(nmg->dwSize!=sizeof(GLMSG::SNETPC_OFFLINE_MODE_FB))return E_INVALIDARG;
        const auto* fb=reinterpret_cast<const GLMSG::SNETPC_OFFLINE_MODE_FB*>(nmg);
        if(fb->version!=GLSERVERBOT_WIRE_VERSION||!memchr(fb->message,0,sizeof(fb->message)))return E_INVALIDARG;
        CInnerInterface::GetInstance().PrintMsgText(NS_UITEXTCOLOR::PALEGREEN,"%s",fb->message);return S_OK;
    }
\tcase NET_MSG_GCTRL_AUTOBOT_STATE:`);
});
patch('Lib_Client\\G-Logic\\GLAgentServer.h',t=>{
 t=includes(t,'#pragma once','#include "GLAgentOfflineState.h"');
 if(!t.includes('ReleaseOfflineSlot('))t=once(t,'\tHRESULT FrameMove ( float fTime, float fElapsedTime );','\tvoid ReleaseOfflineSlot(DWORD gaea);\n\tHRESULT FrameMove ( float fTime, float fElapsedTime );');
 if(!t.includes('IsDisconnectedClient(dwClientID)'))t=once(t,'inline void GLAgentServer::SENDTOCLIENT ( DWORD dwClientID, LPVOID nmg )\r\n{','inline void GLAgentServer::SENDTOCLIENT ( DWORD dwClientID, LPVOID nmg )\n{\n\tif(GLAgentOfflineState::IsDisconnectedClient(dwClientID))return;');
 return t;
});
patch('Lib_Client\\G-Logic\\GLAgentServer.cpp',t=>{
 if(t.includes('void GLAgentServer::ReleaseOfflineSlot'))return t;
 t=includes(t,'#include "stdafx.h"','#include "GLGameItemShopServer.h"\n#include "GLAgentOfflineState.h"');
 t=once(t,'\t//offline vend\r\n\tif ( pPChar->m_sPMarket.IsOpen() )','\tif(!bForce && GLAgentOfflineState::IsRetainedGaea(dwGaeaID))return E_FAIL;\n\tGLGameItemShopServer::GetInstance().OnDisconnect(dwGaeaID);\n\t//offline vend\n\tif ( pPChar->m_sPMarket.IsOpen() )');
 t=once(t,'\tm_FreePCGIDs.push_back ( dwGaeaID );','\tif(!GLAgentOfflineState::IsRetainedGaea(dwGaeaID))m_FreePCGIDs.push_back ( dwGaeaID );');
 t=once(t,'\t\t\tpChar->FrameMove ( fTime, fElapsedTime );','\t\t\tpChar->FrameMove ( fTime, fElapsedTime );\n\t\t\tGLGameItemShopServer::GetInstance().OnlineTick(pChar,fElapsedTime,!GLAgentOfflineState::IsRetainedGaea(i) && !pChar->m_bOffVend && m_pMsgServer && m_pMsgServer->IsSlotOnline(pChar->m_dwClientID));');
 t=once(t,'HRESULT GLAgentServer::FrameMove ( float fTime, float fElapsedTime )',`void GLAgentServer::ReleaseOfflineSlot(DWORD gaea)
{
    if(gaea>=m_dwMaxClient||m_PCArray[gaea])return;
    if(std::find(m_FreePCGIDs.begin(),m_FreePCGIDs.end(),gaea)==m_FreePCGIDs.end())m_FreePCGIDs.push_back(gaea);
}

HRESULT GLAgentServer::FrameMove ( float fTime, float fElapsedTime )`);
 return t;
});
patch('Lib_Client\\G-Logic\\GLAgentServerMsg.cpp',t=>{
 if(t.includes('case NET_MSG_GCTRL_LIVESHOP_OPEN:'))return t;
 t=includes(t,'#include "stdafx.h"','#include "GLGameItemShopServer.h"');
 return once(t,'HRESULT GLAgentServer::MsgProcess ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )\r\n{\r\n\tswitch ( nmg->nType )\r\n\t{',`HRESULT GLAgentServer::MsgProcess ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
    if(!nmg)return E_INVALIDARG;
    switch ( nmg->nType )
    {
    case NET_MSG_GCTRL_LIVESHOP_OPEN:
    case NET_MSG_GCTRL_LIVESHOP_QUOTE:
    case NET_MSG_GCTRL_LIVESHOP_COMMIT:
        return GLGameItemShopServer::GetInstance().MsgProcess(nmg,dwGaeaID);`);
});
patch('Lib_Network\\s_CAgentServerMsg.cpp',t=>{
 if(t.includes('// LiveSystems trusted Field updates'))return t;
 t=includes(t,'#include "stdafx.h"','#include "../Lib_Client/G-Logic/GLGameItemShopServer.h"\n#include "../Lib_Client/G-Logic/GLAgentOfflineState.h"\n#include "../Lib_Client/G-Logic/GLServerBotMsg.h"');
 const anchor='\tswitch (nmg->nType)\r\n\t{';
 let i=t.indexOf(anchor);if(i<0)throw Error('Agent switch anchor');
 t=t.slice(0,i)+t.slice(i).replace(anchor,`${anchor}
    // LiveSystems trusted Field updates use the paired Field transport slot.
    case NET_MSG_GCTRL_OFFLINE_AGENT_STATE:
    {
        const DWORD cap=(DWORD)m_pClientManager->GetMaxClient();
        if(dwClient<cap||dwClient>=cap*2||nmg->dwSize!=sizeof(GLMSG::SNET_OFFLINE_AGENT_STATE))return NET_ERROR;
        const auto* update=reinterpret_cast<const GLMSG::SNET_OFFLINE_AGENT_STATE*>(nmg);
        const DWORD client=dwClient-cap;
        if(update->mode==0)
        {
            GLAgentOfflineState::State previous;
            if(!GLAgentOfflineState::Get(update->dwGaeaID,previous)||previous.client!=client)return NET_ERROR;
            if(GLAgentOfflineState::Clear(update->dwGaeaID,update->dwUserID,update->dwCharID,previous)&&previous.disconnected)
            {
                PGLCHARAG actor=GLAgentServer::GetInstance().GetChar(update->dwGaeaID);
                if(actor&&actor->m_dwUserID==previous.user&&actor->m_dwCharID==previous.character)GLAgentServer::GetInstance().DropOutPC(previous.gaea,true);
                m_pClientManager->CloseClient(previous.client);m_pClientManager->CloseField(previous.client);
                DecreaseChannelUser(m_pClientManager->GetChannel(previous.client));
                GLAgentServer::GetInstance().ReleaseOfflineSlot(previous.gaea);
            }
        }
        else
        {
            PGLCHARAG actor=GLAgentServer::GetInstance().GetChar(update->dwGaeaID);
            if(!actor||actor->m_dwClientID!=client||actor->m_dwUserID!=update->dwUserID||actor->m_dwCharID!=update->dwCharID)return NET_ERROR;
            GLAgentOfflineState::State state;state.gaea=update->dwGaeaID;state.client=client;state.user=update->dwUserID;state.character=update->dwCharID;state.mode=update->mode;
            if(!GLAgentOfflineState::Arm(state))return NET_ERROR;
        }
        return NET_OK;
    }
    case NET_MSG_GCTRL_LIVESHOP_DB_RESULT: return NET_ERROR;
    case NET_MSG_GCTRL_LIVESHOP_OPEN:
    case NET_MSG_GCTRL_LIVESHOP_QUOTE:
    case NET_MSG_GCTRL_LIVESHOP_COMMIT:
        if(dwClient>=(DWORD)m_pClientManager->GetMaxClient())return NET_ERROR;
        GLAgentServer::GetInstance().MsgProcess(nmg,dwClient,dwGaeaID);return NET_OK;`);
 t=once(t,'\tif (nmg == NULL) return;\r\n\r\n\tswitch (nmg->nType)','\tif (nmg == NULL) return;\n\tif(dwClient==0 && nmg->nType==NET_MSG_GCTRL_LIVESHOP_DB_RESULT){GLGameItemShopServer::GetInstance().MsgDBResult(nmg);return;}\n\n\tswitch (nmg->nType)');
 return t;
});
patch('Lib_Network\\s_CAgentServer.cpp',t=>{
 if(t.includes('GLAgentOfflineState::MarkDisconnected'))return t;
 t=includes(t,'#include "stdafx.h"','#include "../Lib_Client/G-Logic/GLAgentOfflineState.h"\n#include "../Lib_Client/G-Logic/GLServerBotMsg.h"');
 t=once(t,'int CAgentServer::SendClient(DWORD dwClient, LPVOID pBuffer)\r\n{','int CAgentServer::SendClient(DWORD dwClient, LPVOID pBuffer)\n{\n\tif(GLAgentOfflineState::IsDisconnectedClient(dwClient))return NET_ERROR;');
 t=once(t,'\t\t\t\tif( pChar )\tbOffVend = pChar->m_bOffVend;',`                if(pChar)bOffVend=pChar->m_bOffVend;
                GLAgentOfflineState::State offline;
                if(pChar && GLAgentOfflineState::MarkDisconnected(dwGaeaID,offline))
                {
                    bOffVend=true;
                    GLMSG::SNET_OFFLINE_AGENT_STATE detach;
                    detach.nmg.nType=NET_MSG_GCTRL_OFFLINE_FIELD_DETACH;
                    detach.dwGaeaID=offline.gaea;detach.dwUserID=offline.user;detach.dwCharID=offline.character;detach.mode=offline.mode;
                    m_pClientManager->SendField(dwClient+(DWORD)m_nMaxClient,&detach);
                }`);
 t=once(t,'\t\t\t\t\tif( pChar->m_sPMarket.IsPremiumMarket() )','\t\t\t\t\tif( pChar->m_sPMarket.IsPremiumMarket() || GLAgentOfflineState::IsRetainedGaea(dwGaeaID))');
 return t;
});
console.log('Central Field, Agent and Client live systems integrated.');
