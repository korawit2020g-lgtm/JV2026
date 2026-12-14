#include "stdafx.h"
#include "./DbActionLiveShop.h"
#include "../Lib_Network/s_CAgentServer.h"
#include "../Lib_Network/s_CCfg.h"
#include "../Lib_Network/s_CConsoleMessage.h"
#include <sstream>
#include <fstream>
#include <objbase.h>

SLiveShopDbRequest::SLiveShopDbRequest() : operation(0),client(0),user(0),character(0),recipientUser(0),recipientCharacter(0),request(0),readyFields(0),gift(FALSE),recipientOnline(FALSE),count(0),awardSeconds(60),awardPoints(1),adminAction(0),adminIndex(0),adminMain(0),adminSub(0),adminPrice(0),adminStock(0),adminCategory(0),adminShopType(1)
{ memset(&job,0,sizeof(job)); memset(&order,0,sizeof(order)); memset(&generation,0,sizeof(generation)); memset(buyerAccount,0,sizeof(buyerAccount)); memset(recipient,0,sizeof(recipient)); memset(adminName,0,sizeof(adminName)); }
SLiveShopDbResult::SLiveShopDbResult() : operation(0),request(0),result(LIVE_SHOP_STORAGE),topup(0),online(0),topupCost(0),onlineCost(0),units(0),gift(FALSE),first(TRUE),last(TRUE),count(0),capabilities(0),receiptOffset(0),receiptTotal(0)
{ nmg.dwSize=sizeof(*this); nmg.nType=NET_MSG_GCTRL_LIVESHOP_DB_RESULT; memset(&job,0,sizeof(job)); memset(&order,0,sizeof(order)); memset(recipient,0,sizeof(recipient)); }
CLiveShopDbAction::CLiveShopDbAction(const SLiveShopDbRequest&r) : CDbAction(r.client),m_request(r) {}

namespace
{
    void WriteLiveShopAudit(const char* line)
    {
        if (!line || !*line) return;
        SYSTEMTIME st;
        GetLocalTime(&st);
        char buf[1024] = {0};
        sprintf_s(buf, "[%04u-%02u-%02u %02u:%02u:%02u] %s",
            st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond, line);
        CConsoleMessage::GetInstance()->Write("%s", buf);
        std::ofstream ofs("_liveshop_audit.txt", std::ios::app);
        if (ofs.is_open())
            ofs << buf << "\n";
    }

    void LogOdbcError(const char* stage, DWORD op, SQLSMALLINT handleType, SQLHANDLE handle)
    {
        SQLCHAR sqlState[6] = {0};
        SQLCHAR msg[512] = {0};
        SQLINTEGER nativeErr = 0;
        SQLSMALLINT msgLen = 0;
        char line[768] = {0};
        if (handle != SQL_NULL_HANDLE &&
            SQL_SUCCEEDED(SQLGetDiagRecA(handleType, handle, 1, sqlState, &nativeErr, msg, sizeof(msg), &msgLen)))
        {
            sprintf_s(line, "[LiveShop ODBC ERROR] op=%lu stage=%s state=%s native=%ld msg=%s",
                op, stage ? stage : "?", (const char*)sqlState, (long)nativeErr, (const char*)msg);
        }
        else
        {
            sprintf_s(line, "[LiveShop ODBC ERROR] op=%lu stage=%s (no SQLGetDiagRec)",
                op, stage ? stage : "?");
        }
        WriteLiveShopAudit(line);
    }

