#include "stdafx.h"

#include "./GLCharData.h"
#include "./GLCrowData.h"
#include "./GLItemMan.h"
#include "./GLogicData.h"

#include "../../Lib_Engine/Common/IniLoader.h" //pandora
#include "../../Lib_Engine/Common/BaseString.h"
#include "../../Lib_Engine/Common/CList.h"
#include "../../Lib_Engine/Common/GLTexFile.h"
#include "../../Lib_Engine/Common/StringUtils.h"
#include "../../Lib_Engine/G-Logic/GLogic.h"
#include "../../Lib_Engine/Meshs/DxSkinDataDummy.h"

#include "../../Lib_Engine/Core/NSRParam.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

char szErrorFileName[MAX_PATH];

namespace GLCONST_CHAR
{
	BOOL	LOADFILE ( char* szFileName, BOOL bServer )
	{
		if( strlen(szFileName) == 0 )	return FALSE;

		//	Note : 
		std::string strPath;
		strPath = GLOGIC::GetPath();
		strPath += szFileName;

		gltexfile cFILE;
		cFILE.reg_sep ( '\t' );
		cFILE.reg_sep ( ' ' );
		cFILE.reg_sep ( ',' );
		cFILE.reg_sep ( '{' );
		cFILE.reg_sep ( '}' );
		cFILE.reg_sep ( '[' );
		cFILE.reg_sep ( ']' );
		cFILE.reg_sep ( '(' );
		cFILE.reg_sep ( ')' );
		cFILE.reg_sep ( '|' );
		cFILE.reg_sep ( '\"' );

		if( GLOGIC::bGLOGIC_ZIPFILE ) // by 경대
			cFILE.SetZipFile( GLOGIC::strGLOGIC_ZIPFILE );

		if( !cFILE.open( strPath, true, GLOGIC::bGLOGIC_PACKFILE ) )
		{
			CDebugSet::ToLogFile ( "ERROR : GLCONST_CHAR::LOADFILE(), %s", szFileName );
			return FALSE;
		}
		
		WORD dwVERSION = 0;
		cFILE.getflag ( "VERSION", 1, 1, dwVERSION );
	
		cFILE.getflag( "bTESTSERVER", 1, 1, bTESTSERVER );
		cFILE.getflag( "nUI_KEYBOARD", 1, 1, nUI_KEYBOARD );
		cFILE.getflag( "bBATTLEROYAL", 1, 1, bBATTLEROYAL );
		cFILE.getflag( "nMAX_FRIEND_NUMBER", 1, 1, nMAX_FRIEND_NUMBER );
		cFILE.getflag( "wLEVEL_FOR_EXTREME", 1, 1, wLEVEL_FOR_EXTREME );

		cFILE.getflag( "wSERVER_NORMAL", 1, 1, wSERVER_NORMAL );
		cFILE.getflag( "wSERVER_CONGEST", 1, 1, wSERVER_CONGEST );
		cFILE.getflag( "wSERVER_NOVACANCY", 1, 1, wSERVER_NOVACANCY );

//		cFILE.getflag( "fDISPRICE", 1, 1, fDISPRICE );
		cFILE.getflag( "wMAXITEM_AGE", 1, 1, wMAXITEM_AGE );
		cFILE.getflag( "wMAXITEM_HOLD", 1, 1, wMAXITEM_HOLD );
		cFILE.getflag( "wMAXMOB_TRACKING", 1, 1, wMAXMOB_TRACKING );

		for ( int i=0; i<GLCI_NUM_8CLASS; ++i )
			cFILE.getflag( "fCHAR_HEIGHT", i+1, GLCI_NUM_8CLASS, fCHAR_HEIGHT[i] );

		cFILE.getflag( "wSCHOOLNUM", 1, 1, wSCHOOLNUM );
		if ( wSCHOOLNUM >= MAX_SCHOOL )		wSCHOOLNUM = MAX_SCHOOL;

		for ( WORD i=0; i<wSCHOOLNUM; ++i )
		{
			CString strFLAG;

			strFLAG.Format ( "strSCHOOLNAME%02d", i );
			cFILE.getflag( strFLAG.GetString(), 1, 1, strSCHOOLNAME[i] );

			strFLAG.Format ( "nidSTARTMAP%02d", i );
			cFILE.getflag( strFLAG.GetString(), 1, 2, nidSTARTMAP[i].wMainID );
			cFILE.getflag( strFLAG.GetString(), 2, 2, nidSTARTMAP[i].wSubID );

			strFLAG.Format ( "dwSTARTGATE%02d", i );
			cFILE.getflag( strFLAG.GetString(), 1, 1, dwSTARTGATE[i] );
		}

		cFILE.getflag( "bPARTY_2OTHERSCHOOL", 1, 1, bPARTY_2OTHERSCHOOL );
		cFILE.getflag( "bCLUB_2OTHERSCHOOL", 1, 1, bCLUB_2OTHERSCHOOL );

		cFILE.getflag( "wMAX_LEVEL", 1, 1, wMAX_LEVEL );
		if( cFILE.getflag( "wMAX_EXTREME_LEVEL", 1, 1, wMAX_EXTREME_LEVEL ) == FALSE )
			wMAX_EXTREME_LEVEL = wMAX_LEVEL;
		cFILE.getflag( "wLVL_STATS_P", 1, 1, wLVL_STATS_P );
		cFILE.getflag( "wLVL_2ndSTATS_P", 1, 1, wLVL_2ndSTATS_P );
		cFILE.getflag( "fLVL_EXP_G", 1, 1, fLVL_EXP_G );
		cFILE.getflag( "fLVL_EXP_S", 1, 1, fLVL_EXP_S );	
		cFILE.getflag( "fREC_EXP_RATE", 1, 1, fREC_EXP_RATE );
		cFILE.getflag( "fKILL_EXP_RATE", 1, 1, fKILL_EXP_RATE );

		for ( int i=0; i<DIE_DECEXP_NUM; ++i )
			cFILE.getflag( "fDIE_DECEXP", 1+i, DIE_DECEXP_NUM, fDIE_DECEXP[i] );

		for ( int i=0; i<DIE_DECEXP_NUM; ++i )
			cFILE.getflag( "fDIE_RECOVERYEXP", 1+i, DIE_DECEXP_NUM, fDIE_RECOVERYEXP[i] );

		for ( int i=0; i<DIE_DECEXP_NUM; ++i )
			cFILE.getflag( "fEXP_RATE_MONEY", 1+i, DIE_DECEXP_NUM, fEXP_RATE_MONEY[i] );

		for ( int i=0; i<EXPTABLE_RANGE; ++i )
			cFILE.getflag ( "fEXP_RATE_TABLE", 1+i, EXPTABLE_RANGE, fEXP_RATE_TABLE[i] );


		cFILE.getflag( "wGRADE_MAX", 1, 1, wGRADE_MAX );
		if ( wGRADE_MAX > GRADE_LIMIT_MAX ) wGRADE_MAX = GRADE_LIMIT_MAX;
		if ( wGRADE_MAX < GRADE_HIGH ) wGRADE_MAX = GRADE_HIGH;

		cFILE.getflag( "wGRADE_MAX_REGI", 1, 1, wGRADE_MAX_REGI );
		if ( wGRADE_MAX_REGI > GRADE_LIMIT_MAX ) wGRADE_MAX_REGI = GRADE_LIMIT_MAX;
		if ( wGRADE_MAX_REGI < GRADE_HIGH ) wGRADE_MAX_REGI = GRADE_HIGH;

		cFILE.getflag( "wDAMAGE_GRADE", 1, 1, wDAMAGE_GRADE );
		cFILE.getflag( "wDEFENSE_GRADE", 1, 1, wDEFENSE_GRADE );

		cFILE.getflag( "fDAMAGE_GRADE", 1, 1, fDAMAGE_GRADE );
		cFILE.getflag( "fDEFENSE_GRADE", 1, 1, fDEFENSE_GRADE );


		for ( int i=0; i<GRADE_LIMIT_MAX-GRADE_HIGH; ++i )
			cFILE.getflag( "fDAMAGE_GRADE_TOP", 1+i, GRADE_LIMIT_MAX-GRADE_HIGH, fDAMAGE_GRADE_TOP[i] );

		for ( int i=0; i<GRADE_LIMIT_MAX-GRADE_HIGH; ++i )
			cFILE.getflag( "fDEFENSE_GRADE_TOP", 1+i, GRADE_LIMIT_MAX-GRADE_HIGH, fDEFENSE_GRADE_TOP[i] );

		for ( int i=0; i<GRADE_LIMIT_MAX-GRADE_HIGH; ++i )
			cFILE.getflag( "wUSE_GRADE_NUM", 1+i, GRADE_LIMIT_MAX-GRADE_HIGH, wUSE_GRADE_NUM[i] );

		cFILE.getflag( "wRESIST_FIRE_GRADE", 1, 1, wRESIST_FIRE_GRADE );
		cFILE.getflag( "wRESIST_ICE_GRADE", 1, 1, wRESIST_ICE_GRADE );
		cFILE.getflag( "wRESIST_ELEC_GRADE", 1, 1, wRESIST_ELEC_GRADE );
		cFILE.getflag( "wRESIST_POISON_GRADE", 1, 1, wRESIST_POISON_GRADE );
		cFILE.getflag( "wRESIST_SPIRIT_GRADE", 1, 1, wRESIST_SPIRIT_GRADE );

		cFILE.getflag( "wLVL_SKILL_P", 1, 1, wLVL_SKILL_P );
		cFILE.getflag( "wLVL_2ndSKILL_P", 1, 1, wLVL_2ndSKILL_P );

		cFILE.getflag( "wMAXATRANGE_SHORT", 1, 1, wMAXATRANGE_SHORT );
		cFILE.getflag( "fPUSHPULL_VELO", 1, 1, fPUSHPULL_VELO );
		cFILE.getflag( "fMOB_TRACING", 1, 1, fMOB_TRACING );
		cFILE.getflag( "fLOW_SEED_DAMAGE", 1, 1, fLOW_SEED_DAMAGE );
		cFILE.getflag( "fCONFT_SPTY_EXP", 1, 1, fCONFT_SPTY_EXP );	

		cFILE.getflag( "wBODYRADIUS", 1, 1, wBODYRADIUS );	

		cFILE.getflag( "fREACT_VALID_SCALE", 1, 1, fREACT_VALID_SCALE );	

		cFILE.getflag( "fUNIT_TIME",  1, 1, fUNIT_TIME );	
		cFILE.getflag( "fHP_INC_PER", 1, 1, fHP_INC_PER );
		cFILE.getflag( "fMP_INC_PER", 1, 1, fMP_INC_PER );
		cFILE.getflag( "fSP_INC_PER", 1, 1, fSP_INC_PER );

		cFILE.getflag( "fUNIT_TIME_CROW",  1, 1, fUNIT_TIME_CROW );	
		cFILE.getflag( "fHP_INC_PER_CROW ", 1, 1, fHP_INC_PER_CROW );
		cFILE.getflag( "fMP_INC_PER_CROW ", 1, 1, fMP_INC_PER_CROW );
		cFILE.getflag( "fSP_INC_PER_CROW ", 1, 1, fSP_INC_PER_CROW );

		cFILE.getflag( "fHP_INC", 1, 1, fHP_INC );
		cFILE.getflag( "fMP_INC", 1, 1, fMP_INC );
		cFILE.getflag( "fSP_INC", 1, 1, fSP_INC );

		cFILE.getflag( "fRESIST_PHYSIC_G", 1, 1, fRESIST_PHYSIC_G );
		cFILE.getflag( "fRESIST_G", 1, 1, fRESIST_G );
		cFILE.getflag( "wBASIC_DIS_SP", 1, 1, wBASIC_DIS_SP );

		cFILE.getflag( "fLOWSP_MOTION",  1, 1, fLOWSP_MOTION );
		
		cFILE.getflag( "fLOWSP_DAMAGE", 1, 1, fLOWSP_DAMAGE );
		cFILE.getflag( "fLOWSP_HIT_DROP", 1, 1, fLOWSP_HIT_DROP );		
		cFILE.getflag( "fLOWSP_AVOID_DROP", 1, 1, fLOWSP_AVOID_DROP );	
		cFILE.getflag( "dwACCEPT_LOWERSTATS", 1, 1, dwACCEPT_LOWERSTATS );

		cFILE.getflag( "fDAMAGE_DEC_RATE", 1, 1, fDAMAGE_DEC_RATE );	
		cFILE.getflag( "fDAMAGE_GRADE_K", 1, 1, fDAMAGE_GRADE_K );
		cFILE.getflag( "fDAMAGE_DEC_MAX_G", 1, 1, fDAMAGE_DEC_MAX_G );
		
		cFILE.getflag( "dwCRITICAL_DAMAGE", 1, 1, dwCRITICAL_DAMAGE );
		cFILE.getflag( "dwCRITICAL_MAX", 1, 1, dwCRITICAL_MAX );

		cFILE.getflag( "dwCRUSHING_BLOW_DAMAGE", 1, 1, dwCRUSHING_BLOW_DAMAGE );
		cFILE.getflag( "dwCRUSHING_BLOW_MAX", 1, 1, dwCRUSHING_BLOW_MAX );
		cFILE.getflag( "fCRUSH_BLOW_RANGE", 1, 1, fCRUSH_BLOW_RANGE );
		
		cFILE.getflag( "fCONFRONT_TIME", 1, 1, fCONFRONT_TIME );
		cFILE.getflag( "fCONFRONT_ELAP", 1, 1, fCONFRONT_ELAP );		
		cFILE.getflag( "dwCONFRONT_MAX", 1, 1, dwCONFRONT_MAX );		
		cFILE.getflag( "fCONFRONT_RESET", 1, 1, fCONFRONT_RESET );		
		cFILE.getflag( "fCONFRONT_ONE_DIST", 1, 1, fCONFRONT_ONE_DIST );	
		cFILE.getflag( "fCONFRONT_PY_DIST", 1, 1, fCONFRONT_PY_DIST );	
		cFILE.getflag( "fCONFRONT_CLB_DIST", 1, 1, fCONFRONT_CLB_DIST );	

		cFILE.getflag( "nCONFRONT_WIN_LP", 1, 1, nCONFRONT_WIN_LP );	
		cFILE.getflag( "nCONFRONT_LOSS_LP", 1, 1, nCONFRONT_LOSS_LP );	

		cFILE.getflag( "nCONFRONT_CLB_WIN_LP", 1, 1, nCONFRONT_CLB_WIN_LP );	
		cFILE.getflag( "nCONFRONT_CLB_LOSS_LP", 1, 1, nCONFRONT_CLB_LOSS_LP );	

		cFILE.getflag( "wCONFRONT_SCHOOL_LIMIT_NUM", 1, 1, wCONFRONT_SCHOOL_LIMIT_NUM );
		cFILE.getflag( "wCONFRONT_SCHOOL_LIMIT_LEVEL", 1, 1, wCONFRONT_SCHOOL_LIMIT_LEVEL );
		cFILE.getflag( "fCONFRONT_SCHOOL_EXP_SCALE", 1, 1, fCONFRONT_SCHOOL_EXP_SCALE );

		cFILE.getflag( "wCONFRONT_SCHOOL_WIN_NUM", 1, 1, wCONFRONT_SCHOOL_WIN_NUM );
		cFILE.getflag( "wCONFRONT_SCHOOL_WIN_RATE", 1, 1, wCONFRONT_SCHOOL_WIN_RATE );	
		cFILE.getflag( "fCONFRONT_SCHOOL_GENITEM", 1, 1, fCONFRONT_SCHOOL_GENITEM );

		for ( int i=0; i<EMSTATEBLOW_LEVEL_SIZE; ++i )
			cFILE.getflag( "nSTATEBLOW_LEVEL", 1+i, EMSTATEBLOW_LEVEL_SIZE, nSTATEBLOW_LEVEL[i] );

		for ( int i=0; i<EMCONFT_RC_TYPENUM; ++i )
			cFILE.getflag( "wCONFT_RC_TYPE", 1+i, EMCONFT_RC_TYPENUM, wCONFT_RC_TYPE[i] );
		
		for ( int i=0; i<EMCONFT_STATE_TYPENUM; ++i )
			cFILE.getflag( "wCONFT_STATE_TYPE", 1+i, EMCONFT_STATE_TYPENUM, fCONFT_STATE_TYPE[i] );

		cFILE.getflag( "fPARTYEXPRANGE", 1, 1, fPARTYEXPRANGE );
		cFILE.getflag( "fPARTYEXP_S", 1, 1, fPARTYEXP_S );

		for ( int i=0; i<MAXPARTY; ++i )
			cFILE.getflag( "aPARTYEXP_ONE", 1+i, MAXPARTY, aPARTYEXP_ONE[i] );

		for ( int i=0; i<MAXPARTY; ++i )
			cFILE.getflag( "aPARTYKILLEXP_ONE", 1+i, MAXPARTY, aPARTYKILLEXP_ONE[i] );

		cFILE.getflag( "dwCLUB_PARTYNUM", 1, 1, dwCLUB_PARTYNUM );
		cFILE.getflag( "dwCLUB_DISSOLUTION_DAY", 1, 1, dwCLUB_DISSOLUTION_DAY );
		cFILE.getflag( "dwCLUB_JOINBLOCK_DAY", 1, 1, dwCLUB_JOINBLOCK_DAY );
		cFILE.getflag( "dwCLUB_AUTHORITY", 1, 1, dwCLUB_AUTHORITY );		
		cFILE.getflag( "dwCLUB_ALLIANCE_SEC", 1, 1, dwCLUB_ALLIANCE_SEC );
		cFILE.getflag( "dwCLUB_ALLIANCE_DIS", 1, 1, dwCLUB_ALLIANCE_DIS );
		cFILE.getflag( "dwCLUB_ALLIANCE_NUM", 1, 1, dwCLUB_ALLIANCE_NUM );

	
		cFILE.getflag( "bCLUB_BATTLE", 1, 1, bCLUB_BATTLE );
		cFILE.getflag( "dwCLUB_BATTLE_MAX", 1, 1, dwCLUB_BATTLE_MAX );
		cFILE.getflag( "dwCLUB_BATTLE_RANK", 1, 1, dwCLUB_BATTLE_RANK );
		cFILE.getflag( "dwCLUB_BATTLE_TIME", 1, 1, dwCLUB_BATTLE_TIME );
		cFILE.getflag( "dwCLUB_BATTLE_TIMEMIN", 1, 1, dwCLUB_BATTLE_TIMEMIN );
		cFILE.getflag( "dwCLUB_BATTLE_TIMEMAX", 1, 1, dwCLUB_BATTLE_TIMEMAX );
		cFILE.getflag( "dwCLUB_BATTLE_GUID_TIME", 1, 1, dwCLUB_BATTLE_GUID_TIME );
		cFILE.getflag( "dwCLUB_BATTLE_DIS_TIME", 1, 1, dwCLUB_BATTLE_DIS_TIME );
		cFILE.getflag( "bCLUB_BATTLE_ALLIANCE", 1, 1, bCLUB_BATTLE_ALLIANCE );

		cFILE.getflag( "bCLUB_DEATHMATCH", 1, 1, bCLUB_DEATHMATCH );
		cFILE.getflag( "dwCLUB_DEATHMATCH_MEM", 1, 1, dwCLUB_DEATHMATCH_MEM );		
		
		cFILE.getflag( "dwMAX_CLUBRANK", 1, 1, dwMAX_CLUBRANK );

		if ( dwMAX_CLUBRANK < MAX_CLUBSTORAGE ) dwMAX_CLUBRANK = MAX_CLUBSTORAGE;
		if ( dwMAX_CLUBRANK > MAX_CLUBRANK ) dwMAX_CLUBRANK = MAX_CLUBRANK;
		
		CString strTemp;
		for ( DWORD i = 0; i < dwMAX_CLUBRANK; ++i )
		{
			strTemp.Format("GLCLUBRANK_%d", i+1 );

            cFILE.getflag( strTemp.GetString(), 1, 4, sCLUBRANK[i].m_dwMasterLvl );
			cFILE.getflag( strTemp.GetString(), 2, 4, sCLUBRANK[i].m_dwLivingPoint );
			cFILE.getflag( strTemp.GetString(), 3, 4, sCLUBRANK[i].m_dwPay );
			cFILE.getflag( strTemp.GetString(), 4, 4, sCLUBRANK[i].m_dwMember );
		}

		cFILE.getflag( "fMAX_COMMISSION",	1, 1, fMAX_COMMISSION );
		cFILE.getflag( "fDEFAULT_COMMISSION",	1, 1, fDEFAULT_COMMISSION );
		cFILE.getflag( "fEARNING_RATE",	1, 1, fEARNING_RATE );
		cFILE.getflag( "fEARNING_RATE_NPC",	1, 1, fEARNING_RATE_NPC );

		cFILE.getflag( "fCDCERTIFY_DIST",	1, 1, fCDCERTIFY_DIST );
		cFILE.getflag( "fCDCERTIFY_TIME",	1, 1, fCDCERTIFY_TIME );

		cFILE.getflag( "fEXP_SCALE",	1, 1, fEXP_SCALE );
		cFILE.getflag( "fITEM_DROP_SCALE",	1, 1, fITEM_DROP_SCALE );
		cFILE.getflag( "fMONEY_DROP_SCALE",	1, 1, fMONEY_DROP_SCALE );
		cFILE.getflag( "fITEM_DROP_LOWER_SCALE", 1, 1, fITEM_DROP_LOWER_SCALE );

		fEXP_SCALE_BACKUP = fEXP_SCALE;
		fITEM_DROP_SCALE_BACKUP = fITEM_DROP_SCALE;
		fMONEY_DROP_SCALE_BACKUP = fMONEY_DROP_SCALE;

		cFILE.getflag( "bPK_MODE",	1, 1, bPK_MODE );
		cFILE.getflag( "nPK_LIMIT_LEVEL",	1, 1, nPK_LIMIT_LEVEL );
		cFILE.getflag( "nPK_LIMIT_DX_LEVEL",	1, 1, nPK_LIMIT_DX_LEVEL );

		cFILE.getflag( "nPK_TRY_BRIGHT_POINT",	1, 1, nPK_TRY_BRIGHT_POINT );
		cFILE.getflag( "nPK_KILL_BRIGHT_POINT",	1, 1, nPK_KILL_BRIGHT_POINT );
		cFILE.getflag( "nPK_TRY_LIVING_POINT",	1, 1, nPK_TRY_LIVING_POINT );
		cFILE.getflag( "nPK_KILL_LIVING_POINT",	1, 1, nPK_KILL_LIVING_POINT );

		cFILE.getflag( "fNONPK_ITEM_DROP",	1, 1, fNONPK_ITEM_DROP );
		cFILE.getflag( "fPK_ITEM_DROP",	1, 1, fPK_ITEM_DROP );

		cFILE.getflag( "dwPK_RECALL_ENABLE_LEVEL",	1, 1, dwPK_RECALL_ENABLE_LEVEL );
		cFILE.getflag( "dwPK_DRUG_ENABLE_LEVEL",	1, 1, dwPK_DRUG_ENABLE_LEVEL );

		cFILE.getflag( "fPK_JUSTNESS_TIME",	1, 1, fPK_JUSTNESS_TIME );
		cFILE.getflag( "fPK_SAFE_TIME",	1, 1, fPK_SAFE_TIME );

		BYTE cA, cR, cG, cB;

		cFILE.getflag( "PK_NORMAL_NAME_COLOR", 1, 4, cA );
		cFILE.getflag( "PK_NORMAL_NAME_COLOR", 2, 4, cR );
		cFILE.getflag( "PK_NORMAL_NAME_COLOR", 3, 4, cG );
		cFILE.getflag( "PK_NORMAL_NAME_COLOR", 4, 4, cB );
		dwPK_NORMAL_NAME_COLOR = D3DCOLOR_RGBA(cR,cG,cB,cA);

		cFILE.getflag( "fPK_POINT_DEC_RATE",1, 1, fPK_POINT_DEC_RATE );

		for ( int i=0; i<GLCL_NUM_CLASS; ++i )
		{
		cFILE.getflag( "fPK_POINT_DEC_PHY",	1+i, GLCL_NUM_CLASS, fPK_POINT_DEC_PHY[i] );
		cFILE.getflag( "fPK_POINT_DEC_MAGIC",	1+i, GLCL_NUM_CLASS, fPK_POINT_DEC_MAGIC[i] );
		}

		for ( int i=0; i<EMPK_STATE_LEVEL; ++i )
		{
			SPLAYERKILL sPK;
			cFILE.getflag ( i, "SPLAYERKILL", 1, 12, sPK.dwLEVEL );

			cFILE.getflag ( i, "SPLAYERKILL", 2, 12, cA );
			cFILE.getflag ( i, "SPLAYERKILL", 3, 12, cR );
			cFILE.getflag ( i, "SPLAYERKILL", 4, 12, cG );
			cFILE.getflag ( i, "SPLAYERKILL", 5, 12, cB );
			sPK.dwNAME_COLOR = D3DCOLOR_RGBA(cR,cG,cB,cA);

			cFILE.getflag ( i, "SPLAYERKILL", 6, 12, sPK.nPKPOINT );

			cFILE.getflag ( i, "SPLAYERKILL", 7, 12, sPK.strNAME );
			cFILE.getflag ( i, "SPLAYERKILL", 8, 12, sPK.fPK_EXP_RATE );
			cFILE.getflag ( i, "SPLAYERKILL", 9, 12, sPK.dwITEM_DROP_NUM );
			cFILE.getflag ( i, "SPLAYERKILL", 10, 12, sPK.fITEM_DROP_RATE );

			cFILE.getflag ( i, "SPLAYERKILL", 11, 12, sPK.fSHOP_2BUY_RATE );
			cFILE.getflag ( i, "SPLAYERKILL", 12, 12, sPK.fSHOP_2SALE_RATE );

			sPK_STATE[i] = sPK;
		}
		/* Gacha System, MontageDev 7/10/24 */
		CString strGachaItem;
		strGachaItem.Format ( "nidGachaItem", 0 );
		cFILE.getflag( strGachaItem.GetString(), 1, 2, nidGachaItem.wMainID );
		cFILE.getflag( strGachaItem.GetString(), 2, 2, nidGachaItem.wSubID );
		/* Gacha System, MontageDev 7/10/24 */
		cFILE.getflag( "wGachaMaxPoint",	1, 1, wGachaMaxPoint );

		//	Note : ----------------------------------------------------------------[school pk event use]
		cFILE.getflag( "bSCHOOL_FREE_PK_ALWAYS", 1, 1, bSCHOOL_FREE_PK_ALWAYS );
		cFILE.getflag( "bSCHOOL_FREE_PK", 1, 1, bSCHOOL_FREE_PK );
		cFILE.getflag( "bSCHOOL_FREE_PK_TIME_REAL", 1, 1, bSCHOOL_FREE_PK_TIME_REAL );
		cFILE.getflag( "bSCHOOL_FREE_PK_Z_FORCED", 1, 1, bSCHOOL_FREE_PK_Z_FORCED );
		cFILE.getflag( "dwSCHOOL_FREE_PK_TIME_START", 1, 1, dwSCHOOL_FREE_PK_TIME_START );
		cFILE.getflag( "dwSCHOOL_FREE_PK_TIME_TERM", 1, 1, dwSCHOOL_FREE_PK_TIME_TERM );
		cFILE.getflag( "fSCHOOL_FREE_PK_ITEM_DROP", 1, 1, fSCHOOL_FREE_PK_ITEM_DROP );
		
		//	Note : ----------------------------------------------------------------
		cFILE.getflag( "bENCHANT_TERMINATE_ITEM", 1, 1, bENCHANT_TERMINATE_ITEM );


		//	Note : ----------------------------------------------------------------기능 설정.
		cFILE.getflag( "bMONEY_DROP2FIELD", 1, 1, bMONEY_DROP2FIELD );

		//	Note : ----------------------------------------------------------------연마 확율.
		for ( int i=0; i<GRADE_LIMIT_MAX; ++i )
		{
			cFILE.getflag( "fGRADE_RATE", 1+i, GRADE_LIMIT_MAX, fGRADE_RATE[i] );
			cFILE.getflag( "fGRADE_RESET_RATE", 1+i, GRADE_LIMIT_MAX, fGRADE_RESET_RATE[i] );
			cFILE.getflag( "fGRADE_TERMINATE_RATE", 1+i, GRADE_LIMIT_MAX, fGRADE_TERMINATE_RATE[i] );
		}

		//	Note : ----------------------------------------------------------------사운드
		//////////////////////////////////////////////
		//MMR Rank
		cFILE.getflag( "bEnableRankName", 1, 1, bEnableRankName );
		cFILE.getflag( "bEnableRankMark", 1, 1, bEnableRankMark );
		cFILE.getflag( "dwMMRMax", 1, 1, dwMMRMax );
		//////////////////////////////////////////////
		
		/////////////////////////////////////////////////////////////////////////////////////////
		/**MMR Rank Stats, Mhundz 01/02/2025**/
		for ( int i=0; i<10; ++i )
		{
			cFILE.getflag( "dwMMR_HPIncrease", 1+i, 10, dwMMR_HPIncrease[i] );
			cFILE.getflag( "dwMMR_MPIncrease", 1+i, 10, dwMMR_MPIncrease[i] );
			cFILE.getflag( "dwMMR_SPIncrease", 1+i, 10, dwMMR_SPIncrease[i] );
			cFILE.getflag( "dwMMR_AttackIncrease", 1+i, 10, dwMMR_AttackIncrease[i] );
			cFILE.getflag( "dwMMR_DefenseIncrease", 1+i, 10, dwMMR_DefenseIncrease[i] );
			cFILE.getflag( "dwMMR_ShootingIncrease", 1+i, 10, dwMMR_ShootingIncrease[i] );
			cFILE.getflag( "dwMMR_MeleeIncrease", 1+i, 10, dwMMR_MeleeIncrease[i] );
			cFILE.getflag( "dwMMR_EnergyIncrease", 1+i, 10, dwMMR_EnergyIncrease[i] );
			cFILE.getflag( "dwMMR_ResistanceIncrease", 1+i, 10, dwMMR_ResistanceIncrease[i] );
			cFILE.getflag( "dwMMR_HitrateIncrease", 1+i, 10, dwMMR_HitrateIncrease[i] );
			cFILE.getflag( "dwMMR_AvoidrateIncrease", 1+i, 10, dwMMR_AvoidrateIncrease[i] );
		}
		/////////////////////////////////////////////////////////////////////////////////////////////
		cFILE.getflag( "strGRINDING_SUCCEED", 1, 1, strGRINDING_SUCCEED );
		cFILE.getflag( "strGRINDING_FAIL", 1, 1, strGRINDING_FAIL );
		cFILE.getflag( "strGRINDING_RESET", 1, 1, strGRINDING_RESET );
		cFILE.getflag( "strGRINDING_BROKEN", 1, 1, strGRINDING_BROKEN );

		cFILE.getflag( "strGAMBLING_SHUFFLE", 1, 1, strGAMBLING_SHUFFLE );  // Monster7j
		cFILE.getflag( "strGAMBLING_WIN", 1, 1, strGAMBLING_WIN );
		cFILE.getflag( "strGAMBLING_LOSE", 1, 1, strGAMBLING_LOSE );

		cFILE.getflag( "strITEMDROP_SUIT", 1, 1, strITEMDROP_SUIT );
		cFILE.getflag( "strITEMDROP_WAPON", 1, 1, strITEMDROP_WAPON );
		cFILE.getflag( "strITEMDROP_SHOES", 1, 1, strITEMDROP_SHOES );
		cFILE.getflag( "strITEMDROP_RING", 1, 1, strITEMDROP_RING );
		cFILE.getflag( "strITEMDROP_QBOX", 1, 1, strITEMDROP_QBOX );

		cFILE.getflag( "strITEMDROP_SCROLL", 1, 1, strITEMDROP_SCROLL );
		cFILE.getflag( "strITEMDROP_COIN", 1, 1, strITEMDROP_COIN );
		cFILE.getflag( "strITEMDROP_DRUGS", 1, 1, strITEMDROP_DRUGS );

		cFILE.getflag( "strPICKUP_ITEM", 1, 1, strPICKUP_ITEM );
		cFILE.getflag( "strQITEM_FACT", 1, 1, strQITEM_FACT );

		for ( int i=0; i<QUESTION_SIZE; ++i )
		{
			cFILE.getflag( "strQITEM_BGM", 1+i, QUESTION_SIZE, strQITEM_BGM[i] );
		}

		cFILE.getflag( "strQITEM_FACT", 1, 1, strQITEM_FACT );

		//	Note : ----------------------------------------------------------------효과
		cFILE.getflag( "strSELECT_CHAR", 1, 1, strSELECT_CHAR );

		cFILE.getflag( "strREBIRTH_EFFECT", 1, 1, strREBIRTH_EFFECT );
		cFILE.getflag( "strLEVELUP_EFFECT", 1, 1, strLEVELUP_EFFECT );

		for ( int i = 0; i < EMELEMENT_MAXNUM; ++i )
            cFILE.getflag( "strSRIKE_ELMT_EFFECT", i+1 , EMELEMENT_MAXNUM , strSRIKE_ELMT_EFFECT[i] );
 
		cFILE.getflag( "strAMBIENT_EFFECT",	1, 1, strAMBIENT_EFFECT );
		cFILE.getflag( "strERASE_EFFECT",	1, 1, strERASE_EFFECT );				

		cFILE.getflag( "strSKILL_LEARN_EFFECT",	1, 1, strSKILL_LEARN_EFFECT );		
		cFILE.getflag( "strSKILL_UP_EFFECT",	1, 1, strSKILL_UP_EFFECT );			

		cFILE.getflag( "strQUEST_START", 1, 1, strQUEST_START );				
		cFILE.getflag( "strQUEST_END_SUCCEED", 1, 1, strQUEST_END_SUCCEED );		
		cFILE.getflag( "strQUEST_END_FAIL", 1, 1, strQUEST_END_FAIL );			

		cFILE.getflag( "strMOB_GEM_EFFECT",	1, 1, strMOB_GEM_EFFECT );
		cFILE.getflag( "strMOB_DIE_BLOOD",	1, 1, strMOB_DIE_BLOOD );

		cFILE.getflag( "strPET_GEN_EFFECT",	1, 1, strPET_GEN_EFFECT );
		
		cFILE.getflag( "strVEHICLE_GEN_EFFECT",	1, 1, strVEHICLE_GEN_EFFECT );

		cFILE.getflag( "strCONFRONT_BOUND",	1, 1, strCONFRONT_BOUND );			
		cFILE.getflag( "strHALFALPHA_EFFECT",	1, 1, strHALFALPHA_EFFECT );			

		cFILE.getflag( "strBLOW_NUMB_EFFECT",	1, 1, strBLOW_NUMB_EFFECT );			
		cFILE.getflag( "strBLOW_STUN_EFFECT",	1, 1, strBLOW_STUN_EFFECT );			
		cFILE.getflag( "strBLOW_STONE_EFFECT",	1, 1, strBLOW_STONE_EFFECT );		
		cFILE.getflag( "strBLOW_BURN_EFFECT",	1, 1, strBLOW_BURN_EFFECT );			
		cFILE.getflag( "strBLOW_FROZEN_EFFECT",	1, 1, strBLOW_FROZEN_EFFECT );		

		cFILE.getflag( "strBLOW_MAD_EFFECT",	1, 1, strBLOW_MAD_EFFECT );			
		cFILE.getflag( "strBLOW_POISON_EFFECT",	1, 1, strBLOW_POISON_EFFECT );		
		cFILE.getflag( "strBLOW_CURSE_EFFECT",	1, 1, strBLOW_CURSE_EFFECT );		

		cFILE.getflag( "strBLOW_BODY_NUMB_EFFECT",	1, 1, strBLOW_BODY_NUMB_EFFECT );	
		cFILE.getflag( "strBLOW_BODY_STUN_EFFECT",	1, 1, strBLOW_BODY_STUN_EFFECT );	
		cFILE.getflag( "strBLOW_BODY_STONE_EFFECT",	1, 1, strBLOW_BODY_STONE_EFFECT );	
		cFILE.getflag( "strBLOW_BODY_BURN_EFFECT",	1, 1, strBLOW_BODY_BURN_EFFECT );	
		cFILE.getflag( "strBLOW_BODY_FROZEN_EFFECT",	1, 1, strBLOW_BODY_FROZEN_EFFECT );	

		cFILE.getflag( "strBLOW_BODY_MAD_EFFECT",	1, 1, strBLOW_BODY_MAD_EFFECT );		
		cFILE.getflag( "strBLOW_BODY_POISON_EFFECT",	1, 1, strBLOW_BODY_POISON_EFFECT );	
		cFILE.getflag( "strBLOW_BODY_CURSE_EFFECT",	1, 1, strBLOW_BODY_CURSE_EFFECT );	

		cFILE.getflag( "strCRUSHING_BLOW_EFFECT",	1, 1, strCRUSHING_BLOW_EFFECT );

		strBLOW_EFFECTS[EMBLOW_NUMB] = GLCONST_CHAR::strBLOW_NUMB_EFFECT;
		strBLOW_EFFECTS[EMBLOW_STUN] = GLCONST_CHAR::strBLOW_STUN_EFFECT;
		strBLOW_EFFECTS[EMBLOW_STONE] = GLCONST_CHAR::strBLOW_STONE_EFFECT;
		strBLOW_EFFECTS[EMBLOW_BURN] = GLCONST_CHAR::strBLOW_BURN_EFFECT;
		strBLOW_EFFECTS[EMBLOW_FROZEN] = GLCONST_CHAR::strBLOW_FROZEN_EFFECT;

		strBLOW_EFFECTS[EMBLOW_MAD] = GLCONST_CHAR::strBLOW_MAD_EFFECT;
		strBLOW_EFFECTS[EMBLOW_POISON] = GLCONST_CHAR::strBLOW_POISON_EFFECT;
		strBLOW_EFFECTS[EMBLOW_CURSE] = GLCONST_CHAR::strBLOW_CURSE_EFFECT;

		strBLOW_BODY_EFFECTS[EMBLOW_NUMB] = GLCONST_CHAR::strBLOW_BODY_NUMB_EFFECT;
		strBLOW_BODY_EFFECTS[EMBLOW_STUN] = GLCONST_CHAR::strBLOW_BODY_STUN_EFFECT;
		strBLOW_BODY_EFFECTS[EMBLOW_STONE] = GLCONST_CHAR::strBLOW_BODY_STONE_EFFECT;
		strBLOW_BODY_EFFECTS[EMBLOW_BURN] = GLCONST_CHAR::strBLOW_BODY_BURN_EFFECT;
		strBLOW_BODY_EFFECTS[EMBLOW_FROZEN] = GLCONST_CHAR::strBLOW_BODY_FROZEN_EFFECT;

		strBLOW_BODY_EFFECTS[EMBLOW_MAD] = GLCONST_CHAR::strBLOW_BODY_MAD_EFFECT;
		strBLOW_BODY_EFFECTS[EMBLOW_POISON] = GLCONST_CHAR::strBLOW_BODY_POISON_EFFECT;
		strBLOW_BODY_EFFECTS[EMBLOW_CURSE] = GLCONST_CHAR::strBLOW_BODY_CURSE_EFFECT;

		std::string strGUIDANCE_FILE;
		int nNUM = (int) cFILE.getflagnum ( "GUIDANCE_FILE" );
		for ( int i=0; i<nNUM; ++i )
		{
			cFILE.getflag ( i, "GUIDANCE_FILE",	1, 1, strGUIDANCE_FILE );
			vecGUIDANCE_FILE.push_back ( strGUIDANCE_FILE );
		}

		std::string strClubDM_FILE;
		nNUM = (int) cFILE.getflagnum ( "CLUB_DM_FILE" );
		for ( int i=0; i<nNUM; ++i )
		{
			cFILE.getflag ( i, "CLUB_DM_FILE",	1, 1, strClubDM_FILE );
			vecClubDM_FILE.push_back ( strClubDM_FILE );
		}

		const char* szSETFILE[GLCI_NUM_8CLASS] = 
		{
			"BRAWLER_M.SETFILE",
			"SWORDSMAN_M.SETFILE",
			"ARCHER_W.SETFILE",
			"SHAMAN_W.SETFILE",
			"EXTREME_M.SETFILE",
			"EXTREME_W.SETFILE",
			"BRAWLER_W.SETFILE",
			"SWORDSMAN_W.SETFILE",
			"ARCHER_M.SETFILE",
			"SHAMAN_M.SETFILE",
			"GUNNER_M.SETFILE",
			"GUNNER_W.SETFILE",
			"ASSASSIN_M.SETFILE",
			"ASSASSIN_W.SETFILE",
			"TRICKER_M.SETFILE",
			"TRICKER_W.SETFILE",
		};

		for ( WORD i=0; i<wSCHOOLNUM; ++i )
		{
			for ( WORD j=0; j<GLCI_NUM_8CLASS; ++j )
			{
				CString strKEY;
				strKEY.Format ( "strCLASS_INIT_%d", i );
				cFILE.getflag( strKEY.GetString(), 1+j, GLCI_NUM_8CLASS, strCLASS_INIT[i][j] );	

			}
		}

		for ( int i=0; i < GLCI_NUM_8CLASS; i++ )
		{
			if ( cFILE.findflag(szSETFILE[i]) )
			{
				CString strArg;
				cFILE.getflag( szSETFILE[i], 1, 1, strArg );

				bCONSTCLASS[i] = cCONSTCLASS[i].LOADFILE ( strArg.GetString() );
				if ( !bCONSTCLASS[i] )	return FALSE;
			}
		}

		//	Note : 파일 이름 기록
		//
		StringCchCopy ( szErrorFileName, MAX_PATH, strPath.c_str() );


		const char* szSKILFILE[GLCI_NUM_8CLASS] = 
		{
			"BRAWLER_M.SKINFILE",
			"SWORDSMAN_M.SKINFILE",
			"ARCHER_W.SKINFILE",
			"SHAMAN_W.SKINFILE",
			"EXTREME_M.SKINFILE",
			"EXTREME_W.SKINFILE",
			"BRAWLER_W.SKINFILE",
			"SWORDSMAN_W.SKINFILE",
			"ARCHER_M.SKINFILE",
			"SHAMAN_M.SKINFILE",
			"GUNNER_M.SKINFILE",
			"GUNNER_W.SKINFILE",
			"ASSASSIN_M.SKINFILE",
			"ASSASSIN_W.SKINFILE",
			"TRICKER_M.SKINFILE",
			"TRICKER_W.SKINFILE",
		};

		for ( int i = 0; i < GLCI_NUM_8CLASS; i++ )
		{
			if( cFILE.findflag( szSKILFILE[i] ) )
			{
				std::string strArg;
				cFILE.getflag( szSKILFILE[i], 1, 1, strArg );
				StringCchCopy ( szCharSkin[i], MAX_PATH, strArg.c_str() );
			}
		}

		// 미니게임 - 홀짝
		for ( UINT i=0; i<MINIGAME_ODDEVEN::MAX_ROUND; ++i )
		{
			cFILE.getflag( "RETURN_RATE", 1+i, MINIGAME_ODDEVEN::MAX_ROUND, MINIGAME_ODDEVEN::fReturnRate[i] );
			cFILE.getflag( "SUCCESS_RATE", 1+i, MINIGAME_ODDEVEN::MAX_ROUND, MINIGAME_ODDEVEN::fSuccessRate[i] );
		}

		cFILE.getflag( "TIME_LIMIT", 1, 1, MINIGAME_ODDEVEN::fTimeLimit );
		cFILE.getflag( "SHUFFLE_TIME", 1, 1, MINIGAME_ODDEVEN::fShuffleTime );
		cFILE.getflag( "MAX_BATTING_MONEY", 1, 1, MINIGAME_ODDEVEN::uiMaxBattingMoney );


		cFILE.getflag( "strCLICK_EFFECT",	1, 1, strCLICK_EFFECT );
		cFILE.getflag( "strTARGET_EFFECT",	1, 1, strTARGET_EFFECT );
		cFILE.getflag( "strMINE_EFFECT",	1, 1, strMINE_EFFECT );
		cFILE.getflag( "strCOMPLETE_NPC_EFFECT",	1, 1, strCOMPLETE_NPC_EFFECT );

		/*combatpoint logic, Juver, 2017/05/27 */
		cFILE.getflag( "wCombatPoint_MAX",	1, 1, wCombatPoint_MAX );
		cFILE.getflag( "wCombatPoint_PK",	1, 1, wCombatPoint_PK );

		/*vehicle booster system, Juver, 2017/08/11 */
		cFILE.getflag( "fVehicleBoosterChargeTime",	1, 1, fVehicleBoosterChargeTime );
		cFILE.getflag( "fVehicleBoosterBoostTime",	1, 1, fVehicleBoosterBoostTime );
		cFILE.getflag( "fVehicleBoosterAddSpeed",	1, 1, fVehicleBoosterAddSpeed );

		/*Money Luck, Juver, 2017/08/24 */
		cFILE.getflag( "fMONEY_LUCK_RATE",	1, 1, fMONEY_LUCK_RATE );

		/*pvp tyranny, Juver, 2017/08/25 */
		cFILE.getflag( "TYRANNY_FILE",	1, 1, strTyrannyFile );

		for ( int i=0; i<TYRANNY_SCHOOL_SIZE; ++i )
		{
			CString strschooleff;
			strschooleff.Format ( "strSCHOOLEFF%02d", i );
			cFILE.getflag( strschooleff.GetString(), 1, 1, strSchoolEffect[i] );
		}

		/*woe Arc Development 08-06-2024*/
		cFILE.getflag("WOE_FILE", 1, 1, strWoeFile);
		/*quest rate, Juver, 2017/09/28 */
		cFILE.getflag( "QUEST_RATE_EXP",	1, 1, fQuestExpRate );
		cFILE.getflag( "QUEST_RATE_MONEY",	1, 1, fQuestMoneyRate );

		/*int-def logic, Juver, 2017/09/30 */
		cFILE.getflag( "INT_DEF_RATE",	1, 1, fIntDefRate );

		/*Platinum Buff, 2025/03/26 */
		for ( int i=0; i<PLATINUM_DURATION_COUNT; ++i )
		{
			cFILE.getflag( "llGoldDurationCost", 1+i, PLATINUM_DURATION_COUNT, llGoldDurationCost[i] );
			cFILE.getflag( "dwPointDurationCost", 1+i, PLATINUM_DURATION_COUNT, dwPointDurationCost[i] );
		}
		/*character simple, Juver, 2017/10/01 */
		for ( int i=0; i<SLOT_WEAR_SIMPLE; ++i )
		{
			cFILE.getflag( "strSimpleWearM", 1+i, SLOT_WEAR_SIMPLE, strSimpleWearM[i] );
			cFILE.getflag( "strSimpleWearF", 1+i, SLOT_WEAR_SIMPLE, strSimpleWearF[i] );
		}

		for ( int i=0; i<SLOT_WEAR_SIMPLE; ++i )
		{
			cFILE.getflag( "strSimpleWearM_SG", 1+i, SLOT_WEAR_SIMPLE, strSimpleWearM_SG[i] );
			cFILE.getflag( "strSimpleWearF_SG", 1+i, SLOT_WEAR_SIMPLE, strSimpleWearF_SG[i] );
		}

		for ( int i=0; i<SLOT_WEAR_SIMPLE; ++i )
		{
			cFILE.getflag( "strSimpleWearM_MP", 1+i, SLOT_WEAR_SIMPLE, strSimpleWearM_MP[i] );
			cFILE.getflag( "strSimpleWearF_MP", 1+i, SLOT_WEAR_SIMPLE, strSimpleWearF_MP[i] );
		}

		for ( int i=0; i<SLOT_WEAR_SIMPLE; ++i )
		{
			cFILE.getflag( "strSimpleWearM_PHX", 1+i, SLOT_WEAR_SIMPLE, strSimpleWearM_PHX[i] );
			cFILE.getflag( "strSimpleWearF_PHX", 1+i, SLOT_WEAR_SIMPLE, strSimpleWearF_PHX[i] );
		}

			/*self buff via NPC, DevArt22, 2023/03/18 */
		SNPC_SELFBUFF sbBAOnly;
		cFILE.getflag( "SELFBUFF_BA_ONLY", 1, 3, sbBAOnly.sidSkill.wMainID );
		cFILE.getflag( "SELFBUFF_BA_ONLY", 2, 3, sbBAOnly.sidSkill.wSubID );
		cFILE.getflag( "SELFBUFF_BA_ONLY", 3, 3, sbBAOnly.wLevel );
		m_sSelfBuffBAOnly = sbBAOnly;

				/*self buff via NPC, DevArt22, 2023/03/18 */
		for ( int i=0; i<MAX_NPC_SELFBUFF; ++i )
		{
			SNPC_SELFBUFF sbFB[MAX_NPC_SELFBUFF];
			CString strbuff;
			strbuff.Format ( "SELFBUFF_FULLBUFF_%02d", i );
			cFILE.getflag( strbuff.GetString(), 1, 3, sbFB[i].sidSkill.wMainID );
			cFILE.getflag( strbuff.GetString(), 2, 3, sbFB[i].sidSkill.wSubID );
			cFILE.getflag( strbuff.GetString(), 3, 3, sbFB[i].wLevel );

			m_sSelfBuffFull[i] = sbFB[i];
		}

				/*self buff via NPC, DevArt22, 2023/03/18 */
		for ( int i=0; i<MAX_NPC_SELFBUFF-1; ++i )
		{
			SNPC_SELFBUFF sbFBNoBA[MAX_NPC_SELFBUFF-1];
			CString strbuff;
			strbuff.Format ( "SELFBUFF_FULLBUFF_NO_BA_%02d", i );
			cFILE.getflag( strbuff.GetString(), 1, 3, sbFBNoBA[i].sidSkill.wMainID );
			cFILE.getflag( strbuff.GetString(), 2, 3, sbFBNoBA[i].sidSkill.wSubID );
			cFILE.getflag( strbuff.GetString(), 3, 3, sbFBNoBA[i].wLevel );

			m_sSelfBuffFullNoBA[i] = sbFBNoBA[i];
		}

				/*self buff via NPC, DevArt22, 2023/03/18 */
		cFILE.getflag( "wSelfBuffPayBA", 1, 1, wSelfBuffPayBA );
		cFILE.getflag( "wSelfBuffPayFull", 1, 1, wSelfBuffPayFull );
	
		/*contribution/activity bonus, Juver, 2017/10/14 */
		cFILE.getflag( "bContributionPointBonusTimer",	1, 1, bContributionPointBonusTimer );
		cFILE.getflag( "fContributionPointBonusTime",	1, 1, fContributionPointBonusTime );
		cFILE.getflag( "wContributionPointBonusAdd",	1, 1, wContributionPointBonusAdd );
		cFILE.getflag( "bActivityPointBonusTimer",	1, 1, bActivityPointBonusTimer );
		cFILE.getflag( "fActivityPointBonusTime",	1, 1, fActivityPointBonusTime );
		cFILE.getflag( "wActivityPointBonusAdd",	1, 1, wActivityPointBonusAdd );

		/*12-9-14, Battle Pass - CNDev*/
		for ( int i=0; i<BATTLEPASS_LEVEL_MAX; ++i )
		{
			cFILE.getflag( "dwBattlePassEXP", 1+i, BATTLEPASS_LEVEL_MAX, dwBattlePassEXP[i] );
		}
		/*activity system, Juver, 2017/10/30 */
		cFILE.getflag( "strCOMPLETE_ACTIVITY_EFFECT",	1, 1, strCOMPLETE_ACTIVITY_EFFECT );

		/*school wars, Juver, 2018/01/19 */
		cFILE.getflag( "SCHOOLWARS_FILE",	1, 1, strSchoolWarsFile );

		/*pvp capture the flag, Juver, 2018/01/23 */
		cFILE.getflag( "CAPTURE_THE_FLAG_FILE",	1, 1, strCaptureTheFlagFile );
		for ( int i=0; i<CAPTURE_THE_FLAG_TEAM_SIZE; ++i )
		{
			CString str_capturetheflag_effect;
			str_capturetheflag_effect.Format ( "strCTF_EFF%02d", i );
			cFILE.getflag( str_capturetheflag_effect.GetString(), 1, 1, strCaptureTheFlagEffect[i] );

			CString str_capturetheflag_effect_direction;
			str_capturetheflag_effect_direction.Format ( "strCTF_DIR_EFF%02d", i );
			cFILE.getflag( str_capturetheflag_effect_direction.GetString(), 1, 1, strCaptureTheFlagDirectionEffect[i] );
		}

		/*away gesture, Juver, 2018/08/23 */
		cFILE.getflag( "fBECOME_AWAY_TIME", 1, 1, fBECOME_AWAY_TIME ); 
		cFILE.getflag( "nAWAY_GESTURE_NUMBER", 1, 1, nAWAY_GESTURE_NUMBER ); 

		/* pvp club death match, Juver, 2020/11/10 */
		cFILE.getflag( "CLUB_DEATH_MATCH_FILE",	1, 1, strClubDeathMatchFile );

		/* skill illusion, Juver, 2021/01/17 */
		cFILE.getflag( "fIllusionInterval", 1, 1, fIllusionInterval );

		cFILE.getflag( "PVP_PARTY_PBG_FILE",	1, 1, strPVPPBGFile);

		EXP_MAX_LOADFILE( "exptable_max.bin" );
		EXP_MAX_2nd_LOADFILE( "exptable_max_2nd.bin" );
		
		LOADFILE_PANDORA ( "pandorabox.ini" ); // Pandora
		
		//////////////////////////////////////////////////
		//MMR Rank
		LOADRANK( "Rank.ini" );
		//////////////////////////////////////////////////

		if ( bServer )
		{
			EXP_LOADFILE ( "exptable.charclass" );
		
			EXP_PC_LOADFILE ( "exptable_pc.bin" );
		}

		CPMAX_LOADFILE( "cp_max.bin" );//add cp

		return TRUE;
	}

