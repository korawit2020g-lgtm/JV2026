#include "stdafx.h"
#include "D3DXFileRead.h"
#include "SAnimation.h"

#include <algorithm>
#include "../Common/stlfunctions.h"
#include "../Common/StringUtils.h"
#include "../DxCommon/DxMethods.h"

#include "../DxEffect/EffAni/DxEffAni.h"
#include "./DxBoneCollector.h"
#include "./DxSkinAniMan.h"
#include "./DxSkinDefine.h"
#include "./DxAniBoneScale.h"


#ifdef _DEBUG
#define new DEBUG_NEW
#endif

const TCHAR SAnimContainer::szFILETYPE[] = _T("AnimContainer");

#define DIV_1_65535	0.000015259021896f
#define DIV_1_32768 0.000030517578125f

void CompressionQuaternion( QUATCOMP& sOut, D3DXQUATERNION& vQuat )
{
	if( vQuat.w < 0.f )
	{
		vQuat.x = -vQuat.x;
		vQuat.y = -vQuat.y;
		vQuat.z = -vQuat.z;
		vQuat.w = -vQuat.w;
	}

	vQuat.x += 1.f;		// 0~2
	vQuat.y += 1.f;
	vQuat.z += 1.f;

	vQuat.x *= 0.5f;	// 0~1
	vQuat.y *= 0.5f;
	vQuat.z *= 0.5f;

	sOut.dwFirst = (DWORD)(vQuat.x * 0xffff) << 16;
	sOut.dwFirst += (DWORD)(vQuat.y * 0xffff);

	sOut.dwSecond = (DWORD)(vQuat.z * 0xffff) << 16;
	sOut.dwSecond += (DWORD)(vQuat.w * 0xffff);
}

void DecompressionQuaternion( D3DXQUATERNION& vOut, const QUATCOMP& sSrc )
{
	int nTemp = sSrc.dwFirst >> 16;
	nTemp -= 32767;
	vOut.x = (float)nTemp * DIV_1_32768;

	nTemp = sSrc.dwFirst & 0xffff;
	nTemp -= 32767;
	vOut.y = (float)nTemp * DIV_1_32768;

	nTemp = sSrc.dwSecond >> 16;
	nTemp -= 32767;
	vOut.z = (float)nTemp * DIV_1_32768;

	nTemp = sSrc.dwSecond & 0xffff;
	vOut.w = (float)nTemp * DIV_1_65535;
}


SMatrixKey* Lower_bound ( SMatrixKey* pFirst, DWORD dwCount, DWORD dwTime )
{
	for (; 0 < dwCount; )
	{
		// divide and conquer, find half that contains answer
		DWORD dwCount2 = dwCount / 2;
		SMatrixKey *pMiddle = pFirst;
		pMiddle += dwCount2;

		if ( pMiddle->dwTime < dwTime )
			pFirst = ++pMiddle, dwCount -= dwCount2 + 1;
		else
			dwCount = dwCount2;
	}

	//DWORD dwCount2(0);
	//SMatrixKey *pMiddle(NULL);
	//for (; 0 < dwCount; )
	//{
	//	// divide and conquer, find half that contains answer
	//	dwCount2 = dwCount/2;
	//	pMiddle = pFirst;
	//	pMiddle += dwCount2;

	//	if ( pMiddle->fTime < fTime )
	//		pFirst = ++pMiddle, dwCount -= dwCount2 + 1;
	//	else
	//		dwCount = dwCount2;
	//}

	return (pFirst);
}

SQuatPosKey* Lower_bound3312( SQuatPosKey* pFirst, DWORD dwCount, DWORD dwTime )
{
	for (; 0 < dwCount; )
	{
		// divide and conquer, find half that contains answer
		DWORD dwCount2 = dwCount / 2;
		SQuatPosKey *pMiddle = pFirst;
		pMiddle += dwCount2;

		if ( pMiddle->m_dwTime < dwTime )
			pFirst = ++pMiddle, dwCount -= dwCount2 + 1;
		else
			dwCount = dwCount2;
	}

	return (pFirst);
}

const SMatrixKey* SAnimation::GetMapThisKey ( float fGlobalTime ) const
{
	//float fLerpValue=0.0f;
	//float fTime1=0.0f;
	//float fTime2=0.0f;
	//const SMatrixKey* pMatrixKey2=NULL;
	//const SMatrixKey* pMatrixKey3=NULL;

	//if ( m_pMatrixKeys )
	//{

	//	//	Note : f = fmod ( x, y )  : x = i*y + f ( 나머지 구하는 함수 )
	//	//		에니메이션 루프.
	//	//
	//	float fTime = (float)fmod ( fGlobalTime, static_cast<float>(m_vecMatrixKeys[m_cMatrixKeys-1].dwTime) );

	//	MATRIXKEY_CITER iter3;
	//	if ( fTime==0 )
	//	{
	//		iter3 = m_vecMatrixKeys.begin();
	//	}
	//	else
	//	{
	//		SMatrixKey sKEY;
	//		sKEY.dwTime = DWORD(fTime);

	//		iter3 = std::lower_bound ( m_vecMatrixKeys.begin(), m_vecMatrixKeys.end(), sKEY );
	//		if ( iter3==m_vecMatrixKeys.end() )		iter3 = m_vecMatrixKeys.begin();
	//	}

	//	pMatrixKey3 = &(*iter3);
	//	if ( iter3==m_vecMatrixKeys.begin() )	return pMatrixKey3;

	//	MATRIXKEY_CITER iter2 = iter3--;
	//	pMatrixKey2 = &(*iter2);

	//	fTime1 = (float)pMatrixKey2->dwTime;
	//	fTime2 = (float)pMatrixKey3->dwTime;

	//	//	Note : 두 키 중에 가장 가까운 키를 선택.
	//	//
	//	if ( (fTime2 - fTime1) ==0 )	fLerpValue = 0;
	//	else							fLerpValue =  (fTime-fTime1)  / (fTime2-fTime1);

	//	if ( fLerpValue > 0.5 )			return pMatrixKey3;
	//	else							return pMatrixKey2;
	//}

	return NULL;
}

