#include "stdafx.h"
#include "./GMToolOdbcConn.h"
#include "./GMToolOdbcHenv.h"
#include "./GMToolLogs.h"
#include "./GMToolOdbcConnectionRules.h"
#include <new>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CGMToolOdbcConn::CGMToolOdbcConn(void) 
	: m_nServerPort(0)
{	
	InitializeCriticalSection( &m_CriticalSection );
	memset( m_szServer, 0, (DB_SVR_NAME_LENGTH+1) * sizeof(TCHAR) );
	memset( m_szDatabase, 0, (DB_SVR_NAME_LENGTH+1) * sizeof(TCHAR) );
	memset( m_szUsrID,    0, (USR_ID_LENGTH+1) * sizeof(TCHAR) );
	memset( m_szUsrPass,  0, (USR_PASS_LENGTH+1) * sizeof(TCHAR) );
}

CGMToolOdbcConn::CGMToolOdbcConn(
	const TCHAR* szServer,
	const TCHAR* szDatabase,
	const TCHAR* szUsrID,
	const TCHAR* szUsrPass,
	int nServerPort ) 
	: m_nServerPort(0)
{
	InitializeCriticalSection( &m_CriticalSection );
	memset( m_szServer, 0, (DB_SVR_NAME_LENGTH+1) * sizeof(TCHAR) );
	memset( m_szDatabase, 0, (DB_SVR_NAME_LENGTH+1) * sizeof(TCHAR) );
	memset( m_szUsrID,    0, (USR_ID_LENGTH+1) * sizeof(TCHAR) );
	memset( m_szUsrPass,  0, (USR_PASS_LENGTH+1) * sizeof(TCHAR) );

	SetDB( szServer, szDatabase, szUsrID, szUsrPass, nServerPort );
}

CGMToolOdbcConn::~CGMToolOdbcConn(void)
{
	DeleteCriticalSection( &m_CriticalSection );
}

void CGMToolOdbcConn::LockOn()
{
	EnterCriticalSection( &m_CriticalSection );
}

void CGMToolOdbcConn::LockOff() 
{
	LeaveCriticalSection( &m_CriticalSection );
}

void CGMToolOdbcConn::SetDB( const TCHAR* szServer, const TCHAR* szDatabase, const TCHAR* szUsrID, const TCHAR* szUsrPass, int nPort )
{
	::StringCchCopy( m_szServer, DB_SVR_NAME_LENGTH+1, szServer );
	::StringCchCopy( m_szDatabase, DB_SVR_NAME_LENGTH+1, szDatabase );
	::StringCchCopy( m_szUsrID, USR_ID_LENGTH+1, szUsrID );
	::StringCchCopy( m_szUsrPass, USR_PASS_LENGTH+1, szUsrPass );
	m_nServerPort = nPort;
}
	
int CGMToolOdbcConn::OpenDB()
{
	ODBC_STMT* pTemp = CreateNewConnection();
	if (pTemp == NULL)
	{
		return DB_ERROR;
	}else{
		FreeConnection( pTemp );
		return DB_OK;
	}
}

