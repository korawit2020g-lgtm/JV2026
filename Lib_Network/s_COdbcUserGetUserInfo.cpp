#include "stdafx.h"
#include "./s_COdbcManager.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// 대만/홍콩/중국
//itemmall
int COdbcManager::GetPoints( int nChaNum , DWORD dwUserID , DWORD dwClientID , int *PPoints , int *VPPoints )
{
if (dwUserID <= 0 || nChaNum <= 0)
	{
		return DB_ERROR;
	}
	
	SQLRETURN	sReturn = 0;
	ODBC_STMT* pConn = m_pUserDB->GetConnection();
	if (!pConn)	return DB_ERROR;

	SQLINTEGER nUserPoint	  = 0; SQLLEN cbUserPoint	   = SQL_NTS;
	SQLINTEGER nBattlePoint	  = 0; SQLLEN cbBattlePoint	   = SQL_NTS;
	// 중국 GameTime Check를 위해서 추가

	TCHAR szTemp[256] = {0};
	_snprintf( szTemp, 256, "SELECT UserPoint, UserPoint2 FROM UserInfo WHERE UserNum='%d'",
							dwUserID );


    sReturn = ::SQLExecDirect(pConn->hStmt, 
							  (SQLCHAR*)szTemp, 
							  SQL_NTS);

	if ((sReturn != SQL_SUCCESS) && (sReturn != SQL_SUCCESS_WITH_INFO)) 
	{
        Print(szTemp);
		Print(GetErrorString(pConn->hStmt));
		m_pUserDB->FreeConnection(pConn);

		return DB_ERROR;
	}
	else
	{
		while(true)
		{
            sReturn = ::SQLFetch(pConn->hStmt);
			if (sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO)
			{
                Print(szTemp);
		        Print(GetErrorString(pConn->hStmt));
				m_pUserDB->FreeConnection(pConn);
				return DB_ERROR;
			}
 			if (sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO)
			{	
				::SQLGetData(pConn->hStmt, 1, SQL_C_LONG,           &nUserPoint, 0, &cbUserPoint);
				::SQLGetData(pConn->hStmt, 2, SQL_C_LONG,           &nBattlePoint, 0, &cbBattlePoint);

				*PPoints	= nUserPoint;
				*VPPoints	= nBattlePoint;
				
			}
			else
			{
				break;
			}
        }
	}
	m_pUserDB->FreeConnection(pConn);

    return DB_OK;
}

USER_INFO_BASIC COdbcManager::GetUserInfo(
	const TCHAR* szUsrId,
	const TCHAR* szPasswd )
{
	USER_INFO_BASIC uib;	

	uib.nUserNum = 0;

	if (szUsrId != NULL)
	{
		::StringCchCopy(uib.szUserID, USR_ID_LENGTH+1, szUsrId);
	}

	//std::strstream strTemp;
	//strTemp << "SELECT UserNum, UserID, LastLoginDate ";
	//strTemp << "FROM UserInfo WITH (NOLOCK) WHERE UserID = '";
	//strTemp << szUsrId;
	//strTemp << "' AND UserPass ='";
	//strTemp << szPasswd << "'";
	//strTemp << std::ends;

	TCHAR szTemp[256] = {0};
	_snprintf( szTemp, 256, "SELECT UserNum, UserID, LastLoginDate "
							"FROM UserInfo WITH (NOLOCK) WHERE UserID = '%s' AND UserPass ='%s'",
							szUsrId, szPasswd );

	SQLRETURN	sReturn = 0;
	ODBC_STMT* pConn = m_pUserDB->GetConnection();
	if (!pConn)	return uib;

	SQLINTEGER nUserNum=0; SQLLEN cbUserNum=SQL_NTS;

	sReturn = ::SQLExecDirect(pConn->hStmt, 
							  (SQLCHAR*)szTemp, 
							  SQL_NTS);

	if ((sReturn != SQL_SUCCESS) && (sReturn != SQL_SUCCESS_WITH_INFO)) 
	{
        Print(szTemp);
		Print(GetErrorString(pConn->hStmt));

		//strTemp.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.
	}
	else
	{
		while(true)
		{
			sReturn = ::SQLFetch(pConn->hStmt);
			if (sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO)
			{				
				break;
			}

 			if (sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO)
			{	
				::SQLGetData(pConn->hStmt, 1, SQL_C_LONG, &nUserNum, 0, &cbUserNum);
				uib.nUserNum = nUserNum;
			}
			else
			{
				break;		
			}
		}

		//strTemp.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.
	}
	m_pUserDB->FreeConnection(pConn);

	return uib;
}

/**
* 사용자 정보를 가져온다
* Thailand
* \param szUserID 
* \param pMsg 
* \return 
*/
int COdbcManager::ThaiGetUserInfo(
	const TCHAR* szUserID, 
	NET_LOGIN_FEEDBACK_DATA2* pMsg )
{
	SQLRETURN	sReturn = 0;
	ODBC_STMT* pConn = m_pUserDB->GetConnection();
	if (!pConn)	return DB_ERROR;

    SQLINTEGER nUserNum       = 0; SQLLEN cbUserNum       = SQL_NTS;
    SQLINTEGER nUserType      = 0; SQLLEN cbUserType      = SQL_NTS;
    SQLINTEGER nChaRemain     = 0; SQLLEN cbChaRemain     = SQL_NTS;
    SQLINTEGER nChaTestRemain = 0; SQLLEN cbChaTestRemain = SQL_NTS;
	SQLINTEGER nUserThaiFlag  = 0; SQLLEN cbUserThaiFlag  = SQL_NTS;
    
    TIMESTAMP_STRUCT sPremiumDate;   SQLLEN cbPremiumDate   = SQL_NTS;
	TIMESTAMP_STRUCT sChatBlockDate; SQLLEN cbChatBlockDate = SQL_NTS;
    
	/* user flag verified, Juver, 2020/02/22 */
	SQLINTEGER nUserFlagVerified  = 0; SQLLEN cbUserFlagVerified  = SQL_NTS;

	/* user flag restricted, Juver, 2020/04/20 */
	SQLINTEGER nUserFlagRestricted  = 0; SQLLEN cbUserFlagRestricted  = SQL_NTS;

	/* login device check, Juver, 2020/11/06 */
	SQLINTEGER nUserLoginDeviceCheck  = 0; SQLLEN cbUserLoginDeviceCheck  = SQL_NTS;

 //   std::strstream strTemp;
	//strTemp << "SELECT UserNum, UserType, PremiumDate, ChaRemain, ChaTestRemain, ChatBlockDate, UserThaiFlag FROM UserInfo WHERE UserID='" << szUserID << "'";
	//strTemp << std::ends;

	TCHAR szTemp[256] = {0};
	_snprintf( szTemp, 256, "SELECT UserNum, UserType, PremiumDate, ChaRemain, "
							"ChaTestRemain, ChatBlockDate, UserThaiFlag, UserFlagVerified, UserFlagRestricted, UserLoginDeviceCheck FROM UserInfo WHERE UserID='%s'",
							szUserID );

    sReturn = ::SQLExecDirect(pConn->hStmt, 
							  (SQLCHAR*)szTemp, 
							  SQL_NTS);

	if ((sReturn != SQL_SUCCESS) && (sReturn != SQL_SUCCESS_WITH_INFO)) 
	{
        Print(szTemp);
		Print(GetErrorString(pConn->hStmt));
		m_pUserDB->FreeConnection(pConn);

		//strTemp.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.

		return DB_ERROR;
	}
	else
	{
		while(true)
		{
            sReturn = ::SQLFetch(pConn->hStmt);
			if (sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO)
			{
                Print(szTemp);
		        Print(GetErrorString(pConn->hStmt));
				m_pUserDB->FreeConnection(pConn);

				//strTemp.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.
				return DB_ERROR;
			}
 			if (sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO)
			{	
				::SQLGetData(pConn->hStmt, 1, SQL_C_LONG,           &nUserNum,       0, &cbUserNum);
                ::SQLGetData(pConn->hStmt, 2, SQL_C_LONG,           &nUserType,      0, &cbUserType);
                ::SQLGetData(pConn->hStmt, 3, SQL_C_TYPE_TIMESTAMP, &sPremiumDate,   0, &cbPremiumDate);
                ::SQLGetData(pConn->hStmt, 4, SQL_C_LONG,           &nChaRemain,     0, &cbChaRemain);
                ::SQLGetData(pConn->hStmt, 5, SQL_C_LONG,           &nChaTestRemain, 0, &cbChaTestRemain);
				::SQLGetData(pConn->hStmt, 6, SQL_C_TYPE_TIMESTAMP, &sChatBlockDate, 0, &cbChatBlockDate);
				::SQLGetData(pConn->hStmt, 7, SQL_C_LONG,           &nUserThaiFlag,  0, &cbUserThaiFlag);

				/* user flag verified, Juver, 2020/02/22 */
				::SQLGetData(pConn->hStmt, 8, SQL_C_LONG,           &nUserFlagVerified,  0, &cbUserFlagVerified);

				/* user flag restricted, Juver, 2020/04/20 */
				::SQLGetData(pConn->hStmt, 9, SQL_C_LONG,           &nUserFlagRestricted,  0, &cbUserFlagRestricted);

				/* login device check, Juver, 2020/11/06 */
				::SQLGetData(pConn->hStmt, 10, SQL_C_LONG,           &nUserLoginDeviceCheck,  0, &cbUserLoginDeviceCheck);

                pMsg->nUserNum       = nUserNum;
                pMsg->nUserType      = nUserType;
				pMsg->uChaRemain     = (USHORT) nChaRemain;
                pMsg->uChaTestRemain = (USHORT) nChaTestRemain;
				pMsg->wThaiFlag      = (WORD) nUserThaiFlag; // Thailand 사용자 타입 플래그

				VerifyTimeValid( "COdbcManager::ThaiGetUserInfo", "sPremiumDate", sPremiumDate );
				VerifyTimeValid( "COdbcManager::ThaiGetUserInfo", "sChatBlockDate", sChatBlockDate );

                CTime cTemp(sPremiumDate.year, sPremiumDate.month,  sPremiumDate.day, 
                            sPremiumDate.hour, sPremiumDate.minute, sPremiumDate.second);
                pMsg->tPremiumTime   = cTemp.GetTime();

				CTime cTemp2(sChatBlockDate.year, sChatBlockDate.month,  sChatBlockDate.day,
                             sChatBlockDate.hour, sChatBlockDate.minute, sChatBlockDate.second);
				pMsg->tChatBlockTime = cTemp2.GetTime();

				/* user flag verified, Juver, 2020/02/25 */
				pMsg->bUserFlagVerified = cast_bool( BOOL(nUserFlagVerified) );	

				/* user flag restricted, Juver, 2020/04/20 */
				pMsg->bUserFlagRestricted = cast_bool( BOOL(nUserFlagRestricted) );	

				/* login device check, Juver, 2020/11/06 */
				pMsg->bUserLoginDeviceCheck = cast_bool( BOOL(nUserLoginDeviceCheck) );	
			}
			else
			{
				break;
			}
        }

		//strTemp.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.
	}
	m_pUserDB->FreeConnection(pConn);

	// 극강부 추가
	// 극강부 생성 가능 여부를 체크하기 위해서
	sReturn = 0;
	pConn = m_pGameDB->GetConnection();
	if (!pConn)	return DB_ERROR;

	SQLINTEGER nExtremeM = 0; SQLLEN cbExtremeM = SQL_NTS;
	SQLINTEGER nExtremeW = 0; SQLLEN cbExtremeW = SQL_NTS;

	// 극강부 생성가능 여부 체크 
	//std::strstream strTemp1;
	//strTemp1 << "Exec sp_Extreme ";
	//strTemp1 << nUserNum;
	//strTemp1 << std::ends;

	_snprintf( szTemp, 256, "Exec sp_Extreme %d", nUserNum );

	sReturn = ::SQLExecDirect(pConn->hStmt,
							(SQLCHAR*)szTemp,
							SQL_NTS);

	if ((sReturn != SQL_SUCCESS) && (sReturn != SQL_SUCCESS_WITH_INFO)) 
	{		
		Print(szTemp);		
		Print(GetErrorString(pConn->hStmt));
		m_pGameDB->FreeConnection(pConn);

		//strTemp1.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.
		return DB_ERROR;
	}

	while (true)
	{
		sReturn = ::SQLFetch(pConn->hStmt);
		if (sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO)
        {
			Print(szTemp);		
			Print(GetErrorString(pConn->hStmt));
            m_pGameDB->FreeConnection(pConn);

			//strTemp1.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.
            return DB_ERROR;
		}

		if (sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO)
		{
			// Bind data
			::SQLGetData( pConn->hStmt, 1, SQL_C_LONG, &nExtremeM, 0, &cbExtremeM );
			::SQLGetData( pConn->hStmt, 2, SQL_C_LONG, &nExtremeW, 0, &cbExtremeW );
			pMsg->nExtremeM = nExtremeM;
			pMsg->nExtremeW = nExtremeW;
		}
		else
		{
			break;
		}
		Sleep( 0 );
	}

	//strTemp1.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.

	m_pGameDB->FreeConnection(pConn);

    return DB_OK;
}