//	Note : MatrixKey 중에서 현제 시간에 맞는 에니메이션 키를 선택해 준다.
//
UINT SAnimation::GetThisKey ( float fGlobalTime ) const
{
	//// Note : 속도 때문에 이것으로 대처 했다.. 정확하지 않은 데이터가 나올 수도 있다.
	//UINT nKey(0);
	//if( m_pMatrixKeys )
	//{
	//	// 1번당.. 걸리는 시간을 구해야 한다.
	//	DWORD dwTime = m_pMatrixKeys[m_cMatrixKeys-1].dwTime+m_pMatrixKeys[1].dwTime;
	//	float fTime = (float)fmod ( fGlobalTime, static_cast<float>(dwTime) );
	//	float fDiv = (float)dwTime/(m_cMatrixKeys-1);
	//	return fTime/fDiv;

	//	//m_pMatrixKeys[1].fTime

	//	////nKey = (UINT)(fGlobalTime * m_fDivFullTime * m_fMatrixKeys);
	//	//float fTime = (float)fmod ( fGlobalTime, static_cast<float>(m_pMatrixKeys[m_cMatrixKeys-1].dwTime) );
	//	//nKey = (UINT)(fTime * m_fDivFullTime * m_fMatrixKeys);
	//}

	//return nKey;

	if ( m_pMatrixKeys )
	{
		//	Note : f = fmod ( x, y )  : x = i*y + f ( 나머지 구하는 함수 )
		//		에니메이션 루프.
		//
		float fTime = (float)fmod ( fGlobalTime, static_cast<float>(m_pMatrixKeys[m_cMatrixKeys-1].dwTime) );

		SMatrixKey* pFOUND =  Lower_bound ( m_pMatrixKeys, m_cMatrixKeys, (DWORD)fTime );
		if ( !pFOUND )	pFOUND = m_pMatrixKeys + (m_cMatrixKeys-1);

		return (pFOUND-m_pMatrixKeys);
	}

	return 0;

	//UINT iKey = 0;
	//UINT dwp2;
	//UINT dwp3;
	//float fTime1;
	//float fTime2;
	//float fLerpValue;
	//float fTime;

	//if ( m_pMatrixKeys )
	//{
	//	//	Note : f = fmod ( x, y )  : x = i*y + f ( 나머지 구하는 함수 )
	//	//		에니메이션 루프.
	//	//
	//	fTime = (float)fmod ( fGlobalTime, static_cast<float>(m_pMatrixKeys[m_cMatrixKeys-1].dwTime) );

	//	SMatrixKey* pFOUND =  Lower_bound ( m_pMatrixKeys, m_cMatrixKeys, (DWORD)fTime );
	//	if ( !pFOUND )	pFOUND = m_pMatrixKeys + (m_cMatrixKeys-1);

	//	dwp3 = (pFOUND-m_pMatrixKeys);
	//	if ( iKey > 0 )
	//	{
	//		dwp2= iKey - 1;
	//	}
	//	else  // when iKey == 0, then dwp2 == 0
	//	{
	//		dwp2 = iKey;
	//	}

	//	//	Note : 현제 fTime에 들어가는 시간대의 키를 선택.
	//	//
	//	//for ( iKey = 0 ; iKey < m_cMatrixKeys ; iKey++ )
	//	//{
	//	//	if ( (float)m_pMatrixKeys[iKey].dwTime > fTime )
	//	//	{
	//	//		dwp3 = iKey;

	//	//		if ( iKey > 0 )
	//	//		{
	//	//			dwp2= iKey - 1;
	//	//		}
	//	//		else  // when iKey == 0, then dwp2 == 0
	//	//		{
	//	//			dwp2 = iKey;
	//	//		}

	//	//		break;
	//	//	}
	//	//}

	//	fTime1 = (float)m_pMatrixKeys[dwp2].dwTime;
	//	fTime2 = (float)m_pMatrixKeys[dwp3].dwTime;

 //       
	//	//	Note : 두 키 중에 가장 가까운 키를 선택.
	//	//
	//	if ( (fTime2 - fTime1) ==0 )	fLerpValue = 0;
	//	else							fLerpValue =  (fTime-fTime1)  / (fTime2-fTime1);

	//	if ( fLerpValue > 0.5 )			iKey = dwp3;
	//	else							iKey = dwp2;
	//}

	//return iKey;
}

void SAnimation::SetMatrix ( UINT iKey )
{
	//	Note : 4byte * 16 개.. 맞나 ? ㅋ
	memcpy( pBoneToAnimate->matRot, m_pMatrixKeys[iKey].mat, 64 ); 
}


namespace
{
	BOOL ISDIFFERENT ( D3DXMATRIX *pmatA, D3DXMATRIX *pmatB )
	{
		for ( int i=0; i<4; ++i )
		for ( int j=0; j<4; ++j )
		{
			if ( fabs ( pmatA->m[i][j] - pmatB->m[i][j] ) > 0.01f )		return TRUE;
		}

		return FALSE;
	}
};

