#include "stdafx.h"
#include "GLGiftDelivery.h"
#include "GLCharData.h"
#include "GLItemMan.h"
#include "GLGaeaServer.h"
#include "../../Lib_Network/s_CCfg.h"
#include "../../Lib_Network/s_COdbcSupervisor.h"
#include <objbase.h>
#include <sstream>
#include <set>
#include <limits.h>

namespace
{
    const DWORD BatchLimit=10,InventoryLimit=1048576;
    struct Connection
    {
        SQLHENV env;SQLHDBC dbc;SQLHSTMT stmt;
        Connection():env(SQL_NULL_HENV),dbc(SQL_NULL_HDBC),stmt(SQL_NULL_HSTMT){}
        ~Connection(){if(stmt!=SQL_NULL_HSTMT)SQLFreeHandle(SQL_HANDLE_STMT,stmt);if(dbc!=SQL_NULL_HDBC){SQLDisconnect(dbc);SQLFreeHandle(SQL_HANDLE_DBC,dbc);}if(env!=SQL_NULL_HENV)SQLFreeHandle(SQL_HANDLE_ENV,env);}
        bool Open()
        {
            CCfg* c=CCfg::GetInstance();if(!c||!*c->GetShopOdbcName())return false;
            return SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_ENV,SQL_NULL_HANDLE,&env))&&
                SQL_SUCCEEDED(SQLSetEnvAttr(env,SQL_ATTR_ODBC_VERSION,(SQLPOINTER)SQL_OV_ODBC3,0))&&
                SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_DBC,env,&dbc))&&
                SQL_SUCCEEDED(SQLSetConnectAttr(dbc,SQL_ATTR_LOGIN_TIMEOUT,(SQLPOINTER)(SQLULEN)5,0))&&
                SQL_SUCCEEDED(SQLConnectA(dbc,(SQLCHAR*)c->GetShopOdbcName(),SQL_NTS,(SQLCHAR*)c->GetShopOdbcUser(),SQL_NTS,(SQLCHAR*)c->GetShopOdbcPass(),SQL_NTS))&&
                SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_STMT,dbc,&stmt))&&
                SQL_SUCCEEDED(SQLSetStmtAttr(stmt,SQL_ATTR_QUERY_TIMEOUT,(SQLPOINTER)(SQLULEN)15,0));
        }
        bool Reset(){return SQL_SUCCEEDED(SQLFreeStmt(stmt,SQL_CLOSE))&&SQL_SUCCEEDED(SQLFreeStmt(stmt,SQL_RESET_PARAMS));}
    };
    struct Parameters
    {
        SQLHSTMT stmt;SQLUSMALLINT index;SQLLEN lengths[8];
        Parameters(SQLHSTMT s):stmt(s),index(0){memset(lengths,0,sizeof(lengths));}
        bool Integer(DWORD& value){if(index>=_countof(lengths))return false;const SQLUSMALLINT n=++index;return SQL_SUCCEEDED(SQLBindParameter(stmt,n,SQL_PARAM_INPUT,SQL_C_ULONG,SQL_INTEGER,10,0,&value,0,&lengths[n-1]));}
        bool Text(char* value,size_t capacity){if(index>=_countof(lengths)||capacity<2)return false;const SQLUSMALLINT n=++index;lengths[n-1]=SQL_NTS;return SQL_SUCCEEDED(SQLBindParameter(stmt,n,SQL_PARAM_INPUT,SQL_C_CHAR,SQL_VARCHAR,capacity-1,0,value,capacity,&lengths[n-1]));}
        bool Binary(const BYTE* bytes,DWORD size){if(index>=_countof(lengths))return false;const SQLUSMALLINT n=++index;lengths[n-1]=size;return SQL_SUCCEEDED(SQLBindParameter(stmt,n,SQL_PARAM_INPUT,SQL_C_BINARY,SQL_LONGVARBINARY,size,0,(SQLPOINTER)bytes,size,&lengths[n-1]));}
    };
    bool ReadInteger(SQLHSTMT stmt,SQLUSMALLINT column,DWORD& value)
    {
        SQLINTEGER n=-1;SQLLEN length=0;if(SQLGetData(stmt,column,SQL_C_SLONG,&n,sizeof(n),&length)!=SQL_SUCCESS||length==SQL_NULL_DATA||n<0)return false;value=(DWORD)n;return true;
    }
    void GuidText(const GUID& id,char(&text)[37])
    {sprintf_s(text,"%08lx-%04x-%04x-%02x%02x-%02x%02x%02x%02x%02x%02x",id.Data1,id.Data2,id.Data3,id.Data4[0],id.Data4[1],id.Data4[2],id.Data4[3],id.Data4[4],id.Data4[5],id.Data4[6],id.Data4[7]);}
    bool GuidRead(SQLHSTMT stmt,SQLUSMALLINT column,char(&text)[37])
    {
        SQLLEN size=0;if(SQLGetData(stmt,column,SQL_C_CHAR,text,sizeof(text),&size)!=SQL_SUCCESS||size!=36)return false;
        wchar_t wide[39]={L'{'};for(int i=0;i<36;++i)wide[i+1]=(unsigned char)text[i];wide[37]=L'}';GUID id;
        if(FAILED(CLSIDFromString(wide,&id)))return false;char normalized[37];GuidText(id,normalized);return _stricmp(text,normalized)==0;
    }
    struct Row{char delivery[37];DWORD main,sub;LONGLONG serial;Row():main(0),sub(0),serial(0){memset(delivery,0,sizeof(delivery));}};
    bool Summary(SQLHSTMT stmt,DWORD& result,DWORD& value)
    {return SQLFetch(stmt)==SQL_SUCCESS&&ReadInteger(stmt,1,result)&&ReadInteger(stmt,2,value)&&SQLFetch(stmt)==SQL_NO_DATA;}
}

