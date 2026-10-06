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
#include "score/scoremessage.h"
#include "gamemodes/savestate.h"
#include "game/locks.h"
#include "frontend/menuflow.h"
#include <string.h>

// The fixed profile blocks the loader refreshes (see savegame.cpp): g_vehicleUnlocked is the
// first byte of g_records.
struct SRecordHead { char data[0x162]; };
extern SRecordHead g_recordsShown;      // 0x0044D4B8

extern int g_saveSpaceNeeded;           // 0x0044CB14 (profile block)
extern int g_saveSpaceFree;             // 0x0044CB18
void ShowPrompt6Off();                  // 0x00080170 (screens_019)
void HideHintWidget();                  // 0x00080270 (screens_019)

#define PROFILE_PROMPT(IDX)     g_widgetMgr.m_w68F0.Func_D0890(false, 1, g_textBank->strings[IDX], 1, 0);     if (g_widgetMgr.m_w0D80.m_active)         g_widgetMgr.m_w0D80.Release();     g_widgetMgr.m_w0D80.Func_D4700(0x109, 0, 3);     return;
// FUNCTION: 0x0007d8b0
// Opens the prompt for a profile/save menu state (mode=EDI, screen=ESI): the hint widget text and
// the prompt box for each of the 16 modes.
__declspec(noinline) void FeProfileMenuSetup(int mode, C_vt_003ABEF4 *screen)
{
    int &state = *(int *)((char *)screen + 4);
    if (g_widgetMgr.m_w68F0.m_active)
        g_widgetMgr.m_w68F0.Release();
    int value;
    switch (mode) {
    case 1:
        PROFILE_PROMPT(0x2310 / 4)
    case 6:
        PROFILE_PROMPT(0x22F0 / 4)
    case 10:
        PROFILE_PROMPT(0x218 / 4)
    case 7:
        PROFILE_PROMPT(0x22F4 / 4)
    case 0:
        g_widgetMgr.m_w68F0.Func_D0890(false, 0, g_textBank->strings[0x2304 / 4], 0, 0);
        HideHintWidget();
        return;
    case 3:
        g_widgetMgr.m_w68F0.Func_D0890(false, 0, g_textBank->strings[0x2300 / 4], 0, 0);
        HideHintWidget();
        return;
    case 4:
        g_widgetMgr.m_w68F0.Func_D0890(false, 2, g_textBank->strings[0x22EC / 4], 0, 0);
        if (g_widgetMgr.m_w0D80.m_active)
            g_widgetMgr.m_w0D80.Release();
        g_widgetMgr.m_w0D80.Func_D4700(0x10, 0, 3);
        *((char *)&g_menuFlow + 0x4D1) = 0;
        *((char *)&g_menuFlow + 0x4D2) = 0;
        return;
    case 5:
        g_widgetMgr.m_w68F0.Func_D0890(false, 2, g_textBank->strings[0x22B8 / 4], 0, 0);
    case 12:
        if (g_widgetMgr.m_w0D80.m_active)
            g_widgetMgr.m_w0D80.Release();
        g_widgetMgr.m_w0D80.Func_D4700(0x10, 0, 3);
        return;
    case 8:
        PROFILE_PROMPT(0x22F8 / 4)
    case 9:
        g_saveSpaceFree = g_saveDevice.m_freeClusters;
        value = g_saveSpaceNeeded - g_saveSpaceFree;
        FormatInt(&value, *(UTF16 **)((char *)screen + 0xC), g_textBank->strings[0x214 / 4]);
        g_widgetMgr.m_w68F0.Func_D0890(false, 1, *(const unsigned short **)((char *)screen + 0xC), 1, 0);
        if (g_widgetMgr.m_w0D80.m_active)
            g_widgetMgr.m_w0D80.Release();
        g_widgetMgr.m_w0D80.Func_D4700(0x109, 0, 3);
        return;
    case 14:
        g_widgetMgr.m_w68F0.Func_D0890(false, 3, g_textBank->strings[0x220 / 4], 1, 0);
        if (g_widgetMgr.m_w0D80.m_active)
            g_widgetMgr.m_w0D80.Release();
        if (state == 0x12)
            g_widgetMgr.m_w0D80.Func_D4700(0x105, 0, 3);
        else
            g_widgetMgr.m_w0D80.Func_D4700(0x109, 0, 3);
        return;
    case 15:
        g_widgetMgr.m_w68F0.Func_D0890(false, 3, g_textBank->strings[0x22E0 / 4], 1, 0);
        if (g_widgetMgr.m_w0D80.m_active)
            g_widgetMgr.m_w0D80.Release();
        if (state == 0x12) {
            g_widgetMgr.m_w0D80.Func_D4700(0x105, 0, 3);
            return;
        }
        g_widgetMgr.m_w0D80.Func_D4700(0x109, 0, 3);
        return;
    default:
        return;
    }
}

