#include "StdAfx.h"
#include "./GLEventClubPointSystem.h"
#include "./GLAgentServer.h"
#include "../../Lib_Network/s_NetGlobal.h"

#include <algorithm>
#include <fstream>
#include <sstream>
#include <set>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

namespace
{
	struct CumulativeSortDesc
	{
		bool operator()( const SEVENT_CLUB_CUMULATIVE& a, const SEVENT_CLUB_CUMULATIVE& b ) const
		{
			if ( a.nTotalPointsX10 != b.nTotalPointsX10 )
				return a.nTotalPointsX10 > b.nTotalPointsX10;
			return a.dwClubID < b.dwClubID;
		}
	};
}

GLEventClubPointSystem::GLEventClubPointSystem()
	: m_bLoaded(false)
{
}

GLEventClubPointSystem::~GLEventClubPointSystem()
{
}

GLEventClubPointSystem& GLEventClubPointSystem::GetInstance()
{
	static GLEventClubPointSystem cInstance;
	return cInstance;
}

int GLEventClubPointSystem::GetRankPointsX10( WORD wRank )
{
	if ( wRank >= 1 && wRank <= EVENT_CLUB_RANK_MAX )
		return EVENT_CLUB_RANK_POINTS_X10[wRank - 1];
	return 0;
}

std::string GLEventClubPointSystem::FormatPoints( int nPointsX10 )
{
	char szBuf[32] = {0};
	int nAbs = (nPointsX10 < 0) ? -nPointsX10 : nPointsX10;
	int nWhole = nAbs / 10;
	int nFrac = nAbs % 10;
	if ( nPointsX10 < 0 )
		_snprintf_s( szBuf, sizeof(szBuf), _TRUNCATE, "-%d.%d", nWhole, nFrac );
	else
		_snprintf_s( szBuf, sizeof(szBuf), _TRUNCATE, "%d.%d", nWhole, nFrac );
	return std::string(szBuf);
}

const char* GLEventClubPointSystem::GetEventTag( EM_EVENT_CLUB_TYPE emType )
{
	return (emType == EM_EVENT_CLUB_WOE) ? "EMPERIUM" : "TYRANNY";
}

std::string GLEventClubPointSystem::Tis620ToUtf8( const char* szTis620 )
{
	if ( !szTis620 || !szTis620[0] )
		return std::string();

	int nWide = ::MultiByteToWideChar( 874, 0, szTis620, -1, NULL, 0 );
	if ( nWide <= 1 )
		return std::string(szTis620);

	std::vector<wchar_t> vecWide(nWide, 0);
	::MultiByteToWideChar( 874, 0, szTis620, -1, &vecWide[0], nWide );

	int nUtf8 = ::WideCharToMultiByte( CP_UTF8, 0, &vecWide[0], -1, NULL, 0, NULL, NULL );
	if ( nUtf8 <= 1 )
		return std::string(szTis620);

	std::vector<char> vecUtf8(nUtf8, 0);
	::WideCharToMultiByte( CP_UTF8, 0, &vecWide[0], -1, &vecUtf8[0], nUtf8, NULL, NULL );
	return std::string(&vecUtf8[0]);
}

std::string GLEventClubPointSystem::Utf8ToTis620( const char* szUtf8 )
{
	if ( !szUtf8 || !szUtf8[0] )
		return std::string();

	int nWide = ::MultiByteToWideChar( CP_UTF8, 0, szUtf8, -1, NULL, 0 );
	if ( nWide <= 1 )
		return std::string(szUtf8);

	std::vector<wchar_t> vecWide(nWide, 0);
	::MultiByteToWideChar( CP_UTF8, 0, szUtf8, -1, &vecWide[0], nWide );

	int nTis = ::WideCharToMultiByte( 874, 0, &vecWide[0], -1, NULL, 0, NULL, NULL );
	if ( nTis <= 1 )
		return std::string(szUtf8);

	std::vector<char> vecTis(nTis, 0);
	::WideCharToMultiByte( 874, 0, &vecWide[0], -1, &vecTis[0], nTis, NULL, NULL );
	return std::string(&vecTis[0]);
}