namespace
{
    // Own every partially-created handle so errors and allocation exceptions
    // cannot leak an authenticated DBC or return an invalid statement handle.
    struct ScopedOdbcConnection
    {
        ODBC_STMT* value;
        bool connected;
        ScopedOdbcConnection() : value(new (std::nothrow) ODBC_STMT),connected(false) {}
        ~ScopedOdbcConnection()
        {
            if (!value) return;
            if (value->hStmt!=SQL_NULL_HSTMT) ::SQLFreeHandle(SQL_HANDLE_STMT,value->hStmt);
            if (connected) ::SQLDisconnect(value->hOdbc);
            if (value->hOdbc!=SQL_NULL_HDBC) ::SQLFreeHandle(SQL_HANDLE_DBC,value->hOdbc);
            delete value;
        }
        ODBC_STMT* Release() { ODBC_STMT* result=value;value=NULL;return result; }
    };
    struct ScopedConnectionInput
    {
        std::vector<char> value;
        ~ScopedConnectionInput() { if (!value.empty()) SecureZeroMemory(&value[0],value.size()); }
    };
    void LogConnectionFailure(SQLHDBC connection,const char* operation)
    {
        SQLCHAR state[6]={0},message[2]={0};SQLINTEGER native=0;SQLSMALLINT length=0;
        const SQLRETURN result=::SQLGetDiagRecA(SQL_HANDLE_DBC,connection,1,state,&native,message,sizeof(message),&length);
        // Driver diagnostic text can echo a connection string. Log only the
        // SQLSTATE/native number, never credentials or returned connect text.
        if (SQL_SUCCEEDED(result)) GMTOOL_LOGS::LogInfo("ERROR:%s SQLSTATE:%s Native:%ld",operation,(const char*)state,(long)native);
        else GMTOOL_LOGS::LogInfo("ERROR:%s",operation);
    }
    bool InstalledSqlDrivers(SQLHENV environment,std::vector<std::string>& drivers)
    {
        SQLUSMALLINT direction=SQL_FETCH_FIRST;
        for (;;)
        {
            SQLCHAR name[256]={0},attributes[2048]={0};SQLSMALLINT nameLength=0,attributeLength=0;
            const SQLRETURN result=::SQLDriversA(environment,direction,name,sizeof(name),&nameLength,
                attributes,sizeof(attributes),&attributeLength);
            if (result==SQL_NO_DATA) return true;
            if (!SQL_SUCCEEDED(result)) return false;
            if (nameLength>0 && nameLength<(SQLSMALLINT)sizeof(name)) drivers.push_back((const char*)name);
            direction=SQL_FETCH_NEXT;
        }
    }
}

ODBC_STMT* CGMToolOdbcConn::CreateNewConnection()
{
    try
    {
        ScopedOdbcConnection connection;
        if (!connection.value) return NULL;
        SQLHENV environment=CCGMToolOdbcHenv::GetInstance()->GetHandle();
        SQLRETURN result=::SQLAllocHandle(SQL_HANDLE_DBC,environment,&connection.value->hOdbc);
        if (!SQL_SUCCEEDED(result))
        {
            GMTOOL_LOGS::LogInfo("ERROR:SQLAllocHandle SQL_HANDLE_DBC Failed");
            return NULL;
        }
        result=::SQLSetConnectAttrA(connection.value->hOdbc,SQL_ATTR_LOGIN_TIMEOUT,
            reinterpret_cast<SQLPOINTER>(static_cast<UINT_PTR>(5)),SQL_IS_UINTEGER);
        if (!SQL_SUCCEEDED(result))
        {
            LogConnectionFailure(connection.value->hOdbc,"SQLSetConnectAttr SQL_ATTR_LOGIN_TIMEOUT Failed");
            return NULL;
        }
        std::vector<std::string> installed;
        if (!InstalledSqlDrivers(environment,installed))
        {
            GMTOOL_LOGS::LogInfo("ERROR:SQLDrivers Failed");
            return NULL;
        }
        const char* driver=GMToolOdbcConnectionRules::ChooseDriver(installed);
        if (!driver)
        {
            GMTOOL_LOGS::LogInfo("ERROR:No compatible SQL Server ODBC driver installed for this process architecture");
            return NULL;
        }
        ScopedConnectionInput input;
        if (!GMToolOdbcConnectionRules::Build(driver,m_szServer,m_szDatabase,m_szUsrID,m_szUsrPass,m_nServerPort,input.value))
        {
            GMTOOL_LOGS::LogInfo("ERROR:Database connection settings invalid (Server/Database/Port)");
            return NULL;
        }
        // Do not request an output connection string: it can contain PWD.
        result=::SQLDriverConnectA(connection.value->hOdbc,NULL,
            reinterpret_cast<SQLCHAR*>(&input.value[0]),SQL_NTS,NULL,0,NULL,SQL_DRIVER_NOPROMPT);
        SecureZeroMemory(&input.value[0],input.value.size());
        if (!SQL_SUCCEEDED(result))
        {
            LogConnectionFailure(connection.value->hOdbc,"SQLDriverConnect Failed");
            return NULL;
        }
        connection.connected=true;
        result=::SQLAllocHandle(SQL_HANDLE_STMT,connection.value->hOdbc,&connection.value->hStmt);
        if (!SQL_SUCCEEDED(result))
        {
            LogConnectionFailure(connection.value->hOdbc,"SQLAllocHandle SQL_HANDLE_STMT Failed");
            return NULL;
        }
        return connection.Release();
    }
    catch (...)
    {
        GMTOOL_LOGS::LogInfo("ERROR:Unable to allocate database connection resources");
        return NULL;
    }
}

