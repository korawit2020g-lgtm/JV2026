Juver2026 x64 isolated local database setup

Instance: .\SQLEXPRESS (SQL Server 2005 Express 9.00.3042)
Authentication: the current Windows user; existing instance security was not changed.

Four new databases and matching 64-bit USER DSNs:
  Juver2026X64_RanUser
  Juver2026X64_RanGame
  Juver2026X64_RanLog
  Juver2026X64_RanShop
Driver: SQL Native Client. Trusted_Connection=Yes. Native server cfg UID/PWD fields empty.
The USER DSNs belong to this Windows account; run the development servers under this account.

Files:
  Initialize-Juver2026X64.ps1 creates the unique databases from the supplied base dumps.
  Configure-UserDsns.ps1 creates missing isolated USER DSNs.
  Update-RuntimeSchema.ps1 adds fields used by current C++ code but absent from the old dumps.
  Seed-LocalTest.ps1 inserts SG1/Svr0 AgentType4 topology and a normal test player using user_register.
  Test-QuerySchema.ps1 checks all 13 catalog-aware queries, normal GetUserInfo and character-create columns.
  Test-LocalAuth.ps1 checks rejection/acceptance using genuine user_verify, then rolls back test writes.
  setup-state.json and logs record ownership, source batches and completion.
  *.schema.sql and *.runtime-columns.sql are isolated offline rewrites/migrations; originals stay untouched.

Run scripts in Windows PowerShell 5.1, for example:
  powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Test-QuerySchema.ps1
The execution policy flag applies only to that process; no machine/user policy was changed.

Initialize's default rerun leaves existing databases unchanged.
-ResumeOwnedSetup is restricted to an incomplete setup with matching local receipt/database ownership tag.
Runtime migrations require the same ownership tag and add missing columns only; they never reset records.
No original RanUser/RanGame/RanLog/RanShop database aliases were created.
The application discovers each actual database catalog from its DSN connection.

Test username: x64test. UserType=0 (USER_TYPE_COMMON), available, offline after validation.
Private generated password and secondary recovery values exist only in:
  D:\Juver2010\jv2026-x64\dev-credentials.json
That file is restricted to the current Windows user and SYSTEM. Do not publish or log its contents.
The local SP_MINCOMS profile uses use_login_control=true and use_login_control_md5=false,
matching the source's normal TEA-protected transit and supplied user_verify password comparison.
No GM privileges, authentication bypass, fake success procedure or prebuilt character was added.

Native validations:
  _Bin\x64\Release\OdbcCatalogCheck.exe links the real network/core libraries.
  It tests all four production COdbcSupervisor connections, actual/cached/reloaded catalogs and queries.
  _Build\x64\EnginePortCheck\OdbcNativeCheck.exe separately checks exact SQLConnect with empty UID/PWD.

Runtime schema additions are based on active source fields:
  s_COdbcGameChaCreate/Get/Save, s_cOdbcGameGlobalRankings, s_cOdbcGameDailyLogin,
  s_cOdbcGameBattlepass, s_cOdbcGameChaPlatBuff, s_COdbcShop, s_COdbcUserGetUserInfo.
New account/character counters default to zero; platinum is inactive with epoch expiry;
new shop items default hidden. Serialized images use the same IMAGE type as legacy fields.
No store products or game characters were fabricated.