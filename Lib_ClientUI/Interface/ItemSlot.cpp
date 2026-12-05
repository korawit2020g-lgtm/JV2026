#include "StdAfx.h"
#include "./ItemSlot.h"
#include "./ItemImage.h"
#include "./InnerInterface.h"
#include "./ItemMove.h"
#include "./BasicTextBox.h"
#include "../../Lib_Engine/DxCommon/DxFontMan.h"
#include "./UITextControl.h"
#include "../../Lib_Engine/DxCommon/d3dfont.h"
#include "./GameTextControl.h"

#include <new>

namespace
{
    void ResetUiInventoryCell(SINVENITEM& item)
    {
        // SINVENITEM has an anonymous union whose default constructor does not
        // activate/initialize sSaveData. Initialize only this UI-owned cache.
        ::new (static_cast<void*>(&item.sSaveData)) SINVENITEM_SAVE;
        item.wBackX=0;
        item.wBackY=0;
    }
}

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

const int CItemSlot::nOUTOFRANGE = -1;

CItemSlot::CItemSlot () :
	m_pMouseOver ( NULL ),
    m_nIndex ( nOUTOFRANGE ),
	m_nMaxColumn ( 0 ),
	m_bBLOCK ( false )
{
    for (int i=0;i<nLIMIT_COLUMN;++i) ResetUiInventoryCell(m_InvenItem[i]);
    ResetUiInventoryCell(m_InvalidInvenItem);
	SecureZeroMemory ( m_pItemImageArray, sizeof( m_pItemImageArray ) );	
	SecureZeroMemory ( m_pNumberBoxArray, sizeof( m_pNumberBoxArray ) );

#if defined( BUILD_EP7 ) || defined( BUILD_EP6 ) || defined( BUILD_EP4 )
	m_pBlock = NULL;
#else
	memset ( m_pBlockEx, 0, sizeof ( CUIControl* ) * nBLOCK_MAX );
#endif // 
}

CItemSlot::~CItemSlot ()
{
}

void CItemSlot::CreateSubControl ( int nMaxColumn, BOOL bNumberUse )
{
	m_nMaxColumn = nMaxColumn<0 ? 0 : (nMaxColumn>nLIMIT_COLUMN ? nLIMIT_COLUMN : nMaxColumn);

	{	//	밑바닥 배경
		CString	strSlotBack[nLIMIT_COLUMN] = 
		{
			"ITEM_IMAGE_BACK0",
			"ITEM_IMAGE_BACK1",
			"ITEM_IMAGE_BACK2",
			"ITEM_IMAGE_BACK3",
			"ITEM_IMAGE_BACK4",
			"ITEM_IMAGE_BACK5",
			"ITEM_IMAGE_BACK6",
			"ITEM_IMAGE_BACK7",
			"ITEM_IMAGE_BACK8",
			"ITEM_IMAGE_BACK9"
		};

		for ( int i = 0; i < m_nMaxColumn; i++ )
		{
			m_pItemImageArray[i] = CreateItemImage ( strSlotBack[i].GetString (), ITEM_IMAGE0 + i );			
		}
	}

	if ( bNumberUse )
	{
		CreateNumberBox ();
	}

	m_pMouseOver = new CUIControl;
	m_pMouseOver->CreateSub ( this, "ITEM_MOUSE_OVER" );
	RegisterControl ( m_pMouseOver );

#if defined( BUILD_EP7 ) || defined( BUILD_EP6 ) || defined( BUILD_EP4 )
	m_pBlock = new CUIControl;
	m_pBlock->CreateSub ( this, "ITEM_SLOT_BLOCK" );	
	RegisterControl ( m_pBlock );
#else
	CString	strSlotBlock[nBLOCK_MAX] = 
	{
		"MODERN_ITEM_SLOT_BLOCK_X0",
		"MODERN_ITEM_SLOT_BLOCK_X1",
		"MODERN_ITEM_SLOT_BLOCK_X2",
		"MODERN_ITEM_SLOT_BLOCK_X3",
		"MODERN_ITEM_SLOT_BLOCK_X4",
		"MODERN_ITEM_SLOT_BLOCK_X5"
	};

	for (int i = 0 ; i < nBLOCK_MAX ; i++ )
	{
		m_pBlockEx[i] = new CUIControl;
		m_pBlockEx[i]->CreateSub ( this, strSlotBlock[i].GetString () );	
		m_pBlockEx[i]->SetVisibleSingle ( FALSE );
		RegisterControl ( m_pBlockEx[i] );
	}
#endif //

}