	BOOL	EXP_LOADFILE ( char* szFileName )
	{
		if( !szFileName || (strlen(szFileName) == 0) )	return FALSE;

		std::string strPath;
		strPath = GLOGIC::GetServerPath();
		strPath += szFileName;

		gltexfile cFILE;
		cFILE.reg_sep ( '\t' );
		cFILE.reg_sep ( ' ' );
		cFILE.reg_sep ( ',' );
		cFILE.reg_sep ( '{' );
		cFILE.reg_sep ( '}' );
		cFILE.reg_sep ( '[' );
		cFILE.reg_sep ( ']' );
		cFILE.reg_sep ( '(' );
		cFILE.reg_sep ( ')' );
		cFILE.reg_sep ( '|' );
		cFILE.reg_sep ( '\"' );

		if( GLOGIC::bGLOGIC_ZIPFILE ) // by 경대
			cFILE.SetZipFile( GLOGIC::strGLOGIC_SERVER_ZIPFILE ); // by 경대, zip파일 사용
		
		if( !cFILE.open( strPath, true ) )
		{
			CDebugSet::ToLogFile ( "ERROR : GLCONST_CHAR::EXP_LOADFILE(), %s", szFileName );
			return FALSE;
		}

		WORD dwVERSION = 0;
		cFILE.getflag ( "VERSION", 1, 1, dwVERSION );

		TCHAR szTemp[10] = {0};
	
		for ( WORD i=1; i<EXPTABLE_SIZE+1; ++i )
		{
			//std::strstream	strBuffer;
			//strBuffer << i << std::ends;

			_snprintf( szTemp, 10, "%u", i);

			for ( WORD j=0; j<EXPTABLE_LVL; ++j )
			{
				cFILE.getflag( szTemp, 2+j, EXPTABLE_LVL+1, wEXPTABLE[i-1][j] );	
			}
			//strBuffer.freeze( false );	// Note : std::strstream의 freeze. 안 하면 Leak 발생.
		}

		return TRUE;
	}

