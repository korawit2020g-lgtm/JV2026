//
//	DXMATERIAL_CHAR_EFF 이 변화하면서 0x105 버전으로 변화 하였다.
//
#include "stdafx.h"
#include "../../DxCommon/DxItemGlowCapture.h"
#include "../../DxCommon/DxGlowMan.h"
#include "../../DxCommon/DxSurfaceTex.h"

#include "../../Common/SerialFile.h"
#include "../../DxCommon/DxCubeMap.h"
#include "../../DxCommon/DxLightMan.h"
#include "../../DxCommon/DxViewPort.h"

#include "../DxEffectMan.h"
#include "../Single/DxEffSingle.h"
#include "../Single/DxEffSinglePropGMan.h"

#include "../../Meshs/DxCharPart.h"
#include "../../Meshs/DxSkinPieceContainer.h"

#include "./DxEffCharSpecular2.h"
#include "../../Meshs/DxMaterialFile.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

extern BOOL			g_bCHAR_EDIT_RUN;
extern int			g_nITEMLEVEL;

DWORD		DxEffCharSpecular2::TYPEID			= EMEFFCHAR_SPECULAR2;
DWORD		DxEffCharSpecular2::VERSION			= 0x0200;
char		DxEffCharSpecular2::NAME[MAX_PATH]	= "DxEffCharSpecular2";

LPDIRECT3DSTATEBLOCK9		DxEffCharSpecular2::m_pSavedStateBlock	= NULL;
LPDIRECT3DSTATEBLOCK9		DxEffCharSpecular2::m_pEffectStateBlock	= NULL;
LPDIRECT3DSTATEBLOCK9		DxEffCharSpecular2::m_pSavedCubeSB		= NULL;
LPDIRECT3DSTATEBLOCK9		DxEffCharSpecular2::m_pDrawCubeSB		= NULL;

DxEffCharSpecular2::DxEffCharSpecular2(void) :
	DxEffChar(),
	m_pSkinMesh(NULL),
	m_pmcMesh(NULL),
	m_dwTempMaterials(0L),
	m_pMaterials(NULL),
	m_pTempMaterials(NULL),
	m_dwMipMapCount(0),
	m_pCubeTex( NULL )
{
	// The property is stored in an anonymous union, so its default constructor
	// is not guaranteed to run. Initialise the fields used by old CPS versions.
	m_dwFlag = 0;
	m_cSpecular = D3DXCOLOR(0.8f, 0.8f, 0.8f, 1.0f);
	m_dwMaterials = 0;
	m_dwColorOP = D3DTOP_MODULATE;
	m_bCubeTexture = FALSE;
	SecureZeroMemory(m_szCubeTexture, sizeof(m_szCubeTexture));
	StringCchCopy(m_szCubeTexture, MAX_PATH, "LobbyCube.dds");
}

DxEffCharSpecular2::~DxEffCharSpecular2(void)
{
	m_dwMaterials = 0L;
	m_dwTempMaterials = 0L;

	SAFE_DELETE_ARRAY ( m_pMaterials );
	SAFE_DELETE_ARRAY ( m_pTempMaterials );
}

DxEffChar* DxEffCharSpecular2::CloneInstance ( LPDIRECT3DDEVICEQ pd3dDevice, DxCharPart* pCharPart, DxSkinPiece* pSkinPiece )
{
	HRESULT hr;
	DxEffCharSpecular2 *pEffChar = new DxEffCharSpecular2;
	pEffChar->SetLinkObj ( pCharPart, pSkinPiece );
	pEffChar->SetProperty ( &m_Property );
	pEffChar->SetMaterials ( pd3dDevice, m_dwMaterials, m_pMaterials );

	hr = pEffChar->Create ( pd3dDevice );
	if ( FAILED(hr) )
	{
		SAFE_DELETE(pEffChar);
		return NULL;
	}

	return pEffChar;
}

void DxEffCharSpecular2::SetMaterials ( LPDIRECT3DDEVICEQ pd3dDevice, DWORD dwMaterials, DXMATERIAL_CHAR_EFF* pMaterials )
{
	SAFE_DELETE_ARRAY ( m_pMaterials );
	m_pMaterials = new DXMATERIAL_CHAR_EFF[dwMaterials];
	m_dwMaterials = dwMaterials;

	for ( DWORD i=0; i<dwMaterials; i++ )
	{
		m_pMaterials[i].bEffUse	= pMaterials[i].bEffUse;
		m_pMaterials[i].d3dMaterial = pMaterials[i].d3dMaterial;
		StringCchCopy( m_pMaterials[i].szTexture,	MAX_PATH, pMaterials[i].szTexture );
		StringCchCopy( m_pMaterials[i].szEffTex,	MAX_PATH, pMaterials[i].szEffTex );

		if ( strlen(m_pMaterials[i].szEffTex) )
		{
			TextureManager::LoadTexture ( m_pMaterials[i].szEffTex, pd3dDevice, m_pMaterials[i].pEffTex, 0, m_dwMipMapCount, TRUE );
		}
	}
}

