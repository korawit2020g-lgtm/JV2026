#include "stdafx.h"
#include "./GLThaiLog.h"
#include <cstdio>
#include <cstring>
#include <vector>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

namespace GLThaiLog
{
namespace
{
	struct LogLockState
	{
		CRITICAL_SECTION cs;
		volatile LONG nSqlOk;
		volatile LONG nSqlFail;
		std::wstring baseDir;

		LogLockState()
			: nSqlOk(0)
			, nSqlFail(0)
		{
			InitializeCriticalSection(&cs);
			wchar_t exePath[MAX_PATH] = {0};
			if (GetModuleFileNameW(NULL, exePath, MAX_PATH) > 0)
			{
				wchar_t* slash = wcsrchr(exePath, L'\\');
				if (slash) *(slash + 1) = L'\0';
				baseDir = exePath;
			}
			else
			{
				baseDir = L".\\";
			}
		}

		~LogLockState()
		{
			DeleteCriticalSection(&cs);
		}
	};

	LogLockState& State()
	{
		static LogLockState s;
		return s;
	}

	std::string WideToUtf8(const wchar_t* wstr)
	{
		if (!wstr || !wstr[0]) return std::string();
		const int needed = WideCharToMultiByte(CP_UTF8, 0, wstr, -1, NULL, 0, NULL, NULL);
		if (needed <= 1) return std::string();
		std::string out(static_cast<size_t>(needed - 1), '\0');
		WideCharToMultiByte(CP_UTF8, 0, wstr, -1, &out[0], needed, NULL, NULL);
		return out;
	}

	std::wstring Tis620ToWide(const char* szTis620)
	{
		if (!szTis620 || !szTis620[0]) return std::wstring();
		const int needed = MultiByteToWideChar(874, 0, szTis620, -1, NULL, 0);
		if (needed <= 1)
		{
			const int fallback = MultiByteToWideChar(CP_ACP, 0, szTis620, -1, NULL, 0);
			if (fallback <= 1) return std::wstring();
			std::wstring out(static_cast<size_t>(fallback - 1), L'\0');
			MultiByteToWideChar(CP_ACP, 0, szTis620, -1, &out[0], fallback);
			return out;
		}
		std::wstring out(static_cast<size_t>(needed - 1), L'\0');
		MultiByteToWideChar(874, 0, szTis620, -1, &out[0], needed);
		return out;
	}

	void EnsureDir(const std::wstring& dir)
	{
		CreateDirectoryW(dir.c_str(), NULL);
	}

	void AppendLineUtf8(const wchar_t* fileName, const wchar_t* headerTitle, const std::wstring& lineText)
	{
		LogLockState& st = State();
		SYSTEMTIME now;
		GetLocalTime(&now);

		wchar_t dateFolder[32] = {0};
		_snwprintf_s(dateFolder, _countof(dateFolder), _TRUNCATE, L"%04u-%02u-%02u",
			(unsigned)now.wYear, (unsigned)now.wMonth, (unsigned)now.wDay);

		wchar_t timeStamp[32] = {0};
		_snwprintf_s(timeStamp, _countof(timeStamp), _TRUNCATE, L"%04u-%02u-%02u %02u:%02u:%02u",
			(unsigned)now.wYear, (unsigned)now.wMonth, (unsigned)now.wDay,
			(unsigned)now.wHour, (unsigned)now.wMinute, (unsigned)now.wSecond);

		const std::wstring logsDir = st.baseDir + L"Logs";
		const std::wstring thaiDir = logsDir + L"\\ThaiLogs";
		const std::wstring dayDir  = thaiDir + L"\\" + dateFolder;
		const std::wstring fullPath = dayDir + L"\\" + fileName;

		std::wstring fullLine = L"[";
		fullLine += timeStamp;
		fullLine += L"] ";
		fullLine += lineText;
		fullLine += L"\r\n";

		const std::string utf8Line = WideToUtf8(fullLine.c_str());

		EnterCriticalSection(&st.cs);
		EnsureDir(logsDir);
		EnsureDir(thaiDir);
		EnsureDir(dayDir);

		const bool bNewFile = (GetFileAttributesW(fullPath.c_str()) == INVALID_FILE_ATTRIBUTES);
		FILE* fp = _wfopen(fullPath.c_str(), L"ab");
		if (fp)
		{
			if (bNewFile)
			{
				const unsigned char bom[3] = { 0xEF, 0xBB, 0xBF };
				fwrite(bom, 1, 3, fp);
				if (headerTitle && headerTitle[0])
				{
					std::wstring hdr = L"====================================================================\r\n";
					hdr += headerTitle;
					hdr += L" (วันที่ ";
					hdr += dateFolder;
					hdr += L")\r\n====================================================================\r\n";
					const std::string utf8Hdr = WideToUtf8(hdr.c_str());
					fwrite(utf8Hdr.data(), 1, utf8Hdr.size(), fp);
				}
			}
			fwrite(utf8Line.data(), 1, utf8Line.size(), fp);
			fclose(fp);
		}
		LeaveCriticalSection(&st.cs);
	}