	BOOL EXP_PC_LOADFILE ( char* szFileName )
	{
		if( !szFileName || (strlen(szFileName) == 0) )
		{
			CDebugSet::ToLogFile ( "ERROR : GLCONST_CHAR::EXP_PC_LOADFILE(), %s", szFileName );
			return FALSE;
		}

		std::string strPath;
		strPath = GLOGIC::GetServerPath();
		strPath += szFileName;

		std::auto_ptr<CBaseString> pBString(GLOGIC::openfile_basestring(GLOGIC::bGLOGIC_ZIPFILE, 
																		GLOGIC::strGLOGIC_SERVER_ZIPFILE.c_str(), 
																		strPath.c_str(), 
																		szFileName, 
																		true ) );
		if ( !pBString.get() )
		{
			CDebugSet::ToLogFile ( "ERROR : GLCONST_CHAR::EXP_PC_LOADFILE(), %s", szFileName );
			return FALSE;
		}
		CBaseString &cBString = *pBString;
		
		int i=0;
		CString strLine;
		while ( cBString.GetNextLine(strLine) )
		{
			int nEXP = atoi(strLine.GetString());

			if ( i>=(MAX_CHARACTER_LEVEL+1) )
			{
				CDebugSet::ToLogFile ( "ERROR : GLCONST_CHAR::EXP_PC_LOADFILE(), too long array %d", i );
				break;
			}

			dwEXP_PC_TABLE[i++] = (DWORD) nEXP;
		}

		return TRUE;
	}