/**
* 사용자 정보를 가져와서 Agent 로 전송
*/
int COdbcManager::GetUserInfo(
	const TCHAR* szUserID,
	NET_LOGIN_FEEDBACK_DATA2* pMsg )
{
	SQLRETURN	sReturn = 0;
	ODBC_STMT* pConn = m_pUserDB->GetConnection();
	if (!pConn)	return DB_ERROR;

    SQLINTEGER nUserNum       = 0; SQLLEN cbUserNum       = SQL_NTS;
    SQLINTEGER nUserType      = 0; SQLLEN cbUserType      = SQL_NTS;
    SQLINTEGER nChaRemain     = 0; SQLLEN cbChaRemain     = SQL_NTS;
    SQLINTEGER nChaTestRemain = 0; SQLLEN cbChaTestRemain = SQL_NTS;
	//SQLINTEGER nUserPoint	  = 0; SQLLEN cbUserPoint	   = SQL_NTS;
	SQLINTEGER nBattlePoint	  = 0; SQLLEN cbBattlePoint	   = SQL_NTS;
    
    TIMESTAMP_STRUCT sPremiumDate;   SQLLEN cbPremiumDate   = SQL_NTS;
	TIMESTAMP_STRUCT sChatBlockDate; SQLLEN cbChatBlockDate = SQL_NTS;	

	/*dmk14 ingame web*/
	SQLINTEGER nPlayTime	  = 0; SQLLEN cbPlayTime	   = SQL_NTS;
	SQLINTEGER nUserPoint     = 0; SQLLEN cbUserPoint     = SQL_NTS;
	SQLINTEGER nUserPoint2     = 0; SQLLEN cbUserPoint2     = SQL_NTS;

	SQLCHAR    szEmail[USR_INFOMAIL_LENGTH+1] = {0}; SQLLEN cbEmail = SQL_NTS;
    
 //   std::strstream strTemp;
	//strTemp << "SELECT UserNum, UserType, PremiumDate, ChaRemain, ChaTestRemain, ChatBlockDate FROM UserInfo WHERE UserID='" << szUserID << "'";
	//strTemp << std::ends;
	TIMESTAMP_STRUCT sLastLoginTime; SQLLEN cbLastLoginTime = SQL_NTS;	
#if defined( CH_PARAM )
	// 중국 GameTime Check를 위해서 추가

	SQLINTEGER nChinaGameTime = 0; SQLLEN cbChinaGameTime = SQL_NTS;
	SQLINTEGER nChinaOfflineTime = 0; SQLLEN cbChinaOfflineTime = SQL_NTS;
	SQLINTEGER nChinaUserAge = 0; SQLLEN cbChinaUserAge = SQL_NTS;


	TCHAR szTemp[256] = {0};
	_snprintf( szTemp, 256, "SELECT UserNum, UserType, PremiumDate, ChaRemain, "
							"ChaTestRemain, ChatBlockDate, GameTime, OfflineTime, LastLoginDate, UserAge, UserFlagVerified, UserFlagRestricted, UserLoginDeviceCheck FROM UserInfo WHERE UserID='%s'",
							szUserID );
#elif defined(_RELEASED)

	TCHAR szTemp[256] = {0};
	_snprintf( szTemp, 256, "SELECT UserNum, UserType, PremiumDate, ChaRemain, "
							"ChaTestRemain, ChatBlockDate, LastLoginDate, UserFlagVerified, UserFlagRestricted, UserLoginDeviceCheck, UserPoint, UserPoint2, UserEmail, PlayTime FROM UserInfo WHERE UserID='%s'",
							szUserID );

#else

	/*dmk14 ingame web*/
	/*TCHAR szTemp[256] = {0};
	_snprintf( szTemp, 256, "SELECT UserNum, UserType, UserType2, PremiumDate, ChaRemain, "
		"ChaTestRemain, ChatBlockDate, PlayTime, UserPoint, UserPoint2, UserEmail FROM UserInfo WHERE UserID='%s'",
		szUserID );*/

	TCHAR szTemp[256] = {0};
	_snprintf( szTemp, 256, "SELECT UserNum, UserType, PremiumDate, ChaRemain, "
							"ChaTestRemain, ChatBlockDate, UserFlagVerified, UserFlagRestricted, UserLoginDeviceCheck, UserPoint, UserPoint2, UserEmail, PlayTime FROM UserInfo WHERE UserID='%s'",
							szUserID );
							
#endif

	/* user flag verified, Juver, 2020/02/22 */
	SQLINTEGER nUserFlagVerified  = 0; SQLLEN cbUserFlagVerified  = SQL_NTS;

	/* user flag restricted, Juver, 2020/04/20 */
	SQLINTEGER nUserFlagRestricted  = 0; SQLLEN cbUserFlagRestricted  = SQL_NTS;

	/* login device check, Juver, 2020/11/06 */
	SQLINTEGER nUserLoginDeviceCheck  = 0; SQLLEN cbUserLoginDeviceCheck  = SQL_NTS;

    sReturn = ::SQLExecDirect(pConn->hStmt, 
							  (SQLCHAR*)szTemp, 
							  SQL_NTS);

	if ((sReturn != SQL_SUCCESS) && (sReturn != SQL_SUCCESS_WITH_INFO)) 
	{
        Print(szTemp);
		Print(GetErrorString(pConn->hStmt));
		m_pUserDB->FreeConnection(pConn);

		//strTemp.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.

		return DB_ERROR;
	}
	else
	{
#if defined( CH_PARAM )
		while(true)
		{
            sReturn = ::SQLFetch(pConn->hStmt);
			if (sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO)
			{
                Print(szTemp);
		        Print(GetErrorString(pConn->hStmt));
				m_pUserDB->FreeConnection(pConn);

				//strTemp.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.
				return DB_ERROR;
			}
 			if (sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO)
			{	
				::SQLGetData(pConn->hStmt, 1, SQL_C_LONG,           &nUserNum,       0, &cbUserNum);
                ::SQLGetData(pConn->hStmt, 2, SQL_C_LONG,           &nUserType,      0, &cbUserType);
                ::SQLGetData(pConn->hStmt, 3, SQL_C_TYPE_TIMESTAMP, &sPremiumDate,   0, &cbPremiumDate);
                ::SQLGetData(pConn->hStmt, 4, SQL_C_LONG,           &nChaRemain,     0, &cbChaRemain);
                ::SQLGetData(pConn->hStmt, 5, SQL_C_LONG,           &nChaTestRemain, 0, &cbChaTestRemain);
				::SQLGetData(pConn->hStmt, 6, SQL_C_TYPE_TIMESTAMP, &sChatBlockDate, 0, &cbChatBlockDate);

				::SQLGetData(pConn->hStmt, 7, SQL_C_LONG,           &nChinaGameTime, 0, &cbChinaGameTime);
				::SQLGetData(pConn->hStmt, 8, SQL_C_LONG,           &nChinaOfflineTime, 0, &cbChinaOfflineTime);
				::SQLGetData(pConn->hStmt, 9, SQL_C_TYPE_TIMESTAMP, &sLastLoginTime, 0, &cbLastLoginTime);
				::SQLGetData(pConn->hStmt, 10, SQL_C_LONG,           &nChinaUserAge, 0, &cbChinaUserAge);

				/* user flag verified, Juver, 2020/02/22 */
				::SQLGetData(pConn->hStmt, 11, SQL_C_LONG,           &nUserFlagVerified, 0, &cbUserFlagVerified);

				/* user flag restricted, Juver, 2020/04/20 */
				::SQLGetData(pConn->hStmt, 12, SQL_C_LONG,           &nUserFlagRestricted,  0, &cbUserFlagRestricted);

				/* login device check, Juver, 2020/11/06 */
				::SQLGetData(pConn->hStmt, 13, SQL_C_LONG,           &nUserLoginDeviceCheck,  0, &cbUserLoginDeviceCheck);
				
				::SQLGetData(pConn->hStmt, 14, SQL_C_LONG,           &nUserPoint, 0, &cbUserPoint);
				::SQLGetData(pConn->hStmt, 15, SQL_C_LONG,           &nBattlePoint, 0, &cbBattlePoint); //userpanel

                pMsg->nUserNum       = nUserNum;
                pMsg->nUserType      = nUserType;
				pMsg->uChaRemain     = (USHORT) nChaRemain;
                pMsg->uChaTestRemain = (USHORT) nChaTestRemain;

				VerifyTimeValid( "COdbcManager::GetUserInfo", "sLastLoginTime", sLastLoginTime );
				VerifyTimeValid( "COdbcManager::GetUserInfo", "sPremiumDate", sPremiumDate );
				VerifyTimeValid( "COdbcManager::GetUserInfo", "sChatBlockDate", sChatBlockDate );

                CTime cTemp(sPremiumDate.year, sPremiumDate.month,  sPremiumDate.day, 
                            sPremiumDate.hour, sPremiumDate.minute, sPremiumDate.second);
                pMsg->tPremiumTime   = cTemp.GetTime();

				CTime cTemp2(sChatBlockDate.year, sChatBlockDate.month,  sChatBlockDate.day,
                             sChatBlockDate.hour, sChatBlockDate.minute, sChatBlockDate.second);
				pMsg->tChatBlockTime = cTemp2.GetTime();

				pMsg->nChinaGameTime	= nChinaGameTime;
				pMsg->nChinaOfflineTime	= nChinaOfflineTime;

				CTime cTemp3(sLastLoginTime.year, sLastLoginTime.month,  sLastLoginTime.day,
                             sLastLoginTime.hour, sLastLoginTime.minute, sLastLoginTime.second);
				pMsg->tLastLoginTime = cTemp3.GetTime();
				
				pMsg->nChinaUserAge = nChinaUserAge;
				
				pMsg->uUserPoints	= nUserPoint;
				pMsg->uBattlePoints	= nBattlePoint;

				/* user flag verified, Juver, 2020/02/25 */
				pMsg->bUserFlagVerified = cast_bool( BOOL(nUserFlagVerified) );	

				/* user flag restricted, Juver, 2020/04/20 */
				pMsg->bUserFlagRestricted = cast_bool( BOOL(nUserFlagRestricted) );	

				/* login device check, Juver, 2020/11/06 */
				pMsg->bUserLoginDeviceCheck = cast_bool( BOOL(nUserLoginDeviceCheck) );	
			}
			else
			{
				break;
			}
        }
 
#else
		while(true)
		{
            sReturn = ::SQLFetch(pConn->hStmt);
			if (sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO)
			{
                Print(szTemp);
		        Print(GetErrorString(pConn->hStmt));
				m_pUserDB->FreeConnection(pConn);

				//strTemp.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.
				return DB_ERROR;
			}
 			if (sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO)
			{	
				::SQLGetData(pConn->hStmt, 1, SQL_C_LONG,           &nUserNum,       0, &cbUserNum);
                ::SQLGetData(pConn->hStmt, 2, SQL_C_LONG,           &nUserType,      0, &cbUserType);
                ::SQLGetData(pConn->hStmt, 3, SQL_C_TYPE_TIMESTAMP, &sPremiumDate,   0, &cbPremiumDate);
                ::SQLGetData(pConn->hStmt, 4, SQL_C_LONG,           &nChaRemain,     0, &cbChaRemain);
                ::SQLGetData(pConn->hStmt, 5, SQL_C_LONG,           &nChaTestRemain, 0, &cbChaTestRemain);
				::SQLGetData(pConn->hStmt, 6, SQL_C_TYPE_TIMESTAMP, &sChatBlockDate, 0, &cbChatBlockDate);
				/*dmk14 ingame web*/
				::SQLGetData(pConn->hStmt, 7, SQL_C_LONG,           &nPlayTime,		 0, &cbPlayTime);
				::SQLGetData(pConn->hStmt, 8, SQL_C_LONG,           &nUserPoint,     0, &cbUserPoint);
				::SQLGetData(pConn->hStmt, 9, SQL_C_LONG,           &nUserPoint2,     0, &cbUserPoint2);
				::SQLGetData(pConn->hStmt, 10, SQL_C_CHAR, szEmail   ,USR_INFOMAIL_LENGTH+1,&cbEmail); 
#if defined(_RELEASED)
				::SQLGetData(pConn->hStmt, 7, SQL_C_TYPE_TIMESTAMP, &sLastLoginTime, 0, &cbLastLoginTime);
				::SQLGetData(pConn->hStmt, 8, SQL_C_LONG,           &nUserPoint, 0, &cbUserPoint);
				::SQLGetData(pConn->hStmt, 9, SQL_C_LONG,           &nBattlePoint, 0, &cbBattlePoint);
#endif

#if defined(_RELEASED)
				/* user flag verified, Juver, 2020/02/22 */
				::SQLGetData(pConn->hStmt, 8, SQL_C_LONG,           &nUserFlagVerified, 0, &cbUserFlagVerified);

				/* user flag restricted, Juver, 2020/04/20 */
				::SQLGetData(pConn->hStmt, 9, SQL_C_LONG,           &nUserFlagRestricted,  0, &cbUserFlagRestricted);

				/* login device check, Juver, 2020/11/06 */
				::SQLGetData(pConn->hStmt, 10, SQL_C_LONG,           &nUserLoginDeviceCheck,  0, &cbUserLoginDeviceCheck);
#else
				/* user flag verified, Juver, 2020/02/22 */
				::SQLGetData(pConn->hStmt, 7, SQL_C_LONG,           &nUserFlagVerified, 0, &cbUserFlagVerified);

				/* user flag restricted, Juver, 2020/04/20 */
				::SQLGetData(pConn->hStmt, 8, SQL_C_LONG,           &nUserFlagRestricted,  0, &cbUserFlagRestricted);

				/* login device check, Juver, 2020/11/06 */
				::SQLGetData(pConn->hStmt, 9, SQL_C_LONG,           &nUserLoginDeviceCheck,  0, &cbUserLoginDeviceCheck);
#endif

                pMsg->nUserNum       = nUserNum;
                pMsg->nUserType      = nUserType;
				pMsg->uChaRemain     = (USHORT) nChaRemain;
                pMsg->uChaTestRemain = (USHORT) nChaTestRemain;

				VerifyTimeValid( "COdbcManager::GetUserInfo", "sPremiumDate", sPremiumDate );
				VerifyTimeValid( "COdbcManager::GetUserInfo", "sChatBlockDate", sChatBlockDate );

                CTime cTemp(sPremiumDate.year, sPremiumDate.month,  sPremiumDate.day, 
                            sPremiumDate.hour, sPremiumDate.minute, sPremiumDate.second);
                pMsg->tPremiumTime   = cTemp.GetTime();

				CTime cTemp2(sChatBlockDate.year, sChatBlockDate.month,  sChatBlockDate.day,
                             sChatBlockDate.hour, sChatBlockDate.minute, sChatBlockDate.second);
				pMsg->tChatBlockTime = cTemp2.GetTime();

				/*dmk14 ingame web*/
				pMsg->dwPPoints	= nUserPoint;
				pMsg->dwVPoints	= nUserPoint2;
				pMsg->dwGameTime		= nPlayTime;

				if (cbEmail != 0 && cbEmail != -1)
				::StringCchCopy(pMsg->szEmail, USR_INFOMAIL_LENGTH, (const char*) szEmail);
				
				

#if defined(_RELEASED)
				VerifyTimeValid( "COdbcManager::GetUserInfo", "sLastLoginTime", sLastLoginTime );

				CTime cTemp3(sLastLoginTime.year, sLastLoginTime.month,  sLastLoginTime.day,
					sLastLoginTime.hour, sLastLoginTime.minute, sLastLoginTime.second);
				pMsg->tLastLoginTime = cTemp3.GetTime();
				pMsg->uUserPoints	= nUserPoint;
				pMsg->uBattlePoints	= nBattlePoint;
#endif

				/* user flag verified, Juver, 2020/02/25 */
				pMsg->bUserFlagVerified = cast_bool( BOOL(nUserFlagVerified) );	

				/* user flag restricted, Juver, 2020/04/20 */
				pMsg->bUserFlagRestricted = cast_bool( BOOL(nUserFlagRestricted) );	

				/* login device check, Juver, 2020/11/06 */
				pMsg->bUserLoginDeviceCheck = cast_bool( BOOL(nUserLoginDeviceCheck) );	
			}
			else
			{
				break;
			}
        }
#endif
		//strTemp.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.
	}
	m_pUserDB->FreeConnection(pConn);

	// 극강부 추가
	// 극강부 생성 가능 여부를 체크하기 위해서
	sReturn = 0;
	pConn = m_pGameDB->GetConnection(); 
	if (!pConn)	return DB_ERROR;

	SQLINTEGER nExtremeM = 0; SQLLEN cbExtremeM = SQL_NTS;
	SQLINTEGER nExtremeW = 0; SQLLEN cbExtremeW = SQL_NTS;

	// 극강부 생성가능 여부 체크 
	//std::strstream strTemp1;
	//strTemp1 << "Exec sp_Extreme ";
	//strTemp1 << nUserNum;
	//strTemp1 << std::ends;

	_snprintf( szTemp, 256, "Exec sp_Extreme %d", nUserNum );

	sReturn = ::SQLExecDirect(pConn->hStmt,
							(SQLCHAR*)szTemp, 
							SQL_NTS);

	if ((sReturn != SQL_SUCCESS) && (sReturn != SQL_SUCCESS_WITH_INFO)) 
	{		
		Print(szTemp);		
		Print(GetErrorString(pConn->hStmt));
		m_pGameDB->FreeConnection(pConn);

		//strTemp1.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.
		return DB_ERROR;
	}

	while (true)
	{
		sReturn = ::SQLFetch(pConn->hStmt);
		if (sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO)
        {
			Print(szTemp);		
			Print(GetErrorString(pConn->hStmt));
            m_pGameDB->FreeConnection(pConn);

			//strTemp1.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.
            return DB_ERROR;
		}

		if (sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO)
		{
			// Bind data
			::SQLGetData( pConn->hStmt, 1, SQL_C_LONG, &nExtremeM, 0, &cbExtremeM );
			::SQLGetData( pConn->hStmt, 2, SQL_C_LONG, &nExtremeW, 0, &cbExtremeW );
			pMsg->nExtremeM = nExtremeM;
			pMsg->nExtremeW = nExtremeW;
		}
		else
		{
			break;
		}
		Sleep( 0 );
	}

	//strTemp1.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.

	m_pGameDB->FreeConnection(pConn);

    return DB_OK;
}

