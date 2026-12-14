#pragma once
#include "../../Lib_Network/s_NetGlobal.h"
namespace GLShopPresence
{
 enum { Agent=1,Field=2,Protocol=2 };
 void Enable(DWORD role);bool Required(DWORD role);
 void Restart(DWORD role);void QueueShutdown(DWORD role);
 void ClearStaleOnStartup(DWORD role);
 GUID Begin(DWORD role,DWORD client,DWORD user,DWORD character);
 bool StorePayload(const GUID&,void*);void* TakePayload(const GUID&,DWORD role,DWORD client);
 bool LoadAdmit(const GUID&,bool* owned=NULL);void LoadRelease(const GUID&); // DB worker only
 bool Accept(DWORD role,const GUID&,DWORD client,DWORD user,DWORD character);
 bool HasPermit(DWORD role,DWORD client,DWORD user,DWORD character);
 void Bind(const GUID&,DWORD gaea);void Abandon(const GUID&);
 void ReleaseActor(DWORD role,DWORD user,DWORD character,DWORD gaea);
 void SaveResult(DWORD user,DWORD character,bool success); // FIFO DB worker
 void AgentTick(float elapsed);bool FieldsReady();
 bool FieldCapability(NET_MSG_GENERIC*);bool AgentCapability(NET_MSG_GENERIC*,DWORD slot);
 struct LoadScope
 {
  GUID token;bool owned,valid,handed;explicit LoadScope(const GUID& t):token(t),owned(false),valid(LoadAdmit(t,&owned)),handed(false){}
  ~LoadScope(){if(owned&&!handed)LoadRelease(token);}void Handoff(){handed=true;}
 };
 struct MainScope
 {
  GUID token;bool kept;explicit MainScope(const GUID& t):token(t),kept(false){}
  ~MainScope(){if(!kept)Abandon(token);}void Keep(DWORD gaea){Bind(token,gaea);kept=true;}
 };
}
#pragma pack(push,1)
struct SShopFieldCapability
{
 NET_MSG_GENERIC nmg;DWORD version,ready;GUID process;
 SShopFieldCapability():version(GLShopPresence::Protocol),ready(0){nmg.dwSize=sizeof(*this);nmg.nType=NET_MSG_GCTRL_SHOP_CAP_REQUEST;memset(&process,0,sizeof(process));}
};
#pragma pack(pop)
