#pragma once
#include "./GLAutoPilot.h"
#include "./GLAutoPilotMsg.h"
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
 void MsgProcess(NET_MSG_GENERIC*);void MsgAutoPilotSetFb(NET_MSG_GENERIC*);void MsgAutoPilotResetFb(NET_MSG_GENERIC*);
private:
 DWORD m_remaining,m_result;ULONGLONG m_stateTick;float m_supportTimer,m_followTimer;bool m_following;
};
