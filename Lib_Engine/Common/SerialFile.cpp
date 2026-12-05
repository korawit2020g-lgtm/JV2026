// SerialFile.cpp: implementation of the CSerialFile class.
//
//////////////////////////////////////////////////////////////////////
#include "stdafx.h"
#include "./SerialFile.h"
#include "./CompByte.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CSerialFile::CSerialFile() :
	m_FileStream(NULL),
	m_nLastDump(0)
{
}

CSerialFile::CSerialFile ( FOPENTYPE _Type, const char *_szFileName, EMRCRYPT_BYTE_TYPE emCryptType ) :
	m_FileStream(NULL)
{
	GASSERT(_szFileName);

	OpenFile ( _Type, _szFileName, emCryptType );
}

CSerialFile::~CSerialFile()
{
	CloseFile ();
}

void CSerialFile::SetEncodeType ( EMRCRYPT_BYTE_TYPE emCryptType )
{
	m_emCrypt_Type = emCryptType; 
}

void CSerialFile::SetFileType( const char *szFileType, DWORD FileID )
{
	StringCchCopy( m_szFileType, FILETYPESIZE, szFileType );
	m_FileID = FileID;
}

void CSerialFile::GetFileType( char *szFileType, int nStrLen, DWORD &FileID )
{
	StringCchCopy( szFileType, nStrLen, m_szFileType );
	FileID = m_FileID;
}

void CSerialFile::ReadFileType ()
{
	GASSERT(m_OpenType==FOT_READ);
	int Num = 0;

	Num = (int)AssetKeyEnvelope::Read(m_FileStream, m_keyEnvelope, &m_szFileType, FILETYPESIZE); if (Num != 1) m_keyEnvelope.failed = true;
	Num = (int)AssetKeyEnvelope::Read(m_FileStream, m_keyEnvelope, &m_FileID, sizeof(DWORD)); if (Num != 1) m_keyEnvelope.failed = true;

	m_DefaultOffSet = static_cast<DWORD>(_ftelli64(m_FileStream) - m_keyEnvelope.PrefixBytes());
}

void CSerialFile::WriteFileType ()
{
	GASSERT(m_OpenType==FOT_WRITE);
	int Num = 0;

	Num = (int)AssetKeyEnvelope::Write(m_FileStream, m_keyEnvelope, &m_szFileType, FILETYPESIZE); if (Num != 1) m_keyEnvelope.failed = true;
	Num = (int)AssetKeyEnvelope::Write(m_FileStream, m_keyEnvelope, &m_FileID, sizeof(DWORD)); if (Num != 1) m_keyEnvelope.failed = true;

	m_DefaultOffSet = static_cast<DWORD>(_ftelli64(m_FileStream) - m_keyEnvelope.PrefixBytes());
}

BOOL CSerialFile::NewFile ( const char* pName )
{
	int fh;

	fh = _creat( pName, _S_IREAD | _S_IWRITE );
	if( fh == -1 )	return FALSE;	//perror( "Couldn't create data file" );
	else			
	{
		//printf( "Created data file.\n" );
		_close( fh );
		return TRUE;
	}
}