/**
* DAUM : 사용자 정보를 가져와서 Agent 로 전송
*/
int COdbcManager::DaumGetUserInfo(
	const TCHAR* szGID,
	DAUM_NET_LOGIN_FEEDBACK_DATA2* pMsg )
{
    SQLRETURN	sReturn = 0;
	ODBC_STMT* pConn = m_pUserDB->GetConnection();
	if (!pConn)	return DB_ERROR;

    SQLINTEGER nUserNum  = 0; SQLLEN cbUserNum   = SQL_NTS;
    SQLINTEGER nUserType = 0; SQLLEN cbUserType   = SQL_NTS;
    SQLINTEGER nChaRemain = 0; SQLLEN cbChaRemain = SQL_NTS;
    SQLINTEGER nChaTestRemain = 0; SQLLEN cbChaTestRemain = SQL_NTS;
    
    TIMESTAMP_STRUCT sPremiumDate;   SQLLEN cbPremiumDate   = SQL_NTS;
	TIMESTAMP_STRUCT sChatBlockDate; SQLLEN cbChatBlockDate = SQL_NTS;
    
	/* user flag verified, Juver, 2020/02/22 */
	SQLINTEGER nUserFlagVerified = 0; SQLLEN cbUserFlagVerified = SQL_NTS;

	/* user flag restricted, Juver, 2020/04/20 */
	SQLINTEGER nUserFlagRestricted  = 0; SQLLEN cbUserFlagRestricted  = SQL_NTS;

	/* login device check, Juver, 2020/11/06 */
	SQLINTEGER nUserLoginDeviceCheck  = 0; SQLLEN cbUserLoginDeviceCheck  = SQL_NTS;

 //   std::strstream strTemp;
	//strTemp << "SELECT UserNum, UserType, PremiumDate, ChaRemain, ChaTestRemain, ChatBlockDate FROM DaumUserInfo WHERE UserUID='" << szUID << "'";
	//strTemp << std::ends;

	TCHAR szTemp[256] = {0};
	_snprintf( szTemp, 256, "SELECT UserNum, UserType, PremiumDate, ChaRemain, "
							"ChaTestRemain, ChatBlockDate, UserFlagVerified, UserFlagRestricted, UserLoginDeviceCheck FROM DaumUserInfo WHERE UserGID='%s'",
							szGID );

    sReturn = ::SQLExecDirect(pConn->hStmt, 
							  (SQLCHAR*)szTemp, 
							  SQL_NTS);

	if ((sReturn != SQL_SUCCESS) && (sReturn != SQL_SUCCESS_WITH_INFO)) 
	{
        Print(szTemp);
		Print(GetErrorString(pConn->hStmt));
		m_pUserDB->FreeConnection(pConn);

		//strTemp.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.

		return DB_ERROR;
	}
	else
	{
		while(true)
		{
            sReturn = ::SQLFetch(pConn->hStmt);
			if (sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO)
			{
                Print(szTemp);
		        Print(GetErrorString(pConn->hStmt));
				m_pUserDB->FreeConnection(pConn);

				//strTemp.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.
				return DB_ERROR;
			}
 			if (sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO)
			{	
				::SQLGetData(pConn->hStmt, 1, SQL_C_LONG,           &nUserNum,       0, &cbUserNum);
                ::SQLGetData(pConn->hStmt, 2, SQL_C_LONG,           &nUserType,      0, &cbUserType);
                ::SQLGetData(pConn->hStmt, 3, SQL_C_TYPE_TIMESTAMP, &sPremiumDate,   0, &cbPremiumDate);
                ::SQLGetData(pConn->hStmt, 4, SQL_C_LONG,           &nChaRemain,     0, &cbChaRemain);
                ::SQLGetData(pConn->hStmt, 5, SQL_C_LONG,           &nChaTestRemain, 0, &cbChaTestRemain);
				::SQLGetData(pConn->hStmt, 6, SQL_C_TYPE_TIMESTAMP, &sChatBlockDate, 0, &cbChatBlockDate);

				/* user flag verified, Juver, 2020/02/22 */
				::SQLGetData(pConn->hStmt, 7, SQL_C_LONG,           &nUserFlagVerified, 0, &cbUserFlagVerified);

				/* user flag restricted, Juver, 2020/04/20 */
				::SQLGetData(pConn->hStmt, 8, SQL_C_LONG,           &nUserFlagRestricted,  0, &cbUserFlagRestricted);

				/* login device check, Juver, 2020/11/06 */
				::SQLGetData(pConn->hStmt, 9, SQL_C_LONG,           &nUserLoginDeviceCheck,  0, &cbUserLoginDeviceCheck);

                pMsg->nUserNum  = nUserNum;
                pMsg->nUserType = nUserType;
				pMsg->uChaRemain     = (USHORT) nChaRemain;
                pMsg->uChaTestRemain = (USHORT) nChaTestRemain;


				VerifyTimeValid( "COdbcManager::DaumGetUserInfo", "sPremiumDate", sPremiumDate );
				VerifyTimeValid( "COdbcManager::DaumGetUserInfo", "sChatBlockDate", sChatBlockDate );

                CTime cTemp(sPremiumDate.year, sPremiumDate.month,  sPremiumDate.day, 
                            sPremiumDate.hour, sPremiumDate.minute, sPremiumDate.second);
                pMsg->tPremiumTime   = cTemp.GetTime();

				CTime cTemp2(sChatBlockDate.year, sChatBlockDate.month,  sChatBlockDate.day,
                             sChatBlockDate.hour, sChatBlockDate.minute, sChatBlockDate.second);
				pMsg->tChatBlockTime = cTemp2.GetTime();

				/* user flag verified, Juver, 2020/02/25 */
				pMsg->bUserFlagVerified = cast_bool( BOOL(nUserFlagVerified) );	

				/* user flag restricted, Juver, 2020/04/20 */
				pMsg->bUserFlagRestricted = cast_bool( BOOL(nUserFlagRestricted) );	

				/* login device check, Juver, 2020/11/06 */
				pMsg->bUserLoginDeviceCheck = cast_bool( BOOL(nUserLoginDeviceCheck) );	
			}
			else
			{
				break;
			}
        }

		//strTemp.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.
	}
	m_pUserDB->FreeConnection(pConn);

    // 극강부 추가
	// 극강부 생성 가능 여부를 체크하기 위해서
	sReturn = 0;
	pConn = m_pGameDB->GetConnection(); 
	if (!pConn)	return DB_ERROR;

	SQLINTEGER nExtremeM = 0; SQLLEN cbExtremeM = SQL_NTS;
	SQLINTEGER nExtremeW = 0; SQLLEN cbExtremeW = SQL_NTS;

	// 극강부 생성가능 여부 체크 
	//std::strstream strTemp1;
	//strTemp1 << "Exec sp_Extreme ";
	//strTemp1 << nUserNum;
	//strTemp1 << std::ends;

	_snprintf( szTemp, 256, "Exec sp_Extreme %d", nUserNum );

	sReturn = ::SQLExecDirect(pConn->hStmt,
							(SQLCHAR*)szTemp, 
							SQL_NTS);

	if ((sReturn != SQL_SUCCESS) && (sReturn != SQL_SUCCESS_WITH_INFO)) 
	{		
		Print(szTemp);		
		Print(GetErrorString(pConn->hStmt));
		m_pGameDB->FreeConnection(pConn);

		//strTemp1.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.
		return DB_ERROR;
	}

	while (true)
	{
		sReturn = ::SQLFetch(pConn->hStmt);
		if (sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO)
        {
			Print(szTemp);		
			Print(GetErrorString(pConn->hStmt));
            m_pGameDB->FreeConnection(pConn);

			//strTemp1.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.
            return DB_ERROR;
		}

		if (sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO)
		{
			// Bind data
			::SQLGetData( pConn->hStmt, 1, SQL_C_LONG, &nExtremeM, 0, &cbExtremeM );
			::SQLGetData( pConn->hStmt, 2, SQL_C_LONG, &nExtremeW, 0, &cbExtremeW );
			pMsg->nExtremeM = nExtremeM;
			pMsg->nExtremeW = nExtremeW;
		}
		else
		{
			break;
		}
		Sleep( 0 );
	}
	
	//strTemp1.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.	

	m_pGameDB->FreeConnection(pConn);

	// Daum 패스워드 입력을 위해서 코드를 추가한다.
	sReturn = 0;
	pConn = m_pUserDB->GetConnection();
	if (!pConn) return DB_ERROR;

	SQLINTEGER nCheckFlag = 0; SQLLEN cbCheckFlag = SQL_NTS;

	// User의 패스워드 입력 여부 판단
	//std::strstream strTemp2;
	//strTemp2 << "SELECT CheckFlag FROM ";
	//strTemp2 << "DaumUserInfo WHERE UserUID='" << szUID << "'";
	//strTemp2 << std::ends;

	_snprintf( szTemp, 256, "SELECT CheckFlag FROM DaumUserInfo WHERE UserGID='%s'", szGID );

	sReturn = ::SQLExecDirect( pConn->hStmt, ( SQLCHAR*)szTemp, SQL_NTS );

	if( (sReturn != SQL_SUCCESS ) && (sReturn != SQL_SUCCESS_WITH_INFO ))
	{
		Print(szTemp);
		Print(GetErrorString(pConn->hStmt));
		m_pUserDB->FreeConnection( false );

		//strTemp2.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.
		return DB_ERROR;
	}

	while( true )
	{
		sReturn = ::SQLFetch( pConn->hStmt );
		if( sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO )
		{
			Print(szTemp);		
			Print(GetErrorString(pConn->hStmt));
            m_pUserDB->FreeConnection(pConn);

			//strTemp2.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.
            return DB_ERROR;
		}
		if( sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO )
		{
			::SQLGetData( pConn->hStmt, 1, SQL_C_LONG, &nCheckFlag, 0, &cbCheckFlag );

			pMsg->nCheckFlag = nCheckFlag;
		}
		else
		{
			break;
		}
		Sleep( 0 );
	}

	//strTemp2.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.

	m_pUserDB->FreeConnection(pConn);

    return DB_OK;
}

