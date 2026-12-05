
#include "stdafx.h"
#include "./GMToolShopData.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

namespace GMTOOL_SHOP_DATA
{
	SGMTOOL_SHOP_ITEM_MAP gmtoolSHOPDATA;

	SGMTOOL_SHOP_ITEM* FindShopItem( DWORD _dwCatalogID )
	{
		SGMTOOL_SHOP_ITEM_MAP_ITER iter = gmtoolSHOPDATA.find( _dwCatalogID );
		if ( iter != gmtoolSHOPDATA.end() ){
			return &(*iter).second;
		}

		return NULL;
	};

	BOOL DeleteShopItem( DWORD _dwCatalogID )
	{
		SGMTOOL_SHOP_ITEM_MAP_ITER iter = gmtoolSHOPDATA.find( _dwCatalogID );
		if ( iter != gmtoolSHOPDATA.end() ){
			gmtoolSHOPDATA.erase( iter );
			return TRUE;
		}

		return FALSE;
	};
};