BOOL CSerialFile::OpenFile ( const FOPENTYPE _Type, const char *_szFileName, EMRCRYPT_BYTE_TYPE emCryptType )
{
	GASSERT(_szFileName);
	CloseFile();

	m_OpenType = _Type;
	m_emCrypt_Type = emCryptType;
	StringCchCopy( m_szFileName, _MAX_FNAME, _szFileName );

	// 이미 열려 있을때 파일 닫음.

	switch ( m_OpenType )
	{
	case FOT_READ:
		m_FileStream = fopen ( m_szFileName, "rb" );
		if ( !m_FileStream ) break;
		
		//if( m_bencode )
		//{
		//	int nVersion;
		//	fread ( &nVersion, sizeof(int), 1, m_FileStream );
		//	if( nVersion > 0 && CRijndael::VERSION >= nVersion )
		//	{
		//		m_nVersion = nVersion;
		//		m_oRijndael.Initialize( CRijndael::sm_Version[nVersion-1], CRijndael::DEFAULT_KEY_LENGTH );
		//	}
		//	else
		//	{
		//		fseek ( m_FileStream, 0, SEEK_SET );
		//	}
		//}

		if (!AssetKeyEnvelope::OpenRead(m_FileStream, m_keyEnvelope, AssetKeyEnvelope::Serial))
		{ fclose(m_FileStream); m_FileStream = NULL; break; }
		ReadFileType ();
		if (m_keyEnvelope.failed) { fclose(m_FileStream); m_FileStream = NULL; break; }
		break;

	case FOT_WRITE:
		m_FileStream = fopen ( m_szFileName, "w+b" );
		if ( !m_FileStream )
		{
			if( NewFile( _szFileName ) )	// New File
			{
				m_FileStream = fopen ( m_szFileName, "w+b" );
				if ( !m_FileStream )	break;
			}
			else	break;					// New File Not Create
		}

		//int nVersion = CRijndael::VERSION;
		//m_oRijndael.Initialize( CRijndael::sm_Version[nVersion-1], CRijndael::DEFAULT_KEY_LENGTH );

		//size_t wtcount = fwrite ( &nVersion, sizeof(int), 1, m_FileStream );
		//GASSERT(wtcount==1&&"CSerialFile::OpenFile()");

		if (!AssetKeyEnvelope::OpenWrite(m_FileStream, m_keyEnvelope, AssetKeyEnvelope::Serial))
		{ fclose(m_FileStream); m_FileStream = NULL; break; }
		WriteFileType ();
		if (m_keyEnvelope.failed) { fclose(m_FileStream); m_FileStream = NULL; break; }
		break;
	};

	if ( m_FileStream )
	{
		m_IsFileOpened = TRUE;
		return TRUE;
	}

	int nErrNo = errno;
	return FALSE;
}

void CSerialFile::CloseFile ()
{
	if (m_FileStream)
	{
		if (!AssetKeyEnvelope::FinishWrite(m_FileStream, m_keyEnvelope))
		{
			SetLastError(ERROR_WRITE_FAULT);
			CDebugSet::ToLogFile("ERROR : asset key envelope finalization failed: %s", m_szFileName);
		}
		fclose(m_FileStream);
	}
	m_keyEnvelope = AssetKeyEnvelope::Context();

	m_FileStream	= NULL;
	m_IsFileOpened	= FALSE;
	m_DefaultOffSet = 0;
}

// Note : SerialFile의 기본 파일 HEADER영역을 제외한 곳 부터.
//		0 - Position.
//
BOOL CSerialFile::SetOffSet ( long _OffSet )
{
	const __int64 physical = static_cast<__int64>(_OffSet) + m_DefaultOffSet + m_keyEnvelope.PrefixBytes(); if (!m_FileStream || physical < m_keyEnvelope.PrefixBytes() || _fseeki64(m_FileStream, physical, SEEK_SET)) return FALSE;

	return TRUE;
}

//	Note : 파일의 m_DefaultOffSet를 제외한 현제 위치를 가져온다.
//
long CSerialFile::GetfTell ()
{
	if (!m_FileStream) return -1; const __int64 position = _ftelli64(m_FileStream) - m_DefaultOffSet - m_keyEnvelope.PrefixBytes(); return position < LONG_MIN || position > LONG_MAX ? -1 : static_cast<long>(position);
}

BOOL CSerialFile::BeginBlock ( EMSFILE_BLOCK _emBLOCK )
{
//	if ( m_dwBlockMarkPOS >= EMBLOCK_SIZE )	return FALSE;

	GASSERT(m_nMarkPos[m_dwBlockMarkPOS]==0&&"CSerialFile::BeginBlock");

	m_nMarkPos[m_dwBlockMarkPOS] = GetfTell();	//	현재 위치 저장.
	*this << DWORD(-1);					//	MARK 저장.

	++m_dwBlockMarkPOS;

	return TRUE;
}

