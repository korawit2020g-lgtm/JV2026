/*!
 * \file MemoryXFile.h
 *
 * \author Juver
 * \date August 2017
 *
 * 
 */
#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include <vector>

class CMemoryXFile
{
public:
	CMemoryXFile();
	~CMemoryXFile();

	enum 
	{
		SKIN_HEADER_SIZE = 12,
		SKIN_VERSION	= 0x4D580001,
		SKIN_MAX_READ_VERSION = SKIN_VERSION,

		//used in version 0x0100
		SKIN_XOR_DATA	= 0x48,
		SKIN_DIFF_DATA	= 0x04,

		//key size
		XOR_KEY_SIZE	= 256,
	};

	static TBYTE m_skin_file_xor_key_v2[XOR_KEY_SIZE];
	static TBYTE m_skin_file_xor_key_v3[XOR_KEY_SIZE];
	static TBYTE m_skin_file_xor_key_v4[XOR_KEY_SIZE];

public:
	BYTE* m_Buffer;
	int m_nSize;
	int m_nFileType;

public:
	bool LoadFileDec( const char* szFileName );
	bool SaveFileEnc( const char* szFileName );
	bool DecryptSkin( FILE* pFile );
	bool EncryptSkin( FILE* pFile, const char* szFileName );
	bool DecryptSkinToTile( FILE* pFile, const char* szFileName );
	BYTE* GetData() { return m_Buffer; }
	int	GetSize() { return m_nSize; }
    // CPU-only writer for migration: preserves decoded bytes and the original type field.
    static bool EncodeBuffer(const BYTE* bytes, size_t length, int fileType, std::vector<BYTE>& encoded);
    int GetFileType() const { return m_nFileType; }
    // Encrypt* and Decrypt*ToFile consume FILE* on every return path;
    // DecryptSkin/DecryptTexture borrow FILE* and leave closing to the caller.
};