HRESULT DxEffCharSpecular2::StaticCreateDevice ( LPDIRECT3DDEVICEQ pd3dDevice )
{
	return S_OK;
}

HRESULT DxEffCharSpecular2::StaticResetDevice ( LPDIRECT3DDEVICEQ pd3dDevice )
{
	D3DCAPSQ d3dCaps;
	pd3dDevice->GetDeviceCaps ( &d3dCaps );

	float fBias = -0.0002f;

	for( UINT which=0; which<2; which++ )
	{
		pd3dDevice->BeginStateBlock();

		//	Note : SetRenderState() 선언
		pd3dDevice->SetRenderState ( D3DRS_DEPTHBIAS,			*((DWORD*)&fBias) );
		pd3dDevice->SetRenderState ( D3DRS_ZWRITEENABLE,		FALSE );
		pd3dDevice->SetRenderState ( D3DRS_ALPHABLENDENABLE,	TRUE );
		pd3dDevice->SetRenderState ( D3DRS_FOGENABLE,			FALSE );

		pd3dDevice->SetRenderState ( D3DRS_SRCBLEND,			D3DBLEND_SRCALPHA );
		pd3dDevice->SetRenderState ( D3DRS_DESTBLEND,			D3DBLEND_ONE );

		if( d3dCaps.AlphaCmpCaps & D3DPCMPCAPS_GREATEREQUAL )
		{
			pd3dDevice->SetRenderState( D3DRS_ALPHATESTENABLE,	TRUE );
			pd3dDevice->SetRenderState( D3DRS_ALPHAREF,			0x01 );
			pd3dDevice->SetRenderState( D3DRS_ALPHAFUNC,		D3DCMP_GREATEREQUAL );
		}

		//	Note : SetTextureStageState() 선언
		pd3dDevice->SetTextureStageState ( 0, D3DTSS_COLORARG2,	D3DTA_SPECULAR );
		pd3dDevice->SetTextureStageState ( 0, D3DTSS_COLOROP,	D3DTOP_SELECTARG2 );

		pd3dDevice->SetTextureStageState ( 0, D3DTSS_ALPHAARG1,	D3DTA_TEXTURE );
		pd3dDevice->SetTextureStageState ( 0, D3DTSS_ALPHAARG2,	D3DTA_TFACTOR );
		pd3dDevice->SetTextureStageState ( 0, D3DTSS_ALPHAOP,	D3DTOP_MODULATE );

		if( which==0 )	pd3dDevice->EndStateBlock( &m_pSavedStateBlock );
		else			pd3dDevice->EndStateBlock( &m_pEffectStateBlock );
	}

	for( UINT which=0; which<2; which++ )
	{
		pd3dDevice->BeginStateBlock();

		//	Note : SetRenderState() 선언
		pd3dDevice->SetRenderState( D3DRS_ZWRITEENABLE,		FALSE );
		pd3dDevice->SetRenderState( D3DRS_ALPHABLENDENABLE,	TRUE );
		pd3dDevice->SetRenderState( D3DRS_FOGCOLOR,			0x00000000 );

		pd3dDevice->SetRenderState( D3DRS_SRCBLEND,			D3DBLEND_ONE );
		pd3dDevice->SetRenderState( D3DRS_DESTBLEND,		D3DBLEND_ONE );

		//	Note : SetTextureStageState() 선언
		pd3dDevice->SetTextureStageState( 0, D3DTSS_COLOROP,	D3DTOP_SELECTARG1 );
		pd3dDevice->SetTextureStageState( 1, D3DTSS_COLOROP,	D3DTOP_MODULATE );

		pd3dDevice->SetTextureStageState( 1, D3DTSS_TEXCOORDINDEX,			D3DTSS_TCI_CAMERASPACENORMAL );
		pd3dDevice->SetTextureStageState( 1, D3DTSS_TEXTURETRANSFORMFLAGS,	D3DTTFF_COUNT3 );

		if( which==0 )	pd3dDevice->EndStateBlock ( &m_pSavedCubeSB );
		else			pd3dDevice->EndStateBlock ( &m_pDrawCubeSB );
	}
	return S_OK;
}

HRESULT DxEffCharSpecular2::StaticLostDevice()
{
	HRESULT hr(S_OK);
	SAFE_RELEASE( m_pSavedStateBlock );
	SAFE_RELEASE( m_pEffectStateBlock );
	SAFE_RELEASE( m_pSavedCubeSB );
	SAFE_RELEASE( m_pDrawCubeSB );

	return S_OK;
}

