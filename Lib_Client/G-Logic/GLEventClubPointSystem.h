#pragma once

#include <map>
#include <vector>
#include <string>
#include "./GLCharDefine.h"

enum EM_EVENT_CLUB_TYPE
{
	EM_EVENT_CLUB_TYRANNY = 0,
	EM_EVENT_CLUB_WOE     = 1,
	EM_EVENT_CLUB_SIZE    = 2,
};

enum
{
	EVENT_CLUB_PHASE_COUNT      = 3,
	EVENT_CLUB_PHASE_POINTS_X10 = 5,   // +0.5 points per phase
	EVENT_CLUB_RANK_MAX         = 10,  // Top 10 clubs (+5.0 down to +0.5)
};

// Phase checkpoints in seconds after battle start: 15m, 30m, 45m
static const float EVENT_CLUB_PHASE_SECONDS[EVENT_CLUB_PHASE_COUNT] = { 900.0f, 1800.0f, 2700.0f };
static const int   EVENT_CLUB_PHASE_MINUTES[EVENT_CLUB_PHASE_COUNT] = { 15, 30, 45 };

// Club ranking points (x10): Rank 1=+5.0, 2=+4.5, ..., 10=+0.5
static const int EVENT_CLUB_RANK_POINTS_X10[EVENT_CLUB_RANK_MAX] = { 50, 45, 40, 35, 30, 25, 20, 15, 10, 5 };

#pragma pack(1)
struct SEVENT_CLUB_FINAL_ENTRY
{
	DWORD	dwClubID;
	DWORD	dwMarkVer;
	WORD	wRank;
	WORD	wKillNum;
	WORD	wDeathNum;
	int		nPhasePointsX10;
	int		nRankPointsX10;
	int		nEventTotalX10;
	int		nCumulativeTotalX10;
	char	szClubName[CHAR_SZNAME];
	char	szLeaderName[CHAR_SZNAME];

	SEVENT_CLUB_FINAL_ENTRY()
		: dwClubID(CLUB_NULL)
		, dwMarkVer(0)
		, wRank(0)
		, wKillNum(0)
		, wDeathNum(0)
		, nPhasePointsX10(0)
		, nRankPointsX10(0)
		, nEventTotalX10(0)
		, nCumulativeTotalX10(0)
	{
		memset( szClubName, 0, sizeof(szClubName) );
		memset( szLeaderName, 0, sizeof(szLeaderName) );
	}
};
#pragma pack()

struct SEVENT_CLUB_CUMULATIVE
{
	DWORD		dwClubID;
	std::string	strClubName;
	int			nTotalPointsX10;
	int			nTyrannyPointsX10;
	int			nWoePointsX10;

	SEVENT_CLUB_CUMULATIVE()
		: dwClubID(CLUB_NULL)
		, nTotalPointsX10(0)
		, nTyrannyPointsX10(0)
		, nWoePointsX10(0)
	{
	}
};

class GLEventClubPointSystem
{
private:
	bool										m_bLoaded;
	std::map<DWORD, SEVENT_CLUB_CUMULATIVE>		m_mapCumulative;
	std::map<DWORD, int>						m_mapSessionPhaseX10[EM_EVENT_CLUB_SIZE];

private:
	void		EnsureLoaded();
	void		LoadTotalsFromDisk();
	void		SaveTotalsToDisk();
	void		AppendHistoryLog( const std::string& strUtf8Line );
	void		BroadcastGlobal( const char* szTis620Text );
	std::string	GetLogDirectory();
	std::string	GetTimestampText();
	static std::string Tis620ToUtf8( const char* szTis620 );
	static std::string Utf8ToTis620( const char* szUtf8 );

public:
	static int			GetRankPointsX10( WORD wRank );
	static std::string	FormatPoints( int nPointsX10 );
	static const char*	GetEventTag( EM_EVENT_CLUB_TYPE emType );

public:
	void	BeginSession( EM_EVENT_CLUB_TYPE emType );
	void	AwardPhase( EM_EVENT_CLUB_TYPE emType, int nPhaseIndex, const std::vector<DWORD>& vecWinnerClubIDs );
	void	FinalizeSession( EM_EVENT_CLUB_TYPE emType,
							 const std::vector<SEVENT_CLUB_FINAL_ENTRY>& vecTopClubs,
							 std::vector<SEVENT_CLUB_FINAL_ENTRY>& vecOutSummary );

	int		GetCumulativePointsX10( DWORD dwClubID );
	int		GetSessionPhasePointsX10( EM_EVENT_CLUB_TYPE emType, DWORD dwClubID ) const;

public:
	GLEventClubPointSystem();
	~GLEventClubPointSystem();

	static GLEventClubPointSystem& GetInstance();
};