std::string GLEventClubPointSystem::GetLogDirectory()
{
	char szModulePath[MAX_PATH] = {0};
	::GetModuleFileNameA( NULL, szModulePath, MAX_PATH );
	std::string strPath(szModulePath);
	size_t pos = strPath.find_last_of("\\/");
	if ( pos != std::string::npos )
		strPath = strPath.substr(0, pos);
	else
		strPath = ".";

	std::string strLogDir = strPath + "\\Logs";
	::CreateDirectoryA( strLogDir.c_str(), NULL );
	return strLogDir;
}

std::string GLEventClubPointSystem::GetTimestampText()
{
	SYSTEMTIME st;
	::GetLocalTime(&st);
	char szBuf[64] = {0};
	_snprintf_s( szBuf, sizeof(szBuf), _TRUNCATE, "%04d-%02d-%02d %02d:%02d:%02d",
		st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond );
	return std::string(szBuf);
}

void GLEventClubPointSystem::EnsureLoaded()
{
	if ( m_bLoaded )
		return;
	m_bLoaded = true;
	LoadTotalsFromDisk();
}

void GLEventClubPointSystem::LoadTotalsFromDisk()
{
	m_mapCumulative.clear();
	std::string strFile = GetLogDirectory() + "\\EventClubScore_Totals.tsv";
	std::ifstream ifs( strFile.c_str(), std::ios::in );
	if ( !ifs.is_open() )
		return;

	std::string strLine;
	bool bFirstLine = true;
	while ( std::getline(ifs, strLine) )
	{
		if ( !strLine.empty() && strLine[strLine.size() - 1] == '\r' )
			strLine.erase(strLine.size() - 1);

		if ( bFirstLine )
		{
			bFirstLine = false;
			// Strip UTF-8 BOM if present
			if ( strLine.size() >= 3 &&
				(unsigned char)strLine[0] == 0xEF &&
				(unsigned char)strLine[1] == 0xBB &&
				(unsigned char)strLine[2] == 0xBF )
			{
				strLine.erase(0, 3);
			}
			if ( strLine.find("ClubID") == 0 )
				continue;
		}

		if ( strLine.empty() )
			continue;

		std::vector<std::string> cols;
		std::stringstream ss(strLine);
		std::string item;
		while ( std::getline(ss, item, '\t') )
			cols.push_back(item);

		if ( cols.size() < 5 )
			continue;

		SEVENT_CLUB_CUMULATIVE rec;
		rec.dwClubID = (DWORD)strtoul( cols[0].c_str(), NULL, 10 );
		rec.strClubName = Utf8ToTis620( cols[1].c_str() );
		rec.nTotalPointsX10 = atoi( cols[2].c_str() );
		rec.nTyrannyPointsX10 = atoi( cols[3].c_str() );
		rec.nWoePointsX10 = atoi( cols[4].c_str() );

		if ( rec.dwClubID != CLUB_NULL && rec.dwClubID != 0 )
			m_mapCumulative[rec.dwClubID] = rec;
	}
}

void GLEventClubPointSystem::SaveTotalsToDisk()
{
	std::vector<SEVENT_CLUB_CUMULATIVE> vecSorted;
	vecSorted.reserve( m_mapCumulative.size() );
	for ( std::map<DWORD, SEVENT_CLUB_CUMULATIVE>::const_iterator it = m_mapCumulative.begin();
		  it != m_mapCumulative.end(); ++it )
	{
		vecSorted.push_back( it->second );
	}
	std::sort( vecSorted.begin(), vecSorted.end(), CumulativeSortDesc() );

	std::string strFile = GetLogDirectory() + "\\EventClubScore_Totals.tsv";
	std::ofstream ofs( strFile.c_str(), std::ios::out | std::ios::trunc | std::ios::binary );
	if ( !ofs.is_open() )
		return;

	// UTF-8 BOM for clean viewing in Notepad/Excel
	const unsigned char bom[3] = { 0xEF, 0xBB, 0xBF };
	ofs.write( (const char*)bom, 3 );

	std::string strNow = GetTimestampText();
	ofs << "ClubID\tClubName\tTotalPointsX10\tTyrannyPointsX10\tWoePointsX10\tTotalDisplay\tTyrannyDisplay\tWoeDisplay\tUpdatedAt\r\n";

	for ( size_t i = 0; i < vecSorted.size(); ++i )
	{
		const SEVENT_CLUB_CUMULATIVE& rec = vecSorted[i];
		std::string strUtf8Name = Tis620ToUtf8( rec.strClubName.c_str() );
		ofs << rec.dwClubID << "\t"
			<< strUtf8Name << "\t"
			<< rec.nTotalPointsX10 << "\t"
			<< rec.nTyrannyPointsX10 << "\t"
			<< rec.nWoePointsX10 << "\t"
			<< FormatPoints(rec.nTotalPointsX10) << "\t"
			<< FormatPoints(rec.nTyrannyPointsX10) << "\t"
			<< FormatPoints(rec.nWoePointsX10) << "\t"
			<< strNow << "\r\n";
	}
}