// FUNCTION: 0x0007dbd0 ?FeProfileMenuKey@@YAXHPAVC_vt_003ABEF4@@@Z (NONMATCHING all blocks, tables, registers match except state 5: the game's `key==0x31` there is `jmp 0x7dc09` into the state-0/0x31 block (state=2; close prompt), ours a 0x20-byte inline copy; so later offsets shift; tried: goto into the 0x31 label (compiler moves the shared block to the end and hoists state=2), goto to a shared close-prompt label for state 6/0x32, separate vs grouped 0x32/0x36-0x39 arms (dword table needs separate), mode local for the EDI constant)
// Profile/save menu key handler (key=EAX, screen=ECX; called with g_screenMgr.m_s1810 from
// 0x68620): a two-level switch on the screen's state and the key, moving to the next state, opening
// the prompt boxes and calling the state setup (0x7D8B0).
void FeProfileMenuKey(int key, C_vt_003ABEF4 *screen)
{
    int &state = *(int *)((char *)screen + 4);
    int mode = 0x10;
    switch (state) {
    case 0:
        switch (key) {
        case 0x31:
            state = 2;
            if (g_widgetMgr.m_w68F0.m_active)
                g_widgetMgr.m_w68F0.Release();
            return;
        case 0x2E:
            ShowPrompt6Off();
            state = 5;
            return;
        case 0x32:
            state = 5;
            ShowPrompt6Off();
            return;
        case 0x36:
        case 0x37:
        case 0x38:
        case 0x39:
            state = 5;
            ShowPrompt6Off();
            return;
        case 0x2F: {
            state = 3;
            if (g_widgetMgr.m_w68F0.m_active)
                g_widgetMgr.m_w68F0.Release();
            g_saveSpaceFree = g_saveDevice.m_freeClusters;
            int missing = g_saveSpaceNeeded - g_saveDevice.m_freeClusters;
            FormatInt(&missing, *(UTF16 **)((char *)screen + 0xC), g_textBank->strings[0x85]);
            g_widgetMgr.m_w68F0.Func_D0890(false, 1, *(UTF16 **)((char *)screen + 0xC), 1, 0);
            if (g_widgetMgr.m_w0D80.m_active)
                g_widgetMgr.m_w0D80.Release();
            g_widgetMgr.m_w0D80.Func_D4700(0x109, 0, 3);
            return;
        }
        case 0x3A:
            if (g_widgetMgr.m_w68F0.m_active)
                g_widgetMgr.m_w68F0.Release();
            g_widgetMgr.m_w68F0.Func_D0890(false, 3, g_textBank->strings[0x88], 1, 0);
            if (g_widgetMgr.m_w0D80.m_active)
                g_widgetMgr.m_w0D80.Release();
            if (state == 0x12) {
                g_widgetMgr.m_w0D80.Func_D4700(0x105, 0, 3);
                state = mode;
                return;
            }
            g_widgetMgr.m_w0D80.Func_D4700(0x109, 0, 3);
            state = mode;
            return;
        case 0x33:
            if (g_widgetMgr.m_w68F0.m_active)
                g_widgetMgr.m_w68F0.Release();
            state = mode;
            return;
        }
        return;
    case 5:
        if (key == 0x31) {
            state = 2;
            if (g_widgetMgr.m_w68F0.m_active)
                g_widgetMgr.m_w68F0.Release();
        }
        return;
    case 2:
        switch (key) {
        case 0x30:
        case 0x32:
            mode = 0;
            state = mode;
            FeProfileMenuSetup(mode, screen);
            StartLoad();
        }
        return;
    case 6:
        switch (key) {
        case 0x35:
            state = 7;
            return;
        case 0x34:
            state = 9;
            ((char *)&g_options)[0x3F] = *((char *)screen + 0x1C);
            mode = 5;
            FeProfileMenuSetup(mode, screen);
            return;
        case 0x32:
            state = 0xD;
            if (g_widgetMgr.m_w68F0.m_active)
                g_widgetMgr.m_w68F0.Release();
            return;
        }
        return;
    case 0xE:
        switch (key) {
        case 0x3C:
            state = 6;
            mode = 3;
            FeProfileMenuSetup(mode, screen);
            SwitchSaveFlow();
            return;
        case 0x3B:
            state = 0xF;
            ((char *)&g_options)[0x3F] = *((char *)screen + 0x1C);
            mode = 0xC;
            FeProfileMenuSetup(mode, screen);
            return;
        }
        return;
    case 3:
    case 0xC:
    case 0xD:
    case 0x10:
        if (key == 0x31) {
            mode = 2;
            state = mode;
            FeProfileMenuSetup(mode, screen);
        }
        return;
    }
}

// FUNCTION: 0x0007d880
// Reloads the profile and the unlock tables after the saves were reset.
void C_vt_003ABEF4::Slot1()
{
    ResetSaveFlows();
    ApplyProfile(g_profile);
    memcpy(&g_recordsShown, g_vehicleUnlocked, sizeof(g_recordsShown));
}

// FUNCTION: 0x0007dee0 (harness MATCH since p386; old note: the original pushes ebx right after the first compare (before the jne); ours pushes it only around the Func_D0890 call; everything else matches; tried: nested ifs, early returns, box reference local, ebx stand-in shapes)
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