ODBC_STMT* CGMToolOdbcConn::GetConnection()
{	
	ODBC_STMT* pTemp = NULL;
	LockOn();
	pTemp = CreateNewConnection();
	LockOff();
	return pTemp;
}

void CGMToolOdbcConn::FreeConnection( ODBC_STMT* hConn )
{	
	if ( hConn == NULL ) return;

	LockOn();
    if (hConn->hStmt!=SQL_NULL_HSTMT)
    {
        ::SQLCloseCursor(hConn->hStmt);
        ::SQLFreeHandle(SQL_HANDLE_STMT,hConn->hStmt);
    }
    if (hConn->hOdbc!=SQL_NULL_HDBC)
    {
        ::SQLDisconnect(hConn->hOdbc);
        ::SQLFreeHandle(SQL_HANDLE_DBC,hConn->hOdbc);
    }
	SAFE_DELETE( hConn );
	LockOff();
}

int	CGMToolOdbcConn::ExecuteSQL( std::strstream& strSQL )
{
	ODBC_STMT*	pConn = NULL;
    SQLRETURN	sReturn = 0;
	
	pConn = GetConnection();
    if (pConn == NULL) return DB_ERROR;
	
	GMTOOL_LOGS::LogSql( "%s", strSQL.str() );
	sReturn = ::SQLExecDirect( pConn->hStmt, (SQLCHAR*) strSQL.str(), SQL_NTS );
	if ( sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO || sReturn == SQL_NO_DATA )
	{		
		FreeConnection(pConn);
		return DB_OK;
	}
	else
	{
		GMTOOL_LOGS::LogSqlError( "%s", GetErrorString( pConn->hStmt ) );
		FreeConnection( pConn );
		return DB_ERROR;
	}
}

int	CGMToolOdbcConn::ExecuteSQL( CString strSQL )
{
	ODBC_STMT*	pConn = NULL;
    SQLRETURN	sReturn = 0;
	
	pConn = GetConnection();
    if (!pConn) return DB_ERROR;
	
	GMTOOL_LOGS::LogSql( "%s", strSQL.GetString() );
	sReturn = ::SQLExecDirect( pConn->hStmt, (SQLCHAR*) strSQL.GetString(), SQL_NTS );
	if ( sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO || sReturn == SQL_NO_DATA )
	{
		FreeConnection(pConn);
		return DB_OK;
	}
	else
	{
		GMTOOL_LOGS::LogSqlError( "%s", GetErrorString( pConn->hStmt ) );
		FreeConnection( pConn );
		return DB_ERROR;
	}
}

