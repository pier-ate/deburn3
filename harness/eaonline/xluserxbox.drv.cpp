// Driver for src/eaonline/xluserxbox.cpp (non-/GL EA online SDK, tools/srcsets.py): keeps every function referenced.
#include "eaonline/xluserxbox.h"

XlUserRefT g_eaUser;
XlUserEntryT g_eaEntry;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    XlUserFn_210C40(&g_eaUser, &g_eaEntry);
    XlUserGetError(&g_eaUser, 1);
    XlUserSetState(&g_eaUser, 2);
    XlUserGetState(&g_eaUser);
}