void GLEventClubPointSystem::AppendHistoryLog( const std::string& strUtf8Line )
{
	std::string strFile = GetLogDirectory() + "\\EventClubScore_History.log";
	bool bNeedBom = false;
	{
		std::ifstream check( strFile.c_str(), std::ios::in | std::ios::binary );
		if ( !check.is_open() || check.peek() == std::ifstream::traits_type::eof() )
			bNeedBom = true;
	}

	std::ofstream ofs( strFile.c_str(), std::ios::out | std::ios::app | std::ios::binary );
	if ( !ofs.is_open() )
		return;

	if ( bNeedBom )
	{
		const unsigned char bom[3] = { 0xEF, 0xBB, 0xBF };
		ofs.write( (const char*)bom, 3 );
	}

	ofs << "[" << GetTimestampText() << "] " << strUtf8Line << "\r\n";
}

void GLEventClubPointSystem::BroadcastGlobal( const char* szTis620Text )
{
	if ( !szTis620Text || !szTis620Text[0] )
		return;

	NET_CHAT_CTRL_FB NetChatFB;
	NetChatFB.emType = CHAT_TYPE_GLOBAL;
	::StringCchCopyA( NetChatFB.szChatMsg, GLOBAL_CHAT_MSG_SIZE + 1, szTis620Text );
	GLAgentServer::GetInstance().SENDTOALLCLIENT( &NetChatFB );
}

int GLEventClubPointSystem::GetCumulativePointsX10( DWORD dwClubID )
{
	EnsureLoaded();
	std::map<DWORD, SEVENT_CLUB_CUMULATIVE>::const_iterator it = m_mapCumulative.find( dwClubID );
	if ( it != m_mapCumulative.end() )
		return it->second.nTotalPointsX10;
	return 0;
}

int GLEventClubPointSystem::GetSessionPhasePointsX10( EM_EVENT_CLUB_TYPE emType, DWORD dwClubID ) const
{
	if ( emType >= EM_EVENT_CLUB_SIZE )
		return 0;
	std::map<DWORD, int>::const_iterator it = m_mapSessionPhaseX10[emType].find( dwClubID );
	if ( it != m_mapSessionPhaseX10[emType].end() )
		return it->second;
	return 0;
}

void GLEventClubPointSystem::BeginSession( EM_EVENT_CLUB_TYPE emType )
{
	if ( emType >= EM_EVENT_CLUB_SIZE )
		return;

	EnsureLoaded();
	m_mapSessionPhaseX10[emType].clear();

	char szLog[256] = {0};
	_snprintf_s( szLog, sizeof(szLog), _TRUNCATE, "=== [%s] Battle Session Started (Phase Checkpoints: 15m/30m/45m = +0.5 pt each) ===", GetEventTag(emType) );
	AppendHistoryLog( szLog );
	CDebugSet::ToFileWithTime( "_event_club_score.txt", "%s", szLog );
}