BOOL CSerialFile::EndBlock ( EMSFILE_BLOCK _emBLOCK )
{
//	if ( m_dwBlockMarkPOS > EMBLOCK_SIZE )	return FALSE;

	--m_dwBlockMarkPOS;

	GASSERT(m_nMarkPos[m_dwBlockMarkPOS]!=0&&"CSerialFile::EndBlock");

	long nEndPos = GetfTell();
	DWORD dwTotalSize = DWORD ( ( nEndPos - m_nMarkPos[m_dwBlockMarkPOS] ) - sizeof(DWORD) );

	SetOffSet ( m_nMarkPos[m_dwBlockMarkPOS] );
	*this << dwTotalSize;

	SetOffSet ( nEndPos );

	m_nMarkPos[m_dwBlockMarkPOS] = 0;

	return TRUE;
}

DWORD CSerialFile::ReadBlockSize ()
{
	DWORD dwSize;
	*this >> dwSize;
	return dwSize;
}

inline size_t CSerialFile::read ( void* pbuffer, DWORD dwSize )
{
	GASSERT(m_FileStream&&"CSerialFile::read()");
	GASSERT(pbuffer&&"CSerialFile::read()");
	
	size_t rdcount;

	if ( m_emCrypt_Type != EMRCRYPT_BYTE_TYPE_NONE )
	{
		rdcount = AssetKeyEnvelope::Read(m_FileStream, m_keyEnvelope, pbuffer, dwSize);
		m_cCrypt.SetType(m_emCrypt_Type);
		if (rdcount == 1) m_cCrypt.Decrypt( (BYTE*)pbuffer, dwSize );
	}
	else
	{
		rdcount = AssetKeyEnvelope::Read(m_FileStream, m_keyEnvelope, pbuffer, dwSize);
	}

	GASSERT(rdcount==1&&"CSerialFile::read()");

	if ( rdcount!=1 )
	{
		CDebugSet::ToLogFile ( "file read error : %s", m_szFileName );
	}

	return rdcount;
}

inline size_t CSerialFile::write ( const void* pbuffer, DWORD dwSize )
{
	GASSERT(m_FileStream&&"CSerialFile::write()");
	GASSERT(pbuffer&&"CSerialFile::write()");

	size_t wtcount(0);

	if ( m_emCrypt_Type != EMRCRYPT_BYTE_TYPE_NONE )
	{
		BYTE *ptemp = new BYTE[dwSize];
		memcpy ( ptemp, pbuffer, sizeof(BYTE)*dwSize );

		m_cCrypt.SetType(m_emCrypt_Type);
		m_cCrypt.Encrypt((BYTE*)ptemp, dwSize);

		wtcount = AssetKeyEnvelope::Write(m_FileStream, m_keyEnvelope, ptemp, dwSize);
		GASSERT(wtcount==1&&"CSerialFile::write()");

		if ( wtcount!=1 )
		{
			CDebugSet::ToLogFile ( "file write error : %s", m_szFileName );
		}

		delete[] ptemp;
	}
	else
	{
		wtcount = AssetKeyEnvelope::Write(m_FileStream, m_keyEnvelope, pbuffer, dwSize);
		GASSERT(wtcount==1&&"CSerialFile::write()");
	}

	return wtcount;
}

BOOL CSerialFile::WriteBuffer ( const void *pBuffer, DWORD Size )
{
	if (Size == 0) return TRUE;
	if (!m_FileStream || !pBuffer || m_OpenType != FOT_WRITE) return FALSE;
	return write(pBuffer, Size) == 1;
}

BOOL CSerialFile::ReadBuffer ( void* pBuffer, DWORD Size )
{
	if (Size == 0) return TRUE;
	if (!m_FileStream || !pBuffer || m_OpenType != FOT_READ) return FALSE;
	return read(pBuffer, Size) == 1;
}

