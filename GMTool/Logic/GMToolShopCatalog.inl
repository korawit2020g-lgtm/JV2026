// Native ODBC adapter for the versioned GMShop SQL API. Included once by
// GMToolOdbcShop.cpp; catalog IDs and delivery product IDs are distinct.
#include <limits.h>
#include <cstring>

namespace GMShopSql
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
        SQLCHAR state[6]={0},message[1024]={0};SQLINTEGER code=0;SQLSMALLINT length=0;
        if (statement && SQL_SUCCEEDED(SQLGetDiagRecA(SQL_HANDLE_STMT,statement,1,state,&code,message,sizeof(message),&length)))
            GMTOOL_LOGS::LogSqlError("GMShop %s SQLSTATE=%s native=%ld: %s",operation,state,code,message);
        else GMTOOL_LOGS::LogSqlError("GMShop %s failed. Install the matching GMShop SQL API and refresh.",operation);
    }
    inline bool Integer(SQLHSTMT statement,SQLUSMALLINT column,SQLINTEGER& value)
    {
        SQLLEN length=0;
        return SQL_SUCCEEDED(SQLGetData(statement,column,SQL_C_LONG,&value,sizeof(value),&length)) && length!=SQL_NULL_DATA;
    }
    inline bool Version(SQLHSTMT statement,SQLUSMALLINT column,BYTE* version)
    {
        SQLLEN length=0;
        return SQL_SUCCEEDED(SQLGetData(statement,column,SQL_C_BINARY,version,8,&length)) && length==8;
    }
    inline bool Name(SQLHSTMT statement,SQLUSMALLINT column,char* destination)
    {
        SQLCHAR text[SHOP_ITEMNAME_LENGTH+1]={0};SQLLEN length=0;
        SQLRETURN result=SQLGetData(statement,column,SQL_C_CHAR,text,sizeof(text),&length);
        if (!SQL_SUCCEEDED(result) || length==SQL_NULL_DATA || length<0 || length>SHOP_ITEMNAME_LENGTH) return false;
        StringCchCopyA(destination,SHOP_ITEMNAME_LENGTH,(const char*)text);
        return true;
    }
    inline bool CatalogRow(SQLHSTMT statement,SGMTOOL_SHOP_ITEM& row)
    {
        SQLINTEGER catalog=0,product=0,mainID=0,subID=0,stock=0,price=0,category=0,currency=0,sale=0;
        if (!Integer(statement,1,catalog) || !Integer(statement,2,product) ||
            !Integer(statement,3,mainID) || !Integer(statement,4,subID) || !Name(statement,5,row.szItemName) ||
            !Integer(statement,6,stock) || !Integer(statement,7,price) || !Integer(statement,8,category) ||
            !Integer(statement,9,currency) || !Integer(statement,10,sale) || !Version(statement,11,row.catalogVersion)) return false;
        if (catalog<=0 || product<=0 || mainID<0 || mainID>65535 || subID<0 || subID>65535 ||
            stock<0 || price<0 || category<0 || category>65535 || currency<0 || currency>65535 || (sale!=0 && sale!=1)) return false;
        row.dwCatalogID=(DWORD)catalog;row.dwProductNum=(DWORD)product;
        row.wItemMain=(WORD)mainID;row.wItemSub=(WORD)subID;
        row.wItemStock=(DWORD)stock;row.dwPrice=(DWORD)price;
        row.wType=(WORD)category;row.wCurrency=(WORD)currency;row.wIsSale=(WORD)sale;
        return true;
    }
    inline bool Valid(const SGMTOOL_SHOP_ITEM& row,bool creating)
    {
        const char* end=(const char*)std::memchr(row.szItemName,0,SHOP_ITEMNAME_LENGTH);
        return end && end!=row.szItemName && end-row.szItemName<=64 &&
            row.wItemMain<65535 && row.wItemSub<65535 && row.wItemStock<=INT_MAX && row.dwPrice<=INT_MAX &&
            row.wType<=5 && (row.wCurrency==1 || row.wCurrency==2) && row.wIsSale<=1 &&
            (creating || (row.dwCatalogID>0 && row.dwCatalogID<=INT_MAX && row.dwProductNum>0 && row.dwProductNum<=INT_MAX));
    }
    struct Parameters
    {
        SQLINTEGER number[9];SQLLEN lengths[11];
        bool Bind(SQLHSTMT statement,const SGMTOOL_SHOP_ITEM& row,bool creating)
        {
            number[0]=creating?0:(SQLINTEGER)row.dwCatalogID;number[1]=creating?0:(SQLINTEGER)row.dwProductNum;
            number[2]=row.wItemMain;number[3]=row.wItemSub;number[4]=(SQLINTEGER)row.wItemStock;
            number[5]=(SQLINTEGER)row.dwPrice;number[6]=row.wType;number[7]=row.wCurrency;number[8]=row.wIsSale;
            const SQLUSMALLINT positions[9]={1,2,3,4,6,7,8,9,10};
            for (int i=0;i<9;++i)
            {
                lengths[i]=0;
                if (!SQL_SUCCEEDED(SQLBindParameter(statement,positions[i],SQL_PARAM_INPUT,SQL_C_LONG,SQL_INTEGER,0,0,
                    &number[i],sizeof(number[i]),&lengths[i]))) return false;
            }
            lengths[9]=SQL_NTS;lengths[10]=creating?SQL_NULL_DATA:8;
            return SQL_SUCCEEDED(SQLBindParameter(statement,5,SQL_PARAM_INPUT,SQL_C_CHAR,SQL_VARCHAR,100,0,
                (SQLPOINTER)row.szItemName,SHOP_ITEMNAME_LENGTH,&lengths[9])) &&
                SQL_SUCCEEDED(SQLBindParameter(statement,11,SQL_PARAM_INPUT,SQL_C_BINARY,SQL_VARBINARY,32,0,
                    (SQLPOINTER)row.catalogVersion,8,&lengths[10]));
        }
    };
    inline int Save(CGMToolOdbcConn* database,SGMTOOL_SHOP_ITEM* item,bool creating)
    {
        if (!item || !Valid(*item,creating)) return DB_ERROR;
        Lease lease(database);SQLHSTMT statement=lease.Statement();if (!statement) return DB_ERROR;
        Parameters parameters;SGMTOOL_SHOP_ITEM saved;
        if (!parameters.Bind(statement,*item,creating) ||
            !SQL_SUCCEEDED(SQLExecDirectA(statement,(SQLCHAR*)"{CALL dbo.GMShop_Save(?,?,?,?,?,?,?,?,?,?,?)}",SQL_NTS)) ||
            !SQL_SUCCEEDED(SQLFetch(statement)) || !CatalogRow(statement,saved) ||
            SQLFetch(statement)!=SQL_NO_DATA || SQLMoreResults(statement)!=SQL_NO_DATA)
        { Failure(statement,creating?"create":"save");return DB_ERROR; }
        if (!creating && (saved.dwCatalogID!=item->dwCatalogID || saved.dwProductNum!=item->dwProductNum)) return DB_ERROR;
        *item=saved;return DB_OK;
    }
}

