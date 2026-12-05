#include "stdafx.h"
#include "DbActionDungeon.h"
#include "../Lib_Network/s_CAgentServer.h"
#include "../Lib_Network/s_CCfg.h"
#include <sstream>
namespace
{
    struct Connection
    {
        SQLHENV env;SQLHDBC dbc;SQLHSTMT stmt;SQLLEN lengths[10];SQLUSMALLINT pos;
        Connection():env(SQL_NULL_HENV),dbc(SQL_NULL_HDBC),stmt(SQL_NULL_HSTMT),pos(0){memset(lengths,0,sizeof(lengths));}
        ~Connection(){if(stmt!=SQL_NULL_HSTMT)SQLFreeHandle(SQL_HANDLE_STMT,stmt);if(dbc!=SQL_NULL_HDBC){SQLDisconnect(dbc);SQLFreeHandle(SQL_HANDLE_DBC,dbc);}if(env!=SQL_NULL_HENV)SQLFreeHandle(SQL_HANDLE_ENV,env);}
        bool Open()
        {
            CCfg* c=CCfg::GetInstance();if(!c||!*c->GetShopOdbcName())return false;
            if(!SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_ENV,SQL_NULL_HANDLE,&env))||!SQL_SUCCEEDED(SQLSetEnvAttr(env,SQL_ATTR_ODBC_VERSION,(SQLPOINTER)SQL_OV_ODBC3,0))||!SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_DBC,env,&dbc)))return false;
            SQLSetConnectAttr(dbc,SQL_ATTR_LOGIN_TIMEOUT,(SQLPOINTER)(SQLULEN)5,0);
            if(!SQL_SUCCEEDED(SQLConnectA(dbc,(SQLCHAR*)c->GetShopOdbcName(),SQL_NTS,(SQLCHAR*)c->GetShopOdbcUser(),SQL_NTS,(SQLCHAR*)c->GetShopOdbcPass(),SQL_NTS))||!SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_STMT,dbc,&stmt)))return false;
            return SQL_SUCCEEDED(SQLSetStmtAttr(stmt,SQL_ATTR_QUERY_TIMEOUT,(SQLPOINTER)(SQLULEN)15,0));
        }
        bool Integer(DWORD& n){++pos;return pos<=10&&SQL_SUCCEEDED(SQLBindParameter(stmt,pos,SQL_PARAM_INPUT,SQL_C_ULONG,SQL_INTEGER,10,0,&n,0,&lengths[pos-1]));}
        bool Text(char* text,size_t cap){++pos;if(pos>10)return false;lengths[pos-1]=SQL_NTS;return SQL_SUCCEEDED(SQLBindParameter(stmt,pos,SQL_PARAM_INPUT,SQL_C_CHAR,SQL_VARCHAR,cap-1,0,text,cap,&lengths[pos-1]));}
        bool Read(SQLUSMALLINT col,DWORD& n){SQLINTEGER v=0;SQLLEN len=0;if(SQLGetData(stmt,col,SQL_C_SLONG,&v,sizeof(v),&len)!=SQL_SUCCESS||len==SQL_NULL_DATA||v<0)return false;n=(DWORD)v;return true;}
    };
}
int CDungeonDbAction::Execute(CServer* server)
{
    if(!server)return DB_ERROR;SDungeonDbResult out;out.job=m_request.job;out.room=m_request.room;out.operation=m_request.operation;
    char room[37];const GUID& g=m_request.room;
    sprintf_s(room,"%08lx-%04x-%04x-%02x%02x-%02x%02x%02x%02x%02x%02x",g.Data1,g.Data2,g.Data3,g.Data4[0],g.Data4[1],g.Data4[2],g.Data4[3],g.Data4[4],g.Data4[5],g.Data4[6],g.Data4[7]);
    std::ostringstream xml;xml<<"<members>";for(DWORD i=0;i<m_request.count&&i<JDungeon::MaxMembers;++i)xml<<"<m u=\""<<m_request.members[i].user<<"\" c=\""<<m_request.members[i].character<<"\"/>";xml<<"</members>";
    char roster[1024]={0};std::string data=xml.str();bool ok=data.size()<sizeof(roster);if(ok)memcpy(roster,data.c_str(),data.size()+1);
    Connection c;
    ok=ok&&c.Open()&&c.Integer(m_request.operation)&&c.Text(room,sizeof(room))&&c.Text(m_request.serverKey,sizeof(m_request.serverKey))&&
       c.Integer(m_request.dungeon)&&c.Integer(m_request.limit)&&c.Integer(m_request.reward)&&c.Integer(m_request.duration)&&c.Integer(m_request.user)&&c.Integer(m_request.character)&&c.Text(roster,sizeof(roster));
    if(ok)ok=SQL_SUCCEEDED(SQLExecDirectA(c.stmt,(SQLCHAR*)"{CALL dbo.JDungeon_Action(?,?,?,?,?,?,?,?,?,?)}",SQL_NTS))&&SQLFetch(c.stmt)==SQL_SUCCESS&&
       c.Read(1,out.result)&&c.Read(2,out.topup)&&c.Read(3,out.online)&&c.Read(4,out.used[0])&&c.Read(5,out.pending[0])&&c.Read(6,out.used[1])&&c.Read(7,out.pending[1]);
    if(!ok)out.result=JDungeon::Storage;
    static_cast<CAgentServer*>(server)->InsertMsg(0,&out);return ok?DB_OK:DB_ERROR;
}
