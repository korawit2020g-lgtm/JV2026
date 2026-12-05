#include "stdafx.h"

#include "./DxOctreeMesh.h"
#include "./DxOctreeMaterialFile.h"
#include "../Common/SerialFile.h"
#include "../DxCommon/Collision.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif


BOOL	DxOctreeMesh::SaveFile ( CSerialFile &SFile )
{
	HRESULT hr(S_OK);

	SFile << m_dwFVF;

	//Note : VB
	OCTREEVERTEX	*ppbDataVB = NULL;
	SFile << m_dwNumVertices;	
	hr = m_pVB->Lock( 0, 0, (VOID**)&ppbDataVB, NULL );
	if( FAILED(hr) )	CDebugSet::ToLogFile( "DxOctreeMesh::SaveFile() -- m_pVB->Lock() -- Failed" );

	SFile.WriteBuffer ( ppbDataVB, sizeof ( OCTREEVERTEX ) * m_dwNumVertices );
	m_pVB->Unlock();

	//Note : IB
	WORD			*ppbDataIB = NULL;
	SFile << m_dwNumFaces;
	hr = m_pIB->Lock( 0, 0, (VOID**)&ppbDataIB, NULL );
	if( FAILED(hr) )	CDebugSet::ToLogFile( "DxOctreeMesh::SaveFile() -- m_pIB->Lock() -- Failed" );

	SFile.WriteBuffer ( ppbDataIB, sizeof ( WORD ) * m_dwNumFaces * 3 );
	m_pIB->Unlock();

	//Note : D3DXATTRIBUTERANGE
	SFile << m_dwAttribTableSize;
	SFile.WriteBuffer ( m_pAttribTable, sizeof ( D3DXATTRIBUTERANGE ) * m_dwAttribTableSize );

	if ( m_pAABBTreeRoot )
	{
		SFile << BOOL ( TRUE );
		m_pAABBTreeRoot->SaveFile ( SFile );
	}
	else
	{
		SFile << BOOL ( FALSE );
	}

	return TRUE;
}

namespace
{
    template<class T>
    bool ReadOctreeArray(CSerialFile& stream, std::unique_ptr<T[]>& values, DWORD count, long blockEnd, const char* stage)
    {
        const long start = stream.GetfTell();
        if (start < 0 || blockEnd < start ||
            count > static_cast<DWORD>(blockEnd - start) / sizeof(T))
            return DxOctreeMaterialFile::Failure(stream, stage, "array byte count exceeds block bounds", count, blockEnd) != FALSE;
        if (count == 0) return true;
        values.reset(new (std::nothrow) T[count]);
        if (!values.get())
            return DxOctreeMaterialFile::Failure(stream, stage, "array allocation failed", count, blockEnd) != FALSE;
        if (!DxMaterialFile::ReadExact(stream, values.get(), static_cast<DWORD>(sizeof(T) * count), blockEnd))
            return DxOctreeMaterialFile::Failure(stream, stage, "array truncated or read failed", count, blockEnd) != FALSE;
        return true;
    }

    // Preflight the existing scalar/tree grammar without recursive allocations.
    // This preserves nonzero BOOL semantics and the original per-scalar cipher calls.
    bool CheckOctreeAABB(CSerialFile& stream, long blockEnd, long& treeEnd)
    {
        const long start = stream.GetfTell();
        std::vector<BYTE> pending(1, 1);
        DWORD nodes = 0;
        while (!pending.empty())
        {
            const bool node = pending.back() != 0;
            pending.pop_back();
            DWORD value = 0;
            if (node)
            {
                ++nodes;
                for (int i = 0; i < 7; ++i)
                    if (!DxMaterialFile::ReadValue(stream, value, blockEnd))
                        return DxOctreeMaterialFile::Failure(stream, "octree-aabb", "node scalar truncated or read failed", nodes, blockEnd) != FALSE;
                pending.push_back(0);
                pending.push_back(0);
            }
            else
            {
                if (!DxMaterialFile::ReadValue(stream, value, blockEnd))
                    return DxOctreeMaterialFile::Failure(stream, "octree-aabb", "child flag truncated or read failed", nodes, blockEnd) != FALSE;
                if (value) pending.push_back(1);
            }
        }
        treeEnd = stream.GetfTell();
        if (!stream.SetOffSet(start))
            return DxOctreeMaterialFile::Failure(stream, "octree-aabb", "tree rewind failed", nodes, blockEnd) != FALSE;
        return true;
    }
}