int CGMToolOdbcBase::ShopGetData(SGMTOOL_SHOP_ITEM_MAP& mapResult)
{
    GMShopSql::Lease lease(m_pShopDB);SQLHSTMT statement=lease.Statement();if (!statement) return DB_ERROR;
    if (!SQL_SUCCEEDED(SQLExecDirectA(statement,(SQLCHAR*)"{CALL dbo.GMShop_List}",SQL_NTS)))
    { GMShopSql::Failure(statement,"list");return DB_ERROR; }
    SGMTOOL_SHOP_ITEM_MAP complete;SQLRETURN result=0;
    while (SQL_SUCCEEDED(result=SQLFetch(statement)))
    {
        SGMTOOL_SHOP_ITEM row;
        if (!GMShopSql::CatalogRow(statement,row) || !complete.insert(std::make_pair(row.dwCatalogID,row)).second)
        { GMShopSql::Failure(statement,"read catalog");return DB_ERROR; }
    }
    if (result!=SQL_NO_DATA || SQLMoreResults(statement)!=SQL_NO_DATA)
    { GMShopSql::Failure(statement,"finish catalog");return DB_ERROR; }
    mapResult.swap(complete);return DB_OK;
}

int CGMToolOdbcBase::ShopGetProductData(SGMTOOL_SHOP_ITEM_MAP& mapResult)
{
    GMShopSql::Lease lease(m_pShopDB);SQLHSTMT statement=lease.Statement();if (!statement) return DB_ERROR;
    if (!SQL_SUCCEEDED(SQLExecDirectA(statement,(SQLCHAR*)"{CALL dbo.GMShop_Products}",SQL_NTS)))
    { GMShopSql::Failure(statement,"bank products");return DB_ERROR; }
    SGMTOOL_SHOP_ITEM_MAP complete;SQLRETURN result=0;
    while (SQL_SUCCEEDED(result=SQLFetch(statement)))
    {
        SGMTOOL_SHOP_ITEM row;SQLINTEGER product=0,mainID=0,subID=0,stock=0,price=0;
        if (!GMShopSql::Integer(statement,1,product) || !GMShopSql::Integer(statement,2,mainID) ||
            !GMShopSql::Integer(statement,3,subID) || !GMShopSql::Name(statement,4,row.szItemName) ||
            !GMShopSql::Integer(statement,5,stock) || !GMShopSql::Integer(statement,6,price) ||
            product<=0 || mainID<0 || mainID>65535 || subID<0 || subID>65535 || stock<0 || price<0)
        { GMShopSql::Failure(statement,"read bank product");return DB_ERROR; }
        row.dwProductNum=(DWORD)product;row.wItemMain=(WORD)mainID;row.wItemSub=(WORD)subID;
        row.wItemStock=(DWORD)stock;row.dwPrice=(DWORD)price;
        if (!complete.insert(std::make_pair(row.dwProductNum,row)).second) return DB_ERROR;
    }
    if (result!=SQL_NO_DATA || SQLMoreResults(statement)!=SQL_NO_DATA) return DB_ERROR;
    mapResult.swap(complete);return DB_OK;
}