	BOOL	EXP_MAX_LOADFILE ( char* szFileName )
	{
		if( !szFileName || (strlen(szFileName) == 0) )
		{
			CDebugSet::ToLogFile ( "ERROR : GLCONST_CHAR::EXP_MAX_LOADFILE(), %s", szFileName );
			return FALSE;
		}

		for ( int i=0; i<MAX_CHARACTER_LEVEL+1; ++i )	lnEXP_MAX_TABLE[i] = LLONG_MAX;

		std::string strPath;
		strPath = GLOGIC::GetPath();
		strPath += szFileName;

		std::auto_ptr<CBaseString> pBString(GLOGIC::openfile_basestring(GLOGIC::bGLOGIC_ZIPFILE, 
																		GLOGIC::strGLOGIC_ZIPFILE.c_str(), 
																		strPath.c_str(), 
																		szFileName, 
																		true,
																		GLOGIC::bGLOGIC_PACKFILE ) );

		if ( !pBString.get() )
		{
			CDebugSet::ToLogFile ( "ERROR : GLCONST_CHAR::EXP_MAX_LOADFILE(), %s", szFileName );
			return FALSE;
		}

		CBaseString &cBString = *pBString;
		
		int i=0;
		CString strLine;
		while ( cBString.GetNextLine(strLine) )
		{
			LONGLONG lnEXP = _atoi64(strLine.GetString());

			if ( i>=(MAX_CHARACTER_LEVEL+1) )
			{
				CDebugSet::ToLogFile ( "ERROR : GLCONST_CHAR::EXP_MAX_LOADFILE(), too long array" );
				break;
			}

			lnEXP_MAX_TABLE[i++] = lnEXP;
		}

		return TRUE;
	}

