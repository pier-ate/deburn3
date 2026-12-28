// Driver for src/eaonline/xluserxbox.cpp (non-/GL EA online SDK, tools/srcsets.py): keeps every function referenced.
#include "eaonline/xluserxbox.h"

XlUserRefT g_eaUser;
OnlineMessageT g_eaEntry;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    XlUserCreate(&g_eaEntry);
    XlUserDestroy(&g_eaUser);
    XlUserStatus(&g_eaUser, 3);
    XlUserUpdate(&g_eaUser);
    XlUserAnswer(&g_eaUser, 3, "x");
    XlUserGetMessage(&g_eaUser, 3);
    XlUserMessageIndex(&g_eaUser, &g_eaEntry);
    XlUserGetError(&g_eaUser, 1);
    XlUserSetState(&g_eaUser, 2);
    XlUserGetState(&g_eaUser);
    XlUserLaunch(&g_eaUser, 0);
    XlUserGetAcceptedInvite(0, 0);
}
