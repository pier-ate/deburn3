// Front-end screens (config/tu_split.csv tu 214, 0x7CF30-0x7E660, .CRT$XCU segment 200: headers
// H1 H2 H3 H5 H4 H6). Only a few small members are decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/screens_017.h"
#include "frontend/widgetmgr.h"
#include "frontend/online/screens_C_vt_003ABECC.h"
#include "game/savegame.h"
#include "cg1/wstring.h"
#include "core/textbank.h"
#include <string.h>

// The fixed profile blocks the loader refreshes (see savegame.cpp): g_vehicleUnlocked is the
// first byte of g_records.
struct SRecordHead { char data[0x162]; };
extern SRecordHead g_recordsShown;      // 0x0044D4B8

// FUNCTION: 0x0007d880
// Reloads the profile and the unlock tables after the saves were reset.
void C_vt_003ABEF4::Slot1()
{
    ResetSaveFlows();
    ApplyProfile(g_profile);
    memcpy(&g_recordsShown, g_vehicleUnlocked, sizeof(g_recordsShown));
}

// FUNCTION: 0x0007dee0 (NONMATCHING the original pushes ebx right after the first compare (before the jne); ours pushes it only around the Func_D0890 call; everything else matches; tried: nested ifs, early returns, box reference local, ebx stand-in shapes)
void FeProfileNameEntered(C_vt_003ABEF4 *screen)
{
    int &state = *(int *)((char *)screen + 4);
    if (state != 0x11)
        return;
    const UTF16 *name = g_widgetMgr.m_w0F40.Raw<const UTF16 *>(0x30D4);
    if (WStrLen(name) == 0)
        return;
    WStrNCpy(g_profile->name, name, 9);
    g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
    state = 0xA;
    if (g_widgetMgr.m_w68F0.m_active)
        g_widgetMgr.m_w68F0.Release();
    g_widgetMgr.m_w68F0.Func_D0890(false, 1, g_textBank->strings[0x8BC], 1, 0);
    if (g_widgetMgr.m_w0D80.m_active)
        g_widgetMgr.m_w0D80.Release();
    g_widgetMgr.m_w0D80.Func_D4700(0x109, 0, 3);
}