void GLEventClubPointSystem::AwardPhase( EM_EVENT_CLUB_TYPE emType, int nPhaseIndex, const std::vector<DWORD>& vecWinnerClubIDs )
{
	if ( emType >= EM_EVENT_CLUB_SIZE )
		return;
	if ( nPhaseIndex < 0 || nPhaseIndex >= EVENT_CLUB_PHASE_COUNT )
		return;

	EnsureLoaded();

	const int nPhaseNum = nPhaseIndex + 1;
	const int nMinute = EVENT_CLUB_PHASE_MINUTES[nPhaseIndex];

	// Deduplicate club IDs safely
	std::set<DWORD> setUnique;
	std::vector<DWORD> vecValid;
	for ( size_t i = 0; i < vecWinnerClubIDs.size(); ++i )
	{
		DWORD dwClubID = vecWinnerClubIDs[i];
		if ( dwClubID == CLUB_NULL || dwClubID == 0 )
			continue;
		if ( setUnique.insert(dwClubID).second )
			vecValid.push_back(dwClubID);
	}

	if ( vecValid.empty() )
	{
		char szAnnounce[GLOBAL_CHAT_MSG_SIZE + 1] = {0};
		if ( emType == EM_EVENT_CLUB_WOE )
		{
			_snprintf_s( szAnnounce, sizeof(szAnnounce), _TRUNCATE,
				"[EMPERIUM \xE0\xBF\xCA %d/3 (%d \xB9\xD2\xB7\xD5)] \xC2\xD1\xA7\xE4\xC1\xE8\xC1\xD5\xA1\xD4\xC5\xB4\xEC\xC2\xD6\xB4\xA4\xC3\xCD\xA7\xCB\xD4\xB9 Emperium \xE4\xC1\xE8\xC1\xD5\xBC\xD9\xE9\xE4\xB4\xE9\xC3\xD1\xBA\xA4\xD0\xE1\xB9\xB9\xE0\xBF\xCA\xB9\xD5\xE9",
				nPhaseNum, nMinute );
		}
		else
		{
			_snprintf_s( szAnnounce, sizeof(szAnnounce), _TRUNCATE,
				"[TYRANNY \xE0\xBF\xCA %d/3 (%d \xB9\xD2\xB7\xD5)] \xC2\xD1\xA7\xE4\xC1\xE8\xC1\xD5\xA1\xD4\xC5\xB4\xEC\xC2\xD6\xB4\xA4\xC3\xCD\xA7\xE0\xCA\xD2 \xE4\xC1\xE8\xC1\xD5\xBC\xD9\xE9\xE4\xB4\xE9\xC3\xD1\xBA\xA4\xD0\xE1\xB9\xB9\xE0\xBF\xCA\xB9\xD5\xE9",
				nPhaseNum, nMinute );
		}
		BroadcastGlobal( szAnnounce );

		char szLog[256] = {0};
		_snprintf_s( szLog, sizeof(szLog), _TRUNCATE, "[%s] Phase %d/3 (%d min): No occupying club (+0.0)",
			GetEventTag(emType), nPhaseNum, nMinute );
		AppendHistoryLog( szLog );
		CDebugSet::ToFileWithTime( "_event_club_score.txt", "%s", szLog );
		return;
	}

	for ( size_t i = 0; i < vecValid.size(); ++i )
	{
		DWORD dwClubID = vecValid[i];
		GLCLUB* pClub = GLAgentServer::GetInstance().GetClubMan().GetClub( dwClubID );
		std::string strClubName;
		if ( pClub && pClub->m_szName[0] )
		{
			strClubName = pClub->m_szName;
		}
		else
		{
			char szFallback[64] = {0};
			_snprintf_s( szFallback, sizeof(szFallback), _TRUNCATE, "Club#%u", dwClubID );
			strClubName = szFallback;
		}

		m_mapSessionPhaseX10[emType][dwClubID] += EVENT_CLUB_PHASE_POINTS_X10;
		int nSessionPhase = m_mapSessionPhaseX10[emType][dwClubID];

		SEVENT_CLUB_CUMULATIVE& rec = m_mapCumulative[dwClubID];
		rec.dwClubID = dwClubID;
		rec.strClubName = strClubName;
		rec.nTotalPointsX10 += EVENT_CLUB_PHASE_POINTS_X10;
		if ( emType == EM_EVENT_CLUB_WOE )
			rec.nWoePointsX10 += EVENT_CLUB_PHASE_POINTS_X10;
		else
			rec.nTyrannyPointsX10 += EVENT_CLUB_PHASE_POINTS_X10;

		std::string strAdd = FormatPoints( EVENT_CLUB_PHASE_POINTS_X10 );
		std::string strSess = FormatPoints( nSessionPhase );
		std::string strCum = FormatPoints( rec.nTotalPointsX10 );

		char szAnnounce[GLOBAL_CHAT_MSG_SIZE + 1] = {0};
		if ( emType == EM_EVENT_CLUB_WOE )
		{
			_snprintf_s( szAnnounce, sizeof(szAnnounce), _TRUNCATE,
				"[EMPERIUM \xE0\xBF\xCA %d/3 (%d \xB9\xD2\xB7\xD5)] \xA1\xD4\xC5\xB4\xEC [%s] \xC2\xD6\xB4\xA4\xC3\xCD\xA7\xCB\xD4\xB9 Emperium \xC3\xD1\xBA +%s \xA4\xD0\xE1\xB9\xB9 (\xC3\xCD\xBA\xB9\xD5\xE9 %s | \xCA\xD0\xCA\xC1 %s)",
				nPhaseNum, nMinute, strClubName.c_str(), strAdd.c_str(), strSess.c_str(), strCum.c_str() );
		}
		else
		{
			_snprintf_s( szAnnounce, sizeof(szAnnounce), _TRUNCATE,
				"[TYRANNY \xE0\xBF\xCA %d/3 (%d \xB9\xD2\xB7\xD5)] \xA1\xD4\xC5\xB4\xEC [%s] \xC2\xD6\xB4\xA4\xC3\xCD\xA7\xE0\xCA\xD2 \xC3\xD1\xBA +%s \xA4\xD0\xE1\xB9\xB9 (\xC3\xCD\xBA\xB9\xD5\xE9 %s | \xCA\xD0\xCA\xC1 %s)",
				nPhaseNum, nMinute, strClubName.c_str(), strAdd.c_str(), strSess.c_str(), strCum.c_str() );
		}
		BroadcastGlobal( szAnnounce );

		std::ostringstream ossLog;
		ossLog << "[" << GetEventTag(emType) << "] Phase " << nPhaseNum << "/3 (" << nMinute
			   << " min): ClubID=" << dwClubID << " Name=" << Tis620ToUtf8(strClubName.c_str())
			   << " +" << strAdd << " (SessionPhase=" << strSess << ", Cumulative=" << strCum << ")";
		AppendHistoryLog( ossLog.str() );
		CDebugSet::ToFileWithTime( "_event_club_score.txt", "[%s] Phase %d/3 (%dm) ClubID=%u Name=%s +%s Total=%s",
			GetEventTag(emType), nPhaseNum, nMinute, dwClubID, strClubName.c_str(), strAdd.c_str(), strCum.c_str() );
	}

	SaveTotalsToDisk();
}