/**
* GSP 사용자 정보를 가져온다.
* \param szUserID UserID varchar(50)
* \param pMsg
* \return 
*/
int COdbcManager::GspGetUserInfo(
	const TCHAR* szUserID,
	GSP_NET_LOGIN_FEEDBACK_DATA2* pMsg )
{
	SQLRETURN sReturn = 0;
	ODBC_STMT* pConn = m_pUserDB->GetConnection();
	if (!pConn)	return DB_ERROR;

    SQLINTEGER nUserNum  = 0; SQLLEN cbUserNum   = SQL_NTS;
    SQLINTEGER nUserType = 0; SQLLEN cbUserType   = SQL_NTS;
    SQLINTEGER nChaRemain = 0; SQLLEN cbChaRemain = SQL_NTS;
    SQLINTEGER nChaTestRemain = 0; SQLLEN cbChaTestRemain = SQL_NTS;
    
    TIMESTAMP_STRUCT sPremiumDate;   SQLLEN cbPremiumDate   = SQL_NTS;
	TIMESTAMP_STRUCT sChatBlockDate; SQLLEN cbChatBlockDate = SQL_NTS;
    
	/* user flag verified, Juver, 2020/02/22 */
	SQLINTEGER nUserFlagVerified  = 0; SQLLEN cbUserFlagVerified  = SQL_NTS;

	/* user flag restricted, Juver, 2020/04/20 */
	SQLINTEGER nUserFlagRestricted  = 0; SQLLEN cbUserFlagRestricted  = SQL_NTS;

	/* login device check, Juver, 2020/11/06 */
	SQLINTEGER nUserLoginDeviceCheck  = 0; SQLLEN cbUserLoginDeviceCheck  = SQL_NTS;

 //   std::strstream strTemp;
	//strTemp << "SELECT UserNum, UserType, PremiumDate, ChaRemain, ChaTestRemain, ChatBlockDate ";
	//strTemp << "FROM GspUserInfo WHERE UserID='" << szUserID << "'";
	//strTemp << std::ends;

	TCHAR szTemp[256] = {0};
	_snprintf( szTemp, 256, "SELECT UserNum, UserType, PremiumDate, ChaRemain, ChaTestRemain, ChatBlockDate, UserFlagVerified, UserFlagRestricted, UserLoginDeviceCheck "
							"FROM GspUserInfo WHERE UserID='%s'", szUserID );

    sReturn = ::SQLExecDirect(
					pConn->hStmt,
					(SQLCHAR*)szTemp,
					SQL_NTS );

	if ( (sReturn != SQL_SUCCESS) && (sReturn != SQL_SUCCESS_WITH_INFO) )
	{
        Print( szTemp );
		Print( GetErrorString( pConn->hStmt ) );
		m_pUserDB->FreeConnection( pConn );
		//strTemp.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.
		return DB_ERROR;
	}
	else
	{
		while (true)
		{
            sReturn = ::SQLFetch( pConn->hStmt );
			if ( (sReturn == SQL_ERROR) || (sReturn == SQL_SUCCESS_WITH_INFO) )
			{
                Print( szTemp );
		        Print( GetErrorString( pConn->hStmt ) );
				m_pUserDB->FreeConnection( pConn );

				//strTemp.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.
				return DB_ERROR;
			}
 			if ( (sReturn == SQL_SUCCESS) || (sReturn == SQL_SUCCESS_WITH_INFO) )
			{	
				::SQLGetData(pConn->hStmt, 1, SQL_C_LONG,           &nUserNum,       0, &cbUserNum);
                ::SQLGetData(pConn->hStmt, 2, SQL_C_LONG,           &nUserType,      0, &cbUserType);
                ::SQLGetData(pConn->hStmt, 3, SQL_C_TYPE_TIMESTAMP, &sPremiumDate,   0, &cbPremiumDate);
                ::SQLGetData(pConn->hStmt, 4, SQL_C_LONG,           &nChaRemain,     0, &cbChaRemain);
                ::SQLGetData(pConn->hStmt, 5, SQL_C_LONG,           &nChaTestRemain, 0, &cbChaTestRemain);
				::SQLGetData(pConn->hStmt, 6, SQL_C_TYPE_TIMESTAMP, &sChatBlockDate, 0, &cbChatBlockDate);

				/* user flag verified, Juver, 2020/02/22 */
				::SQLGetData(pConn->hStmt, 7, SQL_C_LONG,           &nUserFlagVerified, 0, &cbUserFlagVerified);

				/* user flag restricted, Juver, 2020/04/20 */
				::SQLGetData(pConn->hStmt, 8, SQL_C_LONG,           &nUserFlagRestricted,  0, &cbUserFlagRestricted);

				/* login device check, Juver, 2020/11/06 */
				::SQLGetData(pConn->hStmt, 9, SQL_C_LONG,           &nUserLoginDeviceCheck,  0, &cbUserLoginDeviceCheck);

                pMsg->nUserNum  = nUserNum;
                pMsg->nUserType = nUserType;
				pMsg->uChaRemain     = (USHORT) nChaRemain;
                pMsg->uChaTestRemain = (USHORT) nChaTestRemain;

				VerifyTimeValid( "COdbcManager::GspGetUserInfo", "sPremiumDate", sPremiumDate );
				VerifyTimeValid( "COdbcManager::GspGetUserInfo", "sChatBlockDate", sChatBlockDate );

                CTime cTemp(sPremiumDate.year, sPremiumDate.month,  sPremiumDate.day, 
                            sPremiumDate.hour, sPremiumDate.minute, sPremiumDate.second);
                pMsg->tPremiumTime   = cTemp.GetTime();

				CTime cTemp2(sChatBlockDate.year, sChatBlockDate.month,  sChatBlockDate.day,
                             sChatBlockDate.hour, sChatBlockDate.minute, sChatBlockDate.second);
				pMsg->tChatBlockTime = cTemp2.GetTime();

				/* user flag verified, Juver, 2020/02/25 */
				pMsg->bUserFlagVerified = cast_bool( BOOL(nUserFlagVerified) );	

				/* user flag restricted, Juver, 2020/04/20 */
				pMsg->bUserFlagRestricted = cast_bool( BOOL(nUserFlagRestricted) );	

				/* login device check, Juver, 2020/11/06 */
				pMsg->bUserLoginDeviceCheck = cast_bool( BOOL(nUserLoginDeviceCheck) );	
			}
			else
			{
				break;
			}
        }

		//strTemp.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.
	}
	m_pUserDB->FreeConnection(pConn);
    return DB_OK;
}

