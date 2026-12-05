// The account bank uses SQL bigint purchase keys, independently of catalog IDs.
// Included once by GMToolOdbcShop.cpp; all account text and identities are bound.
#include <limits.h>
#include <cstring>

namespace GMBankSql
{
    struct Lease
    {
        CGMToolOdbcConn* database;
        ODBC_STMT* connection;
        explicit Lease(CGMToolOdbcConn* db):database(db),connection(db?db->GetConnection():NULL) {}
        ~Lease()
        {
            if (!connection) return;
            SQLFreeStmt(connection->hStmt,SQL_CLOSE);
            SQLFreeStmt(connection->hStmt,SQL_UNBIND);
            SQLFreeStmt(connection->hStmt,SQL_RESET_PARAMS);
            database->FreeConnection(connection);
        }
        SQLHSTMT Statement() const { return connection?connection->hStmt:SQL_NULL_HSTMT; }
    private:
        Lease(const Lease&); Lease& operator=(const Lease&);
    };
    inline void Failure(SQLHSTMT statement,const char* operation)
    {
        SQLCHAR state[6]={0},message[1024]={0}; SQLINTEGER code=0; SQLSMALLINT length=0;
        if (statement && SQL_SUCCEEDED(SQLGetDiagRecA(SQL_HANDLE_STMT,statement,1,state,&code,message,sizeof(message),&length)))
            GMTOOL_LOGS::LogSqlError("GMBank %s SQLSTATE=%s native=%ld: %s",operation,state,code,message);
        else GMTOOL_LOGS::LogSqlError("GMBank %s failed; refresh the account bank and check the matching shop schema.",operation);
    }
    inline bool ValidAccount(const std::string& account)
    { return !account.empty() && account.size()<=20 && account.find('\0')==std::string::npos; }
    inline bool Prepare(SQLHSTMT statement,const char* query)
    { return statement && SQL_SUCCEEDED(SQLPrepareA(statement,(SQLCHAR*)query,SQL_NTS)); }
    inline bool Account(SQLHSTMT statement,std::string& account,SQLLEN& length)
    {
        length=SQL_NTS;
        return SQL_SUCCEEDED(SQLBindParameter(statement,1,SQL_PARAM_INPUT,SQL_C_CHAR,SQL_VARCHAR,20,0,
            (SQLPOINTER)account.c_str(),(SQLLEN)account.size()+1,&length));
    }
    inline bool Finish(SQLHSTMT statement)
    {
        SQLRETURN result;
        while ((result=SQLMoreResults(statement))!=SQL_NO_DATA)
            if (!SQL_SUCCEEDED(result)) return false;
        return true;
    }
    inline bool Execute(SQLHSTMT statement)
    {
        SQLRETURN result=SQLExecute(statement);
        return (SQL_SUCCEEDED(result) || result==SQL_NO_DATA) && Finish(statement);
    }
    inline bool Integer(SQLHSTMT statement,SQLUSMALLINT column,SQLINTEGER& value)
    {
        SQLLEN length=0;
        return SQLGetData(statement,column,SQL_C_SLONG,&value,sizeof(value),&length)==SQL_SUCCESS && length!=SQL_NULL_DATA;
    }
    inline bool Row(SQLHSTMT statement,SGMTOOL_USER_BANK_ITEM& row)
    {
        SQLBIGINT key=0; SQLLEN length=0;
        SQLINTEGER product=0,price=0,mainID=0,subID=0;
        TIMESTAMP_STRUCT date={0}; SQLCHAR name[SHOP_ITEMNAME_LENGTH]={0};
        if (SQLGetData(statement,1,SQL_C_SBIGINT,&key,sizeof(key),&length)!=SQL_SUCCESS || length==SQL_NULL_DATA || key<=0 ||
            !Integer(statement,2,product) || !Integer(statement,3,price) ||
            SQLGetData(statement,4,SQL_C_TYPE_TIMESTAMP,&date,sizeof(date),&length)!=SQL_SUCCESS || length==SQL_NULL_DATA ||
            SQLGetData(statement,5,SQL_C_CHAR,name,sizeof(name),&length)!=SQL_SUCCESS || length==SQL_NULL_DATA || length<0 || length>=sizeof(name) ||
            !Integer(statement,6,mainID) || !Integer(statement,7,subID) ||
            product<=0 || price<0 || mainID<0 || mainID>=65535 || subID<0 || subID>=65535) return false;
        row.dwPurKey=(LONGLONG)key; row.dwProductNum=(DWORD)product; row.dwPrice=(DWORD)price;
        row.wItemMain=(WORD)mainID; row.wItemSub=(WORD)subID;
        StringCchCopyA(row.szItemName,SHOP_ITEMNAME_LENGTH,(const char*)name);
        _HLIB::timestamp_correction(date); row.tPurchaseDate=_HLIB::timestamp_timet64(date);
        return true;
    }
}