void SAnimation::SetMix ( float fGlobalTime )
{
	if ( pBoneToAnimate == NULL )	return;

	if ( m_pMatrixKeys )
	{
		//	Note : 에니메이션 키 설정.
		//
		UINT iKey = GetThisKey(fGlobalTime);
		const SMatrixKey* pMatrixKey = &m_pMatrixKeys[iKey];

		//const SMatrixKey* pMatrixKey = GetMapThisKey ( fGlobalTime );

		//	Note : 에니메이션 키 설정.
		if ( pMatrixKey )
		{
			//if ( ISDIFFERENT(&pMatrixKey->mat,&pBoneToAnimate->matRotOrig) )
			{
				D3DXMATRIX matInv;
				D3DXMatrixInverse ( &matInv, NULL, &m_pMatrixKeys[0].mat );
				D3DXMatrixMultiply ( &matInv, &pMatrixKey->mat, &matInv );

				D3DXMatrixMultiply ( &pBoneToAnimate->matRot, &matInv, &pBoneToAnimate->matRot );
			}
		}
	}
	else if( m_pQuatPosKeys )
	{
		//	Note : f = fmod ( x, y )  : x = i*y + f ( 나머지 구하는 함수 )
		//		에니메이션 루프.
		float fTime = (float)fmod ( fGlobalTime, static_cast<float>(m_pQuatPosKeys[m_cQuatPosKeys-1].m_dwTime) );

		SQuatPosKey* pFOUND =  Lower_bound3312( m_pQuatPosKeys, m_cQuatPosKeys, (DWORD)fGlobalTime );
		if ( !pFOUND )	pFOUND = m_pQuatPosKeys + (m_cQuatPosKeys-1);
		DWORD dwKey = pFOUND-m_pQuatPosKeys;
		if( dwKey >= m_cQuatPosKeys )	
		{
			dwKey = m_cQuatPosKeys-1;
		}

		// Note : 없는 애들만 셋팅한다.. MIX 만 하는 것임.
		if( !m_pQuatOrigRot )
		{
			m_pQuatOrigRot = new D3DXQUATERNION[m_cQuatPosKeys];

			D3DXQUATERNION vQuat;
			D3DXQUATERNION vQuatInv;
			for( DWORD i=0; i<m_cQuatPosKeys; ++i )
			{
				DecompressionQuaternion( vQuat, m_pQuatPosKeys[0].m_vQuatComp );
				D3DXQuaternionInverse( &vQuatInv, &vQuat );

				DecompressionQuaternion( vQuat, m_pQuatPosKeys[i].m_vQuatComp );
				D3DXQuaternionMultiply( &m_pQuatOrigRot[i], &vQuat, &vQuatInv );	// 실제 회전이다.
			}
		}

		pBoneToAnimate->m_dwFlag |= USE_ANI_ADD;
		pBoneToAnimate->m_vQuatMIX = m_pQuatOrigRot[dwKey];
	}
}

void SetPosQuat( SQuatPosKey* pQuatPosKeys, DWORD cMatrixKeys, DxBoneTrans* pBoneToAnimate, float fGlobalTime, float fWeight, BOOL bFirst )
{
	if( !pQuatPosKeys )		return;

	//	Note : f = fmod ( x, y )  : x = i*y + f ( 나머지 구하는 함수 )
	//		에니메이션 루프.
	float fTime = (float)fmod ( fGlobalTime, static_cast<float>(pQuatPosKeys[cMatrixKeys-1].m_dwTime) );

	SQuatPosKey* pFOUND =  Lower_bound3312( pQuatPosKeys, cMatrixKeys, (DWORD)fTime );
	if ( !pFOUND )	pFOUND = pQuatPosKeys + (cMatrixKeys-1);
	DWORD dwKey = pFOUND-pQuatPosKeys;
	if( dwKey >= cMatrixKeys )
	{
		dwKey = cMatrixKeys-1;
	}

	// Note : Quaternion의.. 보간.
	
	// Note : Bone에 셋팅.~!
	if( bFirst )
	{
		pBoneToAnimate->m_pQuatPosCUR.m_vPos = pQuatPosKeys[dwKey].m_vPos;
		pBoneToAnimate->m_pQuatPosCUR.m_vScale = pQuatPosKeys[dwKey].m_vScale;

		//pBoneToAnimate->m_pQuatPosPREV.m_vQuat = pQuatPosKeys[dwKey].m_vQuat;
		DecompressionQuaternion( pBoneToAnimate->m_pQuatPosCUR.m_vQuat, pQuatPosKeys[dwKey].m_vQuatComp );
	}
	else
	{
		pBoneToAnimate->m_dwFlag |= USE_ANI_BLENDING;
		pBoneToAnimate->m_pQuatPosPREV.m_vPos = pQuatPosKeys[dwKey].m_vPos;
		pBoneToAnimate->m_pQuatPosPREV.m_vScale = pQuatPosKeys[dwKey].m_vScale;

		//pBoneToAnimate->m_pQuatPosPREV.m_vQuat = pQuatPosKeys[dwKey].m_vQuat;
		DecompressionQuaternion( pBoneToAnimate->m_pQuatPosPREV.m_vQuat, pQuatPosKeys[dwKey].m_vQuatComp );
	}
}

