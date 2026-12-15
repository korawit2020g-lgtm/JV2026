
// EditorItemDlg.h : header file
//

#pragma once

#include "./Search.h"
#include <d3d9.h>
#include <string>

class	CsheetWithTab;
struct	SITEM;

// CEditorItemDlg dialog
class CEditorItemDlg : public CDialog
{
// Construction
public:
	CEditorItemDlg(CWnd* pParent = NULL);	// standard constructor

// Dialog Data
	enum { IDD = IDD_EDITORITEM_DIALOG };

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV support

public:
	CsheetWithTab	*m_pSheetTab;
	CSearch			m_SearchDlg;

	bool			DataLoad();
	bool			DataSave();

public:
	std::vector<SSEARCH>	m_vec;

	void			SetPreviewItem( SITEM* pItem );
	void			ClearPreviewItem();

private:
	void			InitIconPreviewD3D();
	void			CleanupIconPreviewD3D();
	bool			EnsureCachedTextureSurface( const char* szTexFile );
	void			BuildIconBitmapFromSurface( WORD wIconX, WORD wIconY );
	void			CalcPreviewRects();

	IDirect3D9*			m_pPreviewD3D;
	IDirect3DDevice9*	m_pPreviewDevice;
	IDirect3DSurface9*	m_pCachedSurface;
	std::string			m_strCachedTexFile;
	UINT				m_nCachedTexW;
	UINT				m_nCachedTexH;
	HBITMAP				m_hIconBitmap;
	bool				m_bHasIcon;
	CString				m_strPreviewLine1;
	CString				m_strPreviewLine2;
	CRect				m_rcIconSlot;
	CRect				m_rcIconInfo;

// Implementation
protected:
	HICON m_hIcon;

	// Generated message map functions
	virtual BOOL OnInitDialog();
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	DECLARE_MESSAGE_MAP()

protected:
	virtual void PostNcDestroy();

public:
	afx_msg void OnClose();
	afx_msg void OnBnClickedLoadItem();
	afx_msg void OnBnClickedSaveItem();
	afx_msg void OnBnClickedLoadCsv();
	afx_msg void OnBnClickedSaveCsv();
	afx_msg void OnBnClickedSearch();
	afx_msg void OnBnClickedLoadCsvRopt();
	afx_msg void OnBnClickedSaveCsvRopt();
};
