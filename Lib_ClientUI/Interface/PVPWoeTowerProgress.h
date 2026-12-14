#pragma	once

#include "../Lib_Engine/GUInterface/UIGroup.h"
#include "../Lib_Client/G-Logic/GLPVPWoeData.h"
#include <string>

class	CBasicProgressBar;
class	CBasicTextBox;

class CPVPWoeTowerProgress : public CUIGroup
{
private:
	enum
	{
	};

public:
	CPVPWoeTowerProgress ();
	virtual	~CPVPWoeTowerProgress ();

public:
	void	CreateSubControl ();
	virtual	void Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl );
	virtual	HRESULT Render ( LPDIRECT3DDEVICEQ pd3dDevice );

private:
	CUIControl*		m_pPanelBg;
	CUIControl*		m_pBorderTop;
	CUIControl*		m_pBorderBot;
	CUIControl*		m_pBorderLeft;
	CUIControl*		m_pBorderRight;
	CUIControl*		m_pClubFrameBg;
	CUIControl*		m_pClubMark;
	CUIControl*		m_pBarTrack;
	CUIControl*		m_pBarFill;
	CUIControl*		m_pBarGlow;
	CBasicTextBox*	m_pTextOwner;
	CBasicTextBox*	m_pTextPercent;

	DWORD			m_dwClubID;
	DWORD			m_dwClubMarkVer;
	std::string		m_strGuildName;
	float			m_fTargetPercent;
	float			m_fDisplayPercent;
	float			m_fEffectTime;
	float			m_fBarX;
	float			m_fBarY;
	float			m_fBarMaxWidth;
	float			m_fBarH;

private:
	CUIControl*		CreateSolidControl( float x, float y, float w, float h, D3DCOLOR color );
	void			UpdateProgressVisual();

public:
	void	UpdateInfo( WORD wOwner, float* fDamage );
	void	UpdateEmperiumInfo( DWORD dwClubID, DWORD dwClubMarkVer, const char* szGuildName, float fCapturePercent );
};
