#pragma once
#include "../../Lib_Engine/G-Logic/GLDefine.h"
#include "../../Lib_Network/s_NetGlobal.h"

enum
{
    GLAUTOQUEST_WIRE_VERSION = 2,
    GLAUTOQUEST_MAX_QUEUE = 10,
    GLAUTOQUEST_CATALOG_BATCH = 12,
    GLAUTOQUEST_TITLE_BYTES = 56,
    GLAUTOQUEST_STATUS_BYTES = 128,
    GLAUTOQUEST_MAX_NAV_MOBS = 4,
};

enum GLAutoQuestReqAction
{
    GLAQ_REQ_QUERY = 0,
    GLAQ_REQ_SET_QUEUE = 1,
    GLAQ_REQ_START = 2,
    GLAQ_REQ_STOP = 3,
    GLAQ_REQ_AUTO_FILL_5 = 4,
    GLAQ_REQ_AUTO_FILL_10 = 5,
};

enum GLAutoQuestCatalogFlags
{
    GLAQ_CAT_NONE = 0x00,
    GLAQ_CAT_IN_PROGRESS = 0x01,
    GLAQ_CAT_ACCEPTABLE = 0x02,
    GLAQ_CAT_REPEATABLE = 0x04,
    GLAQ_CAT_DAILY = 0x08,
    GLAQ_CAT_UNSUPPORTED = 0x10,
};

enum GLAutoQuestSlotStatus
{
    GLAQ_SLOT_PENDING = 0,
    GLAQ_SLOT_RUNNING = 1,
    GLAQ_SLOT_DONE = 2,
    GLAQ_SLOT_SKIPPED = 3,
    GLAQ_SLOT_FAILED = 4,
};

enum GLAutoQuestError
{
    GLAQ_ERR_OK = 0,
    GLAQ_ERR_EMPTY_QUEUE = 1,
    GLAQ_ERR_NOT_ALLOWED_MAP = 2,
    GLAQ_ERR_INVENTORY_FULL = 3,
    GLAQ_ERR_DEAD = 4,
    GLAQ_ERR_PMARKET = 5,
    GLAQ_ERR_ALL_DONE = 6,
    GLAQ_ERR_UNSUPPORTED = 7,
    GLAQ_ERR_NEED_MONEY = 8,
};

enum GLAutoQuestNavMode
{
    GLAQ_NAV_NONE = 0,
    GLAQ_NAV_WALK = 1,
    GLAQ_NAV_HUNT = 2,
};

#pragma pack(push, 4)
struct GLAutoQuestCatalogEntry
{
    DWORD questID;
    WORD reqLevel;
    BYTE flags;
    BYTE stepCount;
    char title[GLAUTOQUEST_TITLE_BYTES];
    GLAutoQuestCatalogEntry() : questID(UINT_MAX), reqLevel(0), flags(0), stepCount(0)
    {
        memset(title, 0, sizeof(title));
    }
};

namespace GLMSG
{
    struct SNETPC_AUTOQUEST_REQ
    {
        NET_MSG_GENERIC nmg;
        DWORD version;
        BYTE action;
        BYTE queueCount;
        WORD reserved;
        DWORD queueIds[GLAUTOQUEST_MAX_QUEUE];

        SNETPC_AUTOQUEST_REQ()
            : version(GLAUTOQUEST_WIRE_VERSION)
            , action(GLAQ_REQ_QUERY)
            , queueCount(0)
            , reserved(0)
        {
            nmg.dwSize = sizeof(*this);
            nmg.nType = NET_MSG_GCTRL_AUTOQUEST_REQ;
            for (int i = 0; i < GLAUTOQUEST_MAX_QUEUE; ++i) queueIds[i] = UINT_MAX;
        }
    };

    struct SNETPC_AUTOQUEST_CATALOG
    {
        NET_MSG_GENERIC nmg;
        DWORD version;
        WORD pageIndex;
        WORD totalPages;
        WORD totalCount;
        WORD entryCount;
        GLAutoQuestCatalogEntry entries[GLAUTOQUEST_CATALOG_BATCH];

        SNETPC_AUTOQUEST_CATALOG()
            : version(GLAUTOQUEST_WIRE_VERSION)
            , pageIndex(0)
            , totalPages(1)
            , totalCount(0)
            , entryCount(0)
        {
            nmg.dwSize = sizeof(*this);
            nmg.nType = NET_MSG_GCTRL_AUTOQUEST_CATALOG;
        }
    };

    struct SNETPC_AUTOQUEST_STATE
    {
        NET_MSG_GENERIC nmg;
        DWORD version;
        BOOL active;
        DWORD currentQuestID;
        BYTE queueCount;
        BYTE currentIndex;
        BYTE errorCode;
        BYTE navMode;
        BYTE navMobCount;
        BYTE reserved[3];
        DWORD completedCount;
        SNATIVEID navMap;
        D3DXVECTOR3 navPos;
        DWORD navMobIDs[GLAUTOQUEST_MAX_NAV_MOBS];
        DWORD queueIds[GLAUTOQUEST_MAX_QUEUE];
        BYTE queueStatus[GLAUTOQUEST_MAX_QUEUE];
        char statusText[GLAUTOQUEST_STATUS_BYTES];

        SNETPC_AUTOQUEST_STATE()
            : version(GLAUTOQUEST_WIRE_VERSION)
            , active(FALSE)
            , currentQuestID(UINT_MAX)
            , queueCount(0)
            , currentIndex(0)
            , errorCode(GLAQ_ERR_OK)
            , navMode(GLAQ_NAV_NONE)
            , navMobCount(0)
            , completedCount(0)
            , navMap(false)
            , navPos(0, 0, 0)
        {
            nmg.dwSize = sizeof(*this);
            nmg.nType = NET_MSG_GCTRL_AUTOQUEST_STATE;
            reserved[0] = reserved[1] = reserved[2] = 0;
            for (int i = 0; i < GLAUTOQUEST_MAX_NAV_MOBS; ++i) navMobIDs[i] = UINT_MAX;
            for (int i = 0; i < GLAUTOQUEST_MAX_QUEUE; ++i)
            {
                queueIds[i] = UINT_MAX;
                queueStatus[i] = GLAQ_SLOT_PENDING;
            }
            memset(statusText, 0, sizeof(statusText));
        }
    };
}
#pragma pack(pop)

static_assert(sizeof(GLMSG::SNETPC_AUTOQUEST_REQ) <= NET_DATA_BUFSIZE, "SNETPC_AUTOQUEST_REQ exceeds NET_DATA_BUFSIZE");
static_assert(sizeof(GLMSG::SNETPC_AUTOQUEST_CATALOG) <= NET_DATA_BUFSIZE, "SNETPC_AUTOQUEST_CATALOG exceeds NET_DATA_BUFSIZE");
static_assert(sizeof(GLMSG::SNETPC_AUTOQUEST_STATE) <= NET_DATA_BUFSIZE, "SNETPC_AUTOQUEST_STATE exceeds NET_DATA_BUFSIZE");