void SAnimation::SetTime ( float fGlobalTime, float fWeight, BOOL bFirst )
{
	UINT iKey;
	UINT dwp2;
	UINT dwp3;
	D3DXMATRIXA16 matResult;
	D3DXMATRIXA16 matTemp;
	float fTime1;
	float fTime2;
	float fLerpValue;
	D3DXVECTOR3 vScale;
	D3DXVECTOR3 vPos;
	D3DXQUATERNION quat;
	BOOL bAnimate = false;
	float fTime;

	if( !pBoneToAnimate )	return;

	if ( m_pMatrixKeys )
	{
		//	Note : 에니메이션 키 설정.
		iKey = GetThisKey ( fGlobalTime );
		SetMatrix ( iKey );

		//	Note : 에니메이션 키 설정.
		//const SMatrixKey* pMatrixKey = GetMapThisKey ( fGlobalTime );
		//if ( pMatrixKey )	SetMatrix ( pMatrixKey );
	}
	else if( m_pQuatPosKeys )
	{
		SetPosQuat( m_pQuatPosKeys, m_cQuatPosKeys, pBoneToAnimate, fGlobalTime, fWeight, bFirst );
	}
	else
	{
		D3DXMatrixIdentity ( &matResult );

		if ( m_pScaleKeys )
		{
			dwp2 = dwp3 = 0;

			fTime = (float)fmod(fGlobalTime, static_cast<float>(m_pScaleKeys[m_cScaleKeys-1].dwTime) );

			for ( iKey = 0 ;iKey < m_cScaleKeys ; iKey++ )
			{
				if ( (float)m_pScaleKeys[iKey].dwTime > fTime )
				{
					dwp3 = iKey;

					if (iKey > 0)
					{
						dwp2= iKey - 1;
					}
					else  // when iKey == 0, then dwp2 == 0
					{
						dwp2 = iKey;
					}

					break;
				}
			}
            
			fTime1 = (float)m_pScaleKeys[dwp2].dwTime;
			fTime2 = (float)m_pScaleKeys[dwp3].dwTime;

			if ( (fTime2 - fTime1) ==0 )
				fLerpValue = 0;
			else
				fLerpValue =  (fTime - fTime1)  / (fTime2 - fTime1);

			//	Note : 선형 보간.
			//
			D3DXVec3Lerp ( &vScale,
					&m_pScaleKeys[dwp2].vScale,
					&m_pScaleKeys[dwp3].vScale,
					fLerpValue );

			D3DXMatrixScaling ( &matTemp, vScale.x, vScale.y, vScale.z );
			D3DXMatrixMultiply ( &matResult, &matResult, &matTemp );

			bAnimate = true;
		}

		// check rot keys
		if ( m_pRotateKeys )
		{
			int i1 = 0;
			int i2 = 0;

			fTime = (float)fmod ( fGlobalTime, static_cast<float>(m_pRotateKeys[m_cRotateKeys-1].dwTime) );

			for ( iKey = 0 ;iKey < m_cRotateKeys ; iKey++ )
			{
				if ( (float)m_pRotateKeys[iKey].dwTime > fTime )
				{
					i1 = (iKey > 0) ? iKey - 1 : 0;
					i2 = iKey;
					break;
				}
			}

			fTime1 = (float)m_pRotateKeys[i1].dwTime;
			fTime2 = (float)m_pRotateKeys[i2].dwTime;

			if ( (fTime2 - fTime1) == 0 )
				fLerpValue = 0;
			else
				fLerpValue =  (fTime - fTime1)  / (fTime2 - fTime1);

#define USE_SQUAD
#ifdef USE_SQUAD
			int i0 = i1 - 1;
			int i3 = i2 + 1;

			if ( i0 < 0 )
				i0 += m_cRotateKeys;

			if ( i3 >= (INT) m_cRotateKeys )
				i3 -= m_cRotateKeys;

			D3DXQUATERNION qA, qB, qC;
			D3DXQuaternionSquadSetup ( &qA, &qB, &qC,
				&m_pRotateKeys[i0].quatRotate, &m_pRotateKeys[i1].quatRotate, 
				&m_pRotateKeys[i2].quatRotate, &m_pRotateKeys[i3].quatRotate );

			D3DXQuaternionSquad ( &quat, &m_pRotateKeys[i1].quatRotate, &qA, &qB, &qC, fLerpValue );
#else
			D3DXQuaternionSlerp ( &quat, &m_pRotateKeys[i1].quatRotate, &m_pRotateKeys[i2].quatRotate, fLerpValue );
#endif

			quat.w = -quat.w;
			D3DXMatrixRotationQuaternion ( &matTemp, &quat );
			D3DXMatrixMultiply ( &matResult, &matResult, &matTemp );

			bAnimate = true;
		}

		if ( m_pPositionKeys )
		{
			dwp2=dwp3=0;

			fTime = (float)fmod ( fGlobalTime, static_cast<float>(m_pPositionKeys[m_cPositionKeys-1].dwTime) );

			for ( iKey = 0 ;iKey < m_cPositionKeys ; iKey++ )
			{
				if ( (float)m_pPositionKeys[iKey].dwTime > fTime )
				{
					dwp3 = iKey;

					if (iKey > 0)
					{
						dwp2= iKey - 1;
					}
					else  // when iKey == 0, then dwp2 == 0
					{
						dwp2 = iKey;
					}

					break;
				}
			}
            
			fTime1 = (float)m_pPositionKeys[dwp2].dwTime;
			fTime2 = (float)m_pPositionKeys[dwp3].dwTime;

			if ( (fTime2 - fTime1) ==0 )
				fLerpValue = 0;
			else
				fLerpValue =  (fTime - fTime1)  / (fTime2 - fTime1);


			D3DXVec3Lerp ( (D3DXVECTOR3*)&vPos,
					&m_pPositionKeys[dwp2].vPos,
					&m_pPositionKeys[dwp3].vPos,
					fLerpValue );

			D3DXMatrixTranslation ( &matTemp, vPos.x, vPos.y, vPos.z );

			D3DXMatrixMultiply ( &matResult, &matResult, &matTemp );
			bAnimate = true;
		}
		else
		{
			D3DXMatrixTranslation ( &matTemp, pBoneToAnimate->matRotOrig._41, pBoneToAnimate->matRotOrig._42, pBoneToAnimate->matRotOrig._43 );

			D3DXMatrixMultiply ( &matResult, &matResult, &matTemp );
		}

		if (bAnimate)
		{
			pBoneToAnimate->matRot = matResult;
		}
	}
}


SAnimContainer::SAnimContainer() :
	m_dwRefCount(0),
	m_pSkeleton(NULL),

	m_bLOAD(false),
	m_bVALID(false)
{
}

SAnimContainer::~SAnimContainer()
{
	std::for_each( m_listAnimation.begin(), m_listAnimation.end(), std_afunc::DeleteObject() );
	m_listAnimation.clear();

	std::for_each( m_listAniUPBODY.begin(), m_listAniUPBODY.end(), std_afunc::DeleteObject() );
	m_listAniUPBODY.clear();
}