void GLEventClubPointSystem::FinalizeSession( EM_EVENT_CLUB_TYPE emType,
											  const std::vector<SEVENT_CLUB_FINAL_ENTRY>& vecTopClubs,
											  std::vector<SEVENT_CLUB_FINAL_ENTRY>& vecOutSummary )
{
	vecOutSummary.clear();
	if ( emType >= EM_EVENT_CLUB_SIZE )
		return;

	EnsureLoaded();

	std::set<DWORD> setProcessed;
	const size_t nLimit = (vecTopClubs.size() < EVENT_CLUB_RANK_MAX) ? vecTopClubs.size() : (size_t)EVENT_CLUB_RANK_MAX;

	for ( size_t i = 0; i < nLimit; ++i )
	{
		SEVENT_CLUB_FINAL_ENTRY entry = vecTopClubs[i];
		if ( entry.dwClubID == CLUB_NULL || entry.dwClubID == 0 )
			continue;
		if ( !setProcessed.insert(entry.dwClubID).second )
			continue;

		WORD wRank = (WORD)(vecOutSummary.size() + 1);
		entry.wRank = wRank;

		GLCLUB* pClub = GLAgentServer::GetInstance().GetClubMan().GetClub( entry.dwClubID );
		if ( pClub )
		{
			entry.dwMarkVer = pClub->m_dwMarkVER;
			if ( !entry.szClubName[0] )
				StringCchCopyA( entry.szClubName, CHAR_SZNAME, pClub->m_szName );
			if ( !entry.szLeaderName[0] )
				StringCchCopyA( entry.szLeaderName, CHAR_SZNAME, pClub->m_szMasterName );
		}
		if ( !entry.szClubName[0] )
			_snprintf_s( entry.szClubName, CHAR_SZNAME, _TRUNCATE, "Club#%u", entry.dwClubID );

		entry.nPhasePointsX10 = GetSessionPhasePointsX10( emType, entry.dwClubID );
		entry.nRankPointsX10  = GetRankPointsX10( wRank );
		entry.nEventTotalX10  = entry.nPhasePointsX10 + entry.nRankPointsX10;

		SEVENT_CLUB_CUMULATIVE& rec = m_mapCumulative[entry.dwClubID];
		rec.dwClubID = entry.dwClubID;
		rec.strClubName = entry.szClubName;
		rec.nTotalPointsX10 += entry.nRankPointsX10;
		if ( emType == EM_EVENT_CLUB_WOE )
			rec.nWoePointsX10 += entry.nRankPointsX10;
		else
			rec.nTyrannyPointsX10 += entry.nRankPointsX10;

		entry.nCumulativeTotalX10 = rec.nTotalPointsX10;
		vecOutSummary.push_back( entry );
	}

	// Include any club that earned phase points during battle even if not in kill top 10
	for ( std::map<DWORD, int>::const_iterator it = m_mapSessionPhaseX10[emType].begin();
		  it != m_mapSessionPhaseX10[emType].end(); ++it )
	{
		if ( it->second <= 0 || setProcessed.count(it->first) )
			continue;

		SEVENT_CLUB_FINAL_ENTRY entry;
		entry.dwClubID = it->first;
		entry.wRank = 0;
		GLCLUB* pClub = GLAgentServer::GetInstance().GetClubMan().GetClub( entry.dwClubID );
		if ( pClub )
		{
			entry.dwMarkVer = pClub->m_dwMarkVER;
			StringCchCopyA( entry.szClubName, CHAR_SZNAME, pClub->m_szName );
			StringCchCopyA( entry.szLeaderName, CHAR_SZNAME, pClub->m_szMasterName );
		}
		else
		{
			_snprintf_s( entry.szClubName, CHAR_SZNAME, _TRUNCATE, "Club#%u", entry.dwClubID );
		}
		entry.nPhasePointsX10 = it->second;
		entry.nRankPointsX10 = 0;
		entry.nEventTotalX10 = entry.nPhasePointsX10;
		entry.nCumulativeTotalX10 = GetCumulativePointsX10( entry.dwClubID );
		vecOutSummary.push_back( entry );
	}

	SaveTotalsToDisk();

	// Write complete session summary into History Log
	{
		std::ostringstream oss;
		oss << "===== [" << GetEventTag(emType) << "] Event Final Club Points Summary =====";
		AppendHistoryLog( oss.str() );

		if ( vecOutSummary.empty() )
		{
			AppendHistoryLog( std::string("[") + GetEventTag(emType) + "] No clubs scored in this session." );
		}
		else
		{
			for ( size_t i = 0; i < vecOutSummary.size(); ++i )
			{
				const SEVENT_CLUB_FINAL_ENTRY& e = vecOutSummary[i];
				std::ostringstream row;
				row << "  Rank #" << e.wRank
					<< " | ClubID=" << e.dwClubID
					<< " | Name=" << Tis620ToUtf8(e.szClubName)
					<< " | K/D=" << e.wKillNum << "/" << e.wDeathNum
					<< " | Phase=+" << FormatPoints(e.nPhasePointsX10)
					<< " | RankPt=+" << FormatPoints(e.nRankPointsX10)
					<< " | EventTotal=" << FormatPoints(e.nEventTotalX10)
					<< " | CumulativeTotal=" << FormatPoints(e.nCumulativeTotalX10);
				AppendHistoryLog( row.str() );
				CDebugSet::ToFileWithTime( "_event_club_score.txt",
					"[%s FINAL] #%u ClubID=%u (%s) K=%u D=%u Phase=+%s Rank=+%s Event=%s Total=%s",
					GetEventTag(emType), e.wRank, e.dwClubID, e.szClubName, e.wKillNum, e.wDeathNum,
					FormatPoints(e.nPhasePointsX10).c_str(),
					FormatPoints(e.nRankPointsX10).c_str(),
					FormatPoints(e.nEventTotalX10).c_str(),
					FormatPoints(e.nCumulativeTotalX10).c_str() );
			}
		}
	}

	// Automatic Global In-Game Broadcast
	char szHeader[GLOBAL_CHAT_MSG_SIZE + 1] = {0};
	_snprintf_s( szHeader, sizeof(szHeader), _TRUNCATE,
		"===== \xCA\xC3\xD8\xBB\xA4\xD0\xE1\xB9\xB9\xA1\xD4\xA8\xA1\xC3\xC3\xC1 [%s] \xA8\xBA\xC3\xCD\xBA =====",
		GetEventTag(emType) );
	BroadcastGlobal( szHeader );

	if ( vecOutSummary.empty() )
	{
		char szEmpty[GLOBAL_CHAT_MSG_SIZE + 1] = {0};
		_snprintf_s( szEmpty, sizeof(szEmpty), _TRUNCATE,
			"[%s] \xA8\xBA\xA1\xD4\xA8\xA1\xC3\xC3\xC1 - \xE4\xC1\xE8\xC1\xD5\xA4\xC5\xD1\xBA\xB7\xD5\xE8\xB7\xD3\xA4\xD0\xE1\xB9\xB9\xE3\xB9\xC3\xCD\xBA\xB9\xD5\xE9",
			GetEventTag(emType) );
		BroadcastGlobal( szEmpty );
	}
	else
	{
		// Group ranked entries cleanly (2 entries per line so messages fit well within GLOBAL_CHAT_MSG_SIZE)
		for ( size_t i = 0; i < vecOutSummary.size(); i += 2 )
		{
			std::string strChunk;
			for ( size_t j = i; j < i + 2 && j < vecOutSummary.size(); ++j )
			{
				const SEVENT_CLUB_FINAL_ENTRY& e = vecOutSummary[j];
				char szPart[192] = {0};
				if ( e.wRank > 0 )
				{
					_snprintf_s( szPart, sizeof(szPart), _TRUNCATE,
						"#%u %s (+%s | \xC3\xC7\xC1 %s | \xCA\xD0\xCA\xC1 %s)",
						e.wRank, e.szClubName,
						FormatPoints(e.nRankPointsX10).c_str(),
						FormatPoints(e.nEventTotalX10).c_str(),
						FormatPoints(e.nCumulativeTotalX10).c_str() );
				}
				else
				{
					_snprintf_s( szPart, sizeof(szPart), _TRUNCATE,
						"%s (\xE0\xBF\xCA +%s | \xCA\xD0\xCA\xC1 %s)",
						e.szClubName,
						FormatPoints(e.nPhasePointsX10).c_str(),
						FormatPoints(e.nCumulativeTotalX10).c_str() );
				}
				if ( !strChunk.empty() )
					strChunk += "  |  ";
				strChunk += szPart;
			}

			char szLine[GLOBAL_CHAT_MSG_SIZE + 1] = {0};
			_snprintf_s( szLine, sizeof(szLine), _TRUNCATE,
				"[%s \xCD\xD1\xB9\xB4\xD1\xBA\xA4\xC5\xD1\xBA] %s",
				GetEventTag(emType), strChunk.c_str() );
			BroadcastGlobal( szLine );
		}
	}

	// Broadcast Top 3 Cumulative Overall Leaders
	std::vector<SEVENT_CLUB_CUMULATIVE> vecCum;
	vecCum.reserve( m_mapCumulative.size() );
	for ( std::map<DWORD, SEVENT_CLUB_CUMULATIVE>::const_iterator it = m_mapCumulative.begin();
		  it != m_mapCumulative.end(); ++it )
	{
		if ( it->second.nTotalPointsX10 > 0 )
			vecCum.push_back( it->second );
	}
	std::sort( vecCum.begin(), vecCum.end(), CumulativeSortDesc() );

	if ( !vecCum.empty() )
	{
		std::string strTop;
		const size_t nTopCount = (vecCum.size() < 3) ? vecCum.size() : 3;
		for ( size_t i = 0; i < nTopCount; ++i )
		{
			char szPart[128] = {0};
			_snprintf_s( szPart, sizeof(szPart), _TRUNCATE, "#%u %s (%s)",
				(unsigned)(i + 1), vecCum[i].strClubName.c_str(), FormatPoints(vecCum[i].nTotalPointsX10).c_str() );
			if ( !strTop.empty() )
				strTop += " | ";
			strTop += szPart;
		}
		char szLine[GLOBAL_CHAT_MSG_SIZE + 1] = {0};
		_snprintf_s( szLine, sizeof(szLine), _TRUNCATE,
			"[\xA4\xD0\xE1\xB9\xB9\xCA\xD0\xCA\xC1\xC3\xC7\xC1\xCA\xD9\xA7\xCA\xD8\xB4] %s",
			strTop.c_str() );
		BroadcastGlobal( szLine );
	}

	m_mapSessionPhaseX10[emType].clear();
}