bool GLGiftDelivery::SaveInventory(COdbcSupervisor* database,DWORD user,DWORD character,DWORD revision,const BYTE* inventory,DWORD size)
{
    if(!database||!user||user>INT_MAX||!character||character>INT_MAX||revision>INT_MAX||!inventory||size<12||size>InventoryLimit)return false;
    ODBC_STMT* connection=database->GetConnection();if(!connection)return false;bool ok=false;
    Parameters bind(connection->hStmt);
    // No revision increment for ordinary snapshots: they are serialized by the
    // Field DB FIFO. Gift checkpoints alone invalidate all older snapshots.
    const char* sql="UPDATE dbo.ChaInfo SET ChaInven=? WHERE UserNum=? AND ChaNum=? AND InventoryRevision=?";
    if(SQL_SUCCEEDED(SQLPrepareA(connection->hStmt,(SQLCHAR*)sql,SQL_NTS))&&bind.Binary(inventory,size)&&bind.Integer(user)&&bind.Integer(character)&&bind.Integer(revision)&&SQL_SUCCEEDED(SQLExecute(connection->hStmt)))
    {SQLLEN affected=0;ok=SQL_SUCCEEDED(SQLRowCount(connection->hStmt,&affected))&&affected==1;}
    database->FreeConnection(connection);
    if(!ok)CDebugSet::ToFileWithTime("_gift_delivery.txt","INVENTORY_SAVE_REJECT char:%u revision:%u",character,revision);
    return ok;
}