//	Note : xFile에서 에니메이션 데이터를 로딩.
//
HRESULT SAnimContainer::CreateAnimationData ( SANIMCONINFO &sAnimInfo, LPDIRECT3DDEVICEQ pd3dDevice, bool bREPRESH /*=false*/ )
{
	bool bTHREAD = true;

	HRESULT hr = S_OK;
	SANIMCONINFO::operator = ( sAnimInfo );

	if ( !bREPRESH && (m_dwFlag&ACF_NEWINFO)==NULL )
	{
		if ( bTHREAD && !(m_MainType==AN_GUARD_N||m_MainType==AN_PLACID) )
		{
			//	스레드를 사용하여 나중에 필요시에 읽음.
			m_bLOAD = false;
			m_bVALID = false;
			
			return S_OK;
		}
		else
		{
			m_bLOAD = true;
			m_bVALID = true;

			CString strBinFile;
			STRUTIL::ChangeExt ( m_szName, _T(".x"), strBinFile, _T(".bin") );

			TSTRING strPath;
			strPath += DxSkinAniMan::GetInstance().GetPath ();
			strPath += strBinFile.GetString();

			hr = LoadAnimFromFile ( strPath );
			if ( SUCCEEDED(hr) )	return hr;
		}

		return E_FAIL;
	}

	//	x 파일에서 직접 읽어오는 경우, 스레드 사용하지 않음.
	m_bLOAD = true;
	m_bVALID = true;

	std::for_each( m_listAnimation.begin(), m_listAnimation.end(), std_afunc::DeleteObject() );
	m_listAnimation.clear();

	std::for_each( m_listAniUPBODY.begin(), m_listAniUPBODY.end(), std_afunc::DeleteObject() );
	m_listAniUPBODY.clear();

	LPD3DXFILE pxofapi = NULL;
	LPD3DXFILEENUMOBJECT pxofenum = NULL;
	LPD3DXFILEDATA pxofobjCur = NULL;
	int cchFileName;

	m_pSkeleton = DxBoneCollector::GetInstance().Load ( m_szSkeletion, pd3dDevice );
	if ( !m_pSkeleton )	return E_FAIL;

	//	Note : xFile 열기.
	//
	cchFileName = strlen(m_szName);
	if (cchFileName < 2)
	{
		hr = E_FAIL;
		goto e_Exit;
	}
    
	//	xFile 개체를 만듬.
	hr = D3DXFileCreate(&pxofapi);
	if (FAILED(hr))	goto e_Exit;
    
    //	xFile 템플리트 등록.
	hr = pxofapi->RegisterTemplates((LPVOID)D3DRM_XTEMPLATES,
		D3DRM_XTEMPLATE_BYTES);
	if (FAILED(hr))
		goto e_Exit;
    

	TCHAR szPath[MAX_PATH];
	StringCchCopy( szPath, MAX_PATH, DxSkinAniMan::GetInstance().GetPath () );
	StringCchCat( szPath, MAX_PATH, m_szName );

    //	실제 xFile을 열음.
	hr = pxofapi->CreateEnumObject((LPVOID)szPath,
		D3DXF_FILELOAD_FROMFILE,
		&pxofenum);
	if (FAILED(hr))	goto e_Exit;

	//	Note : 최상위 오브젝트를 읽어옴.
	//
	SIZE_T childCount;
		hr = pxofenum->GetChildren(&childCount);
		if (FAILED(hr)) goto e_Exit;
		for (SIZE_T childIndex = 0; childIndex < childCount; ++childIndex)
		{
			hr = pxofenum->GetChild(childIndex, &pxofobjCur);
			if (FAILED(hr)) goto e_Exit;
		GUID type;

		hr = pxofobjCur->GetType(&type);
		if (FAILED(hr))	goto e_Exit;

		//	Note : 에니메이션 오브젝트.
		//
		if ( type == TID_D3DRMAnimationSet )
		{
			hr = LoadAnimationSet ( pxofobjCur );
		}
		else if ( type == TID_D3DRMAnimation )
		{
			hr = LoadAnimation ( pxofobjCur );
		}

		GXRELEASE(pxofobjCur);
        
		if (FAILED(hr))	goto e_Exit;
	}


	if ( m_dwFlag & ACF_NEWINFO )
	{
		m_dwFlag &= ~ACF_NEWINFO;
	}

	SaveToFile ();

e_Exit:
    GXRELEASE(pxofobjCur);
    GXRELEASE(pxofenum);
    GXRELEASE(pxofapi);
    
    return hr;
}

