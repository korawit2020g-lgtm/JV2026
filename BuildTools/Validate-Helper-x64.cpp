#include <afxwin.h>
#include <afxcmn.h>
#include <afxdisp.h>
#include "../Lib_Helper/ReportCtrl.h"
#include "../Lib_Helper/DxControlFunc.h"
#include <cstdio>

static CWinApp app;
static int failures = 0;
static void Check(bool condition, const char* message)
{
    if (!condition) { std::fprintf(stderr, "FAIL: %s\n", message); ++failures; }
}

int main()
{
    static_assert(sizeof(DWORD_PTR) == 8, "This regression test must run as x64");
    if (!AfxWinInit(GetModuleHandle(NULL), NULL, GetCommandLine(), 0)) return 2;
    INITCOMMONCONTROLSEX controls = { sizeof(controls), ICC_LISTVIEW_CLASSES | ICC_TREEVIEW_CLASSES };
    if (!InitCommonControlsEx(&controls)) return 3;
    CWnd parent;
    if (!parent.CreateEx(0, AfxRegisterWndClass(0), _T("Hidden x64 regression fixture"),
        WS_OVERLAPPED, CRect(0, 0, 400, 300), NULL, 0)) return 4;
    CReportCtrl report;
    if (!report.Create(&parent, 101)) return 5;
    Check(!!report.SetColumnHeader(_T("Name,150")), "create report header");
    const DWORD_PTR high = static_cast<DWORD_PTR>(0x1234567800000000ULL);
    report.InsertItem(0, _T("charlie")); report.SetItemData(0, high + 3);
    report.InsertItem(1, _T("alpha")); report.SetItemData(1, high + 1);
    report.InsertItem(2, _T("bravo")); report.SetItemData(2, high + 2);
    Check(report.MoveTo(0, 2) == 2, "move report row");
    Check(report.GetItemText(2, 0) == _T("charlie") && report.GetItemData(2) == high + 3,
        "moving rows preserves full-width internal and user pointers");
    Check(!!report.SwapItems(0, 1), "swap report rows");
    Check(report.GetItemText(0, 0) == _T("bravo") && report.GetItemData(0) == high + 2,
        "swapping rows preserves full-width internal and user pointers");
    report.SortItems(0, TRUE);
    Check(report.GetItemText(0, 0) == _T("alpha") && report.GetItemData(0) == high + 1,
        "sorting keeps alpha data intact");
    Check(report.GetItemText(1, 0) == _T("bravo") && report.GetItemData(1) == high + 2,
        "sorting keeps bravo data intact");
    Check(report.GetItemText(2, 0) == _T("charlie") && report.GetItemData(2) == high + 3,
        "sorting keeps charlie data intact");
    LVITEM item = {};
    item.mask = LVIF_PARAM;
    item.iItem = 1;
    item.lParam = static_cast<LPARAM>(high + 99);
    Check(!!report.SetItem(&item), "set LPARAM user data");
    item.lParam = 0;
    Check(!!report.GetItem(&item) && static_cast<DWORD_PTR>(item.lParam) == high + 99,
        "LVITEM roundtrip preserves high bits");
    report.SetItem(1, 0, LVIF_PARAM, NULL, 0, 0, 0, static_cast<LPARAM>(high + 88));
    Check(report.GetItemData(1) == high + 88, "SetItem overload preserves high bits");

    CTreeCtrl tree;
    Check(!!tree.Create(WS_CHILD | TVS_HASBUTTONS, CRect(0, 0, 100, 100), &parent, 102), "create tree");
    HTREEITEM root = tree.InsertItem(_T("root"));
    HTREEITEM child = tree.InsertItem(_T("child"), root);
    tree.SetItemData(root, high + 11);
    tree.SetItemData(child, high + 22);
    Check(FindTreeItem(tree, high + 22) == child, "tree search compares full-width item data");
    tree.DestroyWindow();
    report.DestroyWindow();
    parent.DestroyWindow();
    if (failures == 0) std::puts("Helper x64 pointer regression validation passed");
    return failures == 0 ? 0 : 1;
}
