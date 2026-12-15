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
    if(m_request.operation==JDungeon::DbReset)
    {
        // Atomic daily dungeon entry reset for a single user (zero schema migration required).
        // Resets today's finished/timed-out runs by shifting DayKey to '19700101'; party runs are
        // cloned for this user so party mates are unaffected and unclaimed rewards stay intact.
        static const char* const kResetSql =
            "SET NOCOUNT ON;SET XACT_ABORT ON;"
            "DECLARE @User int=?,@Character int=?,@Dungeon int=?;"
            "DECLARE @Result int,@Lock int,@Now datetime,@Day char(8),@Cash int,@Online int;"
            "SELECT @Result=0,@Now=GETUTCDATE(),@Cash=0,@Online=0;"
            "SET @Day=CONVERT(char(8),DATEADD(hour,7,@Now),112);"
            "IF @User<=0 OR @Character<=0 OR @Dungeon NOT IN(0,1,2) BEGIN SET @Result=2;GOTO Resp; END;"
            "IF NOT EXISTS(SELECT 1 FROM dbo.LiveShopCharacter WHERE ChaNum=@Character AND UserNum=@User AND ChaDeleted=0) BEGIN SET @Result=12;GOTO Resp; END;"
            "BEGIN TRY BEGIN TRAN;"
            "EXEC @Lock=sys.sp_getapplock @Resource='JDungeon_Action_v1',@LockMode='Exclusive',@LockOwner='Transaction',@LockTimeout=5000;"
            "IF @Lock<0 BEGIN SET @Result=7;GOTO Fin; END;"
            "UPDATE dbo.JDungeonRun SET State=3 WHERE State=0 AND ExpiresAt<@Now;"
            "UPDATE dbo.JDungeonRun SET State=4 WHERE State=1 AND ExpiresAt<@Now;"
            "DECLARE @Runs TABLE(RunID uniqueidentifier NOT NULL PRIMARY KEY,MemberCount int NOT NULL);"
            "INSERT @Runs(RunID,MemberCount) "
            "SELECT r.RunID,(SELECT COUNT(*) FROM dbo.JDungeonMember m2 WHERE m2.RunID=r.RunID) "
            "FROM dbo.JDungeonRun r JOIN dbo.JDungeonMember m ON m.RunID=r.RunID "
            "WHERE m.UserNum=@User AND r.DayKey=@Day AND r.State IN(2,4) AND (@Dungeon=0 OR r.DungeonID=@Dungeon);"
            "UPDATE r SET DayKey='19700101' FROM dbo.JDungeonRun r JOIN @Runs t ON t.RunID=r.RunID WHERE t.MemberCount=1;"
            "DECLARE @OldRun uniqueidentifier,@NewRun uniqueidentifier;"
            "DECLARE cur CURSOR LOCAL FAST_FORWARD FOR SELECT RunID FROM @Runs WHERE MemberCount>1;"
            "OPEN cur; FETCH NEXT FROM cur INTO @OldRun;"
            "WHILE @@FETCH_STATUS=0 BEGIN "
            " SET @NewRun=NEWID();"
            " INSERT dbo.JDungeonRun(RunID,ServerKey,DungeonID,DayKey,State,CreatedAt,ExpiresAt,CompletedAt) "
            " SELECT @NewRun,ServerKey,DungeonID,'19700101',State,CreatedAt,ExpiresAt,CompletedAt FROM dbo.JDungeonRun WHERE RunID=@OldRun;"
            " UPDATE dbo.JDungeonMember SET RunID=@NewRun WHERE RunID=@OldRun AND UserNum=@User;"
            " FETCH NEXT FROM cur INTO @OldRun;"
            "END; CLOSE cur; DEALLOCATE cur;"
            "Fin: IF @Result=0 COMMIT TRAN ELSE ROLLBACK TRAN;"
            "END TRY BEGIN CATCH IF @@TRANCOUNT>0 ROLLBACK TRAN; SET @Result=7; END CATCH;"
            "Resp: SELECT @Cash=CASE WHEN UserPoint>=0 THEN UserPoint ELSE 0 END,@Online=CASE WHEN UserPoint2>=0 THEN UserPoint2 ELSE 0 END FROM dbo.LiveShopUser WHERE UserNum=@User;"
            "SELECT @Result Result,@Cash Topup,@Online Online,"
            "(SELECT COUNT(*) FROM dbo.JDungeonMember m JOIN dbo.JDungeonRun r ON r.RunID=m.RunID WHERE m.UserNum=@User AND r.DungeonID=1 AND r.DayKey=@Day AND r.State<>3) Used1,"
            "(SELECT COUNT(*) FROM dbo.JDungeonMember m JOIN dbo.JDungeonRun r ON r.RunID=m.RunID WHERE m.UserNum=@User AND m.ChaNum=@Character AND r.DungeonID=1 AND r.State=2 AND m.ClaimedAt IS NULL) Pending1,"
            "(SELECT COUNT(*) FROM dbo.JDungeonMember m JOIN dbo.JDungeonRun r ON r.RunID=m.RunID WHERE m.UserNum=@User AND r.DungeonID=2 AND r.DayKey=@Day AND r.State<>3) Used2,"
            "(SELECT COUNT(*) FROM dbo.JDungeonMember m JOIN dbo.JDungeonRun r ON r.RunID=m.RunID WHERE m.UserNum=@User AND m.ChaNum=@Character AND r.DungeonID=2 AND r.State=2 AND m.ClaimedAt IS NULL) Pending2;";
        ok=c.Open()&&c.Integer(m_request.user)&&c.Integer(m_request.character)&&c.Integer(m_request.dungeon);
        if(ok)ok=SQL_SUCCEEDED(SQLExecDirectA(c.stmt,(SQLCHAR*)kResetSql,SQL_NTS))&&SQLFetch(c.stmt)==SQL_SUCCESS&&
           c.Read(1,out.result)&&c.Read(2,out.topup)&&c.Read(3,out.online)&&c.Read(4,out.used[0])&&c.Read(5,out.pending[0])&&c.Read(6,out.used[1])&&c.Read(7,out.pending[1]);
    }
    else
    {
        ok=ok&&c.Open()&&c.Integer(m_request.operation)&&c.Text(room,sizeof(room))&&c.Text(m_request.serverKey,sizeof(m_request.serverKey))&&
           c.Integer(m_request.dungeon)&&c.Integer(m_request.limit)&&c.Integer(m_request.reward)&&c.Integer(m_request.duration)&&c.Integer(m_request.user)&&c.Integer(m_request.character)&&c.Text(roster,sizeof(roster));
        if(ok)ok=SQL_SUCCEEDED(SQLExecDirectA(c.stmt,(SQLCHAR*)"{CALL dbo.JDungeon_Action(?,?,?,?,?,?,?,?,?,?)}",SQL_NTS))&&SQLFetch(c.stmt)==SQL_SUCCESS&&
           c.Read(1,out.result)&&c.Read(2,out.topup)&&c.Read(3,out.online)&&c.Read(4,out.used[0])&&c.Read(5,out.pending[0])&&c.Read(6,out.used[1])&&c.Read(7,out.pending[1]);
    }
    if(!ok)out.result=JDungeon::Storage;
    static_cast<CAgentServer*>(server)->InsertMsg(0,&out);return ok?DB_OK:DB_ERROR;
}