	BOOL	EXP_MAX_2nd_LOADFILE ( char* szFileName )
	{
		if( !szFileName || (strlen(szFileName) == 0) )
		{
			CDebugSet::ToLogFile ( "ERROR : GLCONST_CHAR::EXP_MAX_2nd_LOADFILE(), %s", szFileName );
			return FALSE;
		}

		for ( int i=0; i<MAX_CHARACTER_LEVEL+1; ++i )	lnEXP_MAX_TABLE_2nd[i] = LLONG_MAX;

		std::string strPath;
		strPath = GLOGIC::GetPath();
		strPath += szFileName;

		std::auto_ptr<CBaseString> pBString(GLOGIC::openfile_basestring(GLOGIC::bGLOGIC_ZIPFILE, 
																		GLOGIC::strGLOGIC_ZIPFILE.c_str(),
                                                                        strPath.c_str(), 
																		szFileName, 
																		true,
																		GLOGIC::bGLOGIC_PACKFILE ) );

		if ( !pBString.get() )
		{
			CDebugSet::ToLogFile ( "ERROR : GLCONST_CHAR::EXP_MAX_2nd_LOADFILE(), %s", szFileName );
			return FALSE;
		}

		CBaseString &cBString = *pBString;

		int i=0;
		CString strLine;
		while ( cBString.GetNextLine(strLine) )
		{
			LONGLONG lnEXP = _atoi64(strLine.GetString());

			if ( i>=(MAX_CHARACTER_LEVEL+1) )
			{
				CDebugSet::ToLogFile ( "ERROR : GLCONST_CHAR::EXP_MAX_2nd_LOADFILE(), too long array" );
				break;
			}

			lnEXP_MAX_TABLE_2nd[i++] = lnEXP;
		}

		return TRUE;
	}
	