//	Note : 에니메이션을 읽어옴.
//
//
HRESULT SAnimContainer::LoadAnimation ( LPD3DXFILEDATA pxofobjCur )
{
	HRESULT hr = S_OK;
	const SRotateKeyXFile *pFileRotateKey;
	const SScaleKeyXFile *pFileScaleKey;
	const SPositionKeyXFile *pFilePosKey;
	const SMatrixKeyXFile *pFileMatrixKey;
	SAnimation *pAnimationCur;
	LPD3DXFILEDATA pxofobjChild = NULL;
	LPD3DXFILEDATA pxofChild = NULL;
	LPD3DXFILEDATA pxofobjChildRef = NULL;
	GUID type;
	const BYTE* pData;
	DWORD dwKeyType;
	DWORD cKeys;
	DWORD iKey;
	SIZE_T cchName;
	TCHAR *szBoneName;
    
	//	Note : 새로운 Animation 만듬.
	//
	pAnimationCur = new SAnimation();
	if (pAnimationCur == NULL)
	{
		hr = E_OUTOFMEMORY;
		goto e_Exit;
	}
    
	//	Note : 순차적으로 탐색하면서 에니메이션을 읽어온다.
	//		QueryInterface()를 사용하여 오브젝트의 타입을 확인함.
	//
	SIZE_T childCount;
	hr = pxofobjCur->GetChildren(&childCount);
	if (FAILED(hr)) goto e_Exit;
	for (SIZE_T childIndex = 0; childIndex < childCount; ++childIndex)
	{
		hr = pxofobjCur->GetChild(childIndex, &pxofChild);
		if (FAILED(hr)) goto e_Exit;
        //	Note : Object가 "FileDataReference"일때.
		//
		hr = pxofChild->IsReference() ? pxofChild->QueryInterface(IID_ID3DXFileData, (LPVOID *)&pxofobjChildRef) : E_NOINTERFACE;
		if (SUCCEEDED(hr))
		{
			hr = pxofobjChildRef->QueryInterface(IID_ID3DXFileData, (LPVOID *)&pxofobjChild);
			if (SUCCEEDED(hr))
			{
				hr = pxofobjChild->GetType(&type);
				if (FAILED(hr))
					goto e_Exit;
                
				//	Note : 에니에이션에 연결된 프레임을 지정.
				//
				if ( TID_D3DRMFrame == type )
				{
					if ( pAnimationCur->pBoneToAnimate != NULL )
					{
						hr = E_INVALIDARG;
						goto e_Exit;
					}
                    
					//	Note : 연결된 프레임의 이름을 가져옴.
					//
					hr = pxofobjChild->GetName ( NULL, &cchName );
					if (FAILED(hr))
						goto e_Exit;
                    
					if (cchName == 0)
					{
						hr = E_INVALIDARG;
						goto e_Exit;
					}
                    
					szBoneName = (TCHAR*)_alloca(cchName);
					if (szBoneName == NULL)
					{
						hr = E_OUTOFMEMORY;
						goto e_Exit;
					}
                    
					hr = pxofobjChild->GetName ( szBoneName, &cchName );
					if (FAILED(hr))
						goto e_Exit;
                    
					//	NEED : 연결된 "BONE" 을 지정.
					//
					pAnimationCur->pBoneToAnimate = m_pSkeleton->FindBone ( szBoneName );
					if ( !pAnimationCur->pBoneToAnimate )
					{
						hr = E_INVALIDARG;
						goto e_Exit;
					}

					//	Note : 연결된 "BONE" 이름 저장.
					//
					pAnimationCur->m_strBone = szBoneName;
				}
                
				GXRELEASE(pxofobjChild);

			}	//	Resolve()
            
			GXRELEASE(pxofobjChildRef);

		}	// IID_IDirectXFileDataReference ?
		else
		{
            //	Note : Object가 "FileData"일 경우.
			//
			hr = pxofChild->QueryInterface(IID_ID3DXFileData,
				(LPVOID *)&pxofobjChild);
			if (SUCCEEDED(hr))
			{
				hr = pxofobjChild->GetType(&type);
				if (FAILED(hr))
				{
					goto e_Exit;
				}
                
				if ( TID_D3DRMAnimationKey == type )
				{
					D3DXFileDataLock keyData(pxofobjChild);
					hr = keyData.Result();
					if (SUCCEEDED(hr) && keyData.Size() < 2 * sizeof(DWORD)) hr = E_FAIL;
					pData = static_cast<const BYTE*>(keyData.Bytes());
					if (FAILED(hr))
					{
						goto e_Exit;
					}
                    
					dwKeyType = ((const DWORD*)pData)[0];
					cKeys = ((const DWORD*)pData)[1];
					SIZE_T recordSize = 0;
					switch (dwKeyType) {
					case 0: recordSize = sizeof(SRotateKeyXFile); break;
					case 1: recordSize = sizeof(SScaleKeyXFile); break;
					case 2: recordSize = sizeof(SPositionKeyXFile); break;
					case 4: recordSize = sizeof(SMatrixKeyXFile); break;
					default: hr = E_INVALIDARG; goto e_Exit;
					}
					if (!cKeys || cKeys > (keyData.Size() - 2 * sizeof(DWORD)) / recordSize) { hr = E_FAIL; goto e_Exit; }

					DWORD dwEndTime = 0;
					DWORD dwUnitKey = UINT_MAX;
					
					//	Note : 쿼터니언 회전 키.
					//
					if ( dwKeyType == 0 )
					{
						if ( pAnimationCur->m_pRotateKeys != NULL )
						{
							hr = E_INVALIDARG;
							goto e_Exit;
						}
                        
						//	Note : 회전키 생성.
						//
						pAnimationCur->m_pRotateKeys = new SRotateKey[cKeys];
						if ( pAnimationCur->m_pRotateKeys == NULL )
						{
							hr = E_OUTOFMEMORY;
							goto e_Exit;
						}
                        
						//	회전키의 갯수.
                        pAnimationCur->m_cRotateKeys = cKeys;
                        
						//	NOTE : 쿼터니언 값.
						//
                        pFileRotateKey =  (const SRotateKeyXFile*)(pData + (sizeof(DWORD) * 2));
                        for (iKey = 0;iKey < cKeys; iKey++)
                        {
							//	현제 키의 시간.
                            pAnimationCur->m_pRotateKeys[iKey].dwTime = pFileRotateKey->dwTime;

                            pAnimationCur->m_pRotateKeys[iKey].quatRotate.x = pFileRotateKey->x;
                            pAnimationCur->m_pRotateKeys[iKey].quatRotate.y = pFileRotateKey->y;
                            pAnimationCur->m_pRotateKeys[iKey].quatRotate.z = pFileRotateKey->z;
                            pAnimationCur->m_pRotateKeys[iKey].quatRotate.w = pFileRotateKey->w;
                            
							if ( iKey!=0 )
							{
								DWORD dxTime = pAnimationCur->m_pRotateKeys[iKey].dwTime - pAnimationCur->m_pRotateKeys[iKey-1].dwTime;
								if (  dxTime < dwUnitKey )
									dwUnitKey = dxTime;
							}

                            pFileRotateKey += 1;
                        }

						dwEndTime = pAnimationCur->m_pRotateKeys[cKeys-1].dwTime;
                    }
					//	Note : 스케일 키.
					//
                    else if (dwKeyType == 1)
                    {
                        if (pAnimationCur->m_pScaleKeys != NULL)
                        {
                            hr = E_INVALIDARG;
                            goto e_Exit;
                        }
                
						//	Note : 스케일키 생성.
						//
                        pAnimationCur->m_pScaleKeys = new SScaleKey[cKeys];
                        if (pAnimationCur->m_pScaleKeys == NULL)
                        {
                            hr = E_OUTOFMEMORY;
                            goto e_Exit;
                        }
                        
						//	스케일키 갯수.
                        pAnimationCur->m_cScaleKeys = cKeys;
                        
						//	Note : 스케일키 값.
						//
                        pFileScaleKey =  (const SScaleKeyXFile*)(pData + (sizeof(DWORD) * 2));
                        for (iKey = 0;iKey < cKeys; iKey++)
                        {
							//	현제 키의 시간.
                            pAnimationCur->m_pScaleKeys[iKey].dwTime = pFileScaleKey->dwTime;
                            
							pAnimationCur->m_pScaleKeys[iKey].vScale = pFileScaleKey->vScale;

							if ( iKey!=0 )
							{
								DWORD dxTime = pAnimationCur->m_pScaleKeys[iKey].dwTime - pAnimationCur->m_pScaleKeys[iKey-1].dwTime;
								if (  dxTime < dwUnitKey )
									dwUnitKey = dxTime;
							}
                            
                            pFileScaleKey += 1;
                        }

						dwEndTime = pAnimationCur->m_pScaleKeys[cKeys-1].dwTime;
                    }
					//	Note : 이동 키.
					//
                    else if (dwKeyType == 2)
                    {
                        if (pAnimationCur->m_pPositionKeys != NULL)
                        {
                            hr = E_INVALIDARG;
                            goto e_Exit;
                        }
                        
						//	Note : 이동 키 생성.
						//
                        pAnimationCur->m_pPositionKeys = new SPositionKey[cKeys];
                        if (pAnimationCur->m_pPositionKeys == NULL)
                        {
                            hr = E_OUTOFMEMORY;
                            goto e_Exit;
                        }
                        
						//	이동키 갯수.
                        pAnimationCur->m_cPositionKeys = cKeys;
                        
						//	Note : 이동키 값.
						//
                        pFilePosKey =  (const SPositionKeyXFile*)(pData + (sizeof(DWORD) * 2));
                        for (iKey = 0;iKey < cKeys; iKey++)
                        {
							//	현제 키의 시간.
                            pAnimationCur->m_pPositionKeys[iKey].dwTime = pFilePosKey->dwTime;
                            
							pAnimationCur->m_pPositionKeys[iKey].vPos = pFilePosKey->vPos;

							if ( iKey!=0 )
							{
								DWORD dxTime = pAnimationCur->m_pPositionKeys[iKey].dwTime - pAnimationCur->m_pPositionKeys[iKey-1].dwTime;
								if (  dxTime < dwUnitKey )
									dwUnitKey = dxTime;
							}
                            
                            pFilePosKey += 1;
                        }

						dwEndTime = pAnimationCur->m_pPositionKeys[cKeys-1].dwTime;
                    }
					//	Note : 트렌스폼 키.
					//
                    else if (dwKeyType == 4)
                    {
						if ( pAnimationCur->m_pMatrixKeys!=NULL )
                        {
                            hr = E_INVALIDARG;
                            goto e_Exit;
                        }
                        
						//	Note : 트렌스폼 키 생성.
						//
						pAnimationCur->m_pMatrixKeys = new SMatrixKey[cKeys];
						if (pAnimationCur->m_pMatrixKeys == NULL)
						{
							hr = E_OUTOFMEMORY;
							goto e_Exit;
						}

						//	트렌스폼 키 갯수.
                        pAnimationCur->m_cMatrixKeys = cKeys;
                        
						//	Note : 트렌스폼 키 값.
						//
                        pFileMatrixKey =  (const SMatrixKeyXFile*)(pData + (sizeof(DWORD) * 2));
                        for (iKey = 0;iKey < cKeys; iKey++)
                        {
							//	현제 프레임의 시간.
                            pAnimationCur->m_pMatrixKeys[iKey].dwTime = pFileMatrixKey->dwTime;
                            
							pAnimationCur->m_pMatrixKeys[iKey].mat = pFileMatrixKey->mat;
                            
							if ( iKey!=0 )
							{
								DWORD dwTime = pAnimationCur->m_pMatrixKeys[iKey].dwTime - pAnimationCur->m_pMatrixKeys[iKey-1].dwTime;
								if (  dwTime < dwUnitKey )
									dwUnitKey = dwTime;
							}

                            pFileMatrixKey += 1;
                        }

						// Optimize 
						pAnimationCur->m_fDivFullTime = 1.f/pAnimationCur->m_pMatrixKeys[cKeys-1].dwTime;
						pAnimationCur->m_fMatrixKeys = (float)pAnimationCur->m_cMatrixKeys;

						dwEndTime = pAnimationCur->m_pMatrixKeys[cKeys-1].dwTime;

						// Convert Quaternion
						pAnimationCur->ConvertMatToQuat();
                    }
                    else
                    {
                        hr = E_INVALIDARG;
                        goto e_Exit;
                    }
					
					m_dwETimeOrig = dwEndTime;
					m_UNITTIME = dwUnitKey;

					if ( m_dwFlag&ACF_NEWINFO || m_dwETime>m_dwETimeOrig )
					{
						m_dwETime = m_dwETimeOrig;
						if ( m_dwSTime > m_dwETime )	m_dwSTime = m_dwETime;
					}
                }
                
                GXRELEASE(pxofobjChild);
            }
        }
        
        GXRELEASE(pxofChild);
    }

	//	Note : 에니메이션 리스트에 등록.
	if (!pAnimationCur->pBoneToAnimate) { hr = E_INVALIDARG; goto e_Exit; }
	switch( pAnimationCur->pBoneToAnimate->m_emBody )
	{
	case EMBODY_DEFAULT:
		m_listAnimation.push_back ( pAnimationCur );
		break;
	case EMBODY_UPBODY:
		m_listAniUPBODY.push_back ( pAnimationCur );
		break;
	};	
    
e_Exit:
    GXRELEASE(pxofobjChild);
    GXRELEASE(pxofChild);
    GXRELEASE(pxofobjChildRef);
    if (FAILED(hr)) delete pAnimationCur;
    return hr;
}