	const wchar_t* ReasonTagToThai(const char* szReasonTag)
	{
		if (!szReasonTag) return L"บันทึกอัตโนมัติ";
		if (_stricmp(szReasonTag, "AUTO_2MIN") == 0)      return L"กันโรลแบ็คทุก 2 นาที";
		if (_stricmp(szReasonTag, "LOGOUT") == 0)         return L"ออกจากเกม/เปลี่ยนเซิร์ฟเวอร์";
		if (_stricmp(szReasonTag, "TRADE") == 0)          return L"บันทึกทันทีหลังแลกเปลี่ยน";
		if (_stricmp(szReasonTag, "UPGRADE") == 0)        return L"บันทึกทันทีหลังตีบวก";
		if (_stricmp(szReasonTag, "PMARKET") == 0)        return L"บันทึกทันทีหลังซื้อขายร้านส่วนตัว";
		if (_stricmp(szReasonTag, "OFFLINE_EXPIRE") == 0) return L"ครบกำหนดโหมดออฟไลน์";
		if (_stricmp(szReasonTag, "MANUAL") == 0)         return L"บันทึกด้วยคำสั่ง";
		return L"บันทึกข้อมูล SQL";
	}

	const wchar_t* AntiCheatReasonToThai(const char* szReason)
	{
		if (!szReason) return L"ตรวจพบความผิดปกติไม่ทราบสาเหตุ";
		if (_stricmp(szReason, "CHEAT_TOOL_DETECTED") == 0) return L"ตรวจพบโปรแกรมโกง (CE/Cheat Tool)";
		if (_stricmp(szReason, "DEBUGGER_DETECTED") == 0)   return L"ตรวจพบโปรแกรม Debugger/Bypass";
		if (_stricmp(szReason, "SPEEDHACK_DETECTED") == 0)  return L"ตรวจพบเร่งความเร็ว (SpeedHack)";
		if (strstr(szReason, "ATTACK"))                     return L"ตรวจพบแก้ไขค่าความเร็ว/ระยะโจมตี";
		if (strstr(szReason, "MOVE"))                       return L"ตรวจพบแก้ไขค่าความเร็วเคลื่อนที่";
		return L"ตรวจพบการแก้ไขค่าในหน่วยความจำตัวเกม";
	}