	//Pandora
	BOOL LOADFILE_PANDORA ( char* szFileName )
    {
        if (!szFileName || (strlen(szFileName) == 0))
            return FALSE;

        std::string strPath;
        strPath = GLOGIC::GetPath();
        strPath += szFileName;
        CIniLoader cFILE;
        if (GLOGIC::bGLOGIC_ZIPFILE)
            cFILE.SetZipFile( GLOGIC::strGLOGIC_ZIPFILE );
        if( !cFILE.open ( strPath, true ) )
        {
            CDebugSet::ToLogFile ( "ERROR GLogicData::LOADFILE_PANDORA File Open %s", szFileName );
            return false;
        }

        cFILE.getflag( "PANDORA_SETTING", "GOLD_VALUE", 0, 1, sPandoraSetting.llGold );
        cFILE.getflag( "PANDORA_SETTING", "EP_VALUE", 0, 1, sPandoraSetting.wEP );
        cFILE.getflag( "PANDORA_SETTING", "PREM_CHANCE", 0, 1, sPandoraSetting.fPremChance );
        cFILE.getflag( "PANDORA_SETTING", "REQ_DELAY", 0, 1, sPandoraSetting.fReqDelay );

        DWORD dwNUM = cFILE.GetKeySize( "PANDORA", "BOX_ITEMS" );

        for( DWORD i=0; i<dwNUM; ++i )
        {
            GLPANDORA_BOX sPBox;
            cFILE.getflag( i, "PANDORA", "BOX_ITEMS", 0, 5, sPBox.sItemID.wMainID );
            cFILE.getflag( i, "PANDORA", "BOX_ITEMS", 1, 5, sPBox.sItemID.wSubID );
            cFILE.getflag( i, "PANDORA", "BOX_ITEMS", 2, 5, sPBox.fRate );
            cFILE.getflag( i, "PANDORA", "BOX_ITEMS", 3, 5, sPBox.llGold );
            cFILE.getflag( i, "PANDORA", "BOX_ITEMS", 4, 5, sPBox.wEP );
            vecPandoraBoxes.push_back(sPBox);
        }
        return TRUE;
    }


	//add cp
	//for cpmax vector
	BOOL CPMAX_LOADFILE ( char* szFileName )
	{
		if( !szFileName || (strlen(szFileName) == 0) )	
			return FALSE;

		std::string strPath;
		strPath = GLOGIC::GetPath();
		strPath += szFileName;

		vecCPMAX.clear();
		vecCPMAX.reserve( MAX_CP_LIST+1 );

		gltexfile cFILE;
		cFILE.reg_sep ( '\t' );
		cFILE.reg_sep ( ' ' );
		cFILE.reg_sep ( ',' );
		cFILE.reg_sep ( '{' );
		cFILE.reg_sep ( '}' );
		cFILE.reg_sep ( '[' );
		cFILE.reg_sep ( ']' );
		cFILE.reg_sep ( '(' );
		cFILE.reg_sep ( ')' );
		cFILE.reg_sep ( '|' );
		cFILE.reg_sep ( '\"' );

		if( GLOGIC::bGLOGIC_ZIPFILE ) 
			cFILE.SetZipFile( GLOGIC::strGLOGIC_ZIPFILE );

		if( !cFILE.open( strPath, true ) )
		{
			CDebugSet::ToLogFile ( "ERROR : GLCONST_CHAR::CPMAX_LOADFILE(), %s", szFileName );
			return FALSE;
		}

		TCHAR szTemp[10] = {0};

		for ( WORD i=0; i<MAX_CP_LIST+1; ++i )
		{
			WORD wValue = 0;
			_snprintf( szTemp, 10, "%u", i);
			cFILE.getflag( szTemp, 1, 1, wValue );

			if ( wValue == 0 )
				wValue = DEFAULT_CP_MAX;

			vecCPMAX.push_back(wValue);
		}

		return TRUE;
	}
	//////////////////////////////////////////////////////////////////////////////////////////////
	//MMR Rank
	BOOL	LOADRANK ( char* szFileName )
	{
		if( !szFileName )				return FALSE;
		if( strlen(szFileName) == 0 )	return FALSE;

		std::string strPath;
		strPath = GLOGIC::GetPath();
		strPath += szFileName;
		
		StringCchCopy ( szErrorFileName, MAX_PATH, strPath.c_str() );

		gltexfile cFILE;
		cFILE.reg_sep ( '\t' );
		cFILE.reg_sep ( ' ' );

		if( GLOGIC::bGLOGIC_ZIPFILE )
			cFILE.SetZipFile( GLOGIC::strGLOGIC_ZIPFILE );

		if( !cFILE.open( strPath, true, GLOGIC::bGLOGIC_PACKFILE ) )
		{
			CDebugSet::ToLogFile ( "ERROR : GLCONST_CHAR::LOADRANK(), %s", szFileName );
			return FALSE;
		}

		for ( DWORD i=0; (i<20); ++i )
		{
			CString strTemp="";
			strTemp.Format("Rank%02d",i);
			cFILE.getflag(strTemp.GetString(), 1, 3, dwRank_Point[i]);    
			cFILE.getflag(strTemp.GetString(), 2, 3, strRank_Name[i]);
			cFILE.getflag(strTemp.GetString(), 3, 3, strRank_Badge[i]);
		}
		return TRUE;
	}
	//////////////////////////////////////////////////////////////////////////////////////////////
};


BOOL GLCONST_CHARCLASS::LOADFILE ( const char* szFileName )
{
	if ( RPARAM::bTextClassConst )
		return LOADFILE_STRING( szFileName, true );

	return LOADFILE_STREAM( szFileName );
}