int CGMToolOdbcConn::ExecuteSp( std::strstream& strSP )
{
	ODBC_STMT* pConn = NULL;
	SQLRETURN sReturn = 0;
	
	pConn = GetConnection();
	if (!pConn)	return DB_ERROR;
	
	GMTOOL_LOGS::LogSql( "%s", strSP.str() );
	::SQLPrepare( pConn->hStmt,(SQLCHAR*) strSP.str(), SQL_NTS );
	sReturn = ::SQLExecute( pConn->hStmt );
	if ( (sReturn != SQL_SUCCESS) && (sReturn != SQL_SUCCESS_WITH_INFO) )
	{
		GMTOOL_LOGS::LogSqlError( "%s", GetErrorString( pConn->hStmt ) );
		FreeConnection( pConn );
		return DB_ERROR;
	}
	else
	{
		FreeConnection(pConn);
		return DB_OK;
	}
}

int CGMToolOdbcConn::ExecuteSpInt( std::strstream& strSP )
{
	ODBC_STMT* pConn = GetConnection();
	if (!pConn)	return DB_ERROR;
		
	SQLRETURN  sReturn=0;
	SQLINTEGER nOutput=0;
	SQLLEN nLenBuffer=SQL_NTS;

	GMTOOL_LOGS::LogSql( "%s", strSP.str() );
	::SQLPrepare( pConn->hStmt, (SQLCHAR*) strSP.str(), SQL_NTS );
	
	sReturn = ::SQLBindParameter( pConn->hStmt, 1, SQL_PARAM_OUTPUT, SQL_C_SLONG, SQL_INTEGER, 0, 0, &nOutput, 0, &nLenBuffer );
	
	if ( sReturn == SQL_ERROR || sReturn == SQL_INVALID_HANDLE )
	{		
		GMTOOL_LOGS::LogSqlError( "ERROR:SQLBindParameter" );
		FreeConnection( pConn );
		return DB_ERROR;
	}

	sReturn = ::SQLExecute( pConn->hStmt );
	if ( (sReturn != SQL_SUCCESS) && (sReturn != SQL_SUCCESS_WITH_INFO) )
	{
		GMTOOL_LOGS::LogSqlError( "%s", GetErrorString( pConn->hStmt ) );
		FreeConnection( pConn );
		return DB_ERROR;
	} 
	else
	{
		FreeConnection( pConn );
	}

    return nOutput;
}

int	CGMToolOdbcConn::ExecuteSQL( const TCHAR * szSQL )
{
	ODBC_STMT*	pConn = NULL;
	SQLRETURN	sReturn = 0;

	pConn = GetConnection();
	if (!pConn) return DB_ERROR;

	GMTOOL_LOGS::LogSql( "%s", szSQL );
	sReturn = ::SQLExecDirect( pConn->hStmt, (SQLCHAR*)szSQL, SQL_NTS );
	if ( sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO || sReturn == SQL_NO_DATA )
	{
		FreeConnection(pConn);
		return DB_OK;
	}
	else
	{
		GMTOOL_LOGS::LogSqlError( "%s", GetErrorString( pConn->hStmt ) );
		FreeConnection( pConn );
		return DB_ERROR;
	}
}

int CGMToolOdbcConn::ExecuteSp( const TCHAR * szSP )
{
	ODBC_STMT* pConn = NULL;
	SQLRETURN sReturn = 0;

	pConn = GetConnection();
	if (!pConn)	return DB_ERROR;

	GMTOOL_LOGS::LogSql( "%s", szSP );
	::SQLPrepare( pConn->hStmt,(SQLCHAR*)szSP, SQL_NTS );
	sReturn = ::SQLExecute( pConn->hStmt );
	if ( (sReturn != SQL_SUCCESS) && (sReturn != SQL_SUCCESS_WITH_INFO) )
	{
		GMTOOL_LOGS::LogSqlError( "%s", GetErrorString( pConn->hStmt ) );
		FreeConnection( pConn );
		return DB_ERROR;
	}
	else
	{
		FreeConnection(pConn);
		return DB_OK;
	}
}