void DxEffCharSpecular2::StaticDestroyDevice()
{
}

HRESULT DxEffCharSpecular2::InitDeviceObjects ( LPDIRECT3DDEVICEQ pd3dDevice )
{
	HRESULT hr = S_OK;

	if ( m_pCharPart )
	{
		m_pSkinMesh = m_pCharPart->m_pSkinMesh;
		m_pmcMesh = m_pCharPart->m_pmcMesh;
	}
	else if ( m_pSkinPiece )
	{
		m_pSkinMesh = m_pSkinPiece->m_pSkinMesh;
		m_pmcMesh = m_pSkinPiece->m_pmcMesh;
	}

	if ( !m_pmcMesh )	return S_OK;

	if ( m_pTempMaterials )
	{
		m_dwMaterials = m_pmcMesh->GetNumMaterials();
		SAFE_DELETE_ARRAY ( m_pMaterials );
		m_pMaterials = new DXMATERIAL_CHAR_EFF[m_dwMaterials];

		for ( DWORD i=0; i<m_dwMaterials; i++ )
		{
			if( !m_pmcMesh->pMaterials[i].pTextureFilename )	continue;

			StringCchCopy( m_pMaterials[i].szTexture, MAX_PATH, m_pmcMesh->pMaterials[i].pTextureFilename );

			if ( i<m_dwTempMaterials )
			{
				m_pMaterials[i].bEffUse = m_pTempMaterials[i].bEffUse;
				StringCchCopy( m_pMaterials[i].szEffTex, MAX_PATH, m_pTempMaterials[i].szEffTex );
			}
			else
			{
				m_pMaterials[i].bEffUse = FALSE;
				StringCchCopy( m_pMaterials[i].szEffTex, MAX_PATH, m_pMaterials[i].szTexture );
			}

			if ( strlen(m_pMaterials[i].szEffTex) )
			{
				TextureManager::LoadTexture ( m_pMaterials[i].szEffTex, pd3dDevice, m_pMaterials[i].pEffTex, 0, m_dwMipMapCount, TRUE );
			}
		}

		m_dwTempMaterials = 0L;
		SAFE_DELETE_ARRAY ( m_pTempMaterials );
	}
	else if ( m_pMaterials && (m_dwMaterials != m_pmcMesh->GetNumMaterials()) )
	{
		m_dwMaterials = m_pmcMesh->GetNumMaterials();		// 매트리얼 정보가 바뀌었을 때 그냥 삭제후 디폴트 생성
		SAFE_DELETE_ARRAY ( m_pMaterials );
		m_pMaterials = new DXMATERIAL_CHAR_EFF[m_dwMaterials];

		for ( DWORD i=0; i<m_dwMaterials; i++ )
		{
			if( !m_pmcMesh->pMaterials[i].pTextureFilename )	continue;

			std::string	strName;
			strName = GetSpecularName ( m_pmcMesh->pMaterials[i].pTextureFilename, "_s" );

			StringCchCopy( m_pMaterials[i].szTexture,	MAX_PATH, m_pmcMesh->pMaterials[i].pTextureFilename );
			StringCchCopy( m_pMaterials[i].szEffTex,	MAX_PATH, strName.c_str() );

			hr = TextureManager::LoadTexture ( m_pMaterials[i].szEffTex, pd3dDevice, m_pMaterials[i].pEffTex, 0, m_dwMipMapCount, TRUE );
			if ( FAILED(hr) )
			{
				StringCchCopy( m_pMaterials[i].szEffTex, MAX_PATH, "" );
			}
		}
	}
	else if ( !m_pMaterials )							// 매트리얼이 없을 때 디폴트 생성
	{
		m_dwMaterials = m_pmcMesh->GetNumMaterials();
		SAFE_DELETE_ARRAY ( m_pMaterials );
		m_pMaterials = new DXMATERIAL_CHAR_EFF[m_dwMaterials];

		for ( DWORD i=0; i<m_dwMaterials; i++ )
		{
			if( !m_pmcMesh->pMaterials[i].pTextureFilename )	continue;

			std::string	strName;
			strName = GetSpecularName ( m_pmcMesh->pMaterials[i].pTextureFilename, "_s" );

			StringCchCopy( m_pMaterials[i].szTexture,	MAX_PATH, m_pmcMesh->pMaterials[i].pTextureFilename );
			StringCchCopy( m_pMaterials[i].szEffTex,	MAX_PATH, strName.c_str() );

			hr = TextureManager::LoadTexture ( m_pMaterials[i].szEffTex, pd3dDevice, m_pMaterials[i].pEffTex, 0, m_dwMipMapCount, TRUE );
			if ( FAILED(hr) )
			{
				StringCchCopy( m_pMaterials[i].szEffTex, MAX_PATH, "" );
			}
		}
	}
	else
	{
		for ( DWORD i=0; i<m_dwMaterials; i++ )
		{
			if ( !m_pMaterials[i].bEffUse )
			{
				StringCchCopy( m_pMaterials[i].szEffTex, MAX_PATH, "" );
				continue;
			}

			hr = TextureManager::LoadTexture ( m_pMaterials[i].szEffTex, pd3dDevice, m_pMaterials[i].pEffTex, 0, m_dwMipMapCount, TRUE );
			if ( FAILED(hr) )
			{
				StringCchCopy( m_pMaterials[i].szEffTex, MAX_PATH, "" );
			}
		}
	}

	// Legacy properties disable cube textures and do not contain a cube name.
	// Do not call strlen through the texture loader on an invalid fixed buffer.
	if (m_bCubeTexture)
	{
		if (memchr(m_szCubeTexture, 0, sizeof(m_szCubeTexture)) && m_szCubeTexture[0])
			TextureManager::LoadCubeTexture( m_szCubeTexture, pd3dDevice, m_pCubeTex, 0, 0 );
		else
			CDebugSet::ToLogFile( "DxEffCharSpecular2::InitDeviceObjects invalid cube texture name" );
	}

	return S_OK;
}

