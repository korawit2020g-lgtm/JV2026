#pragma once

#include "../../Lib_Client/G-Logic/GLMapAxisInfo.h"
#include "../../Lib_Engine/G-Logic/GLogic.h"
#include "../../Lib_Engine/Common/Unzipper.h"

namespace GroundZeroMinimapFallback
{
inline const char* Basename(const char* path)
{
	if (!path) return "";
	const char* name = path;
	for (const char* p = path; *p; ++p)
		if (*p == '\\' || *p == '/') name = p + 1;
	return name;
}

inline const char* MissingMember(WORD mainID, WORD subID, const char* level, const char* world)
{
	if (subID != 0 || _stricmp(Basename(world), "ground_zero.wld") != 0) return NULL;
	const char* name = Basename(level);
	if (mainID == 72 && _stricmp(name, "w_ground_zero_A.Lev") == 0) return "w_ground_zero_A.mmp";
	if (mainID == 73 && _stricmp(name, "w_ground_zero_B.Lev") == 0) return "w_ground_zero_B.mmp";
	if (mainID == 74 && _stricmp(name, "w_ground_zero_C.Lev") == 0) return "w_ground_zero_C.mmp";
	return NULL;
}

inline bool TryLoad(bool hasCoordinates, WORD mainID, WORD subID, const char* level,
	const char* world, GLMapAxisInfo& fallback)
{
	if (hasCoordinates || !GLOGIC::bENGLIB_ZIPFILE) return false;
	const char* member = MissingMember(mainID, subID, level, world);
	if (!member) return false;
	CUnzipper archive;
	if (!archive.OpenZip(GLOGIC::strMAP_ZIPFILE.c_str())) return false;
	if (archive.GotoFile(member, FALSE)) return false;
	return fallback.LoadFile("w_ground_zero.Lev") && fallback.HasCoordinates() && fallback.GetMinMapTex()[0];
}
}