BOOL CSerialFile::operator << ( short Value )
{
	GASSERT(m_OpenType==FOT_WRITE);
	int Num = 0;

	Num = (int)write ( &Value, sizeof(Value) );

	return TRUE;
}

BOOL CSerialFile::operator << ( int Value )
{
	GASSERT(m_OpenType==FOT_WRITE);
	int Num = 0;

	Num = (int)write ( &Value, sizeof(Value) );

	return TRUE;
}

BOOL CSerialFile::operator << ( WORD Value )
{
	GASSERT(m_OpenType==FOT_WRITE);
	int Num = 0;

	Num = (int)write ( &Value, sizeof(Value) );

	return TRUE;
}

BOOL CSerialFile::operator << ( DWORD Value )
{
	GASSERT(m_OpenType==FOT_WRITE);
	return write ( &Value, sizeof(Value) ) == 1;
}

BOOL CSerialFile::operator << ( UINT Value )
{
	GASSERT(m_OpenType==FOT_WRITE);
	int Num = 0;

	Num = (int)write ( &Value, sizeof(Value) );

	return TRUE;
}

BOOL CSerialFile::operator << ( float Value )
{
	GASSERT(m_OpenType==FOT_WRITE);
	int Num = 0;

	Num = (int)write ( &Value, sizeof(Value) );

	return TRUE;
}

BOOL CSerialFile::operator << ( double Value )
{
	GASSERT(m_OpenType==FOT_WRITE);
	int Num = 0;

	Num = (int)write ( &Value, sizeof(Value) );

	return TRUE;
}

BOOL CSerialFile::operator << ( D3DVECTOR Value )
{
	GASSERT(m_OpenType==FOT_WRITE);
	int Num = 0;

	Num = (int)write ( &Value, sizeof(Value) );

	return TRUE;
}

BOOL CSerialFile::operator << ( D3DCOLORVALUE &Value )
{
	GASSERT(m_OpenType==FOT_WRITE);
	int Num = 0;

	Num = (int)write ( &Value, sizeof(Value) );

	return TRUE;
}

BOOL CSerialFile::operator << ( D3DBLEND &Value )
{
	GASSERT(m_OpenType==FOT_WRITE);
	int Num = 0;

	Num = (int)write ( &Value, sizeof(Value) );

	return TRUE;
}

BOOL CSerialFile::operator << ( BYTE Value )
{
	GASSERT(m_OpenType==FOT_WRITE);
	int Num = 0;

	Num = (int)write ( &Value, sizeof(Value) );

	return TRUE;
}

BOOL CSerialFile::operator << ( char Value )
{
	GASSERT(m_OpenType==FOT_WRITE);
	int Num = 0;

	Num = (int)write ( &Value, sizeof(Value) );

	return TRUE;
}

BOOL CSerialFile::operator << ( bool Value )
{
	GASSERT(m_OpenType==FOT_WRITE);
	int Num = 0;

	Num = (int)write ( &Value, sizeof(Value) );

	return TRUE;
}

BOOL CSerialFile::operator << ( const std::string &str )
{
	GASSERT(m_OpenType==FOT_WRITE);
	int Num = 0;

	*this << DWORD(str.length()+1);
	
	Num = (int)write ( str.c_str(), sizeof(char)*(DWORD(str.length())+1) );

	return TRUE;
}

BOOL CSerialFile::operator >> ( short &Value )
{
	GASSERT(m_OpenType==FOT_READ);
	int Num = 0;

	Value = FALSE;
	Num = (int)read ( &Value, sizeof(Value) );

	return TRUE;
}

BOOL CSerialFile::operator >> ( int &Value )
{
	GASSERT(m_OpenType==FOT_READ);
	int Num = 0;

	Value = FALSE;
	Num = (int)read ( &Value, sizeof(Value) );

	return TRUE;
}

BOOL CSerialFile::operator >> ( WORD &Value )
{
	GASSERT(m_OpenType==FOT_READ);
	int Num = 0;

	Value = FALSE;
	Num = (int)read ( &Value, sizeof(Value) );

	return TRUE;
}

