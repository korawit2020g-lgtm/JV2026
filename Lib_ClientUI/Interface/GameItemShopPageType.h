#pragma once

#include "../../Lib_Client/G-Logic/GLGameItemShopDef.h"
#include "../../Lib_Engine/GUInterface/UIGroup.h"
#include "./GameItemShopCategoryXml.h"

const DWORD UIMSG_GAME_ITEM_SHOP_SELECT = UIMSG_USER1;
class CBasicTextButton;

class CGameItemShopPageType : public CUIGroup
{
private:
    enum
    {
        GAME_ITEM_SHOP_TYPE_SPECIAL = NO_ID+1,
        GAME_ITEM_SHOP_TYPE_CONSUMABLE,
        GAME_ITEM_SHOP_TYPE_WEARABLE,
        GAME_ITEM_SHOP_TYPE_ACCESSORY,
        GAME_ITEM_SHOP_TYPE_PET,
        GAME_ITEM_SHOP_TYPE_VEHICLE
    };
    CBasicTextButton* m_categoryButtons[ItemShopCategoryXml::COUNT];
    ItemShopCategoryXml::Layout m_categories;
    int m_nSelect;

public:
    enum { GAME_ITEM_SHOP_CATEGORY_SIZE = ItemShopCategoryXml::COUNT };
    CGameItemShopPageType();
    virtual ~CGameItemShopPageType();
    void CreateSubControl();
    int GetSelect() { return m_nSelect; }
    void DefaultSelect();
    virtual void TranslateUIMessage(UIGUID controlID, DWORD message);
};
