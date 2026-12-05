#include "stdafx.h"
#include "./DaumGameCrypt.h"
#ifdef _WIN32
#include <comutil.h>

#pragma comment(lib, "comsupp.lib")
#endif

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CDaumGameCrypt::CDaumGameCrypt( void ) : m_bInit( FALSE )
#ifdef _WIN32
	, m_bOwnComInitialization(FALSE), m_dwComThread(0)
#else
	, m_pCryptor(NULL)
#endif
{
	Init();
}

CDaumGameCrypt::~CDaumGameCrypt( void )
{
	Destroy();
}

BOOL CDaumGameCrypt::Init( void )
{
	if( m_bInit == TRUE )
		return FALSE;
#ifdef _WIN32
	const HRESULT apartment = CoInitialize(NULL);
	if (FAILED(apartment) && apartment != RPC_E_CHANGED_MODE)
		return FALSE;
	// S_OK and S_FALSE each require a matching CoUninitialize. An existing
	// different apartment (RPC_E_CHANGED_MODE) does not increment that count.
	m_bOwnComInitialization = SUCCEEDED(apartment);
	m_dwComThread = GetCurrentThreadId();
	HRESULT result = m_pEncrypt.CreateInstance(DAUM::CLSID_Encrypt, NULL, CLSCTX_INPROC_SERVER);
	if (SUCCEEDED(result))
		result = m_pDecrypt.CreateInstance(DAUM::CLSID_Decrypt, NULL, CLSCTX_INPROC_SERVER);
	if (FAILED(result) || !m_pEncrypt || !m_pDecrypt)
	{
		Destroy();
		return FALSE;
	}
#else
	m_pCryptor	= new ::daum_encrypt_type;
#endif
	m_bInit = TRUE;
	return TRUE;
}

void CDaumGameCrypt::Destroy( void )
{
#ifdef _WIN32
	m_pEncrypt = NULL;
	m_pDecrypt = NULL;
	if (m_bOwnComInitialization)
	{
		// COM apartments belong to threads. Do not uninitialize a different
		// thread's apartment when an owner destroys this object incorrectly.
		if (m_dwComThread == GetCurrentThreadId()) CoUninitialize();
		else OutputDebugStringA("CDaumGameCrypt must be destroyed on its initialization thread.\n");
	}
	m_bOwnComInitialization = FALSE;
	m_dwComThread = 0;
#else
	if( m_pCryptor ) {
		delete m_pCryptor;
		m_pCryptor = NULL;
	}
#endif
	m_bInit = FALSE;
}

BOOL CDaumGameCrypt::SetKey( LPCTSTR szKey )
{
	if (!m_bInit || !szKey) return FALSE;
#ifdef _WIN32
	if (!m_pEncrypt || !m_pDecrypt) return FALSE;
	try {
		if (FAILED(m_pEncrypt->Init(_bstr_t(szKey))) || FAILED(m_pDecrypt->Init(_bstr_t(szKey))))
			return FALSE;
	}
	catch( const _com_error& ) {
		return FALSE;
	}
#else
	daum_encrypt_init( m_pCryptor, (LPTSTR) szKey );
#endif
	return TRUE;
}

BOOL CDaumGameCrypt::Encrypt( IN LPCTSTR szText, OUT LPTSTR szEncryptText, int nMaxSize )
{
	if (!szEncryptText || nMaxSize <= 0) return FALSE;
	if (!m_bInit || !szText) { szEncryptText[0] = 0; return FALSE; }
#ifdef _WIN32
	if (!m_pEncrypt) { szEncryptText[0] = 0; return FALSE; }
	try {
		m_pEncrypt->PutInput( _bstr_t( szText ) );
		const _bstr_t output(m_pEncrypt->GetOutput());
		LPCTSTR text = (LPCTSTR)output;
		if (!text || _tcslen(text) >= static_cast<size_t>(nMaxSize)) { szEncryptText[0] = 0; return FALSE; }
		if (FAILED(StringCchCopy(szEncryptText, nMaxSize, text))) { szEncryptText[0] = 0; return FALSE; }
	}
	catch( const _com_error& ) {
		szEncryptText[0] = 0;
		return FALSE;
	}
#else
	if( daum_encrypt( m_pCryptor, (LPTSTR) szText, _tcslen( szText ), szEncryptText, &nMaxSize ) != 0 )
			return FALSE;
#endif
	return TRUE;
}

BOOL CDaumGameCrypt::Decrypt( IN LPCTSTR szEncryptedText, OUT LPTSTR szText, int nMaxSize )
{
	if (!szText || nMaxSize <= 0) return FALSE;
	if (!m_bInit || !szEncryptedText) { szText[0] = 0; return FALSE; }
#ifdef _WIN32
	if (!m_pDecrypt) { szText[0] = 0; return FALSE; }
	try {
		m_pDecrypt->PutInput( _bstr_t( szEncryptedText ) );
		const _bstr_t output(m_pDecrypt->GetOutput());
		LPCTSTR text = (LPCTSTR)output;
		if (!text || _tcslen(text) >= static_cast<size_t>(nMaxSize)) { szText[0] = 0; return FALSE; }
		if (FAILED(StringCchCopy(szText, nMaxSize, text))) { szText[0] = 0; return FALSE; }
	}
	catch( const _com_error& ) {
		szText[0] = 0;
		return FALSE;
	}
#else
	if( daum_decrypt( m_pCryptor, (LPTSTR) szEncryptedText, _tcslen( szEncryptedText ), szText, &nMaxSize ) != 0 )
			return FALSE;
#endif
	return TRUE;
}