bool GLGiftDelivery::DeliverPending(SCHARDATA2& data,const GUID& fieldPresenceToken)
{
    data.m_dwGiftDelivered=data.m_dwGiftPending=0;static const GUID zero={0};
    if(!data.GetUserID()||data.GetUserID()>INT_MAX||!data.m_dwCharID||data.m_dwCharID>INT_MAX||memcmp(&fieldPresenceToken,&zero,sizeof(zero))==0||data.m_dwInventoryRevision>=INT_MAX)return false;
    try
    {
        Connection connection;if(!connection.Open())return false;DWORD user=data.GetUserID(),character=data.m_dwCharID,revision=data.m_dwInventoryRevision;
        char session[37];GuidText(fieldPresenceToken,session);Parameters pending(connection.stmt);
        if(!pending.Integer(user)||!pending.Integer(character)||!pending.Text(session,sizeof(session))||
            !SQL_SUCCEEDED(SQLExecDirectA(connection.stmt,(SQLCHAR*)"{CALL dbo.LiveShopGift_Pending(?,?,?)}",SQL_NTS)))return false;
        DWORD result=2,total=0;if(!Summary(connection.stmt,result,total)||result!=0||SQLMoreResults(connection.stmt)!=SQL_SUCCESS)return false;
        data.m_dwGiftPending=total;std::vector<Row> rows;std::set<std::string> unique;SQLRETURN fetched=SQL_NO_DATA;
        while((fetched=SQLFetch(connection.stmt))==SQL_SUCCESS)
        {
            Row row;SQLLEN serialLength=0;
            if(rows.size()>=BatchLimit||!GuidRead(connection.stmt,1,row.delivery)||!ReadInteger(connection.stmt,2,row.main)||!ReadInteger(connection.stmt,3,row.sub)||
                row.main>=GLItemMan::MAX_MID||row.sub>=GLItemMan::MAX_SID||!unique.insert(row.delivery).second||
                SQLGetData(connection.stmt,4,SQL_C_SBIGINT,&row.serial,sizeof(row.serial),&serialLength)!=SQL_SUCCESS||serialLength==SQL_NULL_DATA||row.serial<=0||row.serial>0x3fffffffffffffffLL)return false;
            rows.push_back(row);
        }
        if(fetched!=SQL_NO_DATA||rows.size()>total)return false;if(rows.empty())return total==0;
        GLInventory snapshot,candidate;if(!data.m_cInventory.CaptureSnapshot(snapshot)||!snapshot.CaptureSnapshot(candidate))return false;
        std::ostringstream xml;xml<<"<deliveries>";DWORD accepted=0;
        for(size_t i=0;i<rows.size();++i)
        {
            const Row& row=rows[i];SITEM* definition=GLItemMan::GetInstance().GetItem(SNATIVEID((WORD)row.main,(WORD)row.sub));
            if(!definition||!definition->sBasicOp.wInvenSizeX||!definition->sBasicOp.wInvenSizeY)continue;
            WORD x=0,y=0;if(!candidate.FindInsrtable(definition->sBasicOp.wInvenSizeX,definition->sBasicOp.wInvenSizeY,x,y))continue;
            SITEMCUSTOM item;item.sNativeID=SNATIVEID((WORD)row.main,(WORD)row.sub);item.wTurnNum=definition->GETAPPLYNUM();
            if(!item.wTurnNum)continue;
            item.cGenType=EMGEN_BILLING;item.cChnID=(BYTE)GLGaeaServer::GetInstance().GetServerChannel();item.cFieldID=(BYTE)GLGaeaServer::GetInstance().GetFieldSvrID();
            // Durable unique serials avoid touching the main-thread item counter
            // from this DB worker; the high namespace is disjoint from counters.
            item.lnGenNum=0x4000000000000000LL+row.serial;item.tBORNTIME=CTime::GetCurrentTime().GetTime();
            item.cDAMAGE=(BYTE)definition->sBasicOp.wGradeAttack;item.cDEFENSE=(BYTE)definition->sBasicOp.wGradeDefense;
            if(definition->sBasicOp.bItemColor){item.wColor1=definition->sBasicOp.wItemColor1;item.wColor2=definition->sBasicOp.wItemColor2;}
            if(!candidate.InsertItem(item,x,y))return false;
            xml<<"<id value=\""<<row.delivery<<"\"/>";++accepted;
        }
        if(!accepted)return true;xml<<"</deliveries>";const std::string ids=xml.str();if(ids.size()>=4000)return false;
        CByteStream stream;if(!candidate.GETITEM_BYBUFFER(stream))return false;LPBYTE bytes=NULL;DWORD size=0;stream.GetBuffer(bytes,size);if(!bytes||size<12||size>InventoryLimit)return false;
        GUID checkpoint;if(FAILED(CoCreateGuid(&checkpoint)))return false;char checkpointText[37];GuidText(checkpoint,checkpointText);char batch[4000]={0};memcpy(batch,ids.c_str(),ids.size()+1);
        bool finalized=false;DWORD newRevision=revision;
        // Retry the identical checkpoint, native image and delivery set after a
        // missing reply. SQL either replays its durable receipt or applies once.
        for(int attempt=0;attempt<2&&!finalized;++attempt)
        {
            if(!connection.Reset())return false;Parameters finalize(connection.stmt);
            if(!finalize.Integer(user)||!finalize.Integer(character)||!finalize.Text(session,sizeof(session))||!finalize.Integer(revision)||!finalize.Text(checkpointText,sizeof(checkpointText))||!finalize.Text(batch,sizeof(batch))||!finalize.Binary(bytes,size))return false;
            if(!SQL_SUCCEEDED(SQLExecDirectA(connection.stmt,(SQLCHAR*)"{CALL dbo.LiveShopGift_Finalize(?,?,?,?,?,?,?)}",SQL_NTS)))continue;
            if(!Summary(connection.stmt,result,newRevision))continue;if(result!=0)return false;finalized=newRevision==revision+1;
        }
        if(!finalized)return false;
        // A local allocation failure here denies actor publication. The next
        // authenticated load reads the already durable image and cannot claim twice.
        if(!data.m_cInventory.CommitAdditions(candidate,snapshot))return false;
        data.m_dwInventoryRevision=newRevision;data.m_dwGiftDelivered=accepted;data.m_dwGiftPending=total-accepted;
        CDebugSet::ToFileWithTime("_gift_delivery.txt","CHECKPOINT char:%u delivered:%u pending:%u revision:%u",character,accepted,data.m_dwGiftPending,newRevision);
        return true;
    }
    catch(...){return false;}
}