HRESULT DxEffCharSpecular2::DeleteDeviceObjects ()
{
	SAFE_DELETE_ARRAY ( m_pMaterials );

	TextureManager::ReleaseTexture ( m_szCubeTexture, m_pCubeTex );

	return S_OK;
}

HRESULT DxEffCharSpecular2::FrameMove ( float fTime, float fElapsedTime )
{
	HRESULT hr = S_OK;

	return S_OK;
}

void	DxEffCharSpecular2::Render( LPDIRECT3DDEVICEQ pd3dDevice, BOOL bPieceRender )
{
	HRESULT hr = S_OK;

	if ( !m_pmcMesh )		return;
	if ( !m_pSkinMesh )		return;

	if( m_dwFlag&EFFCHARSPEC2_CUBE )	Render_Cube( pd3dDevice, bPieceRender );
	else								Render_Vertex( pd3dDevice, bPieceRender );

    DxItemGlowCapture glow(pd3dDevice, DxSurfaceTex::GetInstance().m_pGlowSuf_SRC,
        DxGlowMan::GetInstance().IsOptionEnable()!=FALSE);
    if (glow.IsActive())
    {
        DxGlowMan::GetInstance().SetGlowON();
        if (m_dwFlag&EFFCHARSPEC2_CUBE) Render_Cube(pd3dDevice,bPieceRender);
        else Render_Vertex(pd3dDevice,bPieceRender);
    }
}

void DxEffCharSpecular2::Render_Cube( LPDIRECT3DDEVICEQ pd3dDevice, const BOOL bPieceRender )
{
	SMATERIAL_PIECE*	pMaterialPiece = NULL;
	if ( m_pCharPart )			pMaterialPiece = m_pCharPart->m_pMaterialPiece;
	else if ( m_pSkinPiece )	pMaterialPiece = m_pSkinPiece->m_pMaterialPiece;

	// Note : Get Texture
	for ( DWORD i=0; i<m_dwMaterials; i++ )
	{
		if( !m_pMaterials[i].pEffTex )	TextureManager::GetTexture( m_pMaterials[i].szEffTex, m_pMaterials[i].pEffTex );
	}

	if ( m_bCubeTexture && m_pCubeTex )
	{
		pd3dDevice->SetTexture( 1, m_pCubeTex );
	}else{
		pd3dDevice->SetTexture( 1, DxCubeMap::GetInstance().GetCubeTexTEST() );
	}
	
	m_pSavedCubeSB->Capture();
	m_pDrawCubeSB->Apply();

	CHARSETTING sCharSetting;
	sCharSetting.pMeshContainerBase = m_pmcMesh;
	sCharSetting.pmtrlPiece			= pMaterialPiece;
	sCharSetting.pmtrlSpecular		= m_pMaterials;
	sCharSetting.bWorldIdentity		= bPieceRender;
	sCharSetting.emRDOP				= CTOP_BASE;

	m_pSkinMesh->SetDrawState( FALSE, FALSE, FALSE, FALSE );
	m_pSkinMesh->DrawMeshContainer( pd3dDevice, sCharSetting );

	m_pSavedCubeSB->Apply();

	pd3dDevice->SetTexture( 1, NULL );
}

