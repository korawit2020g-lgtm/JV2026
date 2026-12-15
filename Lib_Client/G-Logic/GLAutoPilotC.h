#pragma once
#include "./GLAutoPilot.h"
#include "./GLAutoPilotMsg.h"
#include <map>
class GLCharacter;
struct NET_MSG_GENERIC;
class GLAutoPilotC:public GLAutoPilot {
public:
 GLCharacter* m_pChar;STARGETID m_sTargetID;BOOL m_bValidTarget;SNATIVEID m_sSkillRun;
 GLAutoPilotConfig m_config;
 GLAutoPilotC(GLCharacter*);virtual ~GLAutoPilotC();
 void Reset() override;void FrameMove(float) override;void Set(BOOL,float);
 void Configure(BOOL,const GLAutoPilotConfig&);void QueryState();
 SNATIVEID NextSkill(bool support,SNATIVEID current);
 void NextItemSlot(bool pet,GLAutoPilotConfig& config);
 DWORD RemainingSeconds()const;DWORD LastResult()const{return m_result;} ULONGLONG StateTick()const{return m_stateTick;}
 bool IsFollowing()const{return m_following;}
 void BlockTarget(DWORD dwGaeaID, DWORD dwDurationMs = 6000);
 bool IsTargetBlocked(DWORD dwGaeaID) const;
 void ClearBlockedTargets();
 bool ConsumeDetour(D3DXVECTOR3& outPos);
 void NotifyObstacleBlocked();
 void TickTargetTracking(float elapsed, bool bQuestHunt);
 void MsgProcess(NET_MSG_GENERIC*);void MsgAutoPilotSetFb(NET_MSG_GENERIC*);void MsgAutoPilotResetFb(NET_MSG_GENERIC*);
private:
 void PruneBlockedTargets();
 DWORD m_remaining,m_result;ULONGLONG m_stateTick;float m_supportTimer,m_followTimer;bool m_following;
 std::map<DWORD, ULONGLONG> m_blockedTargets;
 DWORD m_dwTrackedTargetID;
 D3DXVECTOR3 m_vLastCheckPos;
 float m_fStuckCheckTimer;
 float m_fStuckDuration;
 float m_fLastTargetDist;
 int m_nDetourSide;
 bool m_bDetourIssued;
 bool m_bDetourPending;
 D3DXVECTOR3 m_vDetourPos;
};