BOOL	DxOctreeMesh::LoadFile ( CSerialFile &SFile, LPDIRECT3DDEVICEQ pd3dDevice )
{
    return LoadFile(SFile, pd3dDevice, LONG_MAX);
}

BOOL	DxOctreeMesh::LoadFile ( CSerialFile &SFile, LPDIRECT3DDEVICEQ pd3dDevice, long blockEnd )
{
    if (!DxOctreeMaterialFile::ClampFileEnd(SFile, blockEnd))
        return DxOctreeMaterialFile::Failure(SFile, "octree-load", "invalid file or block bounds", 0, blockEnd);
    DWORD fvf = 0, vertices = 0, faces = 0, attributes = 0;
    std::unique_ptr<OCTREEVERTEX[]> vertexData;
    std::unique_ptr<WORD[]> indexData;
    std::unique_ptr<D3DXATTRIBUTERANGE[]> attributeData;
    if (!DxMaterialFile::ReadValue(SFile, fvf, blockEnd))
        return DxOctreeMaterialFile::Failure(SFile, "octree-header", "FVF truncated or read failed", 0, blockEnd);
    if (!DxMaterialFile::ReadValue(SFile, vertices, blockEnd))
        return DxOctreeMaterialFile::Failure(SFile, "octree-vertices", "vertex count truncated or read failed", 0, blockEnd);
    if (!ReadOctreeArray(SFile, vertexData, vertices, blockEnd, "octree-vertices")) return FALSE;
    if (!DxMaterialFile::ReadValue(SFile, faces, blockEnd))
        return DxOctreeMaterialFile::Failure(SFile, "octree-indices", "face count truncated or read failed", 0, blockEnd);
    if (faces > MAXDWORD / 3)
        return DxOctreeMaterialFile::Failure(SFile, "octree-indices", "triangle index count overflow", faces, blockEnd);
    if (!ReadOctreeArray(SFile, indexData, faces * 3, blockEnd, "octree-indices")) return FALSE;
    if (!DxMaterialFile::ReadValue(SFile, attributes, blockEnd))
        return DxOctreeMaterialFile::Failure(SFile, "octree-attributes", "attribute count truncated or read failed", 0, blockEnd);
    if (!ReadOctreeArray(SFile, attributeData, attributes, blockEnd, "octree-attributes")) return FALSE;

    BOOL exists = FALSE;
    if (!DxMaterialFile::ReadValue(SFile, exists, blockEnd))
        return DxOctreeMaterialFile::Failure(SFile, "octree-aabb", "tree flag truncated or read failed", 0, blockEnd);
    std::unique_ptr<DxAABBNode> tree;
    if (exists)
    {
        long treeEnd = 0;
        if (!CheckOctreeAABB(SFile, blockEnd, treeEnd)) return FALSE;
        tree.reset(new (std::nothrow) DxAABBNode);
        if (!tree.get())
            return DxOctreeMaterialFile::Failure(SFile, "octree-aabb", "tree allocation failed", 1, blockEnd);
        if (!tree->LoadFile(SFile) || SFile.GetfTell() != treeEnd)
            return DxOctreeMaterialFile::Failure(SFile, "octree-aabb", "tree load failed or boundary mismatch", 1, blockEnd);
    }

    const bool dataOK = vertices > 0 && faces > 0 && attributes > 0;
    if (dataOK && !pd3dDevice)
        return DxOctreeMaterialFile::Failure(SFile, "octree-gpu", "graphics device is null", vertices, blockEnd, E_POINTER);
    ReleaseDxOctreeMesh();
    ReleaseAttribure();
    SAFE_DELETE(m_pAABBTreeRoot);
    m_dwFVF = fvf;
    m_dwNumVertices = vertices;
    m_dwNumFaces = faces;
    if (dataOK)
    {
        HRESULT hr = CreateDxOctreeMesh(pd3dDevice, faces, vertices, fvf);
        if (FAILED(hr))
        {
            ReleaseDxOctreeMesh();
            return DxOctreeMaterialFile::Failure(SFile, "octree-gpu", "vertex/index buffer creation failed", vertices, blockEnd, hr);
        }
        OCTREEVERTEX* vertexLock = NULL;
        hr = m_pVB ? m_pVB->Lock(0, 0, reinterpret_cast<VOID**>(&vertexLock), 0) : E_POINTER;
        if (FAILED(hr) || !vertexLock)
        {
            ReleaseDxOctreeMesh();
            return DxOctreeMaterialFile::Failure(SFile, "octree-gpu", "vertex buffer lock failed", vertices, blockEnd, FAILED(hr) ? hr : E_POINTER);
        }
        std::memcpy(vertexLock, vertexData.get(), sizeof(OCTREEVERTEX) * vertices);
        hr = m_pVB->Unlock();
        if (FAILED(hr))
        {
            ReleaseDxOctreeMesh();
            return DxOctreeMaterialFile::Failure(SFile, "octree-gpu", "vertex buffer unlock failed", vertices, blockEnd, hr);
        }
        WORD* indexLock = NULL;
        hr = m_pIB ? m_pIB->Lock(0, 0, reinterpret_cast<VOID**>(&indexLock), 0) : E_POINTER;
        if (FAILED(hr) || !indexLock)
        {
            ReleaseDxOctreeMesh();
            return DxOctreeMaterialFile::Failure(SFile, "octree-gpu", "index buffer lock failed", faces, blockEnd, FAILED(hr) ? hr : E_POINTER);
        }
        std::memcpy(indexLock, indexData.get(), sizeof(WORD) * faces * 3);
        hr = m_pIB->Unlock();
        if (FAILED(hr))
        {
            ReleaseDxOctreeMesh();
            return DxOctreeMaterialFile::Failure(SFile, "octree-gpu", "index buffer unlock failed", faces, blockEnd, hr);
        }
        m_dwAttribTableSize = attributes;
        m_pAttribTable = attributeData.release();
    }
    m_pAABBTreeRoot = tree.release();
    return TRUE;
}