void DxEffCharSpecular2::Render_Vertex( LPDIRECT3DDEVICEQ pd3dDevice, const BOOL bPieceRender )
{
	int nLevel = 0;

	//	Note : CharEdit 에서만 쓰이는 것이다.
	if( g_bCHAR_EDIT_RUN )	nLevel = g_nITEMLEVEL;

	if ( nLevel )		return;		// 흐르기 시작하면 스펙큘러는 끈다.
	if ( DxEffectMan::GetInstance().GetSkinDetail() == SKD_NONE )		return;
	if ( !(DxEffectMan::GetInstance().GetDetailFlag()&REALSPECULAR) )	return; 

	//	빛위치
	D3DXVECTOR3		vDir, vSrcDir, vWidth, vUp;
	vSrcDir		= DxLightMan::GetInstance()->GetDirectLight()->m_Light.Direction;
	vDir		= DxViewPort::GetInstance().GetLookDir();

	vDir.y  = 0.4f;
	D3DXVec3Normalize ( &vDir, &vDir );

	D3DLIGHTQ	pSrcLight4, pSrcLight5;
	BOOL		bLightEnable4, bLightEnable5;

	pd3dDevice->GetLightEnable	( 4, &bLightEnable4 );
	pd3dDevice->GetLight		( 4, &pSrcLight4 );

	pd3dDevice->GetLightEnable	( 5, &bLightEnable5 );
	pd3dDevice->GetLight		( 5, &pSrcLight5 );

	D3DLIGHTQ	pLight;

	pLight.Type        = D3DLIGHT_DIRECTIONAL;
	pLight.Diffuse.a   = 1.0f;
	pLight.Diffuse.r   = 1.0f;
	pLight.Diffuse.g   = 1.0f;
	pLight.Diffuse.b   = 1.0f;
	pLight.Ambient.a    = 0.6f;
	pLight.Ambient.r	= 0.6f;
	pLight.Ambient.g	= 0.6f;
	pLight.Ambient.b	= 0.6f;
	pLight.Specular.a   = 1.0f;
	pLight.Specular.r   = m_cSpecular.r;
	pLight.Specular.g   = m_cSpecular.g;
	pLight.Specular.b   = m_cSpecular.b;
	pLight.Direction	= vDir;
	pLight.Range		= 80.0f;
	pLight.Attenuation0 = 1.0f;
	pLight.Attenuation1 = 0.0f;
	pLight.Attenuation2 = 0.0f;

	pd3dDevice->LightEnable ( 4, TRUE );
	pd3dDevice->SetLight ( 4, &pLight );

	vDir.y  = -vDir.y;
	pLight.Direction	= vDir;

	pd3dDevice->LightEnable ( 5, TRUE );
	pd3dDevice->SetLight ( 5, &pLight );

	pd3dDevice->LightEnable ( 0, FALSE );

	m_pSavedStateBlock->Capture();
	m_pEffectStateBlock->Apply();

	pd3dDevice->SetTextureStageState ( 0, D3DTSS_COLOROP,	m_dwColorOP );		// 변경

	// Note : Get Texture
	for ( DWORD i=0; i<m_dwMaterials; i++ )
	{
		if( !m_pMaterials[i].pEffTex )	TextureManager::GetTexture( m_pMaterials[i].szEffTex, m_pMaterials[i].pEffTex );
	}

	SMATERIAL_PIECE*	pMaterialPiece = NULL;
	if ( m_pCharPart )			pMaterialPiece = m_pCharPart->m_pMaterialPiece;
	else if ( m_pSkinPiece )	pMaterialPiece = m_pSkinPiece->m_pMaterialPiece;

	CHARSETTING sCharSetting;
	sCharSetting.pMeshContainerBase = m_pmcMesh;
	sCharSetting.pmtrlPiece			= pMaterialPiece;
	sCharSetting.pmtrlSpecular		= m_pMaterials;
	sCharSetting.bWorldIdentity		= bPieceRender;
	sCharSetting.emRDOP				= CTOP_BASE;

	m_pSkinMesh->SetDrawState ( FALSE, FALSE, FALSE, FALSE );
	m_pSkinMesh->DrawMeshContainer ( pd3dDevice, sCharSetting );

	m_pSavedStateBlock->Apply();

	pd3dDevice->LightEnable ( 0, TRUE );

	pd3dDevice->LightEnable ( 4, bLightEnable4 );
	pd3dDevice->SetLight ( 4, &pSrcLight4 );

	pd3dDevice->LightEnable ( 5, bLightEnable5 );
	pd3dDevice->SetLight ( 5, &pSrcLight5 );
}

