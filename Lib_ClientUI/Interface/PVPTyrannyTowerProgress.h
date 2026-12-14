#pragma	once

#include "../../Lib_Engine/GUInterface/UIGroup.h"

#include "../../Lib_Client/G-Logic/GLPVPTyrannyData.h"

class	CBasicProgressBar;
class	CBasicTextBox;

class CPVPTyrannyTowerProgress : public CUIGroup
{
private:
	enum
	{
	};

public:
	CPVPTyrannyTowerProgress ();
	virtual	~CPVPTyrannyTowerProgress ();

public:
	void	CreateSubControl ();
	virtual	void Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl );
	virtual	HRESULT Render ( LPDIRECT3DDEVICEQ pd3dDevice );

	CBasicProgressBar*	m_pTowerStatus[TYRANNY_SCHOOL_SIZE];
	CUIControl*			m_pTowerOwner[TYRANNY_SCHOOL_SIZE];
	CUIControl*			m_pImageClub;

	// Unified 0% -> 100% Status Effect Gauge + Guild Logo Panel
	CUIControl*			m_pPanelBg;
	CUIControl*			m_pPanelBorderTop;
	CUIControl*			m_pPanelBorderBot;
	CUIControl*			m_pPanelBorderLeft;
	CUIControl*			m_pPanelBorderRight;
	CUIControl*			m_pClubFrameBg;
	CUIControl*			m_pClubLogoBar;
	CUIControl*			m_pBarTrack;
	CUIControl*			m_pBarFill;
	CUIControl*			m_pBarGlow;
	CBasicTextBox*		m_pTextOwner;
	CBasicTextBox*		m_pTextPercent;

	DWORD				m_dwClubID;
	DWORD				m_dwClubMarkVer;
	WORD				m_wOwnerSchool;
	float				m_fTargetPercent;
	float				m_fDisplayPercent;
	float				m_fEffectTime;
	float				m_fBarMaxWidth;
	float				m_fBarX;
	float				m_fBarY;
	float				m_fBarH;

private:
	CUIControl*			CreateSolidControl( float x, float y, float w, float h, D3DCOLOR color );
	void				UpdateProgressVisual();

public:
	void	UpdateInfo( WORD wOwner, float* fDamage, DWORD dwClubID, DWORD dwClubMarkVer );	
};