int CGMToolOdbcConn::ExecuteSpInt( const TCHAR * szSP )
{
	ODBC_STMT* pConn = GetConnection();
	if (!pConn)	return DB_ERROR;

	SQLRETURN  sReturn=0;
	SQLINTEGER nOutput=0;
	SQLLEN nLenBuffer=SQL_NTS;

	GMTOOL_LOGS::LogSql( "%s", szSP );
	::SQLPrepare( pConn->hStmt, (SQLCHAR*)szSP, SQL_NTS );

	sReturn = ::SQLBindParameter( pConn->hStmt, 1, SQL_PARAM_OUTPUT, SQL_C_SLONG, SQL_INTEGER, 0, 0, &nOutput, 0, &nLenBuffer );

	if ( sReturn == SQL_ERROR || sReturn == SQL_INVALID_HANDLE )
	{		
		GMTOOL_LOGS::LogSqlError( "ERROR:SQLBindParameter" );
		FreeConnection( pConn );
		return DB_ERROR;
	}

	sReturn = ::SQLExecute( pConn->hStmt );
	if ( (sReturn != SQL_SUCCESS) && (sReturn != SQL_SUCCESS_WITH_INFO) )
	{
		GMTOOL_LOGS::LogSqlError( "%s", GetErrorString( pConn->hStmt ) );
		FreeConnection( pConn );
		return DB_ERROR;
	} 
	else
	{
		FreeConnection( pConn );
	}
	return nOutput;
}

int	CGMToolOdbcConn::ReadImage( const TCHAR* objName, int nChaNum, CByteStream &ByteStream )
{
	if (objName == NULL) return DB_ERROR;

	SQLRETURN	sReturn = 0;
	ODBC_STMT*	pConn = NULL;
	SQLCHAR		pBinary[DB_IMAGE_BUF_SIZE] = {0};
	SQLLEN lSize=0; SQLINTEGER lTotalSize=0;	
	
	pConn = GetConnection();
    if (!pConn) return DB_ERROR;	
	
	TCHAR szTemp[128] = {0};
	_snprintf( szTemp, 128, "SELECT %s FROM ChaInfo where (ChaNum=%d)", objName, nChaNum );

	GMTOOL_LOGS::LogSql( "%s", szTemp );

	sReturn = ::SQLExecDirect( pConn->hStmt, (SQLCHAR*)szTemp, SQL_NTS );
	if ( sReturn != SQL_SUCCESS && sReturn != SQL_SUCCESS_WITH_INFO )
	{
		GMTOOL_LOGS::LogSqlError( "%s", GetErrorString( pConn->hStmt ) );
		FreeConnection( pConn );
		return DB_ERROR;
	}
	
	ByteStream.ClearBuffer();

	while ( (sReturn = ::SQLFetch(pConn->hStmt) ) != SQL_NO_DATA )
	{			
		while (1) 
		{
			::memset( pBinary, 0, DB_IMAGE_BUF_SIZE );
			lSize = 0;
			sReturn = ::SQLGetData( pConn->hStmt, 1, SQL_C_BINARY, pBinary, DB_IMAGE_BUF_SIZE, &lSize );
			if (lSize > 0)
			{
				if (lSize > DB_IMAGE_BUF_SIZE) lSize = DB_IMAGE_BUF_SIZE;
				lTotalSize += lSize;
				ByteStream.WriteBuffer( (LPBYTE) pBinary, lSize );
			}

			if (sReturn == SQL_NO_DATA || lSize == 0){
				break;
			}

			Sleep(0);
		}

		if ( lTotalSize < DB_IMAGE_MIN_SIZE ){		
			ByteStream.ClearBuffer ();
		}

		Sleep(0);
	}

	FreeConnection(pConn);
	return DB_OK;
}