    // A job owns its connection; no Agent/UI thread or borrowed pool handle is
    // touched. SQL parameters include every string; no user text enters SQL.
    struct ShopConnection
    {
        SQLHENV env; SQLHDBC dbc; SQLHSTMT stmt;
        ShopConnection() : env(SQL_NULL_HENV),dbc(SQL_NULL_HDBC),stmt(SQL_NULL_HSTMT) {}
        ~ShopConnection()
        {
            if(stmt!=SQL_NULL_HSTMT) SQLFreeHandle(SQL_HANDLE_STMT,stmt);
            if(dbc!=SQL_NULL_HDBC) { SQLDisconnect(dbc); SQLFreeHandle(SQL_HANDLE_DBC,dbc); }
            if(env!=SQL_NULL_HENV) SQLFreeHandle(SQL_HANDLE_ENV,env);
        }
        bool Open(DWORD op)
        {
            CCfg*c=CCfg::GetInstance();
            if(!c || !*c->GetShopOdbcName()) { WriteLiveShopAudit("[LiveShop ODBC ERROR] ShopOdbcName is empty in ServerAgent.cfg"); return false; }
            if(!SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_ENV,SQL_NULL_HANDLE,&env))) { LogOdbcError("AllocEnv",op,SQL_HANDLE_ENV,env); return false; }
            if(!SQL_SUCCEEDED(SQLSetEnvAttr(env,SQL_ATTR_ODBC_VERSION,(SQLPOINTER)SQL_OV_ODBC3,0))) { LogOdbcError("SetEnvAttr",op,SQL_HANDLE_ENV,env); return false; }
            if(!SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_DBC,env,&dbc))) { LogOdbcError("AllocDbc",op,SQL_HANDLE_ENV,env); return false; }
            if(!SQL_SUCCEEDED(SQLSetConnectAttr(dbc,SQL_ATTR_LOGIN_TIMEOUT,(SQLPOINTER)(SQLULEN)5,0))) { LogOdbcError("SetLoginTimeout",op,SQL_HANDLE_DBC,dbc); return false; }
            if(!SQL_SUCCEEDED(SQLConnectA(dbc,(SQLCHAR*)c->GetShopOdbcName(),SQL_NTS,(SQLCHAR*)c->GetShopOdbcUser(),SQL_NTS,(SQLCHAR*)c->GetShopOdbcPass(),SQL_NTS))) { LogOdbcError("SQLConnect",op,SQL_HANDLE_DBC,dbc); return false; }
            if(!SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_STMT,dbc,&stmt))) { LogOdbcError("AllocStmt",op,SQL_HANDLE_DBC,dbc); return false; }
            if(!SQL_SUCCEEDED(SQLSetStmtAttr(stmt,SQL_ATTR_QUERY_TIMEOUT,(SQLPOINTER)(SQLULEN)15,0))) { LogOdbcError("SetQueryTimeout",op,SQL_HANDLE_STMT,stmt); return false; }
            return true;
        }
    };
    struct Params
    {
        SQLHSTMT stmt; SQLUSMALLINT pos;
        SQLLEN lengths[12];
        Params(SQLHSTMT s) : stmt(s),pos(0) { memset(lengths,0,sizeof(lengths)); }
        bool Integer(DWORD&v)
        { if(pos>=_countof(lengths))return false; ++pos; return SQL_SUCCEEDED(SQLBindParameter(stmt,pos,SQL_PARAM_INPUT,SQL_C_ULONG,SQL_INTEGER,10,0,&v,0,&lengths[pos-1])); }
        bool Text(char*v,size_t capacity)
        { if(pos>=_countof(lengths) || capacity<2)return false; ++pos; lengths[pos-1]=SQL_NTS; return SQL_SUCCEEDED(SQLBindParameter(stmt,pos,SQL_PARAM_INPUT,SQL_C_CHAR,SQL_VARCHAR,(SQLULEN)capacity-1,0,v,(SQLLEN)capacity,&lengths[pos-1])); }
    };
    bool ReadInt(SQLHSTMT stmt,SQLUSMALLINT column,DWORD&value)
    {
        SQLINTEGER n=0; SQLLEN size=0;
        SQLRETURN rc=SQLGetData(stmt,column,SQL_C_SLONG,&n,sizeof(n),&size);
        if(rc!=SQL_SUCCESS || size==SQL_NULL_DATA || n<0) return false;
        value=(DWORD)n; return true;
    }
    bool ReadSummary(SQLHSTMT stmt,SLiveShopDbResult&out)
    {
        SQLRETURN rc=SQLFetch(stmt); if(rc!=SQL_SUCCESS) return false;
        DWORD gift=0;
        if(!ReadInt(stmt,1,out.result)||!ReadInt(stmt,2,out.topup)||!ReadInt(stmt,3,out.online)||!ReadInt(stmt,4,out.topupCost)||!ReadInt(stmt,5,out.onlineCost)||!ReadInt(stmt,6,out.units)||!ReadInt(stmt,7,gift)) return false;
        SQLLEN size=0;
        if(SQLGetData(stmt,8,SQL_C_CHAR,out.recipient,sizeof(out.recipient),&size)!=SQL_SUCCESS || size==SQL_NULL_DATA || size<0 || size>=sizeof(out.recipient)) return false;
        if(gift>1) return false; out.gift=gift?TRUE:FALSE; return true;
    }
    void GuidText(const GUID&g,char(&text)[37])
    { sprintf_s(text,"%08lx-%04x-%04x-%02x%02x-%02x%02x%02x%02x%02x%02x",g.Data1,g.Data2,g.Data3,g.Data4[0],g.Data4[1],g.Data4[2],g.Data4[3],g.Data4[4],g.Data4[5],g.Data4[6],g.Data4[7]); }
}