DWORD CGMToolOdbcBase::ShopItemNew(SGMTOOL_SHOP_ITEM* item)
{ return GMShopSql::Save(m_pShopDB,item,true); }

int CGMToolOdbcBase::ShopItemUpdate(SGMTOOL_SHOP_ITEM* item)
{ return GMShopSql::Save(m_pShopDB,item,false); }

int CGMToolOdbcBase::ShopItemDelete(SGMTOOL_SHOP_ITEM* item)
{
    if (!item || item->dwCatalogID==0 || item->dwCatalogID>INT_MAX) return DB_ERROR;
    GMShopSql::Lease lease(m_pShopDB);SQLHSTMT statement=lease.Statement();if (!statement) return DB_ERROR;
    SQLINTEGER catalog=(SQLINTEGER)item->dwCatalogID;SQLLEN intLength=0,versionLength=8;
    SGMTOOL_SHOP_ITEM saved=*item;SQLINTEGER returned=0,sale=1;
    if (!SQL_SUCCEEDED(SQLBindParameter(statement,1,SQL_PARAM_INPUT,SQL_C_LONG,SQL_INTEGER,0,0,&catalog,sizeof(catalog),&intLength)) ||
        !SQL_SUCCEEDED(SQLBindParameter(statement,2,SQL_PARAM_INPUT,SQL_C_BINARY,SQL_VARBINARY,32,0,item->catalogVersion,8,&versionLength)) ||
        !SQL_SUCCEEDED(SQLExecDirectA(statement,(SQLCHAR*)"{CALL dbo.GMShop_Retire(?,?)}",SQL_NTS)) ||
        !SQL_SUCCEEDED(SQLFetch(statement)) || !GMShopSql::Integer(statement,1,returned) ||
        returned!=catalog || !GMShopSql::Integer(statement,2,sale) || sale!=0 ||
        !GMShopSql::Version(statement,3,saved.catalogVersion) || SQLFetch(statement)!=SQL_NO_DATA || SQLMoreResults(statement)!=SQL_NO_DATA)
    { GMShopSql::Failure(statement,"retire");return DB_ERROR; }
    saved.wIsSale=0;*item=saved;return DB_OK;
}
