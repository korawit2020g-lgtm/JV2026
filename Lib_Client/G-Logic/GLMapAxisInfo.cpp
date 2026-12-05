#include "stdafx.h"
#include "./GLMapAxisInfo.h"

#include "../../Lib_Engine/Common/GLTexFile.h"
#include "../../Lib_Engine/Common/Unzipper.h"
#include <fstream>
#include <sstream>
#include <cerrno>
#include <cstdlib>
#include "../../Lib_Engine/G-Logic/GLogic.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

namespace
{
bool AxisFinite(float value)
{
	DWORD bits = 0;
	memcpy(&bits, &value, sizeof(bits));
	return (bits & 0x7f800000U) != 0x7f800000U;
}
bool AxisFloatOK(float value, float limit)
{
	return AxisFinite(value) && value >= -limit && value <= limit;
}
bool AxisIntToken(const std::string& s)
{
	if (s.empty() || s.find('\0') != std::string::npos) return false;
	char* end = NULL; errno = 0;
	strtol(s.c_str(), &end, 10);
	return errno != ERANGE && end && *end == '\0' && end != s.c_str();
}
bool AxisFloatToken(const std::string& s)
{
	if (s.empty() || s.find('\0') != std::string::npos) return false;
	char* end = NULL; errno = 0;
	const double d = strtod(s.c_str(), &end);
	if (errno == ERANGE || !end || *end != '\0' || end == s.c_str()) return false;
	return AxisFloatOK(static_cast<float>(d), 10000000.0f);
}
bool AxisPlainTokensValid(gltexfile& file)
{
	gltexfile::VECSTRING* texture = file.findflag("MINIMAPNAME");
	gltexfile::VECSTRING* mx = file.findflag("MAPSIZE_X");
	gltexfile::VECSTRING* my = file.findflag("MAPSIZE_Y");
	gltexfile::VECSTRING* ts = file.findflag("TEXTURE_SIZE");
	gltexfile::VECSTRING* tp = file.findflag("TEXTURE_POS");
	if (!texture || !mx || !my || !ts || !tp || texture->size()!=2 || mx->size()!=3 || my->size()!=3 || ts->size()!=3 || tp->size()!=5) return false;
	if ((*texture)[1].empty() || (*texture)[1].size() >= MAX_PATH || (*texture)[1].find('\0') != std::string::npos) return false;
	if (!AxisIntToken((*mx)[1]) || !AxisIntToken((*mx)[2]) || !AxisIntToken((*my)[1]) || !AxisIntToken((*my)[2])) return false;
	for (int i=1; i<3; ++i) if (!AxisFloatToken((*ts)[i])) return false;
	for (int i=1; i<5; ++i) if (!AxisFloatToken((*tp)[i])) return false;
	return true;
}
}
std::string GLMapAxisInfo::m_strRootPath;

void GLMapAxisInfo::SetPath ( const char* szPath )
{
	m_strRootPath = szPath;
}

GLMapAxisInfo::GLMapAxisInfo(void)
{
	Reset();
}

void GLMapAxisInfo::Reset()
{
	m_strMapTexture.clear();
	m_nMapSizeX = m_nMapSizeY = 0;
	m_nMapStartX = m_nMapStartY = 0;
	m_vecTextureSize = D3DXVECTOR2(0.0f, 0.0f);
	for (int i = 0; i < 4; ++i) m_fTextureMapPos[i] = 0.0f;
	m_vecTexturePos = D3DXVECTOR4(0.0f, 0.0f, 0.0f, 0.0f);
}

GLMapAxisInfo::~GLMapAxisInfo(void)
{
}

bool GLMapAxisInfo::LoadFile ( const char *szFile )
{
	Reset();
	if (!szFile || !szFile[0]) return false;
	//미니맵 설정 파일 확장자로 변경
	CString	MapName;
	STRUTIL::ChangeExt(szFile,MapName,".mmp");
	
	std::string strFullPath = m_strRootPath + MapName.GetString();

	gltexfile cFILE;
	cFILE.reg_sep ( '\t' );
	cFILE.reg_sep ( ' ' );
	cFILE.reg_sep ( ',' );

	if( GLOGIC::bENGLIB_ZIPFILE )
		cFILE.SetZipFile( GLOGIC::strMAP_ZIPFILE );

	if ( !cFILE.open(strFullPath.c_str(),false) )
	{
		CDebugSet::ToLogFile ( "ERROR : GLMapAxisInfo::LoadFile(), %s", MapName.GetString() );
		return false;
	}

	if (cFILE.getparamnum("MINIMAPNAME") != 2 || cFILE.getparamnum("MAPSIZE_X") != 3 ||
		cFILE.getparamnum("MAPSIZE_Y") != 3 || cFILE.getparamnum("TEXTURE_SIZE") != 3 ||
		cFILE.getparamnum("TEXTURE_POS") != 5)
		return LoadLegacyFile(strFullPath.c_str(), MapName.GetString());
	if (!AxisPlainTokensValid(cFILE)) return false;
	cFILE.getflag ( "MINIMAPNAME", 1, 1, m_strMapTexture );

	cFILE.getflag ( "MAPSIZE_X", 1, 2, m_nMapSizeX );
	cFILE.getflag ( "MAPSIZE_X", 2, 2, m_nMapStartX );

	cFILE.getflag ( "MAPSIZE_Y", 1, 2, m_nMapSizeY );
	cFILE.getflag ( "MAPSIZE_Y", 2, 2, m_nMapStartY );

	cFILE.getflag ( "TEXTURE_SIZE", 1, 2, m_vecTextureSize.x );
	cFILE.getflag ( "TEXTURE_SIZE", 2, 2, m_vecTextureSize.y );

	cFILE.getflag ( "TEXTURE_POS", 1, 4, m_fTextureMapPos[0] );
	cFILE.getflag ( "TEXTURE_POS", 2, 4, m_fTextureMapPos[1] );
	cFILE.getflag ( "TEXTURE_POS", 3, 4, m_fTextureMapPos[2] );
	cFILE.getflag ( "TEXTURE_POS", 4, 4, m_fTextureMapPos[3] );

	if (m_nMapSizeX <= 0 || m_nMapSizeY <= 0 || !AxisFloatOK(m_vecTextureSize.x, 65536.0f) || !AxisFloatOK(m_vecTextureSize.y, 65536.0f) || m_vecTextureSize.x < 1.0f || m_vecTextureSize.y < 1.0f)
	{ Reset(); return false; }
	for (int i=0; i<4; ++i) if (!AxisFloatOK(m_fTextureMapPos[i], 10000000.0f)) { Reset(); return false; }
	 m_vecTexturePos = D3DXVECTOR4 ( m_fTextureMapPos[0]/m_vecTextureSize.x, m_fTextureMapPos[1]/m_vecTextureSize.y,
		m_fTextureMapPos[2]/m_vecTextureSize.x, m_fTextureMapPos[3]/m_vecTextureSize.y );

	return true;
}