//	Note : AnimationSet 를 읽어와 구성함.
//
HRESULT SAnimContainer::LoadAnimationSet ( LPD3DXFILEDATA pxofobjCur )
{
    GUID type;
    HRESULT hr = S_OK;
    LPD3DXFILEDATA pxofobjChild = NULL;
    LPD3DXFILEDATA pxofChild = NULL;
    
   
	//	Note : 순차적으로 탐색하면서 에니메이션을 읽어온다.
	//		QueryInterface()를 사용하여 오브젝트의 타입을 확인함.
	//
    SIZE_T childCount;
	hr = pxofobjCur->GetChildren(&childCount);
	if (FAILED(hr)) goto e_Exit;
	for (SIZE_T childIndex = 0; childIndex < childCount; ++childIndex)
	{
		hr = pxofobjCur->GetChild(childIndex, &pxofChild);
		if (FAILED(hr)) goto e_Exit;
        // Query the child for it's FileData
        hr = pxofChild->QueryInterface ( IID_ID3DXFileData, (LPVOID *)&pxofobjChild );
        
		if (SUCCEEDED(hr))
        {
            hr = pxofobjChild->GetType(&type);
            if (FAILED(hr))
                goto e_Exit;
            
            if( TID_D3DRMAnimation == type )
            {
                hr = LoadAnimation ( pxofobjChild );
                if (FAILED(hr))
                    goto e_Exit;
            }
            
            GXRELEASE(pxofobjChild);
        }
        
        GXRELEASE(pxofChild);
    }
    
e_Exit:
    GXRELEASE(pxofobjChild);
    GXRELEASE(pxofChild);
    return hr;
}

