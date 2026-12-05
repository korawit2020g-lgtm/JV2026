#include "stdafx.h"
#include "./GLGameItemShopClient.h"
#include "../DxGlobalStage.h"
void LiveShopSendToAgent(NET_MSG_GENERIC*packet) { NETSEND(packet); }