HRESULT	DxEffCharSpecular2::LoadFile ( basestream &SFile, LPDIRECT3DDEVICEQ pd3dDevice )
{
	HRESULT hr;
	DWORD dwVer, dwSize;

	long legacyEffectEnd = 0;
	if (!DxMaterialFile::ReadHeader(SFile, dwVer, dwSize, legacyEffectEnd)) return E_FAIL;

	//	Note : 버전이 일치할 경우. 
	//
	if ( dwVer == VERSION )
	{
		//	Note : 이팩트의 Property 를 저장.
		//
		if (!DxMaterialFile::ReadExact(SFile, &m_Property, sizeof(m_Property), legacyEffectEnd)) return E_FAIL;

		if (!DxMaterialFile::ReadValue(SFile, m_dwMaterials, legacyEffectEnd)) return E_FAIL;
		if ( m_dwMaterials )
		{
			SAFE_DELETE_ARRAY ( m_pMaterials );
			if (!DxMaterialFile::Read(SFile, m_pMaterials, m_dwMaterials, legacyEffectEnd)) return E_FAIL;

			for ( DWORD i=0; i<m_dwMaterials; i++ )
			{
				m_pMaterials[i].pEffTex = NULL;
				if ( strlen(m_pMaterials[i].szEffTex) && m_pMaterials[i].bEffUse )
				{
					TextureManager::LoadTexture ( m_pMaterials[i].szEffTex, pd3dDevice, m_pMaterials[i].pEffTex, 0, m_dwMipMapCount, TRUE );
				}
			}
		}

		//	Note : Device 자원을 생성한다.
		//
		hr = Create ( pd3dDevice );
		if ( FAILED(hr) )	return hr;
	}
	else if ( dwVer == 0x0106 )
	{
		//	Note : 이팩트의 Property 를 저장.
		//
		EFFCHAR_PROPERTY_SPECULAR2_106 sProp;
		if (!DxMaterialFile::ReadExact(SFile, &sProp, sizeof(EFFCHAR_PROPERTY_SPECULAR2_106), legacyEffectEnd)) return E_FAIL;

		m_Property.m_dwFlag			= sProp.m_dwFlag;
		m_Property.m_cSpecular		= sProp.m_cSpecular;
		m_Property.m_dwMaterials	= sProp.m_dwMaterials;
		m_Property.m_dwColorOP		= sProp.m_dwColorOP;
		m_Property.m_bCubeTexture	= FALSE;

		if (!DxMaterialFile::ReadValue(SFile, m_dwMaterials, legacyEffectEnd)) return E_FAIL;
		if ( m_dwMaterials )
		{
			SAFE_DELETE_ARRAY ( m_pMaterials );
			if (!DxMaterialFile::Read(SFile, m_pMaterials, m_dwMaterials, legacyEffectEnd)) return E_FAIL;

			for ( DWORD i=0; i<m_dwMaterials; i++ )
			{
				m_pMaterials[i].pEffTex = NULL;
				if ( strlen(m_pMaterials[i].szEffTex) && m_pMaterials[i].bEffUse )
				{
					TextureManager::LoadTexture ( m_pMaterials[i].szEffTex, pd3dDevice, m_pMaterials[i].pEffTex, 0, m_dwMipMapCount, TRUE );
				}
			}
		}

		//	Note : Device 자원을 생성한다.
		//
		hr = Create ( pd3dDevice );
		if ( FAILED(hr) )	return hr;
	}
	else if ( dwVer == 0x0105 )
	{
		//	Note : 이팩트의 Property 를 저장.
		//
		EFFCHAR_PROPERTY_SPECULAR2_104_105 sProp;
		if (!DxMaterialFile::ReadExact(SFile, &sProp, sizeof(EFFCHAR_PROPERTY_SPECULAR2_104_105), legacyEffectEnd)) return E_FAIL;

		m_Property.m_dwFlag			= sProp.m_dwFlag;
		m_Property.m_cSpecular		= sProp.m_cSpecular;
		m_Property.m_dwMaterials	= sProp.m_dwMaterials;
		m_Property.m_dwColorOP		= sProp.m_dwColorOP;
		m_Property.m_bCubeTexture	= FALSE;

		if (!DxMaterialFile::ReadValue(SFile, m_dwMaterials, legacyEffectEnd)) return E_FAIL;
		if ( m_dwMaterials )
		{
			SAFE_DELETE_ARRAY ( m_pMaterials );
			if (!DxMaterialFile::Read(SFile, m_pMaterials, m_dwMaterials, legacyEffectEnd)) return E_FAIL;

			for ( DWORD i=0; i<m_dwMaterials; i++ )
			{
				m_pMaterials[i].pEffTex = NULL;
				if ( strlen(m_pMaterials[i].szEffTex) && m_pMaterials[i].bEffUse )
				{
					TextureManager::LoadTexture ( m_pMaterials[i].szEffTex, pd3dDevice, m_pMaterials[i].pEffTex, 0, m_dwMipMapCount, TRUE );
				}
			}
		}

		//	Note : Device 자원을 생성한다.
		//
		hr = Create ( pd3dDevice );
		if ( FAILED(hr) )	return hr;
	}
	else if ( dwVer == 0x0104 )
	{
		//	Note : 이팩트의 Property 를 저장.
		//
		EFFCHAR_PROPERTY_SPECULAR2_104_105 sProp;
		if (!DxMaterialFile::ReadExact(SFile, &sProp, sizeof(EFFCHAR_PROPERTY_SPECULAR2_104_105), legacyEffectEnd)) return E_FAIL;

		m_Property.m_dwFlag			= sProp.m_dwFlag;
		m_Property.m_cSpecular		= sProp.m_cSpecular;
		m_Property.m_dwMaterials	= sProp.m_dwMaterials;
		m_Property.m_dwColorOP		= sProp.m_dwColorOP;
		m_Property.m_bCubeTexture	= FALSE;

		if (!DxMaterialFile::ReadValue(SFile, m_dwMaterials, legacyEffectEnd)) return E_FAIL;
		if ( m_dwMaterials )
		{
			DXMATERIAL_CHAR_EFF_100*	pMaterials;
			if (!DxMaterialFile::Read(SFile, pMaterials, m_dwMaterials, legacyEffectEnd)) return E_FAIL;

			SAFE_DELETE_ARRAY ( m_pMaterials );
			m_pMaterials = new DXMATERIAL_CHAR_EFF[m_dwMaterials];
			for ( DWORD i=0; i<m_dwMaterials; ++i )
			{
				m_pMaterials[i].bEffUse				= pMaterials[i].bEffUse;
				m_pMaterials[i].d3dMaterial.Power	= pMaterials[i].fMaterial_Power;
				StringCchCopy( m_pMaterials[i].szEffTex,	MAX_PATH, pMaterials[i].szEffTex );
				StringCchCopy( m_pMaterials[i].szTexture,	MAX_PATH, pMaterials[i].szTexture );
				m_pMaterials[i].pEffTex				= NULL;
			}

			SAFE_DELETE_ARRAY ( pMaterials );

			for ( DWORD i=0; i<m_dwMaterials; i++ )
			{
				m_pMaterials[i].pEffTex = NULL;
				if ( strlen(m_pMaterials[i].szEffTex) && m_pMaterials[i].bEffUse )
				{
					TextureManager::LoadTexture ( m_pMaterials[i].szEffTex, pd3dDevice, m_pMaterials[i].pEffTex, 0, m_dwMipMapCount, TRUE );
				}
			}
		}

		//	Note : Device 자원을 생성한다.
		//
		hr = Create ( pd3dDevice );
		if ( FAILED(hr) )	return hr;
	}
	else
	{
		CDebugSet::ErrorVersion( "DxEffCharSpecular2::LoadFile", SFile.GetFileName(), dwVer );

		//	Note : 버전이 틀릴 경우에는 파일에 쓰여진 DATA영역을 건더 띄는 작업을 진행.
		//
		SFile.SetOffSet ( SFile.GetfTell()+dwSize );
		
		return E_FAIL;
	}

	return S_OK;
}

