#include "stdafx.h"

#include "./GameTextControl.h"
#include "./UITextControl.h"
#include "./InnerInterface.h"
#include "./GameItemShopPageType.h"
#include "./BasicTextButton.h"
#include "./BasicTextBox.h"
#include "../../Lib_Engine/GUInterface/UIMan.h"
#include "../../Lib_Engine/DxCommon/DxFontMan.h"
#include "../../Lib_Engine/Core/NSRParam.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CGameItemShopPageType::CGameItemShopPageType() : m_nSelect(0)
{
    for (int i=0; i<GAME_ITEM_SHOP_CATEGORY_SIZE; ++i) m_categoryButtons[i]=NULL;
}

CGameItemShopPageType::~CGameItemShopPageType() {}

void CGameItemShopPageType::CreateSubControl()
{
    for (int id=0; id<GAME_ITEM_SHOP_CATEGORY_SIZE; ++id)
        m_categories.items[id].name=ID2GAMEWORD("GAME_ITEM_SHOP_PAGE_CATEGORY",id);

    CString path=CUIMan::GetPath();
    if (!path.IsEmpty() && path.Right(1)!="\\" && path.Right(1)!="/") path+="\\";
    path+="itemshop_categories.xml";
    std::string error;
    const bool loaded=ItemShopCategoryXml::Load(path,CD3DFontPar::nCodePage[RPARAM::emLangSet],m_categories,error);
    CDebugSet::ToLogFile("[ITEMSHOP_XML] categories=%s result=%s visible=%d default=%d detail=%s",
        path.GetString(),loaded?"loaded":"defaults",m_categories.VisibleCount(),m_categories.DefaultId(),error.c_str());

    CD3DFontPar* pHeaderFont = DxFontMan::GetInstance().LoadDxFont(_DEFAULT_FONT, 10, _DEFAULT_FONT_SHADOW_FLAG);
    CBasicTextBox* pHeader = new CBasicTextBox;
    pHeader->CreateSub(this, "LIVE_SHOP_CART_TITLE");
    pHeader->SetLocalPos(UIRECT(4.0f, 10.0f, 98.0f, 20.0f));
    pHeader->SetFont(pHeaderFont);
    pHeader->SetTextAlign(TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y);
    pHeader->SetText("\xCB\xC1\xC7\xB4\xCB\xC1\xD9\xE8", D3DCOLOR_XRGB(235, 205, 125));
    pHeader->SetNoMessage(TRUE);
    RegisterControl(pHeader);

    CUIControl* pRule = new CUIControl;
    pRule->CreateSub(this, "LIVE_SHOP_CART_DIVIDER");
    pRule->SetLocalPos(UIRECT(8.0f, 33.0f, 90.0f, 1.0f));
    pRule->SetDiffuse(D3DCOLOR_ARGB(180, 210, 178, 96));
    pRule->SetNoMessage(TRUE);
    RegisterControl(pRule);

    // Vertical stack on the right-side category panel (W=106, H=546)
    for (int slot=0; slot<m_categories.VisibleCount(); ++slot)
    {
        const int id=m_categories.VisibleId(slot);
        CBasicTextButton* button=new CBasicTextButton;
        button->CreateSub(this,"BASIC_TEXT_BUTTON22",UI_FLAG_XSIZE|UI_FLAG_YSIZE,GAME_ITEM_SHOP_TYPE_SPECIAL+id);
        button->CreateBaseButton("LIVE_SHOP_CATEGORY_BUTTON",CBasicTextButton::SIZE22,CBasicButton::RADIO_FLIP,
            m_categories.items[id].name.c_str(),_DEFAULT_FONT_SHADOW_FLAG);
        const UIRECT before=button->GetLocalPos();
        const UIRECT after(6.0f, 42.0f + float(slot) * 34.0f, 94.0f, 26.0f);
        button->AlignSubControl(before,after);
        button->SetLocalPos(after);
        RegisterControl(button);
        m_categoryButtons[id]=button;
    }
    DefaultSelect();
}

void CGameItemShopPageType::TranslateUIMessage(UIGUID controlID, DWORD message)
{
    CUIGroup::TranslateUIMessage(controlID,message);
    if (controlID<GAME_ITEM_SHOP_TYPE_SPECIAL || controlID>GAME_ITEM_SHOP_TYPE_VEHICLE || !CHECK_MOUSE_IN(message)) return;
    const int id=int(controlID-GAME_ITEM_SHOP_TYPE_SPECIAL);
    if (!m_categories.items[id].visible || !m_categoryButtons[id]) return;
    if (CHECK_LB_UP_LIKE(message))
    {
        m_nSelect=id;
        for (int i=0; i<GAME_ITEM_SHOP_CATEGORY_SIZE; ++i)
            if (m_categoryButtons[i]) m_categoryButtons[i]->SetFlip(i==m_nSelect);
        AddMessageEx(UIMSG_GAME_ITEM_SHOP_SELECT);
    }
    // Category names are visible on their buttons; no duplicate floating tooltip.
}

void CGameItemShopPageType::DefaultSelect()
{
    m_nSelect=m_categories.DefaultId();
    for (int i=0; i<GAME_ITEM_SHOP_CATEGORY_SIZE; ++i)
        if (m_categoryButtons[i]) m_categoryButtons[i]->SetFlip(i==m_nSelect);
}
