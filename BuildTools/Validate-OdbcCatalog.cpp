// Tests the production connection helper against isolated, Windows-authenticated DSNs.
#include "../Lib_Network/stdafx.h"
#include "../Lib_Network/s_COdbcSupervisor.h"
#include <cstdio>
static CWinApp app;
int main()
{
    if (!AfxWinInit(GetModuleHandle(NULL), NULL, GetCommandLine(), 0)) return 1;
    const char* names[] = {"Juver2026X64_RanUser", "Juver2026X64_RanGame", "Juver2026X64_RanLog", "Juver2026X64_RanShop"};
    for (size_t i=0; i<_countof(names); ++i)
    {
        COdbcSupervisor database(names[i], "", "", "DisplayLabelIsNotCatalog");
        if (database.OpenDB() != DB_OK) return 2;
        CString identifier;
        if (!database.GetDatabaseIdentifier(identifier)) return 3;
        CString expected;
        expected.Format("[%s]", names[i]);
        if (identifier != expected) return 4;
        CString cached;
        if (!database.GetDatabaseIdentifier(cached) || cached != expected) return 5;
        database.SetDBName("AnotherDisplayLabel");
        if (!database.GetDatabaseIdentifier(cached) || cached != expected) return 6;
        ODBC_STMT* connection=database.GetConnection();
        if (!connection) return 7;
        SQLRETURN result=SQLExecDirectA(connection->hStmt,(SQLCHAR*)"SELECT DB_NAME()",SQL_NTS);
        if (!SQL_SUCCEEDED(result) || !SQL_SUCCEEDED(SQLFetch(connection->hStmt))) { database.FreeConnection(connection); return 8; }
        SQLCHAR catalog[256]={}; SQLLEN length=0;
        result=SQLGetData(connection->hStmt,1,SQL_C_CHAR,catalog,sizeof(catalog),&length);
        database.FreeConnection(connection);
        if (!SQL_SUCCEEDED(result) || strcmp((const char*)catalog,names[i])) return 9;
        std::printf("PASS production COdbcSupervisor: %s; cached/reloaded catalog and ordinary query.\n", names[i]);
    }
    COdbcEnv::ReleaseInstance();
    return 0;
}