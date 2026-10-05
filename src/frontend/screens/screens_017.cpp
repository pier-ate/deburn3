// Front-end screens (config/tu_split.csv tu 214, 0x7CF30-0x7E660, .CRT$XCU segment 200: headers
// H1 H2 H3 H5 H4 H6). Only a few small members are decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/screens_017.h"
#include "frontend/widgetmgr.h"
#include "frontend/fescreen.h"
#include "frontend/screens_016.h"
#include "frontend/online/screens_C_vt_003ABECC.h"
#include "frontend/online/screens_C_vt_003ABF04.h"
#include "game/savegame.h"
#include "cg1/wstring.h"
#include "core/textbank.h"
#include "game/raceobj.h"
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

// FUNCTION: 0x0007dfa0
// Confirm on the profile-name screen (screen=EAX, called with g_screenMgr.m_s1810 from 0x68620):
// in state 0x11 it either leaves the screen (profile reset) or goes back to the normal state 1.
void FeProfileNameConfirm(C_vt_003ABEF4 *screen)
{
    int &state = *(int *)((char *)screen + 4);
    if (state != 0x11)
        return;
    if (*(bool *)((char *)&g_race + 0x2D09C)) {
        g_fe_557A68 = 3;
        g_feScreenPhase = 3;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        PlayFeStartSound();
    } else {
        state = 1;
        if (g_widgetMgr.m_w68F0.m_active)
            g_widgetMgr.m_w68F0.Release();
        g_widgetMgr.m_w68F0.Func_D0890(false, 1, g_textBank->strings[0x8C4], 1, 0);
        if (g_widgetMgr.m_w0D80.m_active)
            g_widgetMgr.m_w0D80.Release();
        g_widgetMgr.m_w0D80.Func_D4700(0x109, 0, 3);
    }
    g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
}

// FUNCTION: 0x0007e0d0
// Starts the save-delete screen (screen=ESI; called with g_screenMgr.m_s17D8 from 0x68980): makes
// it current, opens its widgets, in state 0 (normal) or 1 (g_race+0x2D09C set: starts the delete).
bool FeDeleteScreenStart(C_vt_003AC0B0 *screen)
{
    SSimpleScreenView *view = (SSimpleScreenView *)screen;
    if (g_feCurrentScreen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFlag_55927D = false;
    }
    g_feCurrentScreen = screen;
    g_feFlag_55927F = false;
    g_feScreenTimer = 0.0f;
    g_feScreenPhase = 2;
    g_widgetMgr.m_w0000.Open(1);
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x192]);
    unsigned short *text = g_feTextHeap;
    g_feTextHeap += 0x100;
    view->text = text;
    if (!*(bool *)((char *)&g_race + 0x2D09C)) {
        view->state = 0;
        if (g_widgetMgr.m_w68F0.m_active)
            g_widgetMgr.m_w68F0.Release();
        g_widgetMgr.m_w68F0.Func_D0890(false, 1, g_textBank->strings[0x8C4], 1, 0);
        if (g_widgetMgr.m_w0D80.m_active)
            g_widgetMgr.m_w0D80.Release();
        g_widgetMgr.m_w0D80.Func_D4700(0x109, 0, 3);
        g_widgetMgr.m_w0A7C.Refresh();
        return true;
    }
    view->state = 1;
    if (g_widgetMgr.m_w68F0.m_active)
        g_widgetMgr.m_w68F0.Release();
    g_widgetMgr.m_w68F0.Func_D0890(false, 0, g_textBank->strings[0x8C1], 0, 0);
    if (g_widgetMgr.m_w0D80.m_active)
        g_widgetMgr.m_w0D80.Release();
    StartDelete();
    g_widgetMgr.m_w0A7C.Refresh();
    return true;
}