int CGMToolOdbcBase::UserBankGet(std::string strUSER,SGMTOOL_USER_BANK_ITEM_MAP& mapResult)
{
    if (!GMBankSql::ValidAccount(strUSER)) return DB_ERROR;
    GMBankSql::Lease lease(m_pShopDB); SQLHSTMT statement=lease.Statement(); if (!statement) return DB_ERROR;
    SQLLEN accountLength=0;
    // Only the display name is bounded; bigint keys are read without conversion.
    if (!GMBankSql::Prepare(statement,"SELECT PurKey,ProductNum,PurPrice,PurDate,LEFT(ISNULL(ItemName,''),99),ItemMain,ItemSub FROM dbo.viewShopPurchase WHERE UserUID=? AND PurFlag=0 ORDER BY PurDate DESC") ||
        !GMBankSql::Account(statement,strUSER,accountLength) || !SQL_SUCCEEDED(SQLExecute(statement)))
    { GMBankSql::Failure(statement,"read"); return DB_ERROR; }
    SGMTOOL_USER_BANK_ITEM_MAP complete; SQLRETURN result;
    while ((result=SQLFetch(statement))==SQL_SUCCESS)
    {
        SGMTOOL_USER_BANK_ITEM row;
        if (!GMBankSql::Row(statement,row) || !complete.insert(std::make_pair(row.dwPurKey,row)).second)
        { GMBankSql::Failure(statement,"read row"); return DB_ERROR; }
    }
    if (result!=SQL_NO_DATA || !GMBankSql::Finish(statement))
    { GMBankSql::Failure(statement,"finish read"); return DB_ERROR; }
    mapResult.swap(complete); return DB_OK;
}

int CGMToolOdbcBase::UserBankMarkTaken(std::string strUSER,LONGLONG nPurKey)
{
    if (!GMBankSql::ValidAccount(strUSER) || nPurKey<=0) return DB_ERROR;
    GMBankSql::Lease lease(m_pShopDB); SQLHSTMT statement=lease.Statement(); if (!statement) return DB_ERROR;
    SQLLEN accountLength=0,keyLength=0; SQLBIGINT key=(SQLBIGINT)nPurKey;
    if (!GMBankSql::Prepare(statement,"UPDATE dbo.ShopPurchase SET PurFlag=1,PurChgDate=GETDATE() WHERE UserUID=? AND PurKey=?") ||
        !GMBankSql::Account(statement,strUSER,accountLength) ||
        !SQL_SUCCEEDED(SQLBindParameter(statement,2,SQL_PARAM_INPUT,SQL_C_SBIGINT,SQL_BIGINT,19,0,&key,sizeof(key),&keyLength)) ||
        !GMBankSql::Execute(statement))
    { GMBankSql::Failure(statement,"mark taken"); return DB_ERROR; }
    return DB_OK;
}

int CGMToolOdbcBase::UserBankWipe(std::string strUSER)
{
    if (!GMBankSql::ValidAccount(strUSER)) return DB_ERROR;
    GMBankSql::Lease lease(m_pShopDB); SQLHSTMT statement=lease.Statement(); if (!statement) return DB_ERROR;
    SQLLEN accountLength=0;
    if (!GMBankSql::Prepare(statement,"DELETE FROM dbo.ShopPurchase WHERE UserUID=?") ||
        !GMBankSql::Account(statement,strUSER,accountLength) || !GMBankSql::Execute(statement))
    { GMBankSql::Failure(statement,"wipe"); return DB_ERROR; }
    return DB_OK;
}

int CGMToolOdbcBase::UserBankInsert(std::string strUSER,DWORD dwPRODUCTNUM)
{
    if (!GMBankSql::ValidAccount(strUSER) || dwPRODUCTNUM==0 || dwPRODUCTNUM>INT_MAX) return DB_ERROR;
    GMBankSql::Lease lease(m_pShopDB); SQLHSTMT statement=lease.Statement(); if (!statement) return DB_ERROR;
    SQLLEN accountLength=0,productLength=0; SQLINTEGER product=(SQLINTEGER)dwPRODUCTNUM;
    if (!GMBankSql::Prepare(statement,"INSERT dbo.ShopPurchase(UserUID,ProductNum,PurFlag,PurDate,PurChgDate) VALUES(?,?,0,GETDATE(),GETDATE())") ||
        !GMBankSql::Account(statement,strUSER,accountLength) ||
        !SQL_SUCCEEDED(SQLBindParameter(statement,2,SQL_PARAM_INPUT,SQL_C_SLONG,SQL_INTEGER,10,0,&product,sizeof(product),&productLength)) ||
        !GMBankSql::Execute(statement))
    { GMBankSql::Failure(statement,"insert"); return DB_ERROR; }
    return DB_OK;
}