int	CGMToolOdbcConn::ReadImage( std::strstream& strTemp, int nChaNum, CByteStream &ByteStream )
{
	SQLRETURN	sReturn = 0;
	ODBC_STMT*	pConn = NULL;
	SQLCHAR		pBinary[DB_IMAGE_BUF_SIZE] = {0};
	SQLLEN lSize=0; SQLINTEGER lTotalSize=0;
	
	pConn = GetConnection();
    if (!pConn) return DB_ERROR;
	
	GMTOOL_LOGS::LogSql( "%s", strTemp.str() );

	sReturn = ::SQLExecDirect( pConn->hStmt, (SQLCHAR*) strTemp.str(), SQL_NTS);
	if (sReturn != SQL_SUCCESS && sReturn != SQL_SUCCESS_WITH_INFO)
	{
		GMTOOL_LOGS::LogSqlError( "%s", GetErrorString( pConn->hStmt ) );
		FreeConnection(pConn);
		return DB_ERROR;
	}
	
	ByteStream.ClearBuffer();

	while ((sReturn = ::SQLFetch(pConn->hStmt)) != SQL_NO_DATA) 
	{			
		while (1) 
		{
			::memset(pBinary, 0, DB_IMAGE_BUF_SIZE);
			lSize = 0;
			sReturn = ::SQLGetData(pConn->hStmt, 1, SQL_C_BINARY, pBinary, DB_IMAGE_BUF_SIZE, &lSize);
			if (lSize > 0)
			{
				if (lSize > DB_IMAGE_BUF_SIZE) lSize = DB_IMAGE_BUF_SIZE;
				lTotalSize += lSize;
				ByteStream.WriteBuffer((LPBYTE) pBinary, lSize);
			}
			if (sReturn == SQL_NO_DATA || lSize == 0){
				break;
			}

			Sleep(0);
		}

		if ( lTotalSize < DB_IMAGE_MIN_SIZE ){		
			ByteStream.ClearBuffer ();
		}

		Sleep(0);
	}

	FreeConnection(pConn);
	return DB_OK;
}

int CGMToolOdbcConn::WriteImage( const TCHAR* strTemp, int nChaNum, BYTE* pData,  int nSize )
{
	SQLRETURN	sReturn = 0;
	ODBC_STMT*	pConn = NULL;
	SQLLEN lSize=0; SQLINTEGER lTotalSize=0;

	pConn = GetConnection();
	if (!pConn) return DB_ERROR;

	GMTOOL_LOGS::LogSql( "%s", strTemp );

	sReturn = ::SQLPrepare(pConn->hStmt, (SQLCHAR*)strTemp, SQL_NTS);
	if (sReturn != SQL_SUCCESS && sReturn != SQL_SUCCESS_WITH_INFO) 
	{
		GMTOOL_LOGS::LogSqlError( "%s", GetErrorString( pConn->hStmt ) );
		FreeConnection(pConn);
		return DB_ERROR;
	}

	SQLLEN cbBinaryParam = SQL_LEN_DATA_AT_EXEC(0);

	sReturn = ::SQLBindParameter(pConn->hStmt, 1, SQL_PARAM_INPUT, SQL_C_BINARY, SQL_LONGVARBINARY, nSize, 0, (SQLPOINTER) 2, 0, &cbBinaryParam);
	if (sReturn != SQL_SUCCESS && sReturn != SQL_SUCCESS_WITH_INFO) 
	{
		FreeConnection(pConn);
		return DB_ERROR;
	}

	sReturn = ::SQLExecute(pConn->hStmt);
	if (sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO)
	{
		GMTOOL_LOGS::LogSqlError( "%s", GetErrorString( pConn->hStmt ) );
		FreeConnection(pConn);
		return DB_ERROR;
	}

	SQLPOINTER pToken;
	while (sReturn == SQL_NEED_DATA) 
	{
		sReturn = ::SQLParamData(pConn->hStmt, &pToken);
		if (sReturn == SQL_NEED_DATA) {				
			::SQLPutData(pConn->hStmt, pData, (SQLINTEGER) nSize);
		}

		Sleep(0);
	}

	FreeConnection(pConn);
	return DB_OK;
}

