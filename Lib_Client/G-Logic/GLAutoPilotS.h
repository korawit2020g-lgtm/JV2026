/*!
 * \file GLAutoPilotS.h
 *
 * \author Juver
 * \date 2022/04/21
 *
 * 
 */

#ifndef GLAUTOPILOTS_H_INCLUDED__
#define GLAUTOPILOTS_H_INCLUDED__

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "./GLAutoPilot.h"
#include "./GLAutoPilotMsg.h"
#include "./GLAutoPilotQuota.h"

// Only the hosting Field/emulator supplies this mode; it is never a packet flag.
namespace GLAutoBotQuota {
inline Result OpenForServerMode(Account& quota,const std::string& runtimeRoot,DWORD user,bool emulatorMode) {
 if(!emulatorMode)return quota.Open(runtimeRoot,user);
 if(runtimeRoot.empty())return IoFailure;
 std::string root=runtimeRoot;if(root.back()!='\\'&&root.back()!='/')root+='\\';
 const std::string cache=root+"Cache",demo=cache+"\\EmulatorQuota";
 const std::string directories[]={cache,demo};
 for(int i=0;i<2;++i){
  if(!CreateDirectoryA(directories[i].c_str(),NULL)&&GetLastError()!=ERROR_ALREADY_EXISTS)return IoFailure;
  const DWORD attributes=GetFileAttributesA(directories[i].c_str());
  if(attributes==INVALID_FILE_ATTRIBUTES||!(attributes&FILE_ATTRIBUTE_DIRECTORY))return IoFailure;
 }
 // One local demo account, isolated from every real account's usage/lock files.
 return quota.Open(demo,1);
}
}
class GLChar;
struct NET_MSG_GENERIC;

class GLAutoPilotS : public GLAutoPilot
{
public:
	GLAutoPilotS(GLChar* pChar);
	virtual ~GLAutoPilotS();

public:
	GLChar* m_pChar;
	GLAutoPilotConfig m_config;
	GLAutoBotQuota::Account m_quota;
	bool m_serverControlled, m_offlineHunt, m_pvp;
	ULONGLONG m_lastTick;
	DWORD m_notifyMilliseconds, m_itemMilliseconds;

public:
	void Reset() override;
	void FrameMove(float elapsed) override;
	void SetServerControlled(bool enabled, bool pvp, float radius);
	bool IsServerControlled() const { return m_serverControlled; }
	bool CanContinueOfflineHunt() const;
	bool EnsureQuotaForOfflineAutoQuest();
	bool AddBonusTimeSeconds(DWORD seconds, DWORD& outRemainingSeconds);
	void SetOfflineHunt(bool enabled);
	void StopForOfflineAFK();
	void MsgAutoBotConfig(NET_MSG_GENERIC* message);
	void SendState(DWORD result=GLAUTOBOT_OK);
	bool ValidateConfig(const GLAutoPilotConfig& config) const;
	void UpdateItems();

public:
	void MsgProcess( NET_MSG_GENERIC* nmg );
	void MsgAutoPilotSet( NET_MSG_GENERIC* nmg );
	void MsgAutoPilotReset( NET_MSG_GENERIC* nmg );

};

#endif // GLAUTOPILOTS_H_INCLUDED__
