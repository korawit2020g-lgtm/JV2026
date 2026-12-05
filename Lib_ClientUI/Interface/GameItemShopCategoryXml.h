#pragma once

#include <string>
#include <cstring>
#include "../../Lib_Engine/GUInterface/tinyxml.h"

// Backend category IDs never change when the visible XML order changes.
namespace ItemShopCategoryXml
{
    enum { COUNT = 6, PANEL_WIDTH = 554, PANEL_HEIGHT = 60 };

    struct Category
    {
        int order;
        bool visible;
        std::string name;
        Category() : order(0), visible(true) {}
    };

    struct Layout
    {
        Category items[COUNT];
        int defaultId, columns, x, y, width, height, gapX, gapY;
        Layout() : defaultId(0), columns(3), x(3), y(8), width(178), height(22), gapX(6), gapY(5)
        {
            const char* names[COUNT] = {"Special", "Consumables", "Wearables", "Accessories", "Pets", "Vehicles"};
            for (int i=0; i<COUNT; ++i) { items[i].order=i; items[i].name=names[i]; }
        }
        int VisibleCount() const
        {
            int count=0;
            for (int i=0; i<COUNT; ++i) if (items[i].visible) ++count;
            return count;
        }
        int VisibleId(int slot) const
        {
            int best=-1;
            for (int rank=0; rank<=slot; ++rank)
            {
                int next=-1;
                for (int id=0; id<COUNT; ++id)
                    if (items[id].visible && (best<0 || items[id].order>items[best].order) &&
                        (next<0 || items[id].order<items[next].order)) next=id;
                if (next<0) return -1;
                best=next;
            }
            return best;
        }
        int DefaultId() const { return items[defaultId].visible ? defaultId : VisibleId(0); }
    };

    inline bool Integer(const TiXmlElement* node, const char* name, int low, int high, int& value)
    {
        const char* text=node ? node->Attribute(name) : NULL;
        if (!text || !*text) return false;
        int result=0;
        for (const char* c=text; *c; ++c)
        {
            if (*c<'0' || *c>'9' || result>(high-(*c-'0'))/10) return false;
            result=result*10+(*c-'0');
            if (result>high) return false;
        }
        if (result<low) return false;
        value=result;
        return true;
    }

    inline bool Name(const char* utf8, UINT codePage, std::string& value)
    {
        if (!utf8 || !*utf8 || std::strlen(utf8)>384) return false;
        WCHAR wide[129]={0};
        const int count=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,utf8,-1,wide,129);
        if (count<=1) return false;
        char native[385]={0};
        if (!WideCharToMultiByte(codePage,0,wide,-1,native,385,NULL,NULL)) return false;
        value=native;
        return true;
    }

    inline bool Parse(TiXmlDocument& document, UINT codePage, Layout& output, std::string& error)
    {
        Layout next;
        const TiXmlElement* root=document.RootElement();
        int version=0;
        if (document.Error() || !root || std::strcmp(root->Value(),"ITEMSHOP_CATEGORIES") ||
            !Integer(root,"Version",1,1,version) || !Integer(root,"Default",0,COUNT-1,next.defaultId))
        { error="invalid root/version/default"; return false; }
        const TiXmlElement* grid=root->FirstChildElement("LAYOUT");
        if (!grid || grid->NextSiblingElement("LAYOUT") ||
            !Integer(grid,"Columns",1,COUNT,next.columns) || !Integer(grid,"X",0,PANEL_WIDTH,next.x) ||
            !Integer(grid,"Y",0,PANEL_HEIGHT,next.y) || !Integer(grid,"ButtonWidth",60,PANEL_WIDTH,next.width) ||
            !Integer(grid,"ButtonHeight",18,30,next.height) || !Integer(grid,"GapX",0,50,next.gapX) ||
            !Integer(grid,"GapY",0,30,next.gapY))
        { error="invalid layout"; return false; }
        bool seen[COUNT]={false};
        bool orders[COUNT]={false};
        int count=0;
        for (const TiXmlElement* row=root->FirstChildElement("CATEGORY"); row; row=row->NextSiblingElement("CATEGORY"))
        {
            int id=0, order=0, visible=0;
            if (!Integer(row,"Id",0,COUNT-1,id) || !Integer(row,"Order",0,COUNT-1,order) ||
                !Integer(row,"Visible",0,1,visible) || seen[id] || orders[order] ||
                !Name(row->Attribute("Name"),codePage,next.items[id].name))
            { error="invalid/duplicate category id, order, visibility or UTF-8 name"; return false; }
            seen[id]=true; orders[order]=true; ++count;
            next.items[id].order=order; next.items[id].visible=visible!=0;
        }
        const int visible=next.VisibleCount();
        const int cols=visible<next.columns ? visible : next.columns;
        const int rows=(visible+next.columns-1)/next.columns;
        if (count!=COUNT || !visible ||
            next.x+cols*next.width+(cols-1)*next.gapX>PANEL_WIDTH ||
            next.y+rows*next.height+(rows-1)*next.gapY>PANEL_HEIGHT)
        { error="category count, visibility or layout outside category panel"; return false; }
        output=next;
        error.clear();
        return true;
    }

    inline bool Load(const char* path, UINT codePage, Layout& output, std::string& error)
    {
        WIN32_FILE_ATTRIBUTE_DATA attributes={0};
        if (!GetFileAttributesExA(path,GetFileExInfoStandard,&attributes) ||
            attributes.nFileSizeHigh || attributes.nFileSizeLow>65536)
        { error="file missing or larger than 64 KiB"; return false; }
        TiXmlDocument document;
        if (!document.LoadFile(path)) { error="XML load failed"; return false; }
        return Parse(document,codePage,output,error);
    }
}
