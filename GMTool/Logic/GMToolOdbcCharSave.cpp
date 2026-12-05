#include "stdAfx.h"
#include "./GMToolOdbcBase.h"
#include "./GMToolOdbcConn.h"
#include "./GMToolLogs.h"
#include "./GMToolGiftInventory.inl"

#include "../../Lib_Client/G-Logic/GLCharDefine.h"
#include "../../Lib_Client/G-Logic/GLCharData.h"
#include "../../Lib_Client/DxLobyStage.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

int CGMToolOdbcBase::CharDataSave( SGMToolCharData* pData )
{
	if ( !pData ){
		return DB_ERROR;
	}

	SCHARDATA2* pCharData2 = pData->pCharData2;

	if ( !pCharData2 ){
		return DB_ERROR;
	}

	DWORD dwChaNum = pCharData2->m_dwCharID;
	DWORD dwUserNum = pCharData2->GetUserID();

	if ( dwChaNum == 0 ){
		return DB_ERROR;
	}

	if ( dwUserNum == 0 ){
		return DB_ERROR;
	}

	if ( pCharData2->m_wLevel == 0 ){
		return DB_ERROR;
	}

	CGMToolOdbcConn* pDatabase = m_pGameDB;
	if ( !pDatabase ){
		return DB_ERROR;
	}

	CString strName (pCharData2->m_szName);
	strName.Trim(_T(" "));
	strName.Replace(_T("'"), _T("''"));

	CString strNick (pCharData2->m_szNick);
	strNick.Trim(_T(" "));
	strNick.Replace(_T("'"), _T("''"));

	if (strName.GetLength() >= (CHR_ID_LENGTH-1)){
		return DB_ERROR;
	}

	if (strNick.GetLength() >= (CHR_ID_LENGTH-1)){
		return DB_ERROR;
	}

    CByteStream giftImage;LPBYTE giftBytes=NULL;DWORD giftSize=0;
    if(!pCharData2->GETINVENTORYE_BYBUF(giftImage))return DB_ERROR;
    giftImage.GetBuffer(giftBytes,giftSize);
    const int giftSave=GMGiftInventorySave(pDatabase,dwUserNum,dwChaNum,pCharData2->m_dwInventoryRevision,giftBytes,giftSize);
    if(giftSave!=DB_OK)return giftSave;

	TCHAR szTemp[1024] = {0};
	_snprintf( szTemp, 1024, "UPDATE ChaInfo SET ChaBright=%d, ChaLevel=%u, ChaMoney=%I64d, "
		"ChaDex=%u, ChaIntel=%u, ChaSchool=%u, ChaHair=%u, ChaFace=%u, ChaLiving=%d, "
		"ChaStrong=%u, ChaPower=%u, ChaSpirit=%u, ChaStrength=%u, ChaStRemain=%u, "
		"ChaExp=%I64d, ChaSkillPoint=%u, ChaPK=%u, ChaStartMap=%u, ChaStartGate=%u, "
		"ChaPosX=%f, ChaPosY=%f, ChaPosZ=%f, ChaSaveMap=%d, ChaSavePosX=%f, ChaSavePosY=%f, "
		"ChaSavePosZ=%f, ChaReturnMap=%d, ChaReturnPosX=%f, ChaReturnPosY=%f, ChaReturnPosZ=%f, "
		"ChaGuName='%s', ChaReExp=%I64d, ChaClass=%u, ChaHairColor=%u, ChaInvenLine=%d, "
		"ChaName='%s', ChaSex=%d, ChaScaleRange=%f, ChaCP=%u, ChaContributionPoint=%u, "
		"ChaActivityPoint=%u, ChaBadge='%s', ChaPKScore=%u, ChaPKDeath=%u, ChaWarChips=%u, ChaGamePoints=%u, "
		"ChaPlayTime=%I64d, ChaPlayPoint=%I64d, ChaReborn=%u "
		"WHERE ChaNum=%u AND UserNum=%u", 
		pCharData2->m_nBright, 
		pCharData2->m_wLevel, 
		pCharData2->m_lnMoney, 
		pCharData2->m_sStats.wDex, 
		pCharData2->m_sStats.wInt, 
		pCharData2->m_wSchool, 
		pCharData2->m_wHair, 
		pCharData2->m_wFace, 
		pCharData2->m_nLiving, 
		pCharData2->m_sStats.wStr, 
		pCharData2->m_sStats.wPow, 
		pCharData2->m_sStats.wSpi, 
		pCharData2->m_sStats.wSta, 
		pCharData2->m_wStatsPoint, 
		pCharData2->m_sExperience.lnNow, 
		pCharData2->m_dwSkillPoint, 
		pCharData2->m_wPK, 
		(int)pCharData2->m_sStartMapID.dwID,
		pCharData2->m_dwStartGate, 
		pCharData2->m_vStartPos.x, 
		pCharData2->m_vStartPos.y, 
		pCharData2->m_vStartPos.z,
		(int)pCharData2->m_sSaveMapID.dwID, 
		pCharData2->m_vSavePos.x, 
		pCharData2->m_vSavePos.y, 
		pCharData2->m_vSavePos.z, 
		(int)pCharData2->m_sLastCallMapID.dwID, 
		pCharData2->m_vLastCallPos.x,
		pCharData2->m_vLastCallPos.y, 
		pCharData2->m_vLastCallPos.z, 
		strNick.GetString(),
		pCharData2->m_lnReExp,
		(int)pCharData2->m_emClass,
		pCharData2->m_wHairColor,
		pCharData2->m_wINVENLINE,
		strName.GetString(),
		(int)CharClassToGender( pCharData2->m_emClass ),
		pCharData2->m_fScaleRange,
		pCharData2->m_sCombatPoint.wNow, /*combatpoint logic, Juver, 2017/05/27 */

		 /*contribution point, Juver, 2017/08/23 */
		pCharData2->m_dwContributionPoint,

		/*activity point, Juver, 2017/08/23 */
		pCharData2->m_dwActivityPoint,

		/*activity system, Juver, 2017/11/04 */
		pCharData2->m_szBadge,

		/*pk info, Juver, 2017/11/17 */
		pCharData2->m_dwPKScore,
		pCharData2->m_dwPKDeath,

		pCharData2->m_dwWarChips,
		pCharData2->m_dwGamePoints,

		/* play time system, Juver, 2021/01/26 */
		pCharData2->m_llPlayTime,
		pCharData2->m_llPlayPoint,

		/* reborn system, Juver, 2021/09/17 */
		pCharData2->m_dwReborn,

		dwChaNum, 
		dwUserNum );		

	if (pDatabase->ExecuteSQL(szTemp) != DB_OK)	{
		return DB_ERROR;
	}

	CByteStream ByteStream;
	LPBYTE pBuffer = NULL;
	DWORD dwSize = 0;

	// Skill 
	pCharData2->GETEXPSKILLS_BYBUF(ByteStream);
	ByteStream.GetBuffer(pBuffer, dwSize);
	if (pBuffer != NULL)
	{
		TCHAR szTemp[128] = {0};
		_snprintf( szTemp, 128, "UPDATE ChaInfo SET ChaInfo.ChaSkills=? WHERE (ChaNum=%u)", dwChaNum );

		pDatabase->WriteImage( szTemp, dwChaNum, (BYTE *) pBuffer, dwSize );
		pBuffer = NULL;
	}

	// Skill Quick Slot	
	pCharData2->GETSKILL_QUICKSLOT(ByteStream);
	ByteStream.GetBuffer(pBuffer, dwSize);
	if (pBuffer != NULL)
	{
		TCHAR szTemp[128] = {0};
		_snprintf( szTemp, 128, "UPDATE ChaInfo SET ChaInfo.ChaSkillSlot=? WHERE (ChaNum=%u)", dwChaNum );

		pDatabase->WriteImage( szTemp, dwChaNum, (BYTE *) pBuffer, dwSize );
		pBuffer = NULL;
	}

	// action slot
	pCharData2->GETACTION_QUICKSLOT(ByteStream);
	ByteStream.GetBuffer(pBuffer, dwSize);	
	if (pBuffer != NULL)
	{
		TCHAR szTemp[128] = {0};
		_snprintf( szTemp, 128, "UPDATE ChaInfo SET ChaInfo.ChaActionSlot=? WHERE (ChaNum=%u)", dwChaNum );

		pDatabase->WriteImage( szTemp, dwChaNum, (BYTE *) pBuffer, dwSize );
		pBuffer = NULL;
	}

	//puton
	pCharData2->GETPUTONITEMS_BYBUF(ByteStream);
	ByteStream.GetBuffer(pBuffer, dwSize);
	if (pBuffer != NULL)
	{
		TCHAR szTemp[128] = {0};
		_snprintf( szTemp, 128, "UPDATE ChaInfo SET ChaInfo.ChaPutOnItems=? WHERE (ChaNum=%u)", dwChaNum );

		pDatabase->WriteImage( szTemp, dwChaNum, (BYTE *) pBuffer, dwSize );		
		pBuffer = NULL;
	}	

	//quest
	pCharData2->GETQUESTPLAY(ByteStream);
	ByteStream.GetBuffer(pBuffer, dwSize);
	if (pBuffer != NULL)
	{
		TCHAR szTemp[128] = {0};
		_snprintf( szTemp, 128, "UPDATE ChaInfo SET ChaInfo.ChaQuest=? WHERE (ChaNum=%u)", dwChaNum );

		pDatabase->WriteImage( szTemp, dwChaNum, (BYTE *) pBuffer, dwSize );
		pBuffer = NULL;
	}

	//cooltime
	pCharData2->GETITEMCOOLTIME_BYBUF(ByteStream);
	ByteStream.GetBuffer(pBuffer, dwSize);
	if (pBuffer != NULL)
	{
		TCHAR szTemp[128] = {0};
		_snprintf( szTemp, 128, "UPDATE ChaInfo SET ChaInfo.ChaCoolTime=? WHERE (ChaNum=%u)", dwChaNum );

		pDatabase->WriteImage( szTemp, dwChaNum, (BYTE *) pBuffer, dwSize );
		pBuffer = NULL;
	}	

	/*itemfood system, Juver, 2017/05/26 */
	pCharData2->GETITEMFOOD_BYBUF(ByteStream);
	ByteStream.GetBuffer(pBuffer, dwSize);
	if (pBuffer != NULL)
	{
		TCHAR szTemp[128] = {0};
		_snprintf( szTemp, 128, "UPDATE ChaInfo SET ChaInfo.ChaItemFood=? WHERE (ChaNum=%u)", dwChaNum );
		m_pGameDB->WriteImage( szTemp, dwChaNum, (BYTE *) pBuffer, dwSize );
		pBuffer = NULL;
	}	

	/*activity system, Juver, 2017/10/23 */
	pCharData2->GETACTIVITY_BYBUF(ByteStream);
	ByteStream.GetBuffer(pBuffer, dwSize);
	if (pBuffer != NULL)
	{
		TCHAR szTemp[128] = {0};
		_snprintf( szTemp, 128, "UPDATE ChaInfo SET ChaInfo.ChaActivity=? WHERE (ChaNum=%u)", dwChaNum );
		m_pGameDB->WriteImage( szTemp, dwChaNum, (BYTE *) pBuffer, dwSize );
		pBuffer = NULL;
	}	
	/*Item Codex, Jhoniex 2/14/2024 */
	pCharData2->GETCODEX_BYBUF(ByteStream);
	ByteStream.GetBuffer(pBuffer, dwSize);
	if (pBuffer != NULL)
	{
		TCHAR szTemp[128] = {0};
		_snprintf( szTemp, 128, "UPDATE ChaInfo SET ChaInfo.ChaCodex=? WHERE (ChaNum=%u)", dwChaNum );
		m_pGameDB->WriteImage( szTemp, dwChaNum, (BYTE *) pBuffer, dwSize );
		pBuffer = NULL;
	}

	//locker binary
	pCharData2->GETSTORAGE_BYBUF(ByteStream);
	ByteStream.GetBuffer(pBuffer, dwSize);		
	if (pBuffer != NULL)
	{
		 UserInvenSaveBinary( pCharData2->GetUserID(), (BYTE *) pBuffer, dwSize);
	}

	//locker basic data
	UserInvenSaveData( pCharData2 );

	/* personal lock system, Juver, 2020/01/15 */
	PersonalLockWrite( pCharData2 );

	/* pk combo, Juver, 2021/02/11 */
	PKComboWrite( pCharData2 );

	/* award title, Juver, 2021/02/14 */
	ChaAwardTitleSave( pCharData2->m_dwCharID, pData->mapAwardTitle );

	CombatRecordWrite( pCharData2 );

	return DB_OK;
}