// 말레이지아
int COdbcManager::TerraGetUserInfo(
	const TCHAR* szTLoginName, 
	TERRA_NET_LOGIN_FEEDBACK_DATA2* pMsg )
{
	SQLRETURN sReturn = 0;
	ODBC_STMT* pConn = m_pUserDB->GetConnection();
	if (!pConn)	return DB_ERROR;

    SQLINTEGER nUserNum  = 0; SQLLEN cbUserNum   = SQL_NTS;
    SQLINTEGER nUserType = 0; SQLLEN cbUserType   = SQL_NTS;
    SQLINTEGER nChaRemain = 0; SQLLEN cbChaRemain = SQL_NTS;
    SQLINTEGER nChaTestRemain = 0; SQLLEN cbChaTestRemain = SQL_NTS;
    
    TIMESTAMP_STRUCT sPremiumDate;   SQLLEN cbPremiumDate   = SQL_NTS;
	TIMESTAMP_STRUCT sChatBlockDate; SQLLEN cbChatBlockDate = SQL_NTS;
    
	/* user flag verified, Juver, 2020/02/22 */
	SQLINTEGER nUserFlagVerified  = 0; SQLLEN cbUserFlagVerified = SQL_NTS;

	/* user flag restricted, Juver, 2020/04/20 */
	SQLINTEGER nUserFlagRestricted  = 0; SQLLEN cbUserFlagRestricted  = SQL_NTS;

	/* login device check, Juver, 2020/11/06 */
	SQLINTEGER nUserLoginDeviceCheck  = 0; SQLLEN cbUserLoginDeviceCheck  = SQL_NTS;

 //   std::strstream strTemp;
	//strTemp << "SELECT UserNum, UserType, PremiumDate, ChaRemain, ChaTestRemain, ChatBlockDate ";
	//strTemp << "FROM TerraUserInfo WHERE TLoginName='" << szTLoginName << "'";
	//strTemp << std::ends;

#if defined( VN_PARAM ) //vietnamtest%%%
// 베트남 탐닉 방지 시스템 추가

	SQLINTEGER nVTGameTime = 0; SQLLEN cbVTGameTime = SQL_NTS;
	TIMESTAMP_STRUCT sLastLoginTime; SQLLEN cbLastLoginTime = SQL_NTS;	

	TCHAR szTemp[256] = {0};
	_snprintf( szTemp, 256, "SELECT UserNum, UserType, PremiumDate, ChaRemain, "
							"ChaTestRemain, ChatBlockDate, GameTime, LastLoginDate, UserFlagVerified, UserFlagRestricted, UserLoginDeviceCheck FROM TerraUserInfo WHERE TLoginName='%s'", 
							szTLoginName );
#else

	TCHAR szTemp[256] = {0};
	_snprintf( szTemp, 256, "SELECT UserNum, UserType, PremiumDate, ChaRemain, ChaTestRemain, ChatBlockDate, UserFlagVerified, UserFlagRestricted, UserLoginDeviceCheck "
							"FROM TerraUserInfo WHERE TLoginName='%s'", 
							szTLoginName );
#endif

    sReturn = ::SQLExecDirect(pConn->hStmt, 
							  (SQLCHAR*)szTemp, 
							  SQL_NTS);

	if ((sReturn != SQL_SUCCESS) && (sReturn != SQL_SUCCESS_WITH_INFO)) 
	{
        Print(szTemp);
		Print(GetErrorString(pConn->hStmt));
		m_pUserDB->FreeConnection(pConn);

		//strTemp.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.

		return DB_ERROR;
	}
	else
	{
#if defined( VN_PARAM ) //vietnamtest%%%
		while(true)
		{
			sReturn = ::SQLFetch(pConn->hStmt);
			if (sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO)
			{
				Print(szTemp);
				Print(GetErrorString(pConn->hStmt));
				m_pUserDB->FreeConnection(pConn);

				//strTemp.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.
				return DB_ERROR;
			}
			if (sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO)
			{	
				::SQLGetData(pConn->hStmt, 1, SQL_C_LONG,           &nUserNum,       0, &cbUserNum);
				::SQLGetData(pConn->hStmt, 2, SQL_C_LONG,           &nUserType,      0, &cbUserType);
				::SQLGetData(pConn->hStmt, 3, SQL_C_TYPE_TIMESTAMP, &sPremiumDate,   0, &cbPremiumDate);
				::SQLGetData(pConn->hStmt, 4, SQL_C_LONG,           &nChaRemain,     0, &cbChaRemain);
				::SQLGetData(pConn->hStmt, 5, SQL_C_LONG,           &nChaTestRemain, 0, &cbChaTestRemain);
				::SQLGetData(pConn->hStmt, 6, SQL_C_TYPE_TIMESTAMP, &sChatBlockDate, 0, &cbChatBlockDate);

				::SQLGetData(pConn->hStmt, 7, SQL_C_LONG,           &nVTGameTime, 0, &cbVTGameTime);
				::SQLGetData(pConn->hStmt, 8, SQL_C_TYPE_TIMESTAMP, &sLastLoginTime, 0, &cbLastLoginTime);

				/* user flag verified, Juver, 2020/02/22 */
				::SQLGetData(pConn->hStmt, 9, SQL_C_LONG,           &nUserFlagVerified, 0, &cbUserFlagVerified);

				/* user flag restricted, Juver, 2020/04/20 */
				::SQLGetData(pConn->hStmt, 10, SQL_C_LONG,           &nUserFlagRestricted,  0, &cbUserFlagRestricted);

				/* login device check, Juver, 2020/11/06 */
				::SQLGetData(pConn->hStmt, 11, SQL_C_LONG,           &nUserLoginDeviceCheck,  0, &cbUserLoginDeviceCheck);

				pMsg->nUserNum       = nUserNum;
				pMsg->nUserType      = nUserType;
				pMsg->uChaRemain     = (USHORT) nChaRemain;
				pMsg->uChaTestRemain = (USHORT) nChaTestRemain;


				VerifyTimeValid( "COdbcManager::TerraGetUserInfo", "sPremiumDate", sPremiumDate );
				VerifyTimeValid( "COdbcManager::TerraGetUserInfo", "sChatBlockDate", sChatBlockDate );
				VerifyTimeValid( "COdbcManager::TerraGetUserInfo", "sLastLoginTime", sLastLoginTime );
		
				CTime cTemp(sPremiumDate.year, sPremiumDate.month,  sPremiumDate.day, 
					sPremiumDate.hour, sPremiumDate.minute, sPremiumDate.second);
				pMsg->tPremiumTime   = cTemp.GetTime();

				CTime cTemp2(sChatBlockDate.year, sChatBlockDate.month,  sChatBlockDate.day,
					sChatBlockDate.hour, sChatBlockDate.minute, sChatBlockDate.second);
				pMsg->tChatBlockTime = cTemp2.GetTime();

				pMsg->nVTGameTime	= nVTGameTime;

				CTime cTemp3(sLastLoginTime.year, sLastLoginTime.month,  sLastLoginTime.day,
					sLastLoginTime.hour, sLastLoginTime.minute, sLastLoginTime.second);
				pMsg->tLastLoginTime = cTemp3.GetTime();

				/* user flag verified, Juver, 2020/02/25 */
				pMsg->bUserFlagVerified = cast_bool( BOOL(nUserFlagVerified) );	

				/* user flag restricted, Juver, 2020/04/20 */
				pMsg->bUserFlagRestricted = cast_bool( BOOL(nUserFlagRestricted) );	

				/* login device check, Juver, 2020/11/06 */
				pMsg->bUserLoginDeviceCheck = cast_bool( BOOL(nUserLoginDeviceCheck) );	
			}
			else
			{
				break;
			}
		}
#else
		while(true)
		{
            sReturn = ::SQLFetch(pConn->hStmt);
			if (sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO)
			{
                Print(szTemp);
		        Print(GetErrorString(pConn->hStmt));
				m_pUserDB->FreeConnection(pConn);

				//strTemp.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.
				return DB_ERROR;
			}
 			if (sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO)
			{	
				::SQLGetData(pConn->hStmt, 1, SQL_C_LONG,           &nUserNum,       0, &cbUserNum);
                ::SQLGetData(pConn->hStmt, 2, SQL_C_LONG,           &nUserType,      0, &cbUserType);
                ::SQLGetData(pConn->hStmt, 3, SQL_C_TYPE_TIMESTAMP, &sPremiumDate,   0, &cbPremiumDate);
                ::SQLGetData(pConn->hStmt, 4, SQL_C_LONG,           &nChaRemain,     0, &cbChaRemain);
                ::SQLGetData(pConn->hStmt, 5, SQL_C_LONG,           &nChaTestRemain, 0, &cbChaTestRemain);
				::SQLGetData(pConn->hStmt, 6, SQL_C_TYPE_TIMESTAMP, &sChatBlockDate, 0, &cbChatBlockDate);

				/* user flag verified, Juver, 2020/02/22 */
				::SQLGetData(pConn->hStmt, 7, SQL_C_LONG,           &nUserFlagVerified, 0, &cbUserFlagVerified);

				/* user flag restricted, Juver, 2020/04/20 */
				::SQLGetData(pConn->hStmt, 8, SQL_C_LONG,           &nUserFlagRestricted,  0, &cbUserFlagRestricted);

				/* login device check, Juver, 2020/11/06 */
				::SQLGetData(pConn->hStmt, 9, SQL_C_LONG,           &nUserLoginDeviceCheck,  0, &cbUserLoginDeviceCheck);


                pMsg->nUserNum  = nUserNum;
                pMsg->nUserType = nUserType;
				pMsg->uChaRemain     = (USHORT) nChaRemain;
                pMsg->uChaTestRemain = (USHORT) nChaTestRemain;

				VerifyTimeValid( "COdbcManager::TerraGetUserInfo", "sPremiumDate", sPremiumDate );
				VerifyTimeValid( "COdbcManager::TerraGetUserInfo", "sChatBlockDate", sChatBlockDate );

                CTime cTemp(sPremiumDate.year, sPremiumDate.month,  sPremiumDate.day, 
                            sPremiumDate.hour, sPremiumDate.minute, sPremiumDate.second);
                pMsg->tPremiumTime   = cTemp.GetTime();

				CTime cTemp2(sChatBlockDate.year, sChatBlockDate.month,  sChatBlockDate.day,
                             sChatBlockDate.hour, sChatBlockDate.minute, sChatBlockDate.second);
				pMsg->tChatBlockTime = cTemp2.GetTime();

				/* user flag verified, Juver, 2020/02/25 */
				pMsg->bUserFlagVerified = cast_bool( BOOL(nUserFlagVerified) );	

				/* user flag restricted, Juver, 2020/04/20 */
				pMsg->bUserFlagRestricted = cast_bool( BOOL(nUserFlagRestricted) );	

				/* login device check, Juver, 2020/11/06 */
				pMsg->bUserLoginDeviceCheck = cast_bool( BOOL(nUserLoginDeviceCheck) );	
			}
			else
			{
				break;
			}
        }
#endif
		//strTemp.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.
	}
	m_pUserDB->FreeConnection(pConn);

	// 극강부 추가
	// 극강부 생성 가능 여부를 체크하기 위해서
	sReturn = 0;
	pConn = m_pGameDB->GetConnection(); 
	if (!pConn)	return DB_ERROR;

	SQLINTEGER nExtremeM = 0; SQLLEN cbExtremeM = SQL_NTS;
	SQLINTEGER nExtremeW = 0; SQLLEN cbExtremeW = SQL_NTS;

	// 극강부 생성가능 여부 체크 
	//std::strstream strTemp1;
	//strTemp1 << "Exec sp_Extreme ";
	//strTemp1 << nUserNum;
	//strTemp1 << std::ends;

	_snprintf( szTemp, 256, "Exec sp_Extreme %d", nUserNum );

	sReturn = ::SQLExecDirect(pConn->hStmt,
							(SQLCHAR*)szTemp, 
							SQL_NTS);

	if ((sReturn != SQL_SUCCESS) && (sReturn != SQL_SUCCESS_WITH_INFO)) 
	{		
		Print(szTemp);		
		Print(GetErrorString(pConn->hStmt));
		m_pGameDB->FreeConnection(pConn);

		//strTemp1.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.
		return DB_ERROR;
	}

	while (true)
	{
		sReturn = ::SQLFetch(pConn->hStmt);
		if (sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO)
        {
			Print(szTemp);		
			Print(GetErrorString(pConn->hStmt));
            m_pGameDB->FreeConnection(pConn);

			//strTemp1.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.
            return DB_ERROR;
		}

		if (sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO)
		{
			// Bind data
			::SQLGetData( pConn->hStmt, 1, SQL_C_LONG, &nExtremeM, 0, &cbExtremeM );
			::SQLGetData( pConn->hStmt, 2, SQL_C_LONG, &nExtremeW, 0, &cbExtremeW );
			pMsg->nExtremeM = nExtremeM;
			pMsg->nExtremeW = nExtremeW;
		}
		else
		{
			break;
		}
		Sleep( 0 );
	}

	//strTemp1.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.

	m_pGameDB->FreeConnection(pConn);
/*	
	// 말레이지아 패스워드 입력을 위해서 코드를 추가한다.
	sReturn = 0;
	pConn = m_pUserDB->GetConnection();
	if (!pConn) return DB_ERROR;

	SQLINTEGER nCheckFlag = 0; SQLLEN cbCheckFlag = SQL_NTS;

	// User의 패스워드 입력 여부 판단
	//std::strstream strTemp1;
	//strTemp1 << "SELECT CheckFlag FROM ";
	//strTemp1 << "TerraUserInfo WHERE TLoginName='" << szTLoginName << "'";
	//strTemp1 << std::ends;

	_snprintf( szTemp, 256, "SELECT CheckFlag FROM "
							"TerraUserInfo WHERE TLoginName='%s'",
							szTLoginName );

	sReturn = ::SQLExecDirect( pConn->hStmt, ( SQLCHAR*)szTemp, SQL_NTS );

	if( (sReturn != SQL_SUCCESS ) && (sReturn != SQL_SUCCESS_WITH_INFO ))
	{
		Print(szTemp);
		Print(GetErrorString(pConn->hStmt));
		m_pUserDB->FreeConnection( false );

		//strTemp1.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.
		return DB_ERROR;
	}

	while( true )
	{
		sReturn = ::SQLFetch( pConn->hStmt );
		if( sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO )
		{
			Print(szTemp);		
			Print(GetErrorString(pConn->hStmt));
            m_pUserDB->FreeConnection(pConn);

			//strTemp1.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.
            return DB_ERROR;
		}
		if( sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO )
		{
			::SQLGetData( pConn->hStmt, 1, SQL_C_LONG, &nCheckFlag, 0, &cbCheckFlag );

			pMsg->nCheckFlag = nCheckFlag;
		}
		else
		{
			break;
		}
		Sleep( 0 );
	}

	//strTemp1.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.

	m_pUserDB->FreeConnection(pConn);
*/
    return DB_OK;
}

