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
            "WHERE UserNum=? AND ChaNum=? AND InventoryRevision=? AND ChaDeleted=0 AND ChaOnline=0 "
            "AND NOT EXISTS(SELECT 1 FROM dbo.LiveShopPresence WITH(UPDLOCK,HOLDLOCK) WHERE UserNum=dbo.ChaInfo.UserNum)";
        if(SQL_SUCCEEDED(SQLPrepareA(connection->hStmt,(SQLCHAR*)sql,SQL_NTS))&&
            SQL_SUCCEEDED(SQLBindParameter(connection->hStmt,1,SQL_PARAM_INPUT,SQL_C_BINARY,SQL_LONGVARBINARY,size,0,(SQLPOINTER)image,size,&lengths[0]))&&
            SQL_SUCCEEDED(SQLBindParameter(connection->hStmt,2,SQL_PARAM_INPUT,SQL_C_SLONG,SQL_INTEGER,10,0,&uid,0,&lengths[1]))&&
            SQL_SUCCEEDED(SQLBindParameter(connection->hStmt,3,SQL_PARAM_INPUT,SQL_C_SLONG,SQL_INTEGER,10,0,&cid,0,&lengths[2]))&&
            SQL_SUCCEEDED(SQLBindParameter(connection->hStmt,4,SQL_PARAM_INPUT,SQL_C_SLONG,SQL_INTEGER,10,0,&expected,0,&lengths[3])))
        {
            const SQLRETURN executed=SQLExecute(connection->hStmt);
            SQLLEN affected=0;if(executed==SQL_NO_DATA)result=GMTOOL_INVENTORY_STALE;
            else if(SQL_SUCCEEDED(executed)&&SQL_SUCCEEDED(SQLRowCount(connection->hStmt,&affected)))
            {if(affected==1){++revision;result=DB_OK;}else if(affected==0)result=GMTOOL_INVENTORY_STALE;}
        }
        database->FreeConnection(connection);
        if(result!=DB_OK)GMTOOL_LOGS::LogError("Inventory save blocked: char %u is online, has an active session, or revision %u is stale. Reload character data.",character,revision);
        return result;
    }
}