BOOL CSerialFile::operator >> ( DWORD &Value )
{
	GASSERT(m_OpenType==FOT_READ);
	DWORD stored = 0;
	if (read ( &stored, sizeof(stored) ) != 1) return FALSE;
	Value = stored;
	return TRUE;
}

BOOL CSerialFile::operator >> ( UINT &Value )
{
	GASSERT(m_OpenType==FOT_READ);
	int Num = 0;

	Num = (int)read ( &Value, sizeof(Value) );

	return TRUE;
}

BOOL CSerialFile::operator >> ( float &Value )
{
	GASSERT(m_OpenType==FOT_READ);
	int Num = 0;

	Num = (int)read ( &Value, sizeof(Value) );

	return TRUE;
}

BOOL CSerialFile::operator >> ( double &Value )
{
	GASSERT(m_OpenType==FOT_READ);
	int Num = 0;

	Num = (int)read ( &Value, sizeof(Value) );

	return TRUE;
}

BOOL CSerialFile::operator >> ( D3DVECTOR &Value )
{
	GASSERT(m_OpenType==FOT_READ);
	int Num = 0;

	Num = (int)read ( &Value, sizeof(Value) );

	return TRUE;
}

BOOL CSerialFile::operator >> ( D3DCOLORVALUE &Value )
{
	GASSERT(m_OpenType==FOT_READ);
	int Num = 0;

	Num = (int)read ( &Value, sizeof(Value) );

	return TRUE;
}

BOOL CSerialFile::operator >> ( D3DBLEND &Value )
{
	GASSERT(m_OpenType==FOT_READ);
	int Num = 0;

	Num = (int)read ( &Value, sizeof(Value) );

	return TRUE;
}

BOOL CSerialFile::operator >> ( BYTE &Value )
{
	GASSERT(m_OpenType==FOT_READ);
	int Num = 0;

	Value = FALSE;
	Num = (int)read ( &Value, sizeof(Value) );

	return TRUE;
}

BOOL CSerialFile::operator >> ( char &Value )
{
	GASSERT(m_OpenType==FOT_READ);
	int Num = 0;

	Value = FALSE;
	Num = (int)read ( &Value, sizeof(Value) );

	return TRUE;
}

BOOL CSerialFile::operator >> ( bool &Value )
{
	GASSERT(m_OpenType==FOT_READ);
	int Num = 0;

	Value = FALSE;
	Num = (int)read ( &Value, sizeof(Value) );

	return TRUE;
}

BOOL CSerialFile::operator >> ( std::string &str )
{
	GASSERT(m_OpenType==FOT_READ);
	int Num = 0;

	DWORD dwSize;
	*this >> dwSize;
	
	char *szBuffer = new char[dwSize];
	Num = (int)read ( szBuffer, sizeof(char)*(dwSize) );

	str = szBuffer;
	delete[] szBuffer;

	return TRUE;
}


void CSerialFile::DumpToDisk_Increment( std::string strPATH )
{
	CString strTEXT;
	strTEXT.Format( "FILE_DUMP_%d", m_nLastDump );
	DumpToDisk( strPATH.c_str(), strTEXT.GetString() );
	++ m_nLastDump;
}

