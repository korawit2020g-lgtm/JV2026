#include "stdafx.h"

#include "./GameTextControl.h"
#include "./UITextControl.h"
#include "./InnerInterface.h"
#include "./GameItemShopPageType.h"
#include "./BasicTextButton.h"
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

    for (int slot=0; slot<m_categories.VisibleCount(); ++slot)
    {
        const int id=m_categories.VisibleId(slot);
        CBasicTextButton* button=new CBasicTextButton;
        button->CreateSub(this,"BASIC_TEXT_BUTTON22",UI_FLAG_XSIZE|UI_FLAG_YSIZE,GAME_ITEM_SHOP_TYPE_SPECIAL+id);
        button->CreateBaseButton("LIVE_SHOP_CATEGORY_BUTTON",CBasicTextButton::SIZE22,CBasicButton::RADIO_FLIP,
            m_categories.items[id].name.c_str(),_DEFAULT_FONT_SHADOW_FLAG);
        const UIRECT before=button->GetLocalPos();
        const UIRECT after(float(m_categories.x+(slot%m_categories.columns)*(m_categories.width+m_categories.gapX)),
            float(m_categories.y+(slot/m_categories.columns)*(m_categories.height+m_categories.gapY)),
            float(m_categories.width),float(m_categories.height));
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