HRESULT	DxEffCharSpecular2::SaveFile ( basestream &SFile )
{
	DWORD legacyMaterialBytes = 0;
	if (!DxMaterialFile::ByteCount<DXMATERIAL_CHAR_EFF>(m_dwMaterials, legacyMaterialBytes) ||
		legacyMaterialBytes > static_cast<DWORD>(LONG_MAX - sizeof(m_Property) - sizeof(DWORD))) return E_FAIL;
	const DWORD legacyPayloadBytes = static_cast<DWORD>(sizeof(m_Property) + sizeof(DWORD)) + legacyMaterialBytes;
	if (!DxMaterialFile::WriteValue(SFile, TYPEID)) return E_FAIL;
	if (!DxMaterialFile::WriteValue(SFile, VERSION)) return E_FAIL;

	//	Note : DATA의 사이즈를 기록한다. Load 시에 버전이 틀릴 경우 사용됨.
	//
	if (!DxMaterialFile::WriteValue(SFile, legacyPayloadBytes)) return E_FAIL;

	//	Note : 이팩트의 Property 를 저장.
	//
	if (!SFile.WriteBuffer(&m_Property, sizeof(m_Property))) return E_FAIL;

	if (!DxMaterialFile::WriteValue(SFile, m_dwMaterials)) return E_FAIL;
	if ( m_dwMaterials )
	{
		if (!DxMaterialFile::Write(SFile, m_pMaterials, m_dwMaterials)) return E_FAIL;
	}

	return S_OK;
}