CItemImage*	CItemSlot::CreateItemImage ( const char* szControl, UIGUID ControlID )
{
	CItemImage* pItemImage = new CItemImage;
	pItemImage->CreateSub ( this, szControl, UI_FLAG_DEFAULT, ControlID );
	pItemImage->CreateSubControl ();
	RegisterControl ( pItemImage );

	return pItemImage;
}

SINVENITEM& CItemSlot::GetItemImage(int nIndex)
{
    if (!IsValidItemIndex(nIndex))
    {
        ResetUiInventoryCell(m_InvalidInvenItem);
        return m_InvalidInvenItem;
    }
    return m_InvenItem[nIndex];
}

void CItemSlot::ResetItemImage ( int nIndex )
{
    if (!IsValidItemIndex(nIndex)) return;
    if (m_pItemImageArray[nIndex]) m_pItemImageArray[nIndex]->ResetItem();
    ResetUiInventoryCell(m_InvenItem[nIndex]);
}

void CItemSlot::SetItemImage ( int nIndex, SINVENITEM& ref_InvenItem )
{
	if ( !IsValidItemIndex(nIndex) )
	{
//		GASSERT ( 0 && "범위를 넘어섭니다." );
		return ;
	}

	SITEMCUSTOM &sItemCustom = ref_InvenItem.sItemCustom;
	SITEM* pItem = GLItemMan::GetInstance().GetItem ( sItemCustom.sNativeID );
	if ( !pItem )
	{
		GASSERT ( 0 && "등록되지 않은 ID입니다." );
		ResetItemImage(nIndex);
		return ;
	}
    
	CItemImage* pItemImage = m_pItemImageArray[nIndex];
    if (!pItemImage) {ResetItemImage(nIndex);return;}
	pItemImage->SetItem ( pItem->sBasicOp.sICONID, pItem->GetInventoryFile(), pItem->sBasicOp.sNativeID );

	/*item wrapper, Juver, 2018/01/12 */
	if ( pItem->sBasicOp.emItemType == ITEM_WRAPPER_BOX )
	{
		SITEM* pitem_disguise = GLItemMan::GetInstance().GetItem( sItemCustom.nidDISGUISE );
		if ( pitem_disguise )
			pItemImage->SetBackItem( pitem_disguise->sBasicOp.sICONID, pitem_disguise->GetInventoryFile() );
	}

	m_InvenItem[nIndex] = ref_InvenItem;
}

void CItemSlot::Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{
    SetItemIndex ( nOUTOFRANGE );
	if (m_pMouseOver) m_pMouseOver->SetVisibleSingle ( FALSE );
    
	CUIGroup::Update ( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );

	if ( m_pNumberBoxArray[0] )
	{
		for ( int i = 0; i < m_nMaxColumn; i++ )
		{
			ResetNumber ( i );

			SNATIVEID sNativeID = m_InvenItem[i].sItemCustom.sNativeID;
			if ( sNativeID != NATIVEID_NULL () )
			{	
				SITEM* pItemData = GLItemMan::GetInstance().GetItem ( sNativeID );
				if ( pItemData )
				{
					const WORD wPileNum = pItemData->sDrugOp.wPileNum;
					const WORD wTurnNum = m_InvenItem[i].sItemCustom.wTurnNum;						

					//	NOTE
					//		겹쳐짐 개수 표시
					//
					if ( wPileNum>1 || wTurnNum>1 )
					{
						SetNumber ( i, wTurnNum, wPileNum );
					}


				}
			}
		}
	}
}

