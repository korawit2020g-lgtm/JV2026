#pragma	once

#include "./UIWindowEx.h"

class CModernRebuildInventoryPage;
class CBasicTextBox;
class CMultiModeButton;
class CBasicButton;

//--------------------------------------------------------------------
// RebuildInventoryWindow : √÷¡ÿ«ı
//--------------------------------------------------------------------
class CModernRebuildInventoryWindow : public CUIWindowEx	// ITEMREBUILD_MARK
{
protected:
	enum
	{
		MODERN_REBUILD_INVENTORY_MONEY_BUTTON = ET_CONTROL_NEXT,
		MODERN_REBUILD_INVENTORY_POINT_BUTTON,
		MODERN_WAR_CHIPS_INVENTORY_POINT_BUTTON,
		MODERN_REBUILD_INVENTORY_PAGE_INVEN,
		MODERN_REBUILD_INVENTORY_RADIO_BUTTON_0,
		MODERN_REBUILD_INVENTORY_RADIO_BUTTON_1,
		MODERN_REBUILD_INVENTORY_RADIO_BUTTON_2,
		MODERN_REBUILD_INVENTORY_HELP_BUTTON,
	};

	enum
	{
		MODERN_REBUILD_INVENTORY_PAGE_SIZE = 3,
	};

private:
	CModernRebuildInventoryPage*	m_pPage;
	CUIControl*					m_pBackGround;
	CBasicTextBox*				m_pMoneyTextBox;
	CBasicTextBox*				m_pPointTextBox;
	CBasicTextBox*				m_pWarChipsTextBox;
	CMultiModeButton*			m_pRadioButton[MODERN_REBUILD_INVENTORY_PAGE_SIZE];
	CBasicButton*				m_pHelpButton;
	int							m_nONE_VIEW_SLOT;

public:
	CModernRebuildInventoryWindow();
	virtual	~CModernRebuildInventoryWindow();

public:
	CMultiModeButton* CreateRadioButton( char* szControl, char* szText, const UIGUID& cID = NO_ID );
	void CreateSubControl();

public:
	virtual	void Update( INT x, INT y, BYTE LB, BYTE MB, BYTE RB, INT nScroll, FLOAT fElapsedTime, BOOL bFirstControl );
	virtual	void TranslateUIMessage( UIGUID ControlID, DWORD dwMsg );
	virtual HRESULT RestoreDeviceObjects( LPDIRECT3DDEVICEQ pd3dDevice );
	virtual	void SetVisibleSingle ( BOOL bVisible );

public:
	void SetOneViewSlot( const INT& nONE_VIEW_SLOT );

private:
	void	SetMoney ( LONGLONG Money );
	void	SetGamePoints ( DWORD dwPoint );
	void	SetWarChips ( DWORD dwWarChips );
	void	OpenPage( int nPage );
};