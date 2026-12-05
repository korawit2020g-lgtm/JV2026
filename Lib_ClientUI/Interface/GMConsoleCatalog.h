#pragma once

#include <afxstr.h>
#include <cstddef>

namespace GMConsole
{
    enum Category
    {
        Movement,
        Players,
        Items,
        Character,
        World,
        Events,
        System,
        FakeAI,
        CategoryCount
    };

    struct Command
    {
        Category category;
        const char* syntax;
        // Prefix of three gameextext entries: _NAME, _DESC and _USAGE.
        const char* textKey;
    };

    const char* CategoryName(Category category);
    const Command* Commands(size_t& count);
    bool HasPermission();
    bool Execute(const char* text, CString& feedback);
}