	const wchar_t* NetSecurityReasonToThai(const char* szReason)
	{
		if (!szReason) return L"แพ็กเก็ตผิดปกติ";
		if (_stricmp(szReason, "PACKET_RATE_LIMIT") == 0)      return L"ยิงแพ็กเก็ตถี่เกินกำหนด (Flood/DDoS)";
		if (_stricmp(szReason, "HEARTBEAT_MISMATCH") == 0)     return L"คีย์ Heartbeat ไม่ตรงกัน (ปลอมแปลงแพ็กเก็ต)";
		if (_stricmp(szReason, "SPOOFED_FIELD_JOIN_FB") == 0)  return L"ปลอมแปลงแพ็กเก็ตเข้า FieldServer";
		if (_stricmp(szReason, "SPOOFED_INTERNAL_MSG") == 0)   return L"ปลอมแปลงแพ็กเก็ตภายในเซิร์ฟเวอร์";
		return L"ตรวจพบการเชื่อมต่อ/แพ็กเก็ตไม่ปลอดภัย";
	}
}

std::string Tis620ToUtf8(const char* szTis620)
{
	return WideToUtf8(Tis620ToWide(szTis620).c_str());
}

void RecordSqlSaveResult(bool bSuccess)
{
	LogLockState& st = State();
	if (bSuccess) InterlockedIncrement(&st.nSqlOk);
	else InterlockedIncrement(&st.nSqlFail);
}

void ConsumeSqlSaveCounters(DWORD& dwOutOk, DWORD& dwOutFail)
{
	LogLockState& st = State();
	dwOutOk = static_cast<DWORD>(InterlockedExchange(&st.nSqlOk, 0));
	dwOutFail = static_cast<DWORD>(InterlockedExchange(&st.nSqlFail, 0));
}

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
	bool bOfflineMode)
{
	const std::wstring wName = Tis620ToWide(szCharName);
	wchar_t buf[1024] = {0};
	_snwprintf_s(buf, _countof(buf), _TRUNCATE,
		L"[%s][%s] ตัวละคร: %s (CharID:%u | UserID:%u | สถานะ:%s) เลเวล:%u | เงินติดตัว:%I64d | เงินคลัง:%I64d | แมพ:(%u,%u) พิกัด:(%.0f,%.0f) | ใช้เวลา:%ums",
		ReasonTagToThai(szReasonTag),
		bSuccess ? L"บันทึก SQL สำเร็จ" : L"บันทึก SQL ล้มเหลว!",
		wName.empty() ? L"(ไม่มีชื่อ)" : wName.c_str(),
		(unsigned)dwCharID,
		(unsigned)dwUserID,
		bOfflineMode ? L"ออฟไลน์บอท/AFK" : L"ออนไลน์",
		(unsigned)wLevel,
		lnMoney,
		lnStorageMoney,
		(unsigned)wMapMain,
		(unsigned)wMapSub,
		fPosX,
		fPosZ,
		(unsigned)dwElapsedMs);

	AppendLineUtf8(L"01_กันโรลแบ็ค_SQL.txt", L"บันทึกการเซฟข้อมูลลง SQL และระบบกันโรลแบ็คทุก 2 นาที", buf);
}

void LogSqlAutoSaveSummary(
	int nOnlinePlayers,
	int nOfflinePlayers,
	int nSavedQueued,
	int nSkippedBusy,
	int nClubsSaved,
	DWORD dwCompletedOk,
	DWORD dwCompletedFail)
{
	wchar_t buf[1024] = {0};
	_snwprintf_s(buf, _countof(buf), _TRUNCATE,
		L"[สรุปรอบกันโรลแบ็ค 2 นาที] ออนไลน์:%d คน | ออฟไลน์บอท/AFK:%d คน | ส่งคิวเซฟรอบนี้:%d | ข้าม(กำลังเซฟอยู่):%d | เซฟคลังกิลด์:%d กิลด์ | ผล SQL รอบล่าสุด: สำเร็จ %u / ล้มเหลว %u",
		nOnlinePlayers, nOfflinePlayers, nSavedQueued, nSkippedBusy, nClubsSaved,
		(unsigned)dwCompletedOk, (unsigned)dwCompletedFail);

	AppendLineUtf8(L"01_กันโรลแบ็ค_SQL.txt", L"บันทึกการเซฟข้อมูลลง SQL และระบบกันโรลแบ็คทุก 2 นาที", buf);
}

void LogSqlClubStorageSave(
	DWORD dwClubID,
	const char* szClubName,
	DWORD dwMasterCharID,
	const char* szMasterName)
{
	const std::wstring wClub = Tis620ToWide(szClubName);
	const std::wstring wMaster = Tis620ToWide(szMasterName);
	wchar_t buf[512] = {0};
	_snwprintf_s(buf, _countof(buf), _TRUNCATE,
		L"[บันทึกคลังกิลด์ SQL] กิลด์: %s (ClubID:%u) | หัวหน้ากิลด์: %s (CharID:%u)",
		wClub.empty() ? L"(ไม่ระบุ)" : wClub.c_str(),
		(unsigned)dwClubID,
		wMaster.empty() ? L"(ไม่ระบุ)" : wMaster.c_str(),
		(unsigned)dwMasterCharID);

	AppendLineUtf8(L"01_กันโรลแบ็ค_SQL.txt", L"บันทึกการเซฟข้อมูลลง SQL และระบบกันโรลแบ็คทุก 2 นาที", buf);
}

