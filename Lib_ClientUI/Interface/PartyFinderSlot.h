#pragma	once

#include "../../Lib_Engine/GUInterface/UIGroup.h"

#include "../../Lib_Client/G-Logic/GLCharDefine.h"
#include "../../Lib_Client/G-Logic/GLPartyFinder.h"
#include "../../Lib_Client/G-Logic/GLGuildFinder.h"

class CBasicTextBox;
class CBasicTextButton;
class CBasicLineBox;

class	CPartyFinderSlot : public CUIGroup
{
	enum
	{
		PARTY_FINDER_SLOT_JOIN_BUTTON = NO_ID + 1,
	};


public:
	CPartyFinderSlot ();
	virtual	~CPartyFinderSlot ();

public:
	void	CreateSubControl ();

public:
	CBasicTextBox*	m_pTextLeaderInfo1;
	CBasicTextBox*	m_pTextLeaderInfo2;
	CBasicTextBox*	m_pTextLeaderInfo3;
	CBasicTextBox*	m_pTextLeaderInfo4;
	CBasicTextBox*	m_pTextLeaderInfo5;

	CUIControl*		m_pSchoolImage[GLSCHOOL_NUM];
	CUIControl*		m_pClassImage[GLCI_NUM_8CLASS];
	CUIControl*		m_pGuildMark;
	CUIControl*		m_pGuildRowBg;
	CUIControl*		m_pGuildRowLine;
	CBasicLineBox*	m_pBaseLineBox;

	CBasicLineBox*	m_pSelectImage;

	CBasicTextButton*	m_pButtonJoin;

	DWORD			m_dwPartyID;
	DWORD			m_dwMarkVer;
	bool m_bGuildMode;
	bool m_bGuildOnline;
	bool m_bGuildLayout;

public:
	virtual	void TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg );
	virtual	void Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl );
	virtual HRESULT Render ( LPDIRECT3DDEVICEQ pd3dDevice );

public:
	void	ConfigureGuildLayout( bool bAlternate );
	void	DataSet( const SPARTY_FINDER_RESULT* pParty );
	void DataSetGuild( const SGuildFinderRow* guild );
	void	DataReset();
	void	SlotSelect( BOOL bSelect );
};