void CItemSlot::TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg )
{
	switch ( ControlID )
	{
	case ITEM_IMAGE0:
	case ITEM_IMAGE1:
	case ITEM_IMAGE2:
	case ITEM_IMAGE3:
	case ITEM_IMAGE4:
	case ITEM_IMAGE5:
	case ITEM_IMAGE6:
	case ITEM_IMAGE7:
	case ITEM_IMAGE8:
	case ITEM_IMAGE9:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{
				m_nIndex = ControlID - ITEM_IMAGE0;
                if (!IsValidItemIndex(m_nIndex) || !m_pItemImageArray[m_nIndex])
                {m_nIndex=nOUTOFRANGE;return;}			

#if !defined( BUILD_EP7 ) && !defined( BUILD_EP6 ) && !defined( BUILD_EP4 )
				if ( m_bBLOCK && m_pItemImageArray[m_nIndex]->GetItem () == NATIVEID_NULL () )
				{
					CInnerInterface::GetInstance().InfoDisplayShowCommonSingleLine( ID2GAMEINTEXT( "MODERN_INVENTORY_INVALID_SLOT" ), NS_UITEXTCOLOR::DARKLBUE );
				}
#endif //

				if ( !CInnerInterface::GetInstance().IsFirstItemSlot () ) return ;								

				//	마우스 표시 테두리
				if ( m_pItemImageArray[m_nIndex]->GetItem () != NATIVEID_NULL () )
				{
					const UIRECT& rcImagePos = m_pItemImageArray[m_nIndex]->GetGlobalPos ();
					const UIRECT& rcImageLocalPos = m_pItemImageArray[m_nIndex]->GetLocalPos ();
					m_pMouseOver->SetLocalPos ( rcImageLocalPos );
					m_pMouseOver->SetGlobalPos ( rcImagePos );
					m_pMouseOver->SetVisibleSingle ( TRUE );
				}

				//	스냅, 스킬 이미지 붙이기
				CItemMove* pItemMove = CInnerInterface::GetInstance().GetItemMove ();
				if ( !pItemMove )
				{
					GASSERT ( 0 && "CItemMove가 널입니다." );
					return ;
				}

				if ( pItemMove->GetItem () != NATIVEID_NULL () )
				{
					const UIRECT& rcSlotPos = m_pItemImageArray[m_nIndex]->GetGlobalPos ();
					pItemMove->SetGlobalPos ( rcSlotPos );						

					AddMessageEx ( UIMSG_MOUSEIN_ITEMSLOT | UIMSG_TOTOPPARENT );
				}
			}
		}
		break;
	};
}

CBasicTextBox* CItemSlot::CreateNumberBox ( const char* szControl )
{
	CD3DFontPar* pFont8 = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 8, D3DFONT_SHADOW | D3DFONT_ASCII );

	CBasicTextBox* pTextBox = new CBasicTextBox;
	pTextBox->CreateSub ( this, szControl );
    pTextBox->SetFont ( pFont8 );
	pTextBox->SetTextAlign ( TEXT_ALIGN_RIGHT );
	RegisterControl ( pTextBox );

	return pTextBox;
}

void CItemSlot::SetNumber ( int nIndex, int nNumber, int nMaxNumber )
{
    if (!IsValidItemIndex(nIndex) || !m_pNumberBoxArray[nIndex]) return;
	CString strNumber;
	strNumber.Format ( "%d", nNumber );
	DWORD dwColor = NS_UITEXTCOLOR::GREENYELLOW;
	if ( nNumber == nMaxNumber ) dwColor = NS_UITEXTCOLOR::ORANGE;
	m_pNumberBoxArray[nIndex]->SetOneLineText ( strNumber, dwColor );
	m_pNumberBoxArray[nIndex]->SetVisibleSingle ( TRUE );
}

void CItemSlot::ResetNumber ( int nIndex )
{
    if (!IsValidItemIndex(nIndex) || !m_pNumberBoxArray[nIndex]) return;
	m_pNumberBoxArray[nIndex]->ClearText ();
	m_pNumberBoxArray[nIndex]->SetVisibleSingle ( FALSE );
}

void CItemSlot::CreateNumberBox ()
{
	{	//	밑바닥 배경
		CString	strSlotBack[nLIMIT_COLUMN] = 
		{
			"ITEM_NUMBER0",
			"ITEM_NUMBER1",
			"ITEM_NUMBER2",
			"ITEM_NUMBER3",
			"ITEM_NUMBER4",
			"ITEM_NUMBER5",
			"ITEM_NUMBER6",
			"ITEM_NUMBER7",
			"ITEM_NUMBER8",
			"ITEM_NUMBER9"
		};

		for ( int i = 0; i < m_nMaxColumn; i++ )
		{
			m_pNumberBoxArray[i] = CreateNumberBox ( strSlotBack[i].GetString () );			
		}
	}
}

void	CItemSlot::SetBLOCK ()
{
	m_bBLOCK = true;

#if defined( BUILD_EP7 ) || defined( BUILD_EP6 ) || defined( BUILD_EP4 )
	m_pBlock->SetUseRender ( TRUE );
	m_pBlock->SetVisibleSingle ( TRUE );
	m_pBlock->SetDiffuse (D3DCOLOR_ARGB(125,0,0,0));
#else
	for ( int i=0; i<nBLOCK_MAX; i++ )
		m_pBlockEx[i]->SetVisibleSingle ( TRUE );
#endif //
}

void	CItemSlot::ResetBLOCK ()
{
	m_bBLOCK = false;

#if defined( BUILD_EP7 ) || defined( BUILD_EP6 ) || defined( BUILD_EP4 )
	m_pBlock->SetUseRender ( FALSE );
	m_pBlock->SetVisibleSingle ( FALSE );
#else
	for ( int i=0; i<nBLOCK_MAX; i++ )
		m_pBlockEx[i]->SetVisibleSingle ( FALSE );
#endif //
	
}