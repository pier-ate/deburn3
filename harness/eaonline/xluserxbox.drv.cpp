// Driver for src/eaonline/xluserxbox.cpp (non-/GL EA online SDK, tools/srcsets.py): keeps every function referenced.
#include "eaonline/xluserxbox.h"

XlUserRefT g_eaUser;
XlUserEntryT g_eaEntry;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    XlUserCreate(&g_eaEntry);
    XlUserDestroy(&g_eaUser);
    XlUserStatus(&g_eaUser, 3);
    XlUserUpdate(&g_eaUser);
    XlUserFn_210A80(&g_eaUser, 3, "x");
    XlUserFn_210BB0(&g_eaUser, 3);
    XlUserFn_210C40(&g_eaUser, &g_eaEntry);
    XlUserGetError(&g_eaUser, 1);
    XlUserSetState(&g_eaUser, 2);
    XlUserGetState(&g_eaUser);
    XlUserLaunch(&g_eaUser, 0);
    XlUserGetName(0, 0);
}
