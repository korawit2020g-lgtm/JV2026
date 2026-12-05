// StringFile.cpp: implementation of the CStringFile class.
//
//////////////////////////////////////////////////////////////////////
#include "stdafx.h"
#include "./CompByte.h"
#include "./StringFileGSV4.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CStringFileGSV4::CStringFileGSV4 ( UINT nBufSize ) :
	m_dwMasterIndex(0),
	m_fFile(NULL)
{
	m_dwRead = nBufSize;
	m_nBufferSize = nBufSize;
	m_pBuffer = new BYTE[nBufSize];
}

CStringFileGSV4::~CStringFileGSV4 ()
{
	delete[] m_pBuffer;
	Close ();
}

//BOOL CStringFileGSV4::OpenAddPastVer ( LPCSTR szFile, BOOL bDecode )
//{
//	GASSERT(m_fFile==NULL&&"CStringFile::Open ()");
//
//	m_fFile = fopen ( szFile, "rb" );
//	if ( m_fFile==NULL )	return FALSE;
//
//	fseek ( m_fFile, 0, SEEK_END );
//	m_nMaxSize = ftell ( m_fFile );
//
//	fseek ( m_fFile, 0, SEEK_SET );
//
//	m_bDecode = bDecode;
//	StringCchCopy( m_szFileName, MAX_PATH, szFile );
//
//	if( m_bDecode )
//	{
//		int nVersion;
//		fread ( &nVersion, sizeof(int), 1, m_fFile );
//		if( nVersion > 0 && CRijndael::VERSION >= nVersion )
//		{
//			m_nVersion = nVersion;
//			m_oRijndael.Initialize( CRijndael::sm_Version[nVersion-1], CRijndael::DEFAULT_KEY_LENGTH );
//		}
//		else
//		{
//			fseek ( m_fFile, 0, SEEK_SET );
//		}
//	}
//	return TRUE;
//}

BOOL CStringFileGSV4::Open ( LPCSTR szFile, BOOL bDecode )
{
	GASSERT(m_fFile==NULL&&"CStringFileGSV4::Open ()");

	m_fFile = fopen ( szFile, "rb" );
	if ( m_fFile==NULL )	return FALSE;

	fseek ( m_fFile, 0, SEEK_END );
	m_nMaxSize = ftell ( m_fFile );

	fseek ( m_fFile, 0, SEEK_SET );

	m_bDecode = bDecode;
	StringCchCopy( m_szFileName, MAX_PATH, szFile );

	char fname[_MAX_FNAME]={0,};
	char ext[_MAX_EXT]={0,};
	_splitpath( szFile, NULL, NULL, fname, ext );

	bool bPastLoad = FALSE;
	if( stricmp( fname, "param" ) == 0 )
	{
		bPastLoad = TRUE;
	}

	if( m_bDecode )
	{
		if (m_nMaxSize < 20 || (m_nMaxSize - sizeof(int)) % 16 != 0) return FALSE;
		int nVersion;
		if (fread(&nVersion, sizeof(int), 1, m_fFile) != 1) return FALSE;
		nVersion = CRijndaelGSV4::KeyVersionFromFile(nVersion);
		if( nVersion > 0 && CRijndaelGSV4::VERSION >= nVersion )
		{
			m_nVersion = nVersion;
			m_oRijndael.Initialize( CRijndaelGSV4::sm_Version[m_nVersion-1].c_str(), CRijndaelGSV4::sm_KeyLength[m_nVersion-1], 
				CRijndaelGSV4::sm_chain0, CRijndaelGSV4::sm_KeyLength[m_nVersion-1] );
		}
		else
		{
			fseek ( m_fFile, 0, SEEK_SET );
			return FALSE;
		}
	}

	return TRUE;
}

void CStringFileGSV4::Close ()
{
	if( m_fFile )
	{
		fclose ( m_fFile );
		m_fFile = NULL;
	} // if( m_fFile )

	m_dwIndex = 0;
	m_dwLine = 0;

	m_dwMasterIndex = 0;
	m_dwIndex = 0;
	m_dwLine = 0;
}