void LogPlayerEnter(
	DWORD dwUserID,
	const char* szUID,
	DWORD dwCharID,
	const char* szCharName,
	WORD wLevel,
	LONGLONG lnMoney,
	WORD wMapMain,
	WORD wMapSub)
{
	const std::wstring wUID = Tis620ToWide(szUID);
	const std::wstring wName = Tis620ToWide(szCharName);
	wchar_t buf[768] = {0};
	_snwprintf_s(buf, _countof(buf), _TRUNCATE,
		L"[เข้าเกม] ไอดี:%s (UserID:%u) | ตัวละคร:%s (CharID:%u) | เลเวล:%u | เงิน:%I64d | แมพ:(%u,%u)",
		wUID.c_str(), (unsigned)dwUserID, wName.c_str(), (unsigned)dwCharID,
		(unsigned)wLevel, lnMoney, (unsigned)wMapMain, (unsigned)wMapSub);

	AppendLineUtf8(L"02_เข้าออกเกม_ออฟไลน์.txt", L"บันทึกการเข้า-ออกเกม และโหมดบอทออฟไลน์/AFK", buf);
}

void LogPlayerLeave(
	DWORD dwUserID,
	const char* szUID,
	DWORD dwCharID,
	const char* szCharName,
	WORD wLevel,
	LONGLONG lnMoney,
	WORD wMapMain,
	WORD wMapSub,
	bool bForced)
{
	const std::wstring wUID = Tis620ToWide(szUID);
	const std::wstring wName = Tis620ToWide(szCharName);
	wchar_t buf[768] = {0};
	_snwprintf_s(buf, _countof(buf), _TRUNCATE,
		L"[%s] ไอดี:%s (UserID:%u) | ตัวละคร:%s (CharID:%u) | เลเวล:%u | เงิน:%I64d | แมพ:(%u,%u)",
		bForced ? L"ออกจากเกม/บันทึกข้อมูลออก" : L"ออกจากแมพ",
		wUID.c_str(), (unsigned)dwUserID, wName.c_str(), (unsigned)dwCharID,
		(unsigned)wLevel, lnMoney, (unsigned)wMapMain, (unsigned)wMapSub);

	AppendLineUtf8(L"02_เข้าออกเกม_ออฟไลน์.txt", L"บันทึกการเข้า-ออกเกม และโหมดบอทออฟไลน์/AFK", buf);
}

void LogOfflineMode(
	const char* szEventTag,
	DWORD dwCharID,
	const char* szCharName,
	bool bHunting,
	bool bAutoQuest,
	WORD wMapMain,
	WORD wMapSub,
	LONGLONG llPlayTime,
	LONGLONG llPlayPoint)
{
	const std::wstring wName = Tis620ToWide(szCharName);
	const wchar_t* wAction = L"อัปเดตโหมดออฟไลน์";
	if (szEventTag)
	{
		if (_stricmp(szEventTag, "DETACH") == 0) wAction = L"เริ่มโหมดออฟไลน์";
		else if (_stricmp(szEventTag, "HUNT_TO_AFK") == 0) wAction = L"เวลาบอทหมด เปลี่ยนเป็นยืน AFK ออฟไลน์";
		else if (_stricmp(szEventTag, "EXPIRE") == 0) wAction = L"ครบเวลา 12 ชม. เซฟ SQL และออกจากเกมอัตโนมัติ";
	}
	wchar_t buf[768] = {0};
	_snwprintf_s(buf, _countof(buf), _TRUNCATE,
		L"[%s] ตัวละคร:%s (CharID:%u) | โหมด:%s | ออโต้เควส:%s | แมพ:(%u,%u) | เวลาเล่น:%I64d | แต้มออนไลน์:%I64d",
		wAction,
		wName.c_str(), (unsigned)dwCharID,
		bHunting ? L"บอทออฟไลน์" : L"AFK ออฟไลน์",
		bAutoQuest ? L"เปิด" : L"ปิด",
		(unsigned)wMapMain, (unsigned)wMapSub,
		llPlayTime, llPlayPoint);

	AppendLineUtf8(L"02_เข้าออกเกม_ออฟไลน์.txt", L"บันทึกการเข้า-ออกเกม และโหมดบอทออฟไลน์/AFK", buf);
}