BOOL SAnimContainer::IsValidateANI()
{
	if ( !m_pSkeleton )		return FALSE;

	if ( !m_bLOAD )		// 로드 요청을 안 했다면 요청을 한다.
	{
		m_bLOAD = true;
		DxSkinAniMan::GetInstance().AddBinFIleLoad ( m_szName, m_pSkeleton );
		return FALSE;
	}

	if( m_bVALID )	return TRUE;
	else			return FALSE;
}

bool SAnimContainer::UpdateTime ( float fCurTime, float fWeight, BOOL bFirst, EMBODY emBody )
{
	if ( !m_pSkeleton )		return false;

	if ( !m_bLOAD )
	{
		//	로드 요청.
		m_bLOAD = true;
		DxSkinAniMan::GetInstance().AddBinFIleLoad ( m_szName, m_pSkeleton );
		return false;
	}

	if ( m_bVALID )
	{
		//std::for_each(m_listAnimation.begin(),m_listAnimation.end(),std::bind2nd(std::mem_fun(&SAnimation::SetTime),fCurTime,fWeight,bFirst));

		SANILIST_ITER iter;
		switch( emBody )
		{
		case EMBODY_DEFAULT:
			iter = m_listAniUPBODY.begin();
			for( ; iter!=m_listAniUPBODY.end(); ++iter )
			{
				(*iter)->SetTime( fCurTime, fWeight, bFirst );
			}

			iter = m_listAnimation.begin();
			for( ; iter!=m_listAnimation.end(); ++iter )
			{
				(*iter)->SetTime( fCurTime, fWeight, bFirst );
			}

			break;

		case EMBODY_UPBODY:
			iter = m_listAniUPBODY.begin();
			for( ; iter!=m_listAniUPBODY.end(); ++iter )
			{
				(*iter)->SetTime( fCurTime, fWeight, bFirst );
			}
			break;

		case EMBODY_DOWNBODY:
			iter = m_listAnimation.begin();
			for( ; iter!=m_listAnimation.end(); ++iter )
			{
				(*iter)->SetTime( fCurTime, fWeight, bFirst );
			}
			break;
		};
		
		return true;
	}

	return false;
}

bool SAnimContainer::UpdateMix ( float fCurMixTime )
{
	if ( !m_pSkeleton )		return false;

	if ( !m_bLOAD )
	{
		//	로드 요청.
		m_bLOAD = true;
		DxSkinAniMan::GetInstance().AddBinFIleLoad ( m_szName, m_pSkeleton );
		return false;
	}

	if ( m_bVALID )
	{
		std::for_each(m_listAniUPBODY.begin(),m_listAniUPBODY.end(),std::bind2nd(std::mem_fun(&SAnimation::SetMix),fCurMixTime));
		std::for_each(m_listAnimation.begin(),m_listAnimation.end(),std::bind2nd(std::mem_fun(&SAnimation::SetMix),fCurMixTime));

		//SANILIST_ITER iter = m_listAnimation.begin();
		//for( ; iter!=m_listAnimation.end(); ++iter )
		//{
		//	(*iter)->SetTime( fCurTime, fWeight, bFirst );
		//}
		return true;
	}

	return false;
}

void SAnimContainer::UpdateBoneScale( float fWeight, BOOL bFirst, float fTime )
{
	m_pAniScale->UpdateBoneScale( m_pSkeleton, fWeight, bFirst, fTime, (float)m_dwSTime, (float)m_dwETime, (float)m_UNITTIME );
}

void SAnimation::ConvertMatToQuat()
{
#ifdef USE_ANI_QUATERNION

	D3DXQUATERNION	vQuat;

	if( !m_pQuatPosKeys && m_pMatrixKeys )
	{
		m_cQuatPosKeys = m_cMatrixKeys;
		m_pQuatPosKeys = new SQuatPosKey[m_cQuatPosKeys];
		for( DWORD i=0; i<m_cQuatPosKeys; ++i )
		{
			m_pQuatPosKeys[i].m_dwTime = m_pMatrixKeys[i].dwTime;

			D3DXMatrixToSQT( m_pQuatPosKeys[i].m_vScale, vQuat, m_pQuatPosKeys[i].m_vPos, m_pMatrixKeys[i].mat );

			CompressionQuaternion( m_pQuatPosKeys[i].m_vQuatComp, vQuat );	// 사원수 압축
		}

		// Note : Matrix는 사용하지 않을 것이다. 데이터의 용량과도 상관이 있다.
		m_cMatrixKeys = 0L;
		SAFE_DELETE_ARRAY( m_pMatrixKeys );
	}

#endif
}

HRESULT SAnimContainer::SetInfo ( SANIMCONINFO &sAnimInfo, LPDIRECT3DDEVICEQ pd3dDevice )
{
	//	Note : INFO 저장.
	SANIMCONINFO::operator = ( sAnimInfo );

	m_pSkeleton = DxBoneCollector::GetInstance().Load ( m_szSkeletion, pd3dDevice );
	if ( !m_pSkeleton )	return E_FAIL;

	return S_OK;
}

void SAnimContainer::SetAnimFromList ( SANILIST &listANI, SANILIST &listANIUPBODY )
{
	//	종전 정보 삭제.
	std::for_each(m_listAnimation.begin(),m_listAnimation.end(),std_afunc::DeleteObject());
	std::for_each(m_listAniUPBODY.begin(),m_listAniUPBODY.end(),std_afunc::DeleteObject());
	m_listAniUPBODY.clear();

	//	로드한 값을 설정.
	m_listAnimation = listANI;
	m_listAniUPBODY = listANIUPBODY;
	
	//	data 유효성 on.
	m_bVALID = true;
}