bool GLMapAxisInfo::LoadLegacyFile ( const char* fullPath, const char* memberName )
{
	std::string raw;
	const size_t MAX_AXIS_BYTES = 1024 * 1024;
	if (GLOGIC::bENGLIB_ZIPFILE)
	{
		PBYTE bytes = NULL;
		CUnzipper zip;
		const UINT n = zip.UnzipToMemory(GLOGIC::strMAP_ZIPFILE.c_str(), memberName, bytes);
		if (!bytes || n == UINT_MAX || n == 0 || n > MAX_AXIS_BYTES) { delete [] bytes; return false; }
		raw.assign(reinterpret_cast<const char*>(bytes), n);
		delete [] bytes;
	}
	else
	{
		std::ifstream file(fullPath, std::ios::binary | std::ios::ate);
		if (!file) return false;
		const std::streamoff n = file.tellg();
		if (n <= 0 || n > MAX_AXIS_BYTES) return false;
		raw.resize(static_cast<size_t>(n));
		file.seekg(0);
		if (!file.read(&raw[0], static_cast<std::streamsize>(n))) return false;
	}
	// Historical MMP data may have an additional per-byte transformation
	// inside the archive. Only accept it when all fields parse successfully.
	for (size_t i = 0; i < raw.size(); ++i)
		raw[i] = static_cast<char>((static_cast<unsigned char>(raw[i]) - 23) ^ 19);
	if (raw.find('\0') != std::string::npos) return false;
	for (size_t i = 0; i < raw.size(); ++i) if (raw[i] == ',') raw[i] = ' ';
	std::istringstream lines(raw);
	std::string line, key, texture;
	int sx=0, sy=0, x=0, y=0;
	float tx=0, ty=0, pos[4]={0,0,0,0};
	unsigned found=0;
	while (std::getline(lines, line))
	{
		std::istringstream fields(line);
		if (!(fields >> key)) continue;
		if (key == "MINIMAPNAME" && (fields >> texture)) found |= 1;
		else if (key == "MAPSIZE_X" && (fields >> sx >> x)) found |= 2;
		else if (key == "MAPSIZE_Y" && (fields >> sy >> y)) found |= 4;
		else if (key == "TEXTURE_SIZE" && (fields >> tx >> ty)) found |= 8;
		else if (key == "TEXTURE_POS" && (fields >> pos[0] >> pos[1] >> pos[2] >> pos[3])) found |= 16;
	}
	if (found != 31 || texture.empty() || texture.size() >= MAX_PATH || sx <= 0 || sy <= 0 || !AxisFloatOK(tx, 65536.0f) || !AxisFloatOK(ty, 65536.0f) || tx < 1.0f || ty < 1.0f) return false;
	for (int i=0; i<4; ++i) if (!AxisFloatOK(pos[i], 10000000.0f)) return false;
	m_strMapTexture=texture; m_nMapSizeX=sx; m_nMapSizeY=sy; m_nMapStartX=x; m_nMapStartY=y;
	m_vecTextureSize=D3DXVECTOR2(tx,ty);
	for (int i=0; i<4; ++i) m_fTextureMapPos[i]=pos[i];
	m_vecTexturePos=D3DXVECTOR4(pos[0]/tx,pos[1]/ty,pos[2]/tx,pos[3]/ty);
	return true;
}
void GLMapAxisInfo::Convert2MapPos ( float fPosX, float fPosY, int &nMapPosX, int &nMapPosY ) const
{
	int nOriginPosX = (int) floor(fPosX);
	int nOriginPosY = (int) floor(fPosY);

	// 월드 좌표를 컨버트
	int nCur_X = nOriginPosX - m_nMapStartX; 
	int nCur_Y = nOriginPosY - m_nMapStartY;

	nMapPosX = nCur_X / 50;
	nMapPosY = nCur_Y / 50;
}

void GLMapAxisInfo::MapPos2MiniPos ( int nMapPosX, int nMapPosY, float &fPosX, float &fPosZ ) const
{
	fPosX = nMapPosX * 50.0f + m_nMapStartX;
	fPosZ = nMapPosY * 50.0f + m_nMapStartY;
}