void LogTrade(
	const char* szMyUID,
	const char* szMyName,
	const char* szTarUID,
	const char* szTarName,
	LONGLONG lnMoneyIn,
	LONGLONG lnMoneyOut,
	LONGLONG lnMyMoneyAfter,
	const char* szItemsSummary)
{
	const std::wstring wMyUID = Tis620ToWide(szMyUID);
	const std::wstring wMyName = Tis620ToWide(szMyName);
	const std::wstring wTarUID = Tis620ToWide(szTarUID);
	const std::wstring wTarName = Tis620ToWide(szTarName);
	const std::wstring wItems = Tis620ToWide(szItemsSummary);

	wchar_t buf[1536] = {0};
	_snwprintf_s(buf, _countof(buf), _TRUNCATE,
		L"[แลกเปลี่ยนสำเร็จ] ผู้เล่น:%s (%s) <-> คู่ค้า:%s (%s) | รับเงิน:%I64d | จ่ายเงิน:%I64d | เงินคงเหลือ:%I64d | รายการไอเท็มที่ส่ง:%s",
		wMyName.c_str(), wMyUID.c_str(),
		wTarName.empty() ? L"(ไม่พบ)" : wTarName.c_str(),
		wTarUID.empty() ? L"-" : wTarUID.c_str(),
		lnMoneyIn, lnMoneyOut, lnMyMoneyAfter,
		wItems.empty() ? L" ไม่มี" : wItems.c_str());

	AppendLineUtf8(L"03_แลกเปลี่ยน_ร้านค้า.txt", L"บันทึกการแลกเปลี่ยน (Trade) และการซื้อขายร้านส่วนตัว", buf);
}

void LogPrivateMarket(
	const char* szBuyerUID,
	const char* szBuyerName,
	LONGLONG lnBuyerMoneyAfter,
	const char* szSellerUID,
	const char* szSellerName,
	LONGLONG lnSellerMoneyAfter,
	LONGLONG lnPrice,
	const char* szItemName,
	DWORD dwQty)
{
	const std::wstring wBuyerUID = Tis620ToWide(szBuyerUID);
	const std::wstring wBuyerName = Tis620ToWide(szBuyerName);
	const std::wstring wSellerUID = Tis620ToWide(szSellerUID);
	const std::wstring wSellerName = Tis620ToWide(szSellerName);
	const std::wstring wItem = Tis620ToWide(szItemName);

	wchar_t buf[1024] = {0};
	_snwprintf_s(buf, _countof(buf), _TRUNCATE,
		L"[ซื้อขายร้านส่วนตัว] ผู้ซื้อ:%s (%s | คงเหลือ:%I64d) ซื้อจาก ผู้ขาย:%s (%s | คงเหลือ:%I64d) | ไอเท็ม:%s x%u | ราคา:%I64d",
		wBuyerName.c_str(), wBuyerUID.c_str(), lnBuyerMoneyAfter,
		wSellerName.c_str(), wSellerUID.c_str(), lnSellerMoneyAfter,
		wItem.c_str(), (unsigned)dwQty, lnPrice);

	AppendLineUtf8(L"03_แลกเปลี่ยน_ร้านค้า.txt", L"บันทึกการแลกเปลี่ยน (Trade) และการซื้อขายร้านส่วนตัว", buf);
}

void LogItemUpgrade(
	const char* szResultTag,
	DWORD dwCharID,
	const char* szCharName,
	const char* szItemName,
	int nTargetGrade,
	const char* szMatName,
	bool bProtected)
{
	const std::wstring wName = Tis620ToWide(szCharName);
	const std::wstring wItem = Tis620ToWide(szItemName);
	const std::wstring wMat = Tis620ToWide(szMatName);

	const wchar_t* wRes = L"ตีบวก";
	if (szResultTag)
	{
		if (_stricmp(szResultTag, "SUCCESS") == 0)       wRes = L"ตีบวกสำเร็จ";
		else if (_stricmp(szResultTag, "FAIL") == 0)     wRes = L"ตีบวกล้มเหลว";
		else if (_stricmp(szResultTag, "VANISHED") == 0) wRes = L"ตีบวกแตก/ไอเท็มหาย";
	}

	wchar_t buf[1024] = {0};
	_snwprintf_s(buf, _countof(buf), _TRUNCATE,
		L"[%s] ตัวละคร:%s (CharID:%u) | ไอเท็ม:%s -> +%d | แร่ที่ใช้:%s | กันแตก:%s",
		wRes,
		wName.c_str(), (unsigned)dwCharID,
		wItem.c_str(), nTargetGrade,
		wMat.c_str(),
		bProtected ? L"ใช้สร้อยกันแตก" : L"ไม่ใช้");

	AppendLineUtf8(L"04_ตีบวก_ไอเท็ม.txt", L"บันทึกการตีบวกไอเท็ม (สำเร็จ/ล้มเหลว/แตก)", buf);
}

