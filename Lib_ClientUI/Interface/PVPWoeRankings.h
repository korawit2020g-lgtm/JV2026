#pragma once

#include "./UIWindowEx.h"

class CMultiModeButton;
class CBasicTextButton;
class CBasicTextBox;

class CPVPWoeRankings : public CUIWindowEx
{
	enum
	{
		WOE_RANK_BUTTON_GUILD = ET_CONTROL_NEXT,
		WOE_RANK_BUTTON_PLAYER,
		WOE_RANK_BUTTON_RESU,
		WOE_RANK_BUTTON_CLOSE,
	};

	enum
	{
		WOE_TAB_GUILD  = 0,
		WOE_TAB_PLAYER = 1,
		WOE_TAB_RESU   = 2,
		WOE_TAB_SIZE   = 3,

		WOE_MAX_ROWS   = 10,
		WOE_MAX_COLS   = 9,
	};

public:
	CPVPWoeRankings();
	virtual ~CPVPWoeRankings();

public:
	void	CreateSubControl();
	virtual	void SetVisibleSingle( BOOL bVisible );
	virtual	void TranslateUIMessage( UIGUID cID, DWORD dwMsg );
	virtual	void Update( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl );
	virtual	HRESULT Render( LPDIRECT3DDEVICEQ pd3dDevice );

private:
	CUIControl*			CreateSolidRect( float x, float y, float w, float h, D3DCOLOR col );
	CBasicTextBox*		CreateTextBox( float x, float y, float w, float h, CD3DFontPar* pFont, int nAlign );
	CBasicTextButton*	CreateTabButton( float x, float y, float w, float h, const char* szLabel, UIGUID id );
	void				ApplyColumnLayout( int nTab );
	void				RefreshCurrentPage();

private:
	CBasicTextButton*	m_pTabButton[WOE_TAB_SIZE];
	CUIControl*			m_pTabIndicator[WOE_TAB_SIZE];
	CBasicTextButton*	m_pButtonClose;
	CBasicTextBox*		m_pInfoExit;

	// Winner Banner
	CUIControl*			m_pWinnerLogo;
	CBasicTextBox*		m_pWinnerText;

	// Table Headers + 10 Rows + Own Row
	CBasicTextBox*		m_pColHeader[WOE_MAX_COLS];
	CUIControl*			m_pRowBg[WOE_MAX_ROWS];
	CUIControl*			m_pRowLogo[WOE_MAX_ROWS];
	CBasicTextBox*		m_pRowCell[WOE_MAX_ROWS][WOE_MAX_COLS];
	DWORD				m_dwRowClubID[WOE_MAX_ROWS];
	DWORD				m_dwRowMarkVer[WOE_MAX_ROWS];

	CUIControl*			m_pSelfRowBg;
	CUIControl*			m_pSelfLogo;
	CBasicTextBox*		m_pSelfCell[WOE_MAX_COLS];
	DWORD				m_dwSelfClubID;
	DWORD				m_dwSelfMarkVer;

	int					m_nPage;
	float				m_fUpdateTime;

public:
	void	SetVisiblePage( int nPage );
	void	UpdateRankings();
};