BOOL	DxOctreeMesh::LoadFile_BETA ( CSerialFile &SFile, LPDIRECT3DDEVICEQ pd3dDevice )
{
	DWORD dw;
	SFile >> dw; //version

	HRESULT hr(S_OK);

	BOOL	bExist = FALSE;
	BOOL	bDataOK = TRUE;

	DWORD dwFVF;
	SFile >> dwFVF;	

	UINT nFVFSize = D3DXGetFVFVertexSize( dwFVF );

	m_dwFVF = OCTREEVERTEX::FVF;

	SFile >> m_dwNumVertices;
	BYTE*	pTempVB(NULL);
	if( m_dwNumVertices > 0 )
	{
		pTempVB = new BYTE[m_dwNumVertices*nFVFSize];
		SFile.ReadBuffer( pTempVB, m_dwNumVertices*nFVFSize );
	}
	else
	{
		bDataOK = FALSE;
		CDebugSet::ToLogFile( "DxOctreeMesh::LoadFile() -- Data Error -- VB" );
	}

	OCTREEVERTEX	*ppbDataVB = NULL;
	ppbDataVB = new OCTREEVERTEX [ m_dwNumVertices ];



	UINT nSize = D3DXGetFVFVertexSize( dwFVF );

	D3DXVECTOR3* pVector(NULL);
	D3DXVECTOR3* pNormal(NULL);
	DWORD* pDiffuse(NULL);
	float*  pTex1x(NULL);
	float*  pTex1y(NULL);
	float*  pTex2x(NULL);
	float*  pTex2y(NULL);
	float*  pTex3x(NULL);
	float*  pTex3y(NULL);
	float*  pTex4x(NULL);
	float*  pTex4y(NULL);

	if ( dwFVF == (D3DFVF_XYZ|D3DFVF_NORMAL|D3DFVF_DIFFUSE|D3DFVF_TEX4) )
	{
		for( DWORD i=0; i<m_dwNumVertices; ++i )
		{
			pVector = (D3DXVECTOR3*)( pTempVB + (nSize*i) );
			pNormal = (D3DXVECTOR3*)( pTempVB + (nSize*i) + 4*3 );
			pDiffuse =(DWORD*)( pTempVB + (nSize*i) + 4*6 );
			pTex1x	= (float*)( pTempVB + (nSize*i) + 4*7 );
			pTex1y	= (float*)( pTempVB + (nSize*i) + 4*8 );
			pTex2x	= (float*)( pTempVB + (nSize*i) + 4*9 );
			pTex2y	= (float*)( pTempVB + (nSize*i) + 4*10 );

			pTex3x	= (float*)( pTempVB + (nSize*i) + 4*11 );
			pTex3y	= (float*)( pTempVB + (nSize*i) + 4*12 );
			pTex4x	= (float*)( pTempVB + (nSize*i) + 4*13 );
			pTex4y	= (float*)( pTempVB + (nSize*i) + 4*14 );


			ppbDataVB[i].vPos = *pVector;
			ppbDataVB[i].vNormal = *pNormal;
			ppbDataVB[i].tu = *pTex1x;
			ppbDataVB[i].tv = *pTex1y;
		}
	}
	else
	{
		DWORD dwFVFTemp = dwFVF & (~D3DFVF_TEXCOUNT_MASK);
		UINT nSize = D3DXGetFVFVertexSize( dwFVF );
		UINT nOffSet = D3DXGetFVFVertexSize( dwFVFTemp );

		dwFVFTemp = dwFVF & D3DFVF_POSITION_MASK;
		UINT nPositionMarkSize = D3DXGetFVFVertexSize( dwFVFTemp );

		D3DXVECTOR3* pVector(NULL);
		D3DXVECTOR3* pNormal(NULL);
		D3DXVECTOR2* pTex(NULL);
		for( DWORD i=0; i<m_dwNumVertices; ++i )
		{
			pVector = (D3DXVECTOR3*)( pTempVB + (nSize*i) );
			pNormal = (D3DXVECTOR3*)( pTempVB + (nSize*i) + nPositionMarkSize );
			pTex = (D3DXVECTOR2*)( pTempVB + (nSize*i) + nOffSet );

			pTex1x	= (float*)( pTempVB + (nSize*i) + nOffSet );
			pTex1y	= (float*)( pTempVB + (nSize*i) + nOffSet + 1 );

			ppbDataVB[i].vPos = *pVector;
			ppbDataVB[i].vNormal = *pNormal;
			ppbDataVB[i].tu = *pTex1x;
			ppbDataVB[i].tv = *pTex1y;
		}
	}

	SAFE_DELETE_ARRAY ( pTempVB );
	
	WORD* ppbDataIB = NULL;	
	SFile >> m_dwNumFaces;
	if( m_dwNumFaces > 0 )
	{
		ppbDataIB = new WORD [ m_dwNumFaces * 3 ];
		SFile.ReadBuffer ( ppbDataIB, sizeof ( WORD ) * m_dwNumFaces * 3 );
	}
	else
	{
		bDataOK = FALSE;
		CDebugSet::ToLogFile( "DxOctreeMesh::LoadFile() -- Data Error -- IB" );
	}

	// Note : D3DXATTRIBUTERANGE
	SFile >> m_dwAttribTableSize;
	if( m_dwAttribTableSize > 0 )
	{
		CreateAttribute ( m_dwAttribTableSize );
		SFile.ReadBuffer ( m_pAttribTable, sizeof ( D3DXATTRIBUTERANGE ) * m_dwAttribTableSize );
	}
	else
	{
		bDataOK = FALSE;
		CDebugSet::ToLogFile( "DxOctreeMesh::LoadFile() -- Data Error -- D3DXATTRIBUTERANGE" );
	}

	if( bDataOK )
	{
		// Note : 
		CreateDxOctreeMesh ( pd3dDevice, m_dwNumFaces, m_dwNumVertices, m_dwFVF );

		// Note : VB
		OCTREEVERTEX	*ppbDataLockVB = NULL;
		hr = m_pVB->Lock( 0, 0, (VOID**)&ppbDataLockVB, NULL );
		if( FAILED(hr) )	CDebugSet::ToLogFile( "DxOctreeMesh::LoadFile() -- m_pVB->Lock() -- Failed" );

		memcpy ( ppbDataLockVB, ppbDataVB, sizeof ( OCTREEVERTEX ) * m_dwNumVertices );			
		m_pVB->Unlock();

		// Note : IB
		WORD			*ppbDataLockIB = NULL;
		hr = m_pIB->Lock( 0, 0, (VOID**)&ppbDataLockIB, NULL );
		if( FAILED(hr) )	CDebugSet::ToLogFile( "DxOctreeMesh::LoadFile() -- m_pIB->Lock() -- Failed" );

		memcpy ( ppbDataLockIB, ppbDataIB, sizeof ( WORD ) * m_dwNumFaces * 3 );
		m_pIB->Unlock();
	}
	else
	{
		SAFE_DELETE_ARRAY( m_pAttribTable );
	}

	SAFE_DELETE_ARRAY ( ppbDataVB );
	SAFE_DELETE_ARRAY ( ppbDataIB );

	SFile >> bExist;
	if ( bExist )
	{
		m_pAABBTreeRoot = new DxAABBNode;
		m_pAABBTreeRoot->LoadFile ( SFile );
	}

	return TRUE;
}