void LogGMCommand(
	DWORD dwUserID,
	DWORD dwUserLvl,
	DWORD dwCharID,
	const char* szCharName,
	const char* szCommand)
{
	const std::wstring wName = Tis620ToWide(szCharName);
	const std::wstring wCmd = Tis620ToWide(szCommand);
	wchar_t buf[1024] = {0};
	_snwprintf_s(buf, _countof(buf), _TRUNCATE,
		L"[คำสั่ง GM] ชื่อ:%s (CharID:%u | UserID:%u | ระดับ GM:%u) | คำสั่ง: %s",
		wName.c_str(), (unsigned)dwCharID, (unsigned)dwUserID, (unsigned)dwUserLvl, wCmd.c_str());

	AppendLineUtf8(L"05_คำสั่ง_GM.txt", L"บันทึกการใช้งานคำสั่ง GM ทั้งหมด", buf);
}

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
	float fV2)
{
	const std::wstring wUID = Tis620ToWide(szUID);
	const std::wstring wName = Tis620ToWide(szCharName);
	const std::wstring wRawReason = Tis620ToWide(szReason);
	wchar_t buf[1024] = {0};
	_snwprintf_s(buf, _countof(buf), _TRUNCATE,
		L"[กันโกง-เตะออกจากเกม] สาเหตุ:%s (%s | รหัส:%d) | ไอดี:%s (UserID:%u) | ตัวละคร:%s (CharID:%u | Lv:%u) | แมพ:(%u,%u) พิกัด:(%.1f,%.1f,%.1f) | ค่าตรวจพบ:(%.4f, %.4f)",
		AntiCheatReasonToThai(szReason),
		wRawReason.c_str(), nCode,
		wUID.c_str(), (unsigned)dwUserID,
		wName.c_str(), (unsigned)dwCharID, (unsigned)wLevel,
		(unsigned)wMapMain, (unsigned)wMapSub,
		fX, fY, fZ, fV1, fV2);

	AppendLineUtf8(L"06_ความปลอดภัย_กันโกง.txt", L"บันทึกความปลอดภัย ตรวจจับโปรแกรมโกง และป้องกันการโจมตีเครือข่าย", buf);
}

void LogNetworkSecurity(
	const char* szAction,
	const char* szReason,
	DWORD dwClientID,
	const char* szIP,
	int nUserNum,
	const char* szUID,
	int nMsgType,
	DWORD dwExtra)
{
	const std::wstring wAct = Tis620ToWide(szAction);
	const std::wstring wRaw = Tis620ToWide(szReason);
	const std::wstring wIP = Tis620ToWide(szIP);
	const std::wstring wUID = Tis620ToWide(szUID);
	wchar_t buf[1024] = {0};
	_snwprintf_s(buf, _countof(buf), _TRUNCATE,
		L"[ป้องกันเครือข่าย-%s] สาเหตุ:%s (%s) | ClientID:%u | IP:%s | ไอดี:%s (UserNum:%d) | MsgType:%d | ข้อมูลเสริม:%u",
		wAct.c_str(),
		NetSecurityReasonToThai(szReason),
		wRaw.c_str(),
		(unsigned)dwClientID,
		wIP.empty() ? L"-" : wIP.c_str(),
		wUID.empty() ? L"-" : wUID.c_str(),
		nUserNum,
		nMsgType,
		(unsigned)dwExtra);

	AppendLineUtf8(L"06_ความปลอดภัย_กันโกง.txt", L"บันทึกความปลอดภัย ตรวจจับโปรแกรมโกง และป้องกันการโจมตีเครือข่าย", buf);
}
}