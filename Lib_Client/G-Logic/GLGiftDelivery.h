#pragma once
struct SCHARDATA2;
class COdbcSupervisor;
// DB worker only, after authenticated Field presence admission and character
// inventory load, before publishing any live actor. SQL claims and native
// inventory persistence form one durable checkpoint.
class GLGiftDelivery
{
public:
    static bool DeliverPending(SCHARDATA2& data,const GUID& fieldPresenceToken);
    // A gift merge advances the epoch. Ordinary snapshots retain their epoch
    // and cannot overwrite inventory loaded by a later gift checkpoint.
    static bool SaveInventory(COdbcSupervisor* database,DWORD user,DWORD character,
        DWORD revision,const BYTE* inventory,DWORD size);
};