DWORD CStringFileGSV4::GetNextLine ( CString &strString )
{
	if ( m_fFile==NULL )	return 0;

	char *szString = strString.GetBuffer ( m_nBufferSize );
	DWORD dwReturn = this->GetNextLine ( szString, m_nBufferSize );
	if ( dwReturn == 0 )	strString.Empty();

	strString.ReleaseBuffer ();

	return dwReturn;
}

DWORD CStringFileGSV4::GetNextLine ( PSTR &szString )
{
	if ( m_fFile==NULL )	return 0;

	SAFE_DELETE(szString);

	szString = new CHAR[m_nBufferSize];
	DWORD dwReturn = this->GetNextLine ( szString, m_nBufferSize );

	SAFE_DELETE(szString);
	
	return dwReturn;
}

DWORD CStringFileGSV4::GetNextLine ( LPSTR szLine, UINT iLineSize )
{
	if ( m_fFile==NULL )	return 0;

	BYTE	*chTemp;
	BOOL	bStop=FALSE;
	int		nOut;

	chTemp = (LPBYTE) szLine;
	*chTemp = 0;
	nOut = 0;

	while ( !bStop )
	{
		if ( !m_dwLine || m_dwIndex==m_dwRead )
		{
			m_dwMasterIndex = ftell ( m_fFile );
			
			if( m_bDecode )
			{
				if( m_nVersion != -1 )
				{
					int nLen = m_oRijndael.GetEncryptLength( m_nBufferSize );
					m_dwRead = (DWORD)fread ( m_pBuffer, sizeof(BYTE), nLen, m_fFile );

					if( m_dwRead > 0 )
						m_oRijndael.DecryptEx( (char*)m_pBuffer, nLen );
				}
				else
				{
					m_dwRead = (DWORD)fread ( m_pBuffer, sizeof(BYTE), m_nBufferSize, m_fFile );

					if( m_dwRead > 0 )
						compbyte::decode_old ( m_pBuffer, sizeof(BYTE)*m_dwRead );
				}
			}
			else
			{
				m_dwRead = (DWORD)fread ( m_pBuffer, sizeof(BYTE), m_nBufferSize, m_fFile );
			}

			m_dwIndex = 0;
			if ( m_dwRead == 0 )
			{
				bStop = TRUE; // Error during readfile or END-OF-FILE encountered

				if ( nOut>0 )
				{
					chTemp[nOut++] = (char) 0;
					return m_dwLine;	
				}
				else return m_dwLine = 0; //nix gelezen
			}
			else
			{
				if ( m_dwRead != (DWORD)m_nBufferSize )
					bStop = TRUE;	//END-OF-FILE
			}
		}

		for ( ; m_dwIndex<m_dwRead; m_dwIndex++ )
		{
			if ( (nOut+1) == iLineSize )
			{
				TCHAR szError[260] = {0};
				StringCchPrintf( szError, 260, "CStringFileGSV4::m_pBuffer Not enough. File:%s, Line:%u(Over Char Number:%d)", m_szFileName, ++m_dwLine, iLineSize );
				::MessageBox ( NULL, szError, "Warning !", MB_ICONEXCLAMATION|MB_OK );
				chTemp[nOut] = '\0';
				return m_dwLine;
			}

			switch ( m_pBuffer[m_dwIndex] )
			{
			case 0x0d://End of Line encountered
			case 0x0a:
				if ( (m_dwIndex+1) < m_dwRead ) // Check we're not on end of m_pBuffer ???
				{
					if ( m_pBuffer[m_dwIndex+1] == '\n' || m_pBuffer[m_dwIndex+1] == '\r' )
					{
						if ( !*chTemp )	m_dwLine++;
						m_dwIndex++;
					}
				}

				if ( *chTemp )
				{
					chTemp[nOut++] = '\0';
					m_dwLine++;

					return m_dwLine;
				}

				break;

			default:
				chTemp[nOut++] = m_pBuffer[m_dwIndex];
				break;
			};
		}
	}

	if ( nOut > 0 )
	{
		chTemp[nOut++] = '\0';
		
		if ( m_dwLine==0 )	m_dwLine++;

		return m_dwLine;
	}

	return m_dwLine = 0; //nix gelezen
}

void CStringFileGSV4::Reset ()
{
	if ( m_fFile==NULL )	return;

	m_dwIndex = 0;
	m_dwLine = 0;

	fseek ( m_fFile, SEEK_SET, 0 );
}
