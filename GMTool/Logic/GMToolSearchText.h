#pragma once
#include <string>

namespace GMToolSearchText
{
    inline std::string FoldAscii(std::string text)
    {
        for (std::string::size_type i=0;i<text.size();++i)
            if (text[i]>='A' && text[i]<='Z') text[i]+='a'-'A';
        return text;
    }
    inline std::string Query(const std::string& text)
    {
        const std::string::size_type first=text.find_first_not_of(" \t\r\n");
        if (first==std::string::npos) return std::string();
        const std::string::size_type last=text.find_last_not_of(" \t\r\n");
        return FoldAscii(text.substr(first,last-first+1));
    }
    inline bool Contains(const char* text,const std::string& foldedQuery)
    {
        return text && !foldedQuery.empty() &&
            FoldAscii(text).find(foldedQuery)!=std::string::npos;
    }
}