BOOL GLCONST_CHARCLASS::LOADFILE_STRING ( const char* szFileName, bool bVersionCheck )
{
	if( !szFileName )				return FALSE;
	if( strlen(szFileName) == 0 )	return FALSE;

	std::string strPath;
	strPath = GLOGIC::GetPath();
	strPath += szFileName;

	//	Note : 파일 이름 기록
	//
	StringCchCopy ( szErrorFileName, MAX_PATH, strPath.c_str() );

	gltexfile cFILE;
	cFILE.reg_sep ( '\t' );
	cFILE.reg_sep ( ' ' );
	cFILE.reg_sep ( ',' );
	cFILE.reg_sep ( '{' );
	cFILE.reg_sep ( '}' );
	cFILE.reg_sep ( '[' );
	cFILE.reg_sep ( ']' );
	cFILE.reg_sep ( '(' );
	cFILE.reg_sep ( ')' );
	cFILE.reg_sep ( '|' );
	cFILE.reg_sep ( '\"' );

	if( GLOGIC::bGLOGIC_ZIPFILE )
		cFILE.SetZipFile( GLOGIC::strGLOGIC_ZIPFILE );

	if( !cFILE.open( strPath, true, GLOGIC::bGLOGIC_PACKFILE ) )
	{
		CDebugSet::ToLogFile ( "ERROR : GLCONST_CHAR::EXP_LOADFILE(), %s", szFileName );
		return FALSE;
	}

	WORD dwVERSION = 0;
	cFILE.getflag ( "VERSION", 1, 1, dwVERSION );

	if ( bVersionCheck && dwVERSION != VERSION_TEXT )	return FALSE;

	cFILE.getflag( "fWALKVELO", 1, 1, fWALKVELO );
	cFILE.getflag( "fRUNVELO",	 1, 1, fRUNVELO );	

	cFILE.getflag( "fHP_STR", 1, 1, fHP_STR );		
	cFILE.getflag( "fMP_SPI", 1, 1, fMP_SPI );		
	cFILE.getflag( "fSP_STA", 1, 1, fSP_STA );		
	cFILE.getflag( "fHIT_DEX", 1, 1, fHIT_DEX );	
	cFILE.getflag( "fAVOID_DEX", 1, 1, fAVOID_DEX );	
	cFILE.getflag( "fDEFENSE_DEX", 1, 1, fDEFENSE_DEX );

	cFILE.getflag( "fPA_POW",	1, 1, fPA_POW );
	cFILE.getflag( "fPA_DEX",	1, 1, fPA_DEX );

	cFILE.getflag( "fSA_POW",	1, 1, fSA_POW );
	cFILE.getflag( "fSA_DEX",	1, 1, fSA_DEX );

	cFILE.getflag( "fMA_DEX",	1, 1, fMA_DEX );		
	cFILE.getflag( "fMA_SPI",	1, 1, fMA_SPI );		
	cFILE.getflag( "fMA_INT",	1, 1, fMA_INT );		

	cFILE.getflag( "fCONV_AP", 1, 1, fCONV_AP );	
	cFILE.getflag( "fCONV_DP", 1, 1, fCONV_DP );	
	cFILE.getflag( "fCONV_PA", 1, 1, fCONV_PA );	
	cFILE.getflag( "fCONV_SA", 1, 1, fCONV_SA );	

	cFILE.getflag( "wBEGIN_AP", 1, 1, wBEGIN_AP );	
	cFILE.getflag( "wBEGIN_DP", 1, 1, wBEGIN_DP );	
	cFILE.getflag( "wBEGIN_PA", 1, 1, wBEGIN_PA );	
	cFILE.getflag( "wBEGIN_SA", 1, 1, wBEGIN_SA );	

	cFILE.getflag( "fLVLUP_AP", 1, 1, fLVLUP_AP );	
	cFILE.getflag( "fLVLUP_DP", 1, 1, fLVLUP_DP );	
	cFILE.getflag( "fLVLUP_PA", 1, 1, fLVLUP_PA );	
	cFILE.getflag( "fLVLUP_SA", 1, 1, fLVLUP_SA );	

	cFILE.getflag( "sBEGIN_STATS", 1, 6, sBEGIN_STATS.wPow );
	cFILE.getflag( "sBEGIN_STATS", 2, 6, sBEGIN_STATS.wStr );
	cFILE.getflag( "sBEGIN_STATS", 3, 6, sBEGIN_STATS.wSpi );
	cFILE.getflag( "sBEGIN_STATS", 4, 6, sBEGIN_STATS.wDex );
	cFILE.getflag( "sBEGIN_STATS", 5, 6, sBEGIN_STATS.wInt );
	cFILE.getflag( "sBEGIN_STATS", 6, 6, sBEGIN_STATS.wSta );

	cFILE.getflag( "sLVLUP_STATS", 1, 6, sLVLUP_STATS.fPow );
	cFILE.getflag( "sLVLUP_STATS", 2, 6, sLVLUP_STATS.fStr );
	cFILE.getflag( "sLVLUP_STATS", 3, 6, sLVLUP_STATS.fSpi );
	cFILE.getflag( "sLVLUP_STATS", 4, 6, sLVLUP_STATS.fDex );
	cFILE.getflag( "sLVLUP_STATS", 5, 6, sLVLUP_STATS.fInt );
	cFILE.getflag( "sLVLUP_STATS", 6, 6, sLVLUP_STATS.fSta );

	for ( DWORD i=0; i<MAX_HEAD; ++i )
		strHEAD_CPS[i] = "";

	for ( DWORD i=0; i<MAX_HAIR; ++i )
		strHAIR_CPS[i] = "";

	cFILE.getflag( "dwHEADNUM", 1, 1, dwHEADNUM );	
	if ( dwHEADNUM >= MAX_HEAD )
		dwHEADNUM = MAX_HEAD;

	cFILE.getflag( "dwHEADNUM_SELECT", 1, 1, dwHEADNUM_SELECT );	
	if ( dwHEADNUM_SELECT >= MAX_HEAD )		
		dwHEADNUM_SELECT = MAX_HEAD;

	for ( DWORD i=0; (i<dwHEADNUM); ++i )
		cFILE.getflag( "strHEAD_CPS", 1+i, dwHEADNUM, strHEAD_CPS[i] );	

	cFILE.getflag( "dwHAIRNUM", 1, 1, dwHAIRNUM );	
	if ( dwHAIRNUM >= MAX_HAIR )		
		dwHAIRNUM = MAX_HAIR;

	cFILE.getflag( "dwHAIRNUM_SELECT", 1, 1, dwHAIRNUM_SELECT );	
	if ( dwHAIRNUM_SELECT >= MAX_HAIR )		
		dwHAIRNUM_SELECT = MAX_HAIR;

	for ( DWORD i=0; (i<dwHAIRNUM); ++i )
		cFILE.getflag( "strHAIR_CPS", 1+i, dwHAIRNUM, strHAIR_CPS[i] );	

	cFILE.getflag( "strCLASS_EFFECT", 1, 1, strCLASS_EFFECT );

	return TRUE;
};

BOOL GLCONST_CHARCLASS::LOADFILE_STREAM ( const char* szFileName )
{
	if( !szFileName )				return FALSE;
	if( strlen(szFileName) == 0 )	return FALSE;

	char szFullPath[MAX_PATH] = {0};
	StringCchCopy ( szFullPath, MAX_PATH, GLOGIC::GetPath() );
	StringCchCat ( szFullPath, MAX_PATH, szFileName );

	StringCchCopy ( szErrorFileName, MAX_PATH, szFullPath );

	std::auto_ptr<basestream> pBStream( GLOGIC::openfile_basestream(GLOGIC::bGLOGIC_ZIPFILE, 
		GLOGIC::strGLOGIC_ZIPFILE.c_str(), szFullPath, szFileName,
		EMRCRYPT_BYTE_TYPE_NONE, GLOGIC::bGLOGIC_PACKFILE ) );

	if ( !pBStream.get() )	return FALSE;

	basestream &SFile = *pBStream;

	DWORD dwfile_version;
	char szfile_type[_MAX_FNAME];
	SFile.GetFileType( szfile_type, _MAX_FNAME, dwfile_version );

	SFile.SetEncodeType ( EMRCRYPT_BYTE_TYPE_OLD );

	if ( dwfile_version>=VERSION_ENCODE )
		SFile.SetEncodeType ( EMRCRYPT_BYTE_TYPE_CLASS_CONST_VER_1 );

	if ( dwfile_version>=ENCODE_VER_BYTE_CRYPT_2021_CLASS_CONST_V1 )
		SFile.SetEncodeType ( EMRCRYPT_BYTE_TYPE_2021_CLASS_CONST_V1 );

	if ( dwfile_version == VERSION_CLASSCONST )
	{
		SFile >> fWALKVELO;
		SFile >> fRUNVELO;	

		SFile >> fHP_STR;	
		SFile >> fMP_SPI;	
		SFile >> fSP_STA;		

		SFile >> fHIT_DEX;
		SFile >> fAVOID_DEX;	
		SFile >> fDEFENSE_DEX;

		SFile >> fPA_POW;
		SFile >> fPA_DEX;

		SFile >> fSA_POW;
		SFile >> fSA_DEX;

		SFile >> fMA_DEX;	
		SFile >> fMA_SPI;	
		SFile >> fMA_INT;

		SFile >> fCONV_AP;	
		SFile >> fCONV_DP;	
		SFile >> fCONV_PA;
		SFile >> fCONV_SA;

		SFile >> wBEGIN_AP;	
		SFile >> wBEGIN_DP;
		SFile >> wBEGIN_PA;	
		SFile >> wBEGIN_SA;	

		SFile >> fLVLUP_AP;	
		SFile >> fLVLUP_DP;	
		SFile >> fLVLUP_PA;
		SFile >> fLVLUP_SA;	

		SFile >> sBEGIN_STATS.wPow;
		SFile >> sBEGIN_STATS.wStr;
		SFile >> sBEGIN_STATS.wSpi;
		SFile >> sBEGIN_STATS.wDex;
		SFile >> sBEGIN_STATS.wInt;
		SFile >> sBEGIN_STATS.wSta;

		SFile >> sLVLUP_STATS.fPow;
		SFile >> sLVLUP_STATS.fStr;
		SFile >> sLVLUP_STATS.fSpi;
		SFile >> sLVLUP_STATS.fDex;
		SFile >> sLVLUP_STATS.fInt;
		SFile >> sLVLUP_STATS.fSta;

		SFile >> dwHEADNUM;
		SFile >> dwHEADNUM_SELECT;	

		for ( DWORD i=0; i<MAX_HEAD; ++i )
			SFile >> strHEAD_CPS[i];

		SFile >> dwHAIRNUM;	
		SFile >> dwHAIRNUM_SELECT;	

		for ( DWORD i=0; i<MAX_HAIR; ++i )
			SFile >> strHAIR_CPS[i];

		SFile >> strCLASS_EFFECT;
	}
	else if ( dwfile_version == 0x0100 )
	{
		SFile >> fWALKVELO;
		SFile >> fRUNVELO;	

		SFile >> fHP_STR;	
		SFile >> fMP_SPI;	
		SFile >> fSP_STA;		

		SFile >> fHIT_DEX;
		SFile >> fAVOID_DEX;	
		SFile >> fDEFENSE_DEX;

		SFile >> fPA_POW;
		SFile >> fPA_DEX;

		SFile >> fSA_POW;
		SFile >> fSA_DEX;

		SFile >> fMA_DEX;	
		SFile >> fMA_SPI;	
		SFile >> fMA_INT;

		SFile >> fCONV_AP;	
		SFile >> fCONV_DP;	
		SFile >> fCONV_PA;
		SFile >> fCONV_SA;

		SFile >> wBEGIN_AP;	
		SFile >> wBEGIN_DP;
		SFile >> wBEGIN_PA;	
		SFile >> wBEGIN_SA;	

		SFile >> fLVLUP_AP;	
		SFile >> fLVLUP_DP;	
		SFile >> fLVLUP_PA;
		SFile >> fLVLUP_SA;	

		SFile >> sBEGIN_STATS.wPow;
		SFile >> sBEGIN_STATS.wStr;
		SFile >> sBEGIN_STATS.wSpi;
		SFile >> sBEGIN_STATS.wDex;
		SFile >> sBEGIN_STATS.wInt;
		SFile >> sBEGIN_STATS.wSta;

		SFile >> sLVLUP_STATS.fPow;
		SFile >> sLVLUP_STATS.fStr;
		SFile >> sLVLUP_STATS.fSpi;
		SFile >> sLVLUP_STATS.fDex;
		SFile >> sLVLUP_STATS.fInt;
		SFile >> sLVLUP_STATS.fSta;

		SFile >> dwHEADNUM;
		SFile >> dwHEADNUM_SELECT;	

		for ( DWORD i=0; i<MAX_HEAD; ++i )
			SFile >> strHEAD_CPS[i];

		SFile >> dwHAIRNUM;	
		SFile >> dwHAIRNUM_SELECT;	

		for ( DWORD i=0; i<MAX_HAIR; ++i )
			SFile >> strHAIR_CPS[i];

		SFile >> strCLASS_EFFECT;
	}
	else
	{
		return FALSE;
	}

	return TRUE;
};

