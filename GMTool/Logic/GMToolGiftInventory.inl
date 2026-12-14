#include "GMToolGiftInventory.h"
#include <limits.h>
namespace
{
    int GMGiftInventorySave(CGMToolOdbcConn* database,DWORD user,DWORD character,DWORD& revision,const BYTE* image,DWORD size)
    {
        if(!database||!user||user>INT_MAX||!character||character>INT_MAX||revision>=INT_MAX||!image||size<12||size>1048576)return DB_ERROR;
        ODBC_STMT* connection=database->GetConnection();if(!connection)return DB_ERROR;
        SQLINTEGER uid=(SQLINTEGER)user,cid=(SQLINTEGER)character,expected=(SQLINTEGER)revision;
        SQLLEN lengths[4]={(SQLLEN)size,0,0,0};int result=DB_ERROR;
        const char* sql="UPDATE dbo.ChaInfo WITH(UPDLOCK,HOLDLOCK) SET ChaInven=?,InventoryRevision=InventoryRevision+1 "
            "WHERE UserNum=? AND ChaNum=? AND InventoryRevision=? AND ChaOnline=0 "
            "AND NOT EXISTS(SELECT 1 FROM dbo.LiveShopPresence WITH(UPDLOCK,HOLDLOCK) WHERE ChaNum=dbo.ChaInfo.ChaNum)";
        bool sqlFailed=false;
        if(SQL_SUCCEEDED(SQLPrepareA(connection->hStmt,(SQLCHAR*)sql,SQL_NTS))&&
            SQL_SUCCEEDED(SQLBindParameter(connection->hStmt,1,SQL_PARAM_INPUT,SQL_C_BINARY,SQL_LONGVARBINARY,size,0,(SQLPOINTER)image,size,&lengths[0]))&&
            SQL_SUCCEEDED(SQLBindParameter(connection->hStmt,2,SQL_PARAM_INPUT,SQL_C_SLONG,SQL_INTEGER,10,0,&uid,0,&lengths[1]))&&
            SQL_SUCCEEDED(SQLBindParameter(connection->hStmt,3,SQL_PARAM_INPUT,SQL_C_SLONG,SQL_INTEGER,10,0,&cid,0,&lengths[2]))&&
            SQL_SUCCEEDED(SQLBindParameter(connection->hStmt,4,SQL_PARAM_INPUT,SQL_C_SLONG,SQL_INTEGER,10,0,&expected,0,&lengths[3])))
        {
            const SQLRETURN executed=SQLExecute(connection->hStmt);
            SQLLEN affected=0;
            if(executed==SQL_NO_DATA)result=GMTOOL_INVENTORY_STALE;
            else if(SQL_SUCCEEDED(executed)&&SQL_SUCCEEDED(SQLRowCount(connection->hStmt,&affected)))
            {
                if(affected==1){++revision;result=DB_OK;}
                else if(affected==0)result=GMTOOL_INVENTORY_STALE;
            }
            else
            {
                sqlFailed=true;
                GMTOOL_LOGS::LogSqlError("GMGiftInventorySave SQL failed (char %u): %s",character,database->GetErrorString(connection->hStmt).GetString());
            }
        }
        else
        {
            sqlFailed=true;
            GMTOOL_LOGS::LogSqlError("GMGiftInventorySave prepare/bind failed (char %u): %s",character,database->GetErrorString(connection->hStmt).GetString());
        }
        database->FreeConnection(connection);

        if(result==GMTOOL_INVENTORY_STALE&&!sqlFailed)
        {
            ODBC_STMT* diag=database->GetConnection();
            if(diag)
            {
                char diagSql[512]={0};
                _snprintf(diagSql,sizeof(diagSql)-1,
                    "SELECT ChaOnline, InventoryRevision, "
                    "CASE WHEN OBJECT_ID(N'dbo.LiveShopPresence',N'U') IS NOT NULL "
                    "THEN (SELECT COUNT(*) FROM dbo.LiveShopPresence WITH(NOLOCK) WHERE ChaNum=dbo.ChaInfo.ChaNum) ELSE 0 END "
                    "FROM dbo.ChaInfo WITH(NOLOCK) WHERE UserNum=%u AND ChaNum=%u",user,character);
                const SQLRETURN dr=::SQLExecDirectA(diag->hStmt,(SQLCHAR*)diagSql,SQL_NTS);
                if(SQL_SUCCEEDED(dr)&&::SQLFetch(diag->hStmt)==SQL_SUCCESS)
                {
                    SQLINTEGER chaOnline=0,dbRev=0,presenceCount=0;
                    SQLLEN cb1=0,cb2=0,cb3=0;
                    ::SQLGetData(diag->hStmt,1,SQL_C_SLONG,&chaOnline,sizeof(chaOnline),&cb1);
                    ::SQLGetData(diag->hStmt,2,SQL_C_SLONG,&dbRev,sizeof(dbRev),&cb2);
                    ::SQLGetData(diag->hStmt,3,SQL_C_SLONG,&presenceCount,sizeof(presenceCount),&cb3);
                    if(chaOnline!=0)
                    {
                        result=GMTOOL_CHAR_ONLINE;
                        GMTOOL_LOGS::LogError("Inventory save blocked: char %u has ChaOnline=%d (presence=%d, rev=%d).",character,(int)chaOnline,(int)presenceCount,(int)dbRev);
                    }
                    else if(presenceCount>0)
                    {
                        result=GMTOOL_SESSION_STUCK;
                        GMTOOL_LOGS::LogError("Inventory save blocked: char %u has %d stuck LiveShopPresence row(s) (ChaOnline=0, rev=%d).",character,(int)presenceCount,(int)dbRev);
                    }
                    else
                    {
                        GMTOOL_LOGS::LogError("Inventory save blocked: char %u revision mismatch (loaded=%u, db=%d).",character,revision,(int)dbRev);
                    }
                }
                else
                {
                    GMTOOL_LOGS::LogError("Inventory save blocked: char %u is online, has an active session, or revision %u is stale.",character,revision);
                }
                database->FreeConnection(diag);
            }
        }
        return result;
    }
}
