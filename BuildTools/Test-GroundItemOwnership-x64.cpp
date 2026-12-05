#include "stdafx.h"
#include "G-Logic/GLLandMan.h"
#include <cstdio>
#include <cstring>
#include <memory>
#include <new>
#include <stdexcept>

namespace
{
    unsigned checks=0;
    void Require(bool condition,const char* name)
    {
        if (!condition) { printf("FAIL: %s\n",name); throw std::runtime_error(name); }
        ++checks;
    }
    class TestLand : public GLLandMan
    {
    public:
        explicit TestLand(SNATIVEID map) { SetMapID(map,false,true); }
        CItemDrop* InstallGroundZero(const SITEMCUSTOM& item)
        {
            Require(m_ItemArray[0]==NULL,"fixture slot zero is initially free");
            if (!m_FreeItemGIDs.IsEmpty())
            {
                DWORD id=UINT_MAX;
                Require(m_FreeItemGIDs.GetHead(id) && id==0,"fixture recycles the actual free ground ID");
                m_FreeItemGIDs.DelHead();
            }
            CItemDrop* drop=m_ItemMemPool.New();
            drop->sItemCustom=item;
            drop->dwGlobID=0;
            drop->dwCeID=0;
            drop->sMapID=GetMapID();
            m_ItemArray[0]=drop;
            return drop;
        }
        DWORD FreeIDs() { return m_FreeItemGIDs.GetAmount(); }
        DWORD ReusableItems() { return m_ItemMemPool.GetAmount(); }
    };
}

int main()
{
    try
    {
        if (!AfxWinInit(GetModuleHandle(NULL),NULL,GetCommandLine(),0)) return 2;
        // Constructor must overwrite hostile prior stack bytes, not rely on
        // zero-filled storage or a coincidentally empty ground slot.
        alignas(CItemDrop) unsigned char storage[sizeof(CItemDrop)];
        memset(storage,0xa5,sizeof(storage));
        CItemDrop* local=new(storage) CItemDrop;
        Require(local->dwGlobID==UINT_MAX,"poisoned-storage constructor sets unregistered ground sentinel");
        Require(local->dwCeID==UINT_MAX,"poisoned-storage constructor sets unregistered cell sentinel");
        Require(local->sMapID==NATIVEID_NULL(),"poisoned-storage constructor sets no map");
        Require(local->pQuadNode==NULL && local->pCellList==NULL && local->pGlobList==NULL,"constructor clears ownership node pointers");
        Require(local->fAge==0 && local->bMobGen==FALSE,"constructor initializes lifetime state");
        SITEMCUSTOM payload;
        payload.sNativeID=SNATIVEID(34,7); payload.wTurnNum=5; payload.lnGenNum=123456;
        local->sItemCustom=payload;
        Require(local->dwGlobID==UINT_MAX && local->sMapID==NATIVEID_NULL(),"assigning payload does not create ground ownership");

        std::unique_ptr<TestLand> first(new TestLand(SNATIVEID(2,0)));
        std::unique_ptr<TestLand> second(new TestLand(SNATIVEID(5,0)));
        Require(!first->ConsumeGroundItem(NULL),"null transfer is rejected");
        const DWORD invalidIDs[]={0x40254a67u,MAXITEM,UINT_MAX};
        for (unsigned n=0;n<_countof(invalidIDs);++n)
        {
            local->sMapID=first->GetMapID(); local->dwGlobID=invalidIDs[n];
            Require(!first->ConsumeGroundItem(local),"temporary invalid ground ID is rejected without indexing");
            Require(!first->DropOutItem(invalidIDs[n]),"DWORD removal rejects invalid ID before assertion/indexing");
        }

        CItemDrop* ground=first->InstallGroundZero(payload);
        CItemDrop* other=second->InstallGroundZero(payload);
        Require(first->GetItem(0)==ground && second->GetItem(0)==other,"real pooled ground slot zero is populated in both maps");
        local->dwGlobID=0; local->sMapID=first->GetMapID();
        Require(!first->ConsumeGroundItem(local),"local transfer with valid ID zero cannot delete a registered item");
        Require(first->GetItem(0)==ground,"real ground zero survives an impostor transfer");
        CItemDrop copied;
        copied.sDrop=ground->sDrop;
        Require(!first->ConsumeGroundItem(&copied),"copy of complete ground metadata has no pointer ownership");
        Require(!second->ConsumeGroundItem(ground),"ground item cannot be consumed by another map");
        ground->sMapID=second->GetMapID();
        Require(!first->ConsumeGroundItem(ground),"registered pointer with mismatching map is rejected");
        ground->sMapID=first->GetMapID();
        Require(first->GetItem(0)==ground && second->GetItem(0)==other,"ownership rejection preserves both actual ground entries");

        const SITEMCUSTOM preserved=ground->sItemCustom;
        Require(first->ConsumeGroundItem(ground)!=FALSE,"exact real pooled ground pointer at zero is consumed");
        Require(first->GetItem(0)==NULL && first->FreeIDs()==1 && first->ReusableItems()==1,"native removal returns slot and pool object exactly once");
        Require(ground->dwGlobID==UINT_MAX && ground->sMapID==NATIVEID_NULL(),"native pool release resets ownership metadata");
        Require(preserved.sNativeID==payload.sNativeID && preserved.wTurnNum==5 && preserved.lnGenNum==123456,"pre-consumption payload snapshot remains intact after pool reset");
        Require(!first->ConsumeGroundItem(ground) && !first->DropOutItem(0),"second consumption is rejected");
        Require(first->FreeIDs()==1 && first->ReusableItems()==1,"failed second consumption does not duplicate free IDs or pool entries");
        Require(second->GetItem(0)==other,"consuming one map's zero leaves the other map's zero intact");
        CItemDrop* recycled=first->InstallGroundZero(payload);
        Require(recycled==ground,"fixture exercises actual native pool reuse");
        Require(first->ConsumeGroundItem(recycled)!=FALSE,"reused registered pool item can be consumed normally");
        Require(second->ConsumeGroundItem(other)!=FALSE,"other map's registered zero can be consumed normally");
        local->~CItemDrop();
        printf("PASS: %u checks; actual CItemDrop constructor and GLLandMan ground ownership/removal/pool reuse; no map assets, GPU, SQL or server launch.\n",checks);
        return 0;
    }
    catch(const std::exception& error) { fprintf(stderr,"Fixture failed: %s\n",error.what()); return 1; }
}