int CGMToolOdbcConn::WriteImage( std::strstream& strTemp, int nChaNum, BYTE* pData, int nSize )
{
	SQLRETURN	sReturn = 0;
	ODBC_STMT*	pConn = NULL;
	SQLLEN lSize=0; SQLINTEGER lTotalSize=0;

	pConn = GetConnection();
    if (!pConn) return DB_ERROR;
	
	GMTOOL_LOGS::LogSql( "%s", strTemp.str() );

	sReturn = ::SQLPrepare(pConn->hStmt, (SQLCHAR*) strTemp.str(), SQL_NTS);
	if (sReturn != SQL_SUCCESS && sReturn != SQL_SUCCESS_WITH_INFO) 
	{
		GMTOOL_LOGS::LogSqlError( "%s", GetErrorString( pConn->hStmt ) );
		FreeConnection(pConn);
		return DB_ERROR;
	}

	SQLLEN cbBinaryParam = SQL_LEN_DATA_AT_EXEC(0);

	sReturn = ::SQLBindParameter(pConn->hStmt, 1, SQL_PARAM_INPUT,SQL_C_BINARY, SQL_LONGVARBINARY, nSize, 0, (SQLPOINTER) 2, 0, &cbBinaryParam);
	if (sReturn != SQL_SUCCESS && sReturn != SQL_SUCCESS_WITH_INFO) 
	{
		FreeConnection(pConn);
		return DB_ERROR;
	}

	sReturn = ::SQLExecute(pConn->hStmt);
	if (sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO)
    {
		GMTOOL_LOGS::LogSqlError( "%s", GetErrorString( pConn->hStmt ) );
        FreeConnection(pConn);
        return DB_ERROR;
	}
	
	SQLPOINTER pToken;
	while (sReturn == SQL_NEED_DATA) 
	{
		sReturn = ::SQLParamData(pConn->hStmt, &pToken);
		if (sReturn == SQL_NEED_DATA) {				
			::SQLPutData(pConn->hStmt, pData, (SQLINTEGER) nSize);
		}

		Sleep(0);
	}
 
	FreeConnection(pConn);
	return DB_OK;
}

CString	CGMToolOdbcConn::GetErrorString(SQLHSTMT hStmt)
{
	SQLRETURN sReturn = 0;
	SQLCHAR SqlState[6] = {0};
	SQLCHAR Msg[ODBC_ERROR_MESSAGE_LENGTH+1] = {0};
	SQLSMALLINT MsgLen = 0;
	SQLINTEGER nError = 0;
	int nDiag = 0;

	CString strTemp;

	::SQLGetDiagField(SQL_HANDLE_STMT, hStmt, 0, SQL_DIAG_NUMBER, &nDiag, 0, &MsgLen);

	for (nDiag=1;;nDiag++)
	{
		sReturn = ::SQLGetDiagRec(SQL_HANDLE_STMT, hStmt, nDiag, SqlState, &nError, Msg, ODBC_ERROR_MESSAGE_LENGTH,  &MsgLen);
		if (sReturn == SQL_NO_DATA)
			break;
		else
			strTemp.Format(_T("%s, NativeError:%d, %s"),(LPCTSTR) SqlState,  nError, (LPCTSTR) Msg);
	}
	return strTemp;
}