/**
* Excite 사용자 정보를 가져온다.일본.
* \param szUserID UserID varchar(20)
* \param pMsg
* \return 
*/
int COdbcManager::ExciteGetUserInfo(
		const TCHAR* szUserID,
		EXCITE_NET_LOGIN_FEEDBACK_DATA2* pMsg )
{
	SQLRETURN sReturn = 0;
	ODBC_STMT* pConn = m_pUserDB->GetConnection();
	if (!pConn)	return DB_ERROR;


    SQLINTEGER nUserNum  = 0; SQLLEN cbUserNum   = SQL_NTS;
    SQLINTEGER nUserType = 0; SQLLEN cbUserType   = SQL_NTS;
    SQLINTEGER nChaRemain = 0; SQLLEN cbChaRemain = SQL_NTS;
    SQLINTEGER nChaTestRemain = 0; SQLLEN cbChaTestRemain = SQL_NTS;
    
    TIMESTAMP_STRUCT sPremiumDate;   SQLLEN cbPremiumDate   = SQL_NTS;
	TIMESTAMP_STRUCT sChatBlockDate; SQLLEN cbChatBlockDate = SQL_NTS;
    
	/* user flag verified, Juver, 2020/02/22 */
	SQLINTEGER nUserFlagVerified  = 0; SQLLEN cbUserFlagVerified  = SQL_NTS;

	/* user flag restricted, Juver, 2020/04/20 */
	SQLINTEGER nUserFlagRestricted  = 0; SQLLEN cbUserFlagRestricted  = SQL_NTS;

	/* login device check, Juver, 2020/11/06 */
	SQLINTEGER nUserLoginDeviceCheck  = 0; SQLLEN cbUserLoginDeviceCheck  = SQL_NTS;

 //   std::strstream strTemp;
	//strTemp << "SELECT UserNum, UserType, PremiumDate, ChaRemain, ChaTestRemain, ChatBlockDate ";
	//strTemp << "FROM ExciteUserInfo WHERE UserID='" << szUserID << "'";
	//strTemp << std::ends;

	TCHAR szTemp[256] = {0};
	_snprintf( szTemp, 256, "SELECT UserNum, UserType, PremiumDate, ChaRemain, ChaTestRemain, ChatBlockDate, UserFlagVerified, UserFlagRestricted, UserLoginDeviceCheck "
							"FROM ExciteUserInfo WHERE UserID='%s'",
							szUserID );

    sReturn = ::SQLExecDirect(pConn->hStmt, 
							  (SQLCHAR*)szTemp, 
							  SQL_NTS);

	if ((sReturn != SQL_SUCCESS) && (sReturn != SQL_SUCCESS_WITH_INFO)) 
	{
        Print(szTemp);
		Print(GetErrorString(pConn->hStmt));
		m_pUserDB->FreeConnection(pConn);	

		//strTemp.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.

		return DB_ERROR;
	}
	else

	{
		while(true)

		{
            sReturn = ::SQLFetch(pConn->hStmt);
			if (sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO)
			{
                Print(szTemp);
		        Print(GetErrorString(pConn->hStmt));
				m_pUserDB->FreeConnection(pConn);

				//strTemp.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.
				return DB_ERROR;
			}
 			if (sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO)
			{	
				::SQLGetData(pConn->hStmt, 1, SQL_C_LONG,           &nUserNum,       0, &cbUserNum);
                ::SQLGetData(pConn->hStmt, 2, SQL_C_LONG,           &nUserType,      0, &cbUserType);
                ::SQLGetData(pConn->hStmt, 3, SQL_C_TYPE_TIMESTAMP, &sPremiumDate,   0, &cbPremiumDate);
                ::SQLGetData(pConn->hStmt, 4, SQL_C_LONG,           &nChaRemain,     0, &cbChaRemain);
                ::SQLGetData(pConn->hStmt, 5, SQL_C_LONG,           &nChaTestRemain, 0, &cbChaTestRemain);
				::SQLGetData(pConn->hStmt, 6, SQL_C_TYPE_TIMESTAMP, &sChatBlockDate, 0, &cbChatBlockDate);

				/* user flag verified, Juver, 2020/02/22 */
				::SQLGetData(pConn->hStmt, 7, SQL_C_LONG,           &nUserFlagVerified, 0, &cbUserFlagVerified);

				/* user flag restricted, Juver, 2020/04/20 */
				::SQLGetData(pConn->hStmt, 8, SQL_C_LONG,           &nUserFlagRestricted,  0, &cbUserFlagRestricted);

				/* login device check, Juver, 2020/11/06 */
				::SQLGetData(pConn->hStmt, 9, SQL_C_LONG,           &nUserLoginDeviceCheck,  0, &cbUserLoginDeviceCheck);

                pMsg->nUserNum  = nUserNum;
                pMsg->nUserType = nUserType;
				pMsg->uChaRemain     = (USHORT) nChaRemain;
                pMsg->uChaTestRemain = (USHORT) nChaTestRemain;

				VerifyTimeValid( "COdbcManager::ExciteGetUserInfo", "sPremiumDate", sPremiumDate );
				VerifyTimeValid( "COdbcManager::ExciteGetUserInfo", "sChatBlockDate", sChatBlockDate );
 
                CTime cTemp(sPremiumDate.year, sPremiumDate.month,  sPremiumDate.day, 
                            sPremiumDate.hour, sPremiumDate.minute, sPremiumDate.second);
                pMsg->tPremiumTime   = cTemp.GetTime();
		
				CTime cTemp2(sChatBlockDate.year, sChatBlockDate.month,  sChatBlockDate.day,
                             sChatBlockDate.hour, sChatBlockDate.minute, sChatBlockDate.second);
				pMsg->tChatBlockTime = cTemp2.GetTime();

				/* user flag verified, Juver, 2020/02/25 */
				pMsg->bUserFlagVerified = cast_bool( BOOL(nUserFlagVerified) );	

				/* user flag restricted, Juver, 2020/04/20 */
				pMsg->bUserFlagRestricted = cast_bool( BOOL(nUserFlagRestricted) );	

				/* login device check, Juver, 2020/11/06 */
				pMsg->bUserLoginDeviceCheck = cast_bool( BOOL(nUserLoginDeviceCheck) );	
			}
			else
			{
				break;
			}
        }

		//strTemp.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.
	}
	m_pUserDB->FreeConnection(pConn);
	
	// 일본 패스워드 입력을 위해서 코드를 추가한다.
	sReturn = 0;
	pConn = m_pUserDB->GetConnection();
	if (!pConn) return DB_ERROR;

	SQLINTEGER nCheckFlag = 0; SQLLEN cbCheckFlag = SQL_NTS;

	// User의 패스워드 입력 여부 판단
	_snprintf( szTemp, 256, "SELECT CheckFlag FROM "
							"ExciteUserInfo WHERE UserID='%s'",
							szUserID );

	sReturn = ::SQLExecDirect( pConn->hStmt, ( SQLCHAR*)szTemp, SQL_NTS );

	if( (sReturn != SQL_SUCCESS ) && (sReturn != SQL_SUCCESS_WITH_INFO ))
	{
		Print(szTemp);
		Print(GetErrorString(pConn->hStmt));
		m_pUserDB->FreeConnection( false );

		return DB_ERROR;
	}

	while( true )
	{
		sReturn = ::SQLFetch( pConn->hStmt );
		if( sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO )
		{
			Print(szTemp);		
			Print(GetErrorString(pConn->hStmt));
            m_pUserDB->FreeConnection(pConn);

            return DB_ERROR;
		}
		if( sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO )
		{
			::SQLGetData( pConn->hStmt, 1, SQL_C_LONG, &nCheckFlag, 0, &cbCheckFlag );

			pMsg->nCheckFlag = nCheckFlag;
		}
		else
		{
			break;
		}
		Sleep( 0 );
	}	

	m_pUserDB->FreeConnection(pConn);

    return DB_OK;
}