HRESULT	DxEffCharSpecular2::R2LoadFile ( basestream &SFile, LPDIRECT3DDEVICEQ pd3dDevice )
{
	HRESULT hr;
	DWORD dwVer, dwSize;

	long legacyEffectEnd = 0;
	if (!DxMaterialFile::ReadHeader(SFile, dwVer, dwSize, legacyEffectEnd)) return E_FAIL;

	//	Note : 버전이 일치할 경우. 
	//
	if ( dwVer == 0x0105 )
	{
		//	Note : 이팩트의 Property 를 저장.
		//
		EFFCHAR_PROPERTY_SPECULAR2_104_105 sProp;
		if (!DxMaterialFile::ReadExact(SFile, &sProp, sizeof(EFFCHAR_PROPERTY_SPECULAR2_104_105), legacyEffectEnd)) return E_FAIL;

		m_Property.m_dwFlag			= sProp.m_dwFlag;
		m_Property.m_cSpecular		= sProp.m_cSpecular;
		m_Property.m_dwMaterials	= sProp.m_dwMaterials;
		m_Property.m_dwColorOP		= sProp.m_dwColorOP;
		m_Property.m_bCubeTexture	= FALSE;

		if (!DxMaterialFile::ReadValue(SFile, m_dwMaterials, legacyEffectEnd)) return E_FAIL;
		if ( m_dwMaterials )
		{
			SAFE_DELETE_ARRAY ( m_pMaterials );
			if (!DxMaterialFile::Read(SFile, m_pMaterials, m_dwMaterials, legacyEffectEnd)) return E_FAIL;

			for ( DWORD i=0; i<m_dwMaterials; i++ )
			{
				m_pMaterials[i].pEffTex = NULL;
				if ( strlen(m_pMaterials[i].szEffTex) && m_pMaterials[i].bEffUse )
				{
					TextureManager::LoadTexture ( m_pMaterials[i].szEffTex, pd3dDevice, m_pMaterials[i].pEffTex, 0, m_dwMipMapCount, TRUE );
				}
			}
		}

		//	Note : Device 자원을 생성한다.
		//
		hr = Create ( pd3dDevice );
		if ( FAILED(hr) )	return hr;
	}
	else if ( dwVer == 0x0104 )
	{
		//	Note : 이팩트의 Property 를 저장.
		//
		EFFCHAR_PROPERTY_SPECULAR2_104_105 sProp;
		if (!DxMaterialFile::ReadExact(SFile, &sProp, sizeof(EFFCHAR_PROPERTY_SPECULAR2_104_105), legacyEffectEnd)) return E_FAIL;

		m_Property.m_dwFlag			= sProp.m_dwFlag;
		m_Property.m_cSpecular		= sProp.m_cSpecular;
		m_Property.m_dwMaterials	= sProp.m_dwMaterials;
		m_Property.m_dwColorOP		= sProp.m_dwColorOP;
		m_Property.m_bCubeTexture	= FALSE;

		if (!DxMaterialFile::ReadValue(SFile, m_dwMaterials, legacyEffectEnd)) return E_FAIL;
		if ( m_dwMaterials )
		{
			DXMATERIAL_CHAR_EFF_100*	pMaterials;
			if (!DxMaterialFile::Read(SFile, pMaterials, m_dwMaterials, legacyEffectEnd)) return E_FAIL;

			SAFE_DELETE_ARRAY ( m_pMaterials );
			m_pMaterials = new DXMATERIAL_CHAR_EFF[m_dwMaterials];
			for ( DWORD i=0; i<m_dwMaterials; ++i )
			{
				m_pMaterials[i].bEffUse				= pMaterials[i].bEffUse;
				m_pMaterials[i].d3dMaterial.Power	= pMaterials[i].fMaterial_Power;
				StringCchCopy( m_pMaterials[i].szEffTex,	MAX_PATH, pMaterials[i].szEffTex );
				StringCchCopy( m_pMaterials[i].szTexture,	MAX_PATH, pMaterials[i].szTexture );
				m_pMaterials[i].pEffTex				= NULL;
			}

			SAFE_DELETE_ARRAY ( pMaterials );

			for ( DWORD i=0; i<m_dwMaterials; i++ )
			{
				m_pMaterials[i].pEffTex = NULL;
				if ( strlen(m_pMaterials[i].szEffTex) && m_pMaterials[i].bEffUse )
				{
					TextureManager::LoadTexture ( m_pMaterials[i].szEffTex, pd3dDevice, m_pMaterials[i].pEffTex, 0, m_dwMipMapCount, TRUE );
				}
			}
		}

		//	Note : Device 자원을 생성한다.
		//
		hr = Create ( pd3dDevice );
		if ( FAILED(hr) )	return hr;
	}
	else
	{
		CDebugSet::ErrorVersion( "DxEffCharSpecular2::R2LoadFile", SFile.GetFileName(), dwVer );

		//	Note : 버전이 틀릴 경우에는 파일에 쓰여진 DATA영역을 건더 띄는 작업을 진행.
		//
		SFile.SetOffSet ( SFile.GetfTell()+dwSize );

		return E_FAIL;
	}

	return S_OK;
}