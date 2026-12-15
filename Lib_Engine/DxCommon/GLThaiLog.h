#ifndef GLTHAILOG_H_
#define GLTHAILOG_H_

#if _MSC_VER > 1000
#pragma once
#endif

#include <windows.h>
#include <string>

namespace GLThaiLog
{
	// Convert game ANSI (TIS-620 / Windows-874) text to UTF-8 for clean Thai log output.
	std::string Tis620ToUtf8(const char* szTis620);

	// Record SQL save outcome counters (called from ODBC DB worker thread).
	void RecordSqlSaveResult(bool bSuccess);
	void ConsumeSqlSaveCounters(DWORD& dwOutOk, DWORD& dwOutFail);

	// 01_กันโรลแบ็ค_SQL.txt
	void LogSqlCharSave(
		const char* szReasonTag,
		bool bSuccess,
		DWORD dwUserID,
		DWORD dwCharID,
		const char* szCharName,
		WORD wLevel,
		LONGLONG lnMoney,
		LONGLONG lnStorageMoney,
		WORD wMapMain,
		WORD wMapSub,
		float fPosX,
		float fPosZ,
		DWORD dwElapsedMs,
		bool bOfflineMode);

	void LogSqlAutoSaveSummary(
		int nOnlinePlayers,
		int nOfflinePlayers,
		int nSavedQueued,
		int nSkippedBusy,
		int nClubsSaved,
		DWORD dwCompletedOk,
		DWORD dwCompletedFail);

	void LogSqlClubStorageSave(
		DWORD dwClubID,
		const char* szClubName,
		DWORD dwMasterCharID,
		const char* szMasterName);

	// 02_เข้าออกเกม_ออฟไลน์.txt
	void LogPlayerEnter(
		DWORD dwUserID,
		const char* szUID,
		DWORD dwCharID,
		const char* szCharName,
		WORD wLevel,
		LONGLONG lnMoney,
		WORD wMapMain,
		WORD wMapSub);

	void LogPlayerLeave(
		DWORD dwUserID,
		const char* szUID,
		DWORD dwCharID,
		const char* szCharName,
		WORD wLevel,
		LONGLONG lnMoney,
		WORD wMapMain,
		WORD wMapSub,
		bool bForced);

	void LogOfflineMode(
		const char* szEventTag,
		DWORD dwCharID,
		const char* szCharName,
		bool bHunting,
		bool bAutoQuest,
		WORD wMapMain,
		WORD wMapSub,
		LONGLONG llPlayTime,
		LONGLONG llPlayPoint);

	// 03_แลกเปลี่ยน_ร้านค้า.txt
	void LogTrade(
		const char* szMyUID,
		const char* szMyName,
		const char* szTarUID,
		const char* szTarName,
		LONGLONG lnMoneyIn,
		LONGLONG lnMoneyOut,
		LONGLONG lnMyMoneyAfter,
		const char* szItemsSummary);

	void LogPrivateMarket(
		const char* szBuyerUID,
		const char* szBuyerName,
		LONGLONG lnBuyerMoneyAfter,
		const char* szSellerUID,
		const char* szSellerName,
		LONGLONG lnSellerMoneyAfter,
		LONGLONG lnPrice,
		const char* szItemName,
		DWORD dwQty);

	// 04_ตีบวก_ไอเท็ม.txt
	void LogItemUpgrade(
		const char* szResultTag,
		DWORD dwCharID,
		const char* szCharName,
		const char* szItemName,
		int nTargetGrade,
		const char* szMatName,
		bool bProtected);

	// 05_คำสั่ง_GM.txt
	void LogGMCommand(
		DWORD dwUserID,
		DWORD dwUserLvl,
		DWORD dwCharID,
		const char* szCharName,
		const char* szCommand);

	// 06_ความปลอดภัย_กันโกง.txt
	void LogAntiCheat(
		const char* szReason,
		int nCode,
		DWORD dwUserID,
		const char* szUID,
		DWORD dwCharID,
		const char* szCharName,
		WORD wLevel,
		WORD wMapMain,
		WORD wMapSub,
		float fX,
		float fY,
		float fZ,
		float fV1,
		float fV2);

	void LogNetworkSecurity(
		const char* szAction,
		const char* szReason,
		DWORD dwClientID,
		const char* szIP,
		int nUserNum,
		const char* szUID,
		int nMsgType,
		DWORD dwExtra);
}

#endif // GLTHAILOG_H_