/**
* Japan(Gonzo) 사용자 정보를 가져온다.
* \param szUserID UserID varchar(16)
* \param pMsg
* \return 
*/
int COdbcManager::JapanGetUserInfo( const TCHAR* szUserID, JAPAN_NET_LOGIN_FEEDBACK_DATA2* pMsg )
{
	SQLRETURN sReturn = 0;
	ODBC_STMT* pConn = m_pUserDB->GetConnection();
	if (!pConn)	return DB_ERROR;


    SQLINTEGER nUserNum  = 0; SQLLEN cbUserNum   = SQL_NTS;
    SQLINTEGER nUserType = 0; SQLLEN cbUserType   = SQL_NTS;
    SQLINTEGER nChaRemain = 0; SQLLEN cbChaRemain = SQL_NTS;
    SQLINTEGER nChaTestRemain = 0; SQLLEN cbChaTestRemain = SQL_NTS;
    
    TIMESTAMP_STRUCT sPremiumDate;   SQLLEN cbPremiumDate   = SQL_NTS;
	TIMESTAMP_STRUCT sChatBlockDate; SQLLEN cbChatBlockDate = SQL_NTS; 

	/* user flag verified, Juver, 2020/02/22 */
	SQLINTEGER nUserFlagVerified  = 0; SQLLEN cbUserFlagVerified  = SQL_NTS;

	/* user flag restricted, Juver, 2020/04/20 */
	SQLINTEGER nUserFlagRestricted  = 0; SQLLEN cbUserFlagRestricted  = SQL_NTS;

	/* login device check, Juver, 2020/11/06 */
	SQLINTEGER nUserLoginDeviceCheck  = 0; SQLLEN cbUserLoginDeviceCheck  = SQL_NTS;

	TCHAR szTemp[256] = {0};
	_snprintf( szTemp, 256, "SELECT UserNum, UserType, PremiumDate, ChaRemain, ChaTestRemain, ChatBlockDate, UserFlagVerified, UserFlagRestricted, UserLoginDeviceCheck "
							"FROM JapanUserInfo WHERE UserID='%s'",
							szUserID );

    sReturn = ::SQLExecDirect(pConn->hStmt, 
							  (SQLCHAR*)szTemp, 
							  SQL_NTS);

	if ((sReturn != SQL_SUCCESS) && (sReturn != SQL_SUCCESS_WITH_INFO))
	{
        Print(szTemp);
		Print(GetErrorString(pConn->hStmt));
		m_pUserDB->FreeConnection(pConn);

		return DB_ERROR;
	}
	else

	{
		while(true)

		{
            sReturn = ::SQLFetch(pConn->hStmt);
			if (sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO)
			{
                Print(szTemp);
		        Print(GetErrorString(pConn->hStmt));
				m_pUserDB->FreeConnection(pConn);
				
				return DB_ERROR;
			}
 			if (sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO)
			{	
				::SQLGetData(pConn->hStmt, 1, SQL_C_LONG,           &nUserNum,       0, &cbUserNum);
                ::SQLGetData(pConn->hStmt, 2, SQL_C_LONG,           &nUserType,      0, &cbUserType);
                ::SQLGetData(pConn->hStmt, 3, SQL_C_TYPE_TIMESTAMP, &sPremiumDate,   0, &cbPremiumDate);
                ::SQLGetData(pConn->hStmt, 4, SQL_C_LONG,           &nChaRemain,     0, &cbChaRemain);
                ::SQLGetData(pConn->hStmt, 5, SQL_C_LONG,           &nChaTestRemain, 0, &cbChaTestRemain);
				::SQLGetData(pConn->hStmt, 6, SQL_C_TYPE_TIMESTAMP, &sChatBlockDate, 0, &cbChatBlockDate);

				/* user flag verified, Juver, 2020/02/22 */
				::SQLGetData(pConn->hStmt, 7, SQL_C_LONG,           &nUserFlagVerified, 0, &cbUserFlagVerified);

				/* user flag restricted, Juver, 2020/04/20 */
				::SQLGetData(pConn->hStmt, 8, SQL_C_LONG,           &nUserFlagRestricted,  0, &cbUserFlagRestricted);

				/* login device check, Juver, 2020/11/06 */
				::SQLGetData(pConn->hStmt, 9, SQL_C_LONG,           &nUserLoginDeviceCheck,  0, &cbUserLoginDeviceCheck);

                pMsg->nUserNum  = nUserNum;
                pMsg->nUserType = nUserType;
				pMsg->uChaRemain     = (USHORT) nChaRemain;
                pMsg->uChaTestRemain = (USHORT) nChaTestRemain;

				VerifyTimeValid( "COdbcManager::JapanGetUserInfo", "sPremiumDate", sPremiumDate );
				VerifyTimeValid( "COdbcManager::JapanGetUserInfo", "sChatBlockDate", sChatBlockDate );
 
                CTime cTemp(sPremiumDate.year, sPremiumDate.month,  sPremiumDate.day, 
                            sPremiumDate.hour, sPremiumDate.minute, sPremiumDate.second);
                pMsg->tPremiumTime   = cTemp.GetTime();

				CTime cTemp2(sChatBlockDate.year, sChatBlockDate.month,  sChatBlockDate.day,
                             sChatBlockDate.hour, sChatBlockDate.minute, sChatBlockDate.second);
				pMsg->tChatBlockTime = cTemp2.GetTime();

				/* user flag verified, Juver, 2020/02/25 */
				pMsg->bUserFlagVerified = cast_bool( BOOL(nUserFlagVerified) );	

				/* user flag restricted, Juver, 2020/04/20 */
				pMsg->bUserFlagRestricted = cast_bool( BOOL(nUserFlagRestricted) );	

				/* login device check, Juver, 2020/11/06 */
				pMsg->bUserLoginDeviceCheck = cast_bool( BOOL(nUserLoginDeviceCheck) );	
			}
			else
			{
				break;
			}
        }

		//strTemp.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.
	}
	m_pUserDB->FreeConnection(pConn);

	// 극강부 생성 가능 여부를 체크하기 위해서
	sReturn = 0;
	pConn = m_pGameDB->GetConnection(); 
	if (!pConn)	return DB_ERROR;

	SQLINTEGER nExtremeM = 0; SQLLEN cbExtremeM = SQL_NTS;
	SQLINTEGER nExtremeW = 0; SQLLEN cbExtremeW = SQL_NTS;

	// 극강부 생성가능 여부 체크 
	_snprintf( szTemp, 256, "Exec sp_Extreme %d", nUserNum );

	sReturn = ::SQLExecDirect(pConn->hStmt,
							(SQLCHAR*)szTemp, 
							SQL_NTS);

	if ((sReturn != SQL_SUCCESS) && (sReturn != SQL_SUCCESS_WITH_INFO)) 
	{		
		Print(szTemp);		
		Print(GetErrorString(pConn->hStmt));
		m_pGameDB->FreeConnection(pConn);
		
		return DB_ERROR;
	}

	while (true)
	{
		sReturn = ::SQLFetch(pConn->hStmt);
		if (sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO)
        {
			Print(szTemp);
			Print(GetErrorString(pConn->hStmt));
            m_pGameDB->FreeConnection(pConn);

            return DB_ERROR;
		}

		if (sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO)
		{
			// Bind data
			::SQLGetData( pConn->hStmt, 1, SQL_C_LONG, &nExtremeM, 0, &cbExtremeM );
			::SQLGetData( pConn->hStmt, 2, SQL_C_LONG, &nExtremeW, 0, &cbExtremeW );
			pMsg->nExtremeM = nExtremeM;
			pMsg->nExtremeW = nExtremeW;
		}
		else
		{
			break;
		}
		Sleep( 0 );
	}

	m_pGameDB->FreeConnection(pConn);

    return DB_OK;
}