BOOL GLCONST_CHARCLASS::SAVEFILE_STREAM ( const char* szFileName )
{
	char szFullPath[MAX_PATH];
	StringCchCopy ( szFullPath, MAX_PATH, GLOGIC::GetPath() );
	StringCchCat ( szFullPath, MAX_PATH, szFileName );

	CSerialFile SFile;
	SFile.SetFileType ( "", VERSION_CLASSCONST );
	if ( !SFile.OpenFile ( FOT_WRITE, szFullPath ) )	return FALSE;
	SFile.SetEncodeType ( EMRCRYPT_BYTE_TYPE_2021_CLASS_CONST_V1 );

	SFile << fWALKVELO;
	SFile << fRUNVELO;	

	SFile << fHP_STR;	
	SFile << fMP_SPI;	
	SFile << fSP_STA;		

	SFile << fHIT_DEX;
	SFile << fAVOID_DEX;	
	SFile << fDEFENSE_DEX;

	SFile << fPA_POW;
	SFile << fPA_DEX;

	SFile << fSA_POW;
	SFile << fSA_DEX;

	SFile << fMA_DEX;	
	SFile << fMA_SPI;	
	SFile << fMA_INT;

	SFile << fCONV_AP;	
	SFile << fCONV_DP;	
	SFile << fCONV_PA;
	SFile << fCONV_SA;

	SFile << wBEGIN_AP;	
	SFile << wBEGIN_DP;
	SFile << wBEGIN_PA;	
	SFile << wBEGIN_SA;	

	SFile << fLVLUP_AP;	
	SFile << fLVLUP_DP;	
	SFile << fLVLUP_PA;
	SFile << fLVLUP_SA;	

	SFile << sBEGIN_STATS.wPow;
	SFile << sBEGIN_STATS.wStr;
	SFile << sBEGIN_STATS.wSpi;
	SFile << sBEGIN_STATS.wDex;
	SFile << sBEGIN_STATS.wInt;
	SFile << sBEGIN_STATS.wSta;

	SFile << sLVLUP_STATS.fPow;
	SFile << sLVLUP_STATS.fStr;
	SFile << sLVLUP_STATS.fSpi;
	SFile << sLVLUP_STATS.fDex;
	SFile << sLVLUP_STATS.fInt;
	SFile << sLVLUP_STATS.fSta;

	SFile << dwHEADNUM;
	SFile << dwHEADNUM_SELECT;	

	for ( DWORD i=0; i<MAX_HEAD; ++i )
		SFile << strHEAD_CPS[i];

	SFile << dwHAIRNUM;	
	SFile << dwHAIRNUM_SELECT;	

	for ( DWORD i=0; i<MAX_HAIR; ++i )
		SFile << strHAIR_CPS[i];

	SFile << strCLASS_EFFECT;

	return TRUE;
};

BOOL GLCONST_CHARCLASS::SAVEFILE_STRING ( const char* szFilePath )
{
	if ( !szFilePath )	return FALSE;

	CString strBuffer;
	strBuffer += _T("/////////////////////////////////////////////////////////////////////\n");
	strBuffer.AppendFormat( "VERSION\t%d\n", VERSION_TEXT );
	strBuffer += _T("/////////////////////////////////////////////////////////////////////\n" );
	strBuffer += _T("//\n" );
	strBuffer += _T("//\n" );
	strBuffer.AppendFormat( "fWALKVELO\t%g\n", fWALKVELO );
	strBuffer.AppendFormat( "fRUNVELO\t%g\n", fRUNVELO );
	strBuffer += _T("//\n" );
	strBuffer.AppendFormat( "fHP_STR\t%g\n", fHP_STR );
	strBuffer.AppendFormat( "fMP_SPI\t%g\n", fMP_SPI );
	strBuffer.AppendFormat( "fSP_STA\t%g\n", fSP_STA );
	strBuffer.AppendFormat( "fHIT_DEX\t%g\n", fHIT_DEX );
	strBuffer.AppendFormat( "fAVOID_DEX\t%g\n", fAVOID_DEX );
	strBuffer.AppendFormat( "fDEFENSE_DEX\t%g\n", fDEFENSE_DEX );
	strBuffer += _T("//\n" );
	strBuffer.AppendFormat( "fPA_POW\t%g\n", fPA_POW );
	strBuffer.AppendFormat( "fPA_DEX\t%g\n", fPA_DEX );
	strBuffer += _T("//\n" );
	strBuffer.AppendFormat( "fSA_POW\t%g\n", fSA_POW );
	strBuffer.AppendFormat( "fSA_DEX\t%g\n", fSA_DEX );
	strBuffer += _T("//\n" );
	strBuffer.AppendFormat( "fMA_DEX\t%g\n", fMA_DEX );
	strBuffer.AppendFormat( "fMA_SPI\t%g\n", fMA_SPI );
	strBuffer.AppendFormat( "fMA_INT\t%g\n", fMA_INT );
	strBuffer += _T("//\n" );
	strBuffer.AppendFormat( "fCONV_AP\t%g\n", fCONV_AP );
	strBuffer.AppendFormat( "fCONV_DP\t%g\n", fCONV_DP );
	strBuffer.AppendFormat( "fCONV_PA\t%g\n", fCONV_PA );
	strBuffer.AppendFormat( "fCONV_SA\t%g\n", fCONV_SA );
	strBuffer += _T("//\n" );
	strBuffer.AppendFormat( "wBEGIN_AP\t%d\n", wBEGIN_AP );
	strBuffer.AppendFormat( "wBEGIN_DP\t%d\n", wBEGIN_DP );
	strBuffer.AppendFormat( "wBEGIN_PA\t%d\n", wBEGIN_PA );
	strBuffer.AppendFormat( "wBEGIN_SA\t%d\n", wBEGIN_SA );
	strBuffer += _T("//\n" );
	strBuffer.AppendFormat( "fLVLUP_AP\t%g\n", fLVLUP_AP );
	strBuffer.AppendFormat( "fLVLUP_DP\t%g\n", fLVLUP_DP );
	strBuffer.AppendFormat( "fLVLUP_PA\t%g\n", fLVLUP_PA );
	strBuffer.AppendFormat( "fLVLUP_SA\t%g\n", fLVLUP_SA );
	strBuffer += _T("//\n" );
	strBuffer.AppendFormat( "sBEGIN_STATS\t[%d | %d]\t[%d | %d]\t[%d | %d]\n", sBEGIN_STATS.wPow, sBEGIN_STATS.wStr, sBEGIN_STATS.wSpi, sBEGIN_STATS.wDex, sBEGIN_STATS.wInt, sBEGIN_STATS.wSta );
	strBuffer += _T("//\n" );
	strBuffer.AppendFormat( "sLVLUP_STATS\t[%g | %g]\t[%g | %g]\t[%g | %g]\n", sLVLUP_STATS.fPow, sLVLUP_STATS.fStr, sLVLUP_STATS.fSpi, sLVLUP_STATS.fDex, sLVLUP_STATS.fInt, sLVLUP_STATS.fSta );
	strBuffer += _T("//\n" );
	strBuffer += _T("//\n" );
	strBuffer.AppendFormat( "dwHEADNUM\t%d\n", dwHEADNUM );
	strBuffer.AppendFormat( "dwHEADNUM_SELECT\t%d\n", dwHEADNUM_SELECT );
	strBuffer += _T("//\n" );

	std::string strHead("");
	for ( DWORD i=0; i<dwHEADNUM; ++i )
	{
		if ( strHead.size() )
			strHead += ", ";

		strHead += strHEAD_CPS[i];
	}

	if ( strHead.size() )
	{
		strBuffer.AppendFormat( "strHEAD_CPS\t%s\n", strHead.c_str() );
	}

	strBuffer += _T("//\n" );
	strBuffer += _T("//\n" );
	strBuffer.AppendFormat( "dwHAIRNUM\t%d\n", dwHAIRNUM );
	strBuffer.AppendFormat( "dwHAIRNUM_SELECT\t%d\n", dwHAIRNUM_SELECT );
	strBuffer += _T("//\n" );

	std::string strHair("");
	for ( DWORD i=0; i<dwHAIRNUM; ++i )
	{
		if ( strHair.size() )
			strHair += ", ";

		strHair += strHAIR_CPS[i];
	}

	if ( strHair.size() )
	{
		strBuffer.AppendFormat(  "strHAIR_CPS\t%s\n", strHair.c_str() );
	}

	strBuffer += _T("//\n" );
	strBuffer += _T("//\n" );

	if ( strCLASS_EFFECT.size() )
	{
		strBuffer.AppendFormat( "strCLASS_EFFECT\t%s\n", strCLASS_EFFECT.c_str() );
		strBuffer += _T("//\n" );
	}
	
	CRijndael oRijndael;
	oRijndael.Initialize( CRijndael::VERSION, CRijndael::sm_Version[CRijndael::VERSION-1].c_str(), CRijndael::sm_KeyLength[CRijndael::VERSION-1] );

	int nLen = oRijndael.GetEncryptStringLength( strBuffer );
	char * szBuffer = new char[nLen];
	memset( szBuffer, 0, nLen );

	oRijndael.EncryptEx( strBuffer.GetString(), szBuffer, strBuffer.GetLength() );
	int nVersion = CRijndael::VERSION;

	if ( nVersion <= 0 && strlen( szBuffer ) <= 0 )	return FALSE;

	CFile file;
	if ( ! file.Open( szFilePath, CFile::modeCreate|CFile::modeWrite ) )
	{
		delete [] szBuffer;
		return FALSE;
	}

	file.Write( &nVersion, sizeof(int) );
	file.Write( szBuffer, nLen );
	file.Close();

	delete [] szBuffer;

	return TRUE;
}

namespace GLCONST_ATTENDANCE
{
	BOOL LoadFile( std::string strFileName, BOOL bServer )
	{
		if ( !bServer ) return FALSE;

		std::string strFullPath;
		strFullPath = std::string(GLOGIC::GetServerPath()) + strFileName;

		gltexfile cFILE;
		cFILE.reg_sep ( '\t' );
		cFILE.reg_sep ( ' ' );
		cFILE.reg_sep ( ',' );
		cFILE.reg_sep ( '{' );
		cFILE.reg_sep ( '}' );
		cFILE.reg_sep ( '[' );
		cFILE.reg_sep ( ']' );
		cFILE.reg_sep ( '(' );
		cFILE.reg_sep ( ')' );
		cFILE.reg_sep ( '|' );
		cFILE.reg_sep ( '\"' );

		if( GLOGIC::bGLOGIC_ZIPFILE )
			cFILE.SetZipFile( GLOGIC::strGLOGIC_SERVER_ZIPFILE );

		if( !cFILE.open( strFullPath, true, GLOGIC::bGLOGIC_PACKFILE ) )
		{
			CDebugSet::ToLogFile ( "ERROR : GLCONST_ATTENDANCE::LoadFile(), %s", strFileName.c_str() );
			return FALSE;
		}

		cFILE.getflag( "dwATTENDTIME", 1, 1, dwAttendTime );		

		cFILE.getflag( "dwMAXREWARD", 1, 1, dwMAXREWARD );
		if ( dwMAXREWARD > MAX_REWARD )		dwMAXREWARD = MAX_REWARD;

		for ( DWORD i=0; i<dwMAXREWARD; ++i )
		{
			CString strFLAG;

			strFLAG.Format ( "REWARD_%02d", i+1 );
			cFILE.getflag( strFLAG.GetString(), 1, 3, sATEEND_REWARD[i].nComboDay );
			cFILE.getflag( strFLAG.GetString(), 2, 3, sATEEND_REWARD[i].idReward.wMainID );
			cFILE.getflag( strFLAG.GetString(), 3, 3, sATEEND_REWARD[i].idReward.wSubID );
		}

		return TRUE;
	}
}