#include "stdafx.h"
#include "GLShopPresence.h"
#include "GLAgentServer.h"
#include "GLGaeaServer.h"
#include "../../Lib_Network/s_CCfg.h"
#include "../../Lib_Network/s_CDbAction.h"
#include "../../Lib_Engine/Core/NSRParam.h"
#include <objbase.h>
#include <map>
#include <vector>
#include <limits.h>
#include <set>
#include <cmath>
namespace GLShopPresence
{
namespace
{
 struct Less{bool operator()(const GUID& a,const GUID& b)const{return memcmp(&a,&b,sizeof(a))<0;}};
 bool Same(const GUID& a,const GUID& b){return memcmp(&a,&b,sizeof(a))==0;}
 bool Nonzero(const GUID& g){static const GUID zero={0};return !Same(g,zero);}
 enum State {Queued,Admitting,Admitted,Active,Releasing,Abandoned};
 struct Ticket{GUID id;DWORD role,client,user,character,gaea,state;void* payload;bool database;Ticket():payload(NULL),database(false),role(0),client(0),user(0),character(0),gaea(GAEAID_NULL),state(Queued){memset(&id,0,sizeof(id));}};
 struct Registry
 {
  CRITICAL_SECTION lock;GUID process;bool enabled[3],stopped[3];std::map<GUID,Ticket,Less> tickets;
  std::map<std::pair<DWORD,DWORD>,GUID> latest;std::set<std::pair<DWORD,DWORD> > failedSaves;
  std::map<DWORD,double> caps;double tick;
  Registry():tick(5){InitializeCriticalSection(&lock);memset(enabled,0,sizeof(enabled));memset(stopped,0,sizeof(stopped));memset(&process,0,sizeof(process));CoCreateGuid(&process);}
  ~Registry(){DeleteCriticalSection(&lock);}
 };
 Registry& Get(){static Registry value;return value;}
 struct Lock{Lock(){EnterCriticalSection(&Get().lock);}~Lock(){LeaveCriticalSection(&Get().lock);}};
 void GuidText(const GUID& g,char(&out)[37]){sprintf_s(out,"%08lx-%04x-%04x-%02x%02x-%02x%02x%02x%02x%02x%02x",g.Data1,g.Data2,g.Data3,g.Data4[0],g.Data4[1],g.Data4[2],g.Data4[3],g.Data4[4],g.Data4[5],g.Data4[6],g.Data4[7]);}
 struct Connection
 {
  SQLHENV env;SQLHDBC dbc;SQLHSTMT stmt;SQLLEN lengths[6];SQLUSMALLINT pos;
  Connection():env(SQL_NULL_HENV),dbc(SQL_NULL_HDBC),stmt(SQL_NULL_HSTMT),pos(0){memset(lengths,0,sizeof(lengths));}
  ~Connection(){if(stmt!=SQL_NULL_HSTMT)SQLFreeHandle(SQL_HANDLE_STMT,stmt);if(dbc!=SQL_NULL_HDBC){SQLDisconnect(dbc);SQLFreeHandle(SQL_HANDLE_DBC,dbc);}if(env!=SQL_NULL_HENV)SQLFreeHandle(SQL_HANDLE_ENV,env);}
  bool Open(){CCfg* c=CCfg::GetInstance();if(!c||!*c->GetShopOdbcName()||!SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_ENV,SQL_NULL_HANDLE,&env))||!SQL_SUCCEEDED(SQLSetEnvAttr(env,SQL_ATTR_ODBC_VERSION,(SQLPOINTER)SQL_OV_ODBC3,0))||!SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_DBC,env,&dbc)))return false;SQLSetConnectAttr(dbc,SQL_ATTR_LOGIN_TIMEOUT,(SQLPOINTER)(SQLULEN)5,0);return SQL_SUCCEEDED(SQLConnectA(dbc,(SQLCHAR*)c->GetShopOdbcName(),SQL_NTS,(SQLCHAR*)c->GetShopOdbcUser(),SQL_NTS,(SQLCHAR*)c->GetShopOdbcPass(),SQL_NTS))&&SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_STMT,dbc,&stmt))&&SQL_SUCCEEDED(SQLSetStmtAttr(stmt,SQL_ATTR_QUERY_TIMEOUT,(SQLPOINTER)(SQLULEN)15,0));}
  bool Number(DWORD& n){if(++pos>6)return false;return SQL_SUCCEEDED(SQLBindParameter(stmt,pos,SQL_PARAM_INPUT,SQL_C_ULONG,SQL_INTEGER,10,0,&n,0,&lengths[pos-1]));}
  bool Text(char* p,size_t size){if(++pos>6)return false;lengths[pos-1]=SQL_NTS;return SQL_SUCCEEDED(SQLBindParameter(stmt,pos,SQL_PARAM_INPUT,SQL_C_CHAR,SQL_VARCHAR,size-1,0,p,size,&lengths[pos-1]));}
  bool Reset(){pos=0;memset(lengths,0,sizeof(lengths));return SQL_SUCCEEDED(SQLFreeStmt(stmt,SQL_CLOSE))&&SQL_SUCCEEDED(SQLFreeStmt(stmt,SQL_RESET_PARAMS));}
  bool RunNoResult(const char* sql){const SQLRETURN r=SQLExecDirectA(stmt,(SQLCHAR*)sql,SQL_NTS);return SQL_SUCCEEDED(r)||r==SQL_NO_DATA;}
  bool Run(const char* call){SQLINTEGER result=-1;SQLLEN len=0;return SQL_SUCCEEDED(SQLExecDirectA(stmt,(SQLCHAR*)call,SQL_NTS))&&SQLFetch(stmt)==SQL_SUCCESS&&SQLGetData(stmt,1,SQL_C_SLONG,&result,sizeof(result),&len)==SQL_SUCCESS&&len!=SQL_NULL_DATA&&result==0;}
 };
 bool Database(Ticket ticket,bool admit)
 {
  Connection c;if(!c.Open())return false;char session[37],process[37];GuidText(ticket.id,session);GuidText(Get().process,process);
  if(admit)return c.Number(ticket.user)&&c.Number(ticket.character)&&c.Text(session,sizeof(session))&&c.Number(ticket.role)&&c.Text(process,sizeof(process))&&c.Run("{CALL dbo.LiveShop_PresenceAdmit(?,?,?,?,?)}");
  // Clean any orphaned rows for this same character+role left behind by earlier crashed/restarted processes
  // BEFORE calling LiveShop_PresenceRelease, so ChaOnline is accurately reconciled to 0 on logout.
  if(c.Number(ticket.character)&&c.Number(ticket.role)&&c.Text(process,sizeof(process)))
  {
   c.RunNoResult("DELETE FROM dbo.LiveShopPresence WHERE ChaNum=? AND Role=? AND ProcessID<>CONVERT(uniqueidentifier,?)");
  }
  if(!c.Reset())return false;
  return c.Number(ticket.character)&&c.Text(session,sizeof(session))&&c.Run("{CALL dbo.LiveShop_PresenceRelease(?,?)}");
 }
 void Erase(const GUID& id)
 {
  Registry& r=Get();auto t=r.tickets.find(id);if(t==r.tickets.end())return;
  auto key=std::make_pair(t->second.role,t->second.client);auto latest=r.latest.find(key);if(latest!=r.latest.end()&&Same(latest->second,id))r.latest.erase(latest);if(t->second.payload){if(t->second.role==Agent)delete static_cast<GLCHARAG_DATA*>(t->second.payload);else delete static_cast<SCHARDATA2*>(t->second.payload);t->second.payload=NULL;}r.tickets.erase(t);
 }
 bool Release(const GUID& id)
 {
  Ticket ticket;bool hadFailedSave=false;
  {Lock lock;auto i=Get().tickets.find(id);if(i==Get().tickets.end())return true;ticket=i->second;auto key=std::make_pair(ticket.user,ticket.character);if(ticket.role==Field&&Get().failedSaves.count(key)){hadFailedSave=true;Get().failedSaves.erase(key);}}
  if(hadFailedSave)CDebugSet::ToLogFile("[SHOP_PRESENCE] releasing presence after SaveCharacter failure user=%lu char=%lu to avoid permanent stuck session",ticket.user,ticket.character);
  if(ticket.database&&!Database(ticket,false))return false;{Lock lock;Erase(id);}return true;
 }
 class ReleaseJob:public CDbAction
 {
  GUID m_id;
 public:explicit ReleaseJob(const GUID& id):m_id(id){}
  virtual int Execute(CServer*){for(int i=0;i<3;++i)if(Release(m_id))return DB_OK;CDebugSet::ToLogFile("[SHOP_PRESENCE] release retained after SQL/save failure; gifts stay blocked");return DB_ERROR;}
 };
 class ShutdownJob:public CDbAction
 {
  DWORD role;
 public:explicit ShutdownJob(DWORD value):role(value){}
  virtual int Execute(CServer*)
  {
   std::vector<GUID> ids;{Lock lock;for(auto i=Get().tickets.begin();i!=Get().tickets.end();++i)if(i->second.role==role){i->second.state=Releasing;ids.push_back(i->first);}}
   int result=DB_OK;for(size_t n=0;n<ids.size();++n){bool released=false;for(int attempt=0;attempt<3&&!released;++attempt)released=Release(ids[n]);if(!released)result=DB_ERROR;}
   if(result!=DB_OK)CDebugSet::ToLogFile("[SHOP_PRESENCE] stopped role retained uncertain tokens; review before clearing");return result;
  }
 };
 void QueueRelease(const GUID& id){COdbcManager::GetInstance()->AddJob(new ReleaseJob(id));}
}
void Restart(DWORD role){if(!role||role>Field)return;Lock lock;Get().stopped[role]=false;if(role==Agent){Get().caps.clear();Get().tick=5;}}
void ClearStaleOnStartup(DWORD role)
{
 if(!role||role>Field)return;
 Connection c;if(!c.Open())return;
 char process[37];GuidText(Get().process,process);
 if(role==Agent)
 {
  // Agent startup logs out all users in the server group, so any pre-existing LiveShopPresence
  // rows from previous Agent/Field processes are orphaned and must be purged immediately.
  if(c.Text(process,sizeof(process))&&c.RunNoResult("DELETE FROM dbo.LiveShopPresence WHERE ProcessID<>CONVERT(uniqueidentifier,?)"))
   CDebugSet::ToLogFile("[SHOP_PRESENCE] cleared stale LiveShopPresence rows on Agent startup");
 }
}
void QueueShutdown(DWORD role){if(!role||role>Field)return;{Lock lock;Get().stopped[role]=true;}COdbcManager::GetInstance()->AddJob(new ShutdownJob(role));}
void Enable(DWORD role){if(role<=Field&&role){Lock lock;Get().enabled[role]=true;}}
bool Required(DWORD role){if(role>Field||!role)return false;Lock lock;return Get().enabled[role];}
GUID Begin(DWORD role,DWORD client,DWORD user,DWORD character)
{
 GUID zero={0};if(!role||role>Field)return zero;if(!user||user>INT_MAX||!character||character>INT_MAX)return zero;
 Ticket ticket;ticket.role=role;ticket.client=client;ticket.user=user;ticket.character=character;if(FAILED(CoCreateGuid(&ticket.id)))return zero;
 Lock lock;Registry& r=Get();if(r.stopped[role]||r.tickets.size()>=10000)return zero;r.tickets[ticket.id]=ticket;r.latest[std::make_pair(role,client)]=ticket.id;return ticket.id;
}
bool LoadAdmit(const GUID& id,bool* owned)
{
 if(owned)*owned=false;if(!Nonzero(id))return !Required(Agent)&&!Required(Field);
 Ticket ticket;{Lock lock;Registry& r=Get();auto i=r.tickets.find(id);if(i==r.tickets.end()||i->second.state!=Queued)return false;
 auto l=r.latest.find(std::make_pair(i->second.role,i->second.client));if(l==r.latest.end()||!Same(l->second,id)){Erase(id);return false;}i->second.state=Admitting;ticket=i->second;if(owned)*owned=true;}
 bool needsDatabase=Required(ticket.role);{Lock lock;auto i=Get().tickets.find(id);if(i!=Get().tickets.end())i->second.database=needsDatabase;}bool success=!needsDatabase||Database(ticket,true),current=false;
 {Lock lock;Registry& r=Get();auto i=r.tickets.find(id);if(i!=r.tickets.end()){auto l=r.latest.find(std::make_pair(ticket.role,ticket.client));current=i->second.state==Admitting&&l!=r.latest.end()&&Same(l->second,id);if(success&&current){i->second.state=Admitted;i->second.database=needsDatabase;}else if(!success){i->second.state=Releasing;i->second.database=needsDatabase;}}}
 if(success&&!current){if(!needsDatabase||Database(ticket,false)){Lock lock;Erase(id);}}if(!success)CDebugSet::ToLogFile("[SHOP_PRESENCE] admission denied user=%lu character=%lu role=%lu",ticket.user,ticket.character,ticket.role);return success&&current;
}
void LoadRelease(const GUID& id){if(Nonzero(id))Release(id);}
bool StorePayload(const GUID& id,void* payload)
{
 if(!payload)return false;Lock lock;auto i=Get().tickets.find(id);if(i==Get().tickets.end()||i->second.state!=Admitted||i->second.payload)return false;i->second.payload=payload;return true;
}
void* TakePayload(const GUID& id,DWORD role,DWORD client)
{
 Lock lock;auto i=Get().tickets.find(id);if(i==Get().tickets.end()||i->second.state!=Admitted||i->second.role!=role||i->second.client!=client)return NULL;void* payload=i->second.payload;i->second.payload=NULL;return payload;
}
bool Accept(DWORD role,const GUID& id,DWORD client,DWORD user,DWORD character)
{
 Lock lock;Registry& r=Get();auto i=r.tickets.find(id);auto l=r.latest.find(std::make_pair(role,client));
 if(r.stopped[role]||i==r.tickets.end()||l==r.latest.end()||!Same(l->second,id)||i->second.state!=Admitted||i->second.role!=role||i->second.client!=client||i->second.user!=user||i->second.character!=character)return false;i->second.state=Active;return true;
}
bool HasPermit(DWORD role,DWORD client,DWORD user,DWORD character)
{
 if(!Required(role))return true;Lock lock;if(Get().stopped[role])return false;for(auto i=Get().tickets.begin();i!=Get().tickets.end();++i){const Ticket& t=i->second;if(t.state==Active&&t.role==role&&t.client==client&&t.user==user&&t.character==character&&t.database){auto latest=Get().latest.find(std::make_pair(role,client));if(latest!=Get().latest.end()&&Same(latest->second,t.id))return true;}}return false;
}
void Bind(const GUID& id,DWORD gaea){Lock lock;auto i=Get().tickets.find(id);if(i!=Get().tickets.end()&&i->second.state==Active)i->second.gaea=gaea;}
void Abandon(const GUID& id)
{
 bool release=false;{Lock lock;auto i=Get().tickets.find(id);if(i==Get().tickets.end())return;if(i->second.state==Queued){Erase(id);return;}if(i->second.state==Admitting){i->second.state=Abandoned;return;}if(i->second.state!=Releasing){i->second.state=Releasing;release=true;}}
 if(release)QueueRelease(id);
}
void ReleaseActor(DWORD role,DWORD user,DWORD character,DWORD gaea)
{
 std::vector<GUID> ids;{Lock lock;for(auto i=Get().tickets.begin();i!=Get().tickets.end();++i){Ticket& t=i->second;if(t.state==Active&&t.role==role&&t.user==user&&t.character==character&&t.gaea==gaea){t.state=Releasing;ids.push_back(t.id);}}}
 for(size_t i=0;i<ids.size();++i)QueueRelease(ids[i]);
}
void SaveResult(DWORD user,DWORD character,bool success){Lock lock;auto key=std::make_pair(user,character);if(success)Get().failedSaves.erase(key);else Get().failedSaves.insert(key);}
void AgentTick(float elapsed)
{
 if(!Required(Agent))return;Registry& r=Get();if(!std::isfinite(elapsed)||elapsed<0||elapsed>60)elapsed=0;r.tick+=elapsed;for(auto i=r.caps.begin();i!=r.caps.end();++i)i->second+=elapsed;if(r.tick<5)return;r.tick=0;
 CCfg* cfg=CCfg::GetInstance();F_SERVER_INFO* fields=cfg->GetFieldServerArray();if(!fields)return;
 // CCfg stores the highest inclusive Field ID, not a count: Field0 alone is 0.
 const int channels=(std::max)(0,(std::min)(cfg->GetServerChannelNumber(),(int)MAX_CHANNEL_NUMBER));
 const int count=(std::max)(0,(std::min)(cfg->GetMaxFieldNumber(),(int)FIELDSERVER_MAX-1)+1);
 std::set<DWORD> configured;
 for(int channel=0;channel<channels;++channel)for(int field=0;field<count;++field)if(fields[channel*FIELDSERVER_MAX+field].IsValid())
 {
  const DWORD slot=channel*FIELDSERVER_MAX+field;configured.insert(slot);
  if(r.caps.find(slot)==r.caps.end())
  {r.caps[slot]=1000;CDebugSet::ToLogFile("[SHOP_GIFT] field_probe channel=%d field=%d slot=%lu",channel,field,slot);}
  SShopFieldCapability message;message.process=r.process;GLAgentServer::GetInstance().SENDTOFIELDSVR(channel,field,&message);
 }
 // Removing a disabled Field must also remove its old readiness requirement.
 for(auto i=r.caps.begin();i!=r.caps.end();)
  if(configured.find(i->first)==configured.end())i=r.caps.erase(i);else ++i;
}
bool FieldsReady(){Registry& r=Get();if(r.caps.empty())return false;for(auto i=r.caps.begin();i!=r.caps.end();++i)if(i->second>15)return false;return true;}
bool FieldCapability(NET_MSG_GENERIC* message)
{
 if(!message||message->nType!=NET_MSG_GCTRL_SHOP_CAP_REQUEST||message->dwSize!=sizeof(SShopFieldCapability))return false;
 SShopFieldCapability out=*(SShopFieldCapability*)message;if(out.version!=Protocol||!Nonzero(out.process))return false;out.nmg.nType=NET_MSG_GCTRL_SHOP_CAP_FB;out.ready=Required(Field)?1:0;GLGaeaServer::GetInstance().SENDTOAGENT(&out);return true;
}
bool AgentCapability(NET_MSG_GENERIC* message,DWORD slot)
{
 if(!message||message->nType!=NET_MSG_GCTRL_SHOP_CAP_FB||message->dwSize!=sizeof(SShopFieldCapability)||slot>=NET_RESERVED_SLOT||slot==NET_RESERVED_SESSION)return false;
 const auto& in=*(SShopFieldCapability*)message;Registry& r=Get();auto i=r.caps.find(slot);if(in.version!=Protocol||!Same(in.process,r.process)||i==r.caps.end()||in.ready!=1)return false;const bool recovered=i->second>15;i->second=0;if(recovered)CDebugSet::ToLogFile("[SHOP_GIFT] field_ready slot=%lu",slot);return true;
}
}