/**
* 사용자 정보를 가져와서 Agent 로 전송
*/
int COdbcManager::GsGetUserInfo(
	const TCHAR* szUserID,
	GS_NET_LOGIN_FEEDBACK_DATA2* pMsg )
{
	SQLRETURN	sReturn = 0;
	ODBC_STMT* pConn = m_pUserDB->GetConnection();
	if (!pConn)	return DB_ERROR;

    SQLINTEGER nUserNum       = 0; SQLLEN cbUserNum       = SQL_NTS;
    SQLINTEGER nUserType      = 0; SQLLEN cbUserType      = SQL_NTS;
    SQLINTEGER nChaRemain     = 0; SQLLEN cbChaRemain     = SQL_NTS;
    SQLINTEGER nChaTestRemain = 0; SQLLEN cbChaTestRemain = SQL_NTS;
    
    TIMESTAMP_STRUCT sPremiumDate;   SQLLEN cbPremiumDate   = SQL_NTS;
	TIMESTAMP_STRUCT sChatBlockDate; SQLLEN cbChatBlockDate = SQL_NTS;	

	/* user flag verified, Juver, 2020/02/22 */
	SQLINTEGER nUserFlagVerified = 0; SQLLEN cbUserFlagVerified  = SQL_NTS;

	/* user flag restricted, Juver, 2020/04/20 */
	SQLINTEGER nUserFlagRestricted  = 0; SQLLEN cbUserFlagRestricted  = SQL_NTS;

	/* login device check, Juver, 2020/11/06 */
	SQLINTEGER nUserLoginDeviceCheck  = 0; SQLLEN cbUserLoginDeviceCheck  = SQL_NTS;

 //   std::strstream strTemp;
	//strTemp << "SELECT UserNum, UserType, PremiumDate, ChaRemain, ChaTestRemain, ChatBlockDate FROM UserInfo WHERE UserID='" << szUserID << "'";
	//strTemp << std::ends;

	TCHAR szTemp[256] = {0};
	_snprintf( szTemp, 256, "SELECT UserNum, UserType, PremiumDate, ChaRemain, "
							"ChaTestRemain, ChatBlockDate, UserFlagVerified, UserFlagRestricted, UserLoginDeviceCheck FROM GSUserInfo WHERE UserID='%s'",
							szUserID );

    sReturn = ::SQLExecDirect(pConn->hStmt, 
							  (SQLCHAR*)szTemp, 
							  SQL_NTS);

	if ((sReturn != SQL_SUCCESS) && (sReturn != SQL_SUCCESS_WITH_INFO)) 
	{
        Print(szTemp);
		Print(GetErrorString(pConn->hStmt));
		m_pUserDB->FreeConnection(pConn);

		//strTemp.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.

		return DB_ERROR;
	}
	else
	{
		while(true)
		{
            sReturn = ::SQLFetch(pConn->hStmt);
			if (sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO)
			{
                Print(szTemp);
		        Print(GetErrorString(pConn->hStmt));
				m_pUserDB->FreeConnection(pConn);

				//strTemp.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.
				return DB_ERROR;
			}
 			if (sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO)
			{	
				::SQLGetData(pConn->hStmt, 1, SQL_C_LONG,           &nUserNum,       0, &cbUserNum);
                ::SQLGetData(pConn->hStmt, 2, SQL_C_LONG,           &nUserType,      0, &cbUserType);
                ::SQLGetData(pConn->hStmt, 3, SQL_C_TYPE_TIMESTAMP, &sPremiumDate,   0, &cbPremiumDate);
                ::SQLGetData(pConn->hStmt, 4, SQL_C_LONG,           &nChaRemain,     0, &cbChaRemain);
                ::SQLGetData(pConn->hStmt, 5, SQL_C_LONG,           &nChaTestRemain, 0, &cbChaTestRemain);
				::SQLGetData(pConn->hStmt, 6, SQL_C_TYPE_TIMESTAMP, &sChatBlockDate, 0, &cbChatBlockDate);

				/* user flag verified, Juver, 2020/02/22 */
				::SQLGetData(pConn->hStmt, 7, SQL_C_LONG,           &nUserFlagVerified, 0, &cbUserFlagVerified);

				/* user flag restricted, Juver, 2020/04/20 */
				::SQLGetData(pConn->hStmt, 8, SQL_C_LONG,           &nUserFlagRestricted,  0, &cbUserFlagRestricted);

				/* login device check, Juver, 2020/11/06 */
				::SQLGetData(pConn->hStmt, 9, SQL_C_LONG,           &nUserLoginDeviceCheck,  0, &cbUserLoginDeviceCheck);

                pMsg->nUserNum       = nUserNum;
                pMsg->nUserType      = nUserType;
				pMsg->uChaRemain     = (USHORT) nChaRemain;
                pMsg->uChaTestRemain = (USHORT) nChaTestRemain;

				VerifyTimeValid( "COdbcManager::GsGetUserInfo", "sPremiumDate", sPremiumDate );
				VerifyTimeValid( "COdbcManager::GsGetUserInfo", "sChatBlockDate", sChatBlockDate );

                CTime cTemp(sPremiumDate.year, sPremiumDate.month,  sPremiumDate.day, 
                            sPremiumDate.hour, sPremiumDate.minute, sPremiumDate.second);
                pMsg->tPremiumTime   = cTemp.GetTime();

				CTime cTemp2(sChatBlockDate.year, sChatBlockDate.month,  sChatBlockDate.day,
                             sChatBlockDate.hour, sChatBlockDate.minute, sChatBlockDate.second);
				pMsg->tChatBlockTime = cTemp2.GetTime();

				/* user flag verified, Juver, 2020/02/25 */
				pMsg->bUserFlagVerified = cast_bool( BOOL(nUserFlagVerified) );	

				/* user flag restricted, Juver, 2020/04/20 */
				pMsg->bUserFlagRestricted = cast_bool( BOOL(nUserFlagRestricted) );	

				/* login device check, Juver, 2020/11/06 */
				pMsg->bUserLoginDeviceCheck = cast_bool( BOOL(nUserLoginDeviceCheck) );	
			}
			else
			{
				break;
			}
        }
		//strTemp.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.
	}
	m_pUserDB->FreeConnection(pConn);

	// 극강부 추가
	// 극강부 생성 가능 여부를 체크하기 위해서
	sReturn = 0;
	pConn = m_pGameDB->GetConnection(); 
	if (!pConn)	return DB_ERROR;

	SQLINTEGER nExtremeM = 0; SQLLEN cbExtremeM = SQL_NTS;
	SQLINTEGER nExtremeW = 0; SQLLEN cbExtremeW = SQL_NTS;

	// 극강부 생성가능 여부 체크 
	//std::strstream strTemp1;
	//strTemp1 << "Exec sp_Extreme ";
	//strTemp1 << nUserNum;
	//strTemp1 << std::ends;

	_snprintf( szTemp, 256, "Exec sp_Extreme %d", nUserNum );

	sReturn = ::SQLExecDirect(pConn->hStmt,
							(SQLCHAR*)szTemp, 
							SQL_NTS);

	if ((sReturn != SQL_SUCCESS) && (sReturn != SQL_SUCCESS_WITH_INFO)) 
	{		
		Print(szTemp);		
		Print(GetErrorString(pConn->hStmt));
		m_pGameDB->FreeConnection(pConn);

		//strTemp1.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.
		return DB_ERROR;
	}

	while (true)
	{
		sReturn = ::SQLFetch(pConn->hStmt);
		if (sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO)
        {
			Print(szTemp);		
			Print(GetErrorString(pConn->hStmt));
            m_pGameDB->FreeConnection(pConn);

			//strTemp1.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.
            return DB_ERROR;
		}

		if (sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO)
		{
			// Bind data
			::SQLGetData( pConn->hStmt, 1, SQL_C_LONG, &nExtremeM, 0, &cbExtremeM );
			::SQLGetData( pConn->hStmt, 2, SQL_C_LONG, &nExtremeW, 0, &cbExtremeW );
			pMsg->nExtremeM = nExtremeM;
			pMsg->nExtremeW = nExtremeW;
		}
		else
		{
			break;
		}
		Sleep( 0 );
	}

	//strTemp1.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.

	m_pGameDB->FreeConnection(pConn);

    return DB_OK;
}

/**
* 태국:해당 사용자의 오늘 게임플레이 시간(분)을 가져온다.
* \param nUserNum 
* \return 
*/
WORD COdbcManager::ThaiGetTodayPlayTime( int nUserNum )
{
	//std::strstream strTemp;
	//strTemp << "{call Thai_GetGameTime(";
	//strTemp << nUserNum << ", ?)}";
	//strTemp << std::ends;

	TCHAR szTemp[128] = {0};
	_snprintf( szTemp, 128, "{call Thai_GetGameTime(%d,?)}", nUserNum );

	int nReturn = m_pUserDB->ExecuteSpInt(szTemp);
	//strTemp.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.
	
	if (nReturn == DB_ERROR)
	{
		return 0;
	}
	else
	{
		return (WORD) nReturn;
	}
}