int CLiveShopDbAction::Execute(CServer*server)
{
    if(!server) return DB_ERROR;
    CAgentServer*agent=static_cast<CAgentServer*>(server);
    SLiveShopDbResult out;
    out.job=m_request.job; out.order=m_request.order; out.operation=m_request.operation; out.request=m_request.request;
    ShopConnection conn;
    bool ok=false;
    if(conn.Open(m_request.operation))
    {
        Params p(conn.stmt);
        char generation[37]={0};GuidText(m_request.generation,generation);
        char order[37]={0}; GuidText(m_request.operation==LIVE_SHOP_DB_AWARD?m_request.job:m_request.order,order);
        DWORD gift=m_request.gift?1:0,recipientOnline=m_request.recipientOnline?1:0;
        const char*call=NULL;
        char cart[1024]={0};
        if(m_request.operation==LIVE_SHOP_DB_CATALOG)
        {
            call="{CALL dbo.LiveShop_Catalog(?,?)}";
            ok=p.Integer(m_request.user)&&p.Integer(m_request.character);
        }
        else if(m_request.operation==LIVE_SHOP_DB_QUOTE && LiveShopValidCart(m_request.count,m_request.lines))
        {
            std::ostringstream xml; xml<<"<cart>";
            for(DWORD i=0;i<m_request.count;++i) xml<<"<line id=\""<<m_request.lines[i].index<<"\" qty=\""<<m_request.lines[i].quantity<<"\"/>";
            xml<<"</cart>"; const std::string data=xml.str();
            if(data.size()<sizeof(cart))
            {
                memcpy(cart,data.c_str(),data.size()+1);
                call="{CALL dbo.LiveShop_Quote(?,?,?,?,?,?,?,?,?,?)}";
                ok=p.Text(order,sizeof(order))&&p.Integer(m_request.user)&&p.Integer(m_request.character)&&p.Integer(m_request.recipientUser)&&p.Integer(m_request.recipientCharacter)&&p.Integer(gift)&&p.Text(m_request.buyerAccount,sizeof(m_request.buyerAccount))&&p.Text(m_request.recipient,sizeof(m_request.recipient))&&p.Text(cart,sizeof(cart))&&p.Text(generation,sizeof(generation));
            }
        }
        else if(m_request.operation==LIVE_SHOP_DB_COMMIT)
        {
            call="{CALL dbo.LiveShop_Commit(?,?,?,?,?,?)}";
            ok=p.Text(order,sizeof(order))&&p.Integer(m_request.user)&&p.Integer(m_request.character)&&p.Text(m_request.recipient,sizeof(m_request.recipient))&&p.Integer(recipientOnline)&&p.Text(generation,sizeof(generation));
        }
        else if(m_request.operation==LIVE_SHOP_DB_RECOVER)
        {
            call="{CALL dbo.LiveShop_Recover(?,?,?,?)}";
            ok=p.Integer(m_request.user)&&p.Integer(m_request.character)&&p.Text(generation,sizeof(generation))&&p.Integer(m_request.readyFields);
        }
        else if(m_request.operation==LIVE_SHOP_DB_AWARD)
        {
            call="{CALL dbo.LiveShop_AwardOnline(?,?,?,?,?)}";
            ok=p.Text(order,sizeof(order))&&p.Integer(m_request.user)&&p.Integer(m_request.character)&&p.Integer(m_request.awardSeconds)&&p.Integer(m_request.awardPoints);
        }
        else if(m_request.operation==LIVE_SHOP_DB_ADMIN)
        {
            if(m_request.adminAction==GLMSG::LIVESHOP_ADMIN_ADD)
            {
                call="{CALL dbo.sp_ItemShop_AddItem(?,?,?,?,?,?,?)}";
                ok=p.Integer(m_request.adminMain)&&p.Integer(m_request.adminSub)&&p.Integer(m_request.adminPrice)&&p.Integer(m_request.adminStock)&&p.Integer(m_request.adminCategory)&&p.Integer(m_request.adminShopType)&&p.Text(m_request.adminName,sizeof(m_request.adminName));
            }
            else if(m_request.adminAction==GLMSG::LIVESHOP_ADMIN_EDIT)
            {
                call="{CALL dbo.sp_ItemShop_UpdateItem(?,?,?)}";
                ok=p.Integer(m_request.adminIndex)&&p.Integer(m_request.adminPrice)&&p.Integer(m_request.adminStock);
            }
            else if(m_request.adminAction==GLMSG::LIVESHOP_ADMIN_DEL)
            {
                call="{CALL dbo.sp_ItemShop_DeleteItem(?)}";
                ok=p.Integer(m_request.adminIndex);
            }
            if(ok && call)
            {
                if(SQL_SUCCEEDED(SQLExecDirectA(conn.stmt,(SQLCHAR*)call,SQL_NTS)))
                {
                    DWORD affectedIdx = m_request.adminIndex;
                    if(SQLFetch(conn.stmt)==SQL_SUCCESS)
                    {
                        DWORD retIdx = 0;
                        if(ReadInt(conn.stmt,1,retIdx)) affectedIdx = retIdx;
                    }
                    out.result = LIVE_SHOP_OK;
                    out.units = affectedIdx;
                    out.topupCost = m_request.adminAction;
                    char logBuf[512]={0};
                    sprintf_s(logBuf,"[LiveShop ADMIN OK] gmUser=%lu action=%lu idx=%lu item=%lu,%lu price=%lu stock=%lu",
                        m_request.user,m_request.adminAction,affectedIdx,m_request.adminMain,m_request.adminSub,m_request.adminPrice,m_request.adminStock);
                    WriteLiveShopAudit(logBuf);
                    agent->InsertMsg(0,&out);
                    return DB_OK;
                }
                else
                {
                    LogOdbcError(call,m_request.operation,SQL_HANDLE_STMT,conn.stmt);
                    ok=false;
                }
            }
            else
            {
                LogOdbcError("AdminBindParams",m_request.operation,SQL_HANDLE_STMT,conn.stmt);
                ok=false;
            }
            out.result = LIVE_SHOP_STORAGE;
            out.topupCost = m_request.adminAction;
            agent->InsertMsg(0,&out);
            return DB_ERROR;
        }
        if(ok && call)
        {
            if(SQL_SUCCEEDED(SQLExecDirectA(conn.stmt,(SQLCHAR*)call,SQL_NTS)))
            {
                ok=ReadSummary(conn.stmt,out);
                if(!ok) LogOdbcError("ReadSummary",m_request.operation,SQL_HANDLE_STMT,conn.stmt);
                else if(m_request.operation==LIVE_SHOP_DB_COMMIT && out.result==LIVE_SHOP_OK)
                {
                    char logBuf[512]={0};
                    sprintf_s(logBuf,"[LiveShop COMMIT OK] order=%s user=%lu recipient=%s units=%lu topup=%lu online=%lu gift=%d",
                        order,m_request.user,out.recipient,out.units,out.topupCost,out.onlineCost,out.gift?1:0);
                    WriteLiveShopAudit(logBuf);
                }
            }
            else
            {
                LogOdbcError(call,m_request.operation,SQL_HANDLE_STMT,conn.stmt);
                ok=false;
            }
        }
        else
        {
            LogOdbcError("BindParams",m_request.operation,SQL_HANDLE_STMT,conn.stmt);
            ok=false;
        }
        if(ok && m_request.operation==LIVE_SHOP_DB_RECOVER) ok=ReadInt(conn.stmt,9,out.capabilities);
        if(ok && m_request.operation==LIVE_SHOP_DB_QUOTE && out.result==LIVE_SHOP_OK)
        {
            ok=SQLMoreResults(conn.stmt)==SQL_SUCCESS;
            SQLRETURN rc=SQL_NO_DATA;
            while(ok && (rc=SQLFetch(conn.stmt))==SQL_SUCCESS)
            {
                if(out.count>=LIVE_SHOP_CART_LIMIT) { ok=false; break; }
                SGAME_ITEM_SHOP_DATA&item=out.items[out.count]; DWORD mainID=0,subID=0;
                ok=ReadInt(conn.stmt,1,item.wIndex)&&ReadInt(conn.stmt,2,item.wProductNum)&&ReadInt(conn.stmt,3,mainID)&&ReadInt(conn.stmt,4,subID);
                if(!ok || mainID>=65535 || subID>=65535) { ok=false; break; }
                item.sItemID=SNATIVEID((WORD)mainID,(WORD)subID); ++out.count;
            }
            if(rc!=SQL_NO_DATA || !out.count) ok=false;
        }
        if(ok && m_request.operation==LIVE_SHOP_DB_RECOVER && out.result==LIVE_SHOP_OK)
        {
            std::vector<SLiveShopReceipt> rows;
            ok=SQLMoreResults(conn.stmt)==SQL_SUCCESS;
            SQLRETURN rc=SQL_NO_DATA;
            while(ok && (rc=SQLFetch(conn.stmt))==SQL_SUCCESS)
            {
                SLiveShopReceipt row;char text[37]={0};SQLLEN size=0;DWORD giftValue=0;
                if(rows.size()>=LIVE_SHOP_RECEIPT_LIMIT || SQLGetData(conn.stmt,1,SQL_C_CHAR,text,sizeof(text),&size)!=SQL_SUCCESS || size!=36)
                {ok=false;break;}
                wchar_t wide[39]={L'{'};for(int i=0;i<36;++i)wide[i+1]=(unsigned char)text[i];wide[37]=L'}';
                ok=SUCCEEDED(CLSIDFromString(wide,&row.order));char canonical[37]={0};GuidText(row.order,canonical);
                ok=ok && _stricmp(canonical,text)==0 && ReadInt(conn.stmt,2,row.units) && ReadInt(conn.stmt,3,row.topupCost) && ReadInt(conn.stmt,4,row.onlineCost) && ReadInt(conn.stmt,5,giftValue) && giftValue<=1;
                row.gift=giftValue?TRUE:FALSE;
                if(ok)ok=SQLGetData(conn.stmt,6,SQL_C_CHAR,row.recipient,sizeof(row.recipient),&size)==SQL_SUCCESS && size>0 && size<sizeof(row.recipient);
                if(ok)ok=SQLGetData(conn.stmt,7,SQL_C_CHAR,row.committedUTC,sizeof(row.committedUTC),&size)==SQL_SUCCESS && size==19;
                if(!ok || !LiveShopValidReceipt(row)){ok=false;break;}
                for(size_t n=0;n<rows.size();++n)if(memcmp(&rows[n].order,&row.order,sizeof(GUID))==0)ok=false;
                if(ok)rows.push_back(row);
            }
            if(rc!=SQL_NO_DATA)ok=false;
            if(ok)
            {
                out.capabilities&=LIVE_SHOP_CAP_GIFT_READY;out.receiptTotal=(DWORD)rows.size();
                for(size_t begin=0;begin<rows.size();begin+=LIVE_SHOP_RECEIPT_CHUNK)
                {
                    out.first=begin==0;out.last=begin+LIVE_SHOP_RECEIPT_CHUNK>=rows.size();out.receiptOffset=(DWORD)begin;
                    out.count=(DWORD)(std::min)((size_t)LIVE_SHOP_RECEIPT_CHUNK,rows.size()-begin);
                    for(DWORD i=0;i<out.count;++i)out.receipts[i]=rows[begin+i];
                    agent->InsertMsg(0,&out);
                }
                if(!rows.empty())return DB_OK;
            }
        }
        if(ok && m_request.operation==LIVE_SHOP_DB_CATALOG && out.result==LIVE_SHOP_OK)
        {
            // Fetch completely before emitting chunks: partial/failed reads must
            // never present an incomplete catalog as a successful response.
            std::vector<SGAME_ITEM_SHOP_DATA> rows;
            ok=SQLMoreResults(conn.stmt)==SQL_SUCCESS;
            SQLRETURN rc=SQL_NO_DATA;
            while(ok && (rc=SQLFetch(conn.stmt))==SQL_SUCCESS)
            {
                SGAME_ITEM_SHOP_DATA item; DWORD mainID=0,subID=0,cat=0,type=0;
                ok=ReadInt(conn.stmt,1,item.wIndex)&&ReadInt(conn.stmt,2,item.wProductNum)&&ReadInt(conn.stmt,3,mainID)&&ReadInt(conn.stmt,4,subID)&&ReadInt(conn.stmt,5,cat)&&ReadInt(conn.stmt,6,item.wStock)&&ReadInt(conn.stmt,7,item.wPrice)&&ReadInt(conn.stmt,8,type);
                if(!ok || mainID>=65535 || subID>=65535 || cat>=GAME_ITEM_SHOP_CATEGORY_SIZE || type<1 || type>2 || rows.size()>=1000) { ok=false; break; }
                item.sItemID=SNATIVEID((WORD)mainID,(WORD)subID); item.wCategory=(WORD)cat; item.wType=(WORD)type; rows.push_back(item);
            }
            if(rc!=SQL_NO_DATA) ok=false;
            if(ok)
            {
                for(size_t begin=0;begin<rows.size();begin+=LIVE_SHOP_CATALOG_CHUNK)
                {
                    out.first=begin==0; out.last=begin+LIVE_SHOP_CATALOG_CHUNK>=rows.size();
                    out.count=(DWORD)(std::min)((size_t)LIVE_SHOP_CATALOG_CHUNK,rows.size()-begin);
                    for(DWORD i=0;i<out.count;++i) out.items[i]=rows[begin+i];
                    agent->InsertMsg(0,&out);
                }
                if(!rows.empty()) return DB_OK;
            }
        }
    }
    if(out.result!=LIVE_SHOP_OK)out.capabilities=0;
    if(!ok) { out.result=LIVE_SHOP_STORAGE; out.count=0; out.capabilities=out.receiptOffset=out.receiptTotal=0; out.first=TRUE; out.last=TRUE; }
    agent->InsertMsg(0,&out);
    return ok?DB_OK:DB_ERROR;
}