void CSerialFile::DumpToDisk( std::string strPATH, std::string strFILE )
{
	if ( strPATH.size() == 0 )
	{
		CString strAppPath;

		TCHAR szPath[MAX_PATH] = {0};
		GetModuleFileName(::AfxGetInstanceHandle(), szPath, MAX_PATH);
		strAppPath = szPath;

		if ( !strAppPath.IsEmpty() )
		{
			DWORD dwFind = strAppPath.ReverseFind ( '\\' );
			if ( dwFind != -1 )
			{
				CString m_strAppPath = strAppPath.Left ( dwFind );

				if ( !m_strAppPath.IsEmpty() )
					if ( m_strAppPath.GetAt(0) == '"' )
						m_strAppPath = m_strAppPath.Right ( m_strAppPath.GetLength() - 1 );

				m_strAppPath += "\\";
				strPATH =  m_strAppPath.GetString() ;
			}
		}
	}

	char szPathName[MAX_PATH] = "";
	StringCchCopy( szPathName, MAX_PATH, strPATH.c_str() );
	StringCchCat( szPathName, MAX_PATH, "_DUMP_" );
	StringCchCat( szPathName, MAX_PATH, "\\" );
	StringCchCat( szPathName, MAX_PATH, strFILE.c_str() );

	FILE* pFileOutput = NULL;
	pFileOutput = fopen( szPathName, "wb" );
	if ( !pFileOutput )
	{
		CDebugSet::MsgBox( "CSerialFile::DumpToDisk Unable to create File %s", szPathName );
		return;
	}

	const __int64 saved = _ftelli64(m_FileStream);
	bool ok = saved >= 0 && _fseeki64(m_FileStream, 0, SEEK_END) == 0;
	const __int64 end = ok ? _ftelli64(m_FileStream) : -1;
	if (end < saved || _fseeki64(m_FileStream, saved, SEEK_SET)) ok = false;
	unsigned char buffer[64 * 1024];
	__int64 remaining = end - saved;
	while (ok && remaining > 0)
	{
		const DWORD count = static_cast<DWORD>(remaining < sizeof(buffer) ? remaining : sizeof(buffer));
		if (AssetKeyEnvelope::Read(m_FileStream, m_keyEnvelope, buffer, count) != 1 || fwrite(buffer, 1, count, pFileOutput) != count) { ok = false; break; }
		remaining -= count;
	}
	if (fclose(pFileOutput)) ok = false;
	if (_fseeki64(m_FileStream, saved, SEEK_SET)) ok = false;
	if (!ok) CDebugSet::ToLogFile("ERROR : CSerialFile::DumpToDisk failed: %s", m_szFileName);
}

BOOL CSerialFile::operator << ( D3DXVECTOR2 Value )
{
	GASSERT(m_OpenType==FOT_WRITE);
	int Num = 0;

	Num = (int)write ( &Value, sizeof(Value) );

	return TRUE;
}

BOOL CSerialFile::operator << ( D3DXVECTOR3 Value )
{
	GASSERT(m_OpenType==FOT_WRITE);
	int Num = 0;

	Num = (int)write ( &Value, sizeof(Value) );

	return TRUE;
}

BOOL CSerialFile::operator << ( D3DXVECTOR4 Value )
{
	GASSERT(m_OpenType==FOT_WRITE);
	int Num = 0;

	Num = (int)write ( &Value, sizeof(Value) );

	return TRUE;
}

BOOL CSerialFile::operator << ( D3DXMATRIX Value )
{
	GASSERT(m_OpenType==FOT_WRITE);
	int Num = 0;

	Num = (int)write ( &Value, sizeof(Value) );

	return TRUE;
}

BOOL CSerialFile::operator >> ( D3DXVECTOR2 &Value )
{
	GASSERT(m_OpenType==FOT_READ);
	int Num = 0;

	Num = (int)read ( &Value, sizeof(Value) );

	return TRUE;
}

BOOL CSerialFile::operator >> ( D3DXVECTOR3 &Value )
{
	GASSERT(m_OpenType==FOT_READ);
	int Num = 0;

	Num = (int)read ( &Value, sizeof(Value) );

	return TRUE;
}

BOOL CSerialFile::operator >> ( D3DXVECTOR4 &Value )
{
	GASSERT(m_OpenType==FOT_READ);
	int Num = 0;

	Num = (int)read ( &Value, sizeof(Value) );

	return TRUE;
}

BOOL CSerialFile::operator >> ( D3DXMATRIX &Value )
{
	GASSERT(m_OpenType==FOT_READ);
	int Num = 0;

	Num = (int)read ( &Value, sizeof(Value) );

	return TRUE;
}