int	CGMToolOdbcConn::ReadImagePet( const TCHAR* objName, int nChaNum, int nPetNum, CByteStream &ByteStream )
{
	if (objName == NULL) return DB_ERROR;

	SQLRETURN	sReturn = 0;
	ODBC_STMT*	pConn = NULL;
	SQLCHAR		pBinary[DB_IMAGE_BUF_SIZE] = {0};
	SQLLEN lSize=0; SQLINTEGER lTotalSize=0;	

	pConn = GetConnection();
	if (!pConn) return DB_ERROR;	

	TCHAR szTemp[128] = {0};
	_snprintf( szTemp, 128, "SELECT %s FROM PetInfo where (PetNum=%d And PetChaNum=%d)", objName, nPetNum, nChaNum );

	GMTOOL_LOGS::LogSql( "%s", szTemp );

	sReturn = ::SQLExecDirect( pConn->hStmt, (SQLCHAR*)szTemp, SQL_NTS );

	if ( sReturn != SQL_SUCCESS && sReturn != SQL_SUCCESS_WITH_INFO )
	{
		GMTOOL_LOGS::LogSqlError( "%s", GetErrorString( pConn->hStmt ) );
		FreeConnection( pConn );
		return DB_ERROR;
	}

	ByteStream.ClearBuffer();

	while ( (sReturn = ::SQLFetch(pConn->hStmt) ) != SQL_NO_DATA )
	{			
		while (1) 
		{
			::memset( pBinary, 0, DB_IMAGE_BUF_SIZE );
			lSize = 0;
			sReturn = ::SQLGetData( pConn->hStmt, 1, SQL_C_BINARY, pBinary, DB_IMAGE_BUF_SIZE, &lSize );
			if (lSize > 0)
			{
				if (lSize > DB_IMAGE_BUF_SIZE) lSize = DB_IMAGE_BUF_SIZE;
				lTotalSize += lSize;
				ByteStream.WriteBuffer( (LPBYTE) pBinary, lSize );
			}
			if (sReturn == SQL_NO_DATA || lSize == 0){
				break;
			}

			Sleep(0);
		}

		if ( lTotalSize < DB_IMAGE_MIN_SIZE ){		
			ByteStream.ClearBuffer ();
		}

		Sleep(0);
	}

	FreeConnection(pConn);
	return DB_OK;
}

int	CGMToolOdbcConn::ReadImageVehicle( const TCHAR* objName, int nVehicleNum, int nCharNum, CByteStream &ByteStream )
{
	if (objName == NULL) return DB_ERROR;

	SQLRETURN	sReturn = 0;
	ODBC_STMT*	pConn = NULL; 
	SQLCHAR		pBinary[DB_IMAGE_BUF_SIZE] = {0};
	SQLLEN lSize=0; SQLINTEGER lTotalSize=0;	

	pConn = GetConnection();
	if (!pConn) return DB_ERROR;	

	TCHAR szTemp[128] = {0};
	_snprintf( szTemp, 128, "SELECT %s FROM VehicleInfo where (VehicleNum=%d) And (VehicleChaNum=%d)", objName, nVehicleNum, nCharNum );

	GMTOOL_LOGS::LogSql( "%s", szTemp );

	sReturn = ::SQLExecDirect( pConn->hStmt, (SQLCHAR*)szTemp, SQL_NTS );

	if ( sReturn != SQL_SUCCESS && sReturn != SQL_SUCCESS_WITH_INFO )
	{
		GMTOOL_LOGS::LogSqlError( "%s", GetErrorString( pConn->hStmt ) );
		FreeConnection( pConn );
		return DB_ERROR;
	}

	ByteStream.ClearBuffer();

	while ( (sReturn = ::SQLFetch(pConn->hStmt) ) != SQL_NO_DATA )
	{			
		while (1) 
		{
			::memset( pBinary, 0, DB_IMAGE_BUF_SIZE );
			lSize = 0;
			sReturn = ::SQLGetData( pConn->hStmt, 1, SQL_C_BINARY, pBinary, DB_IMAGE_BUF_SIZE, &lSize );

			if (lSize > 0)
			{
				if (lSize > DB_IMAGE_BUF_SIZE) lSize = DB_IMAGE_BUF_SIZE;
				lTotalSize += lSize;
				ByteStream.WriteBuffer( (LPBYTE) pBinary, lSize );
			}
			if (sReturn == SQL_NO_DATA || lSize == 0){
				break;
			}

			Sleep(0);
		}

		if ( lTotalSize < DB_IMAGE_MIN_SIZE ){		
			ByteStream.ClearBuffer ();
		}

		Sleep(0);
	}

	FreeConnection(pConn);

	return DB_OK;
}