// C_vt_003AC0B0: the game's source file of row 216 of config/xcu/header_profiles.csv. Part of screens_017.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"

// The file's own constants, in the game's order: the tables and texts further down, or none (row 216 of config/xcu/header_profiles.csv).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants216(float r) { return r * krPopupWidth; }
#include "core/inobject.h"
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
    g_widgetMgr.m_w0D80.Func_D4700(0x109, 3);
}

// FUNCTION: 0x0007dfa0
// Confirm on the profile-name screen (screen=EAX, called with g_screenMgr.m_s1810 from 0x68620):
// in state 0x11 it either leaves the screen (profile reset) or goes back to the normal state 1.
void FeProfileNameConfirm(C_vt_003ABEF4 *screen)
{
    int &state = *(int *)((char *)screen + 4);
    if (state != 0x11)
        return;
    if (*(bool *)((char *)&g_game + 0x2D09C)) {
        g_feFade.m_result = 3;
        g_feFade.m_phase = 3;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        PlayFeStartSound();
    } else {
        state = 1;
        if (g_widgetMgr.m_w68F0.m_active)
            g_widgetMgr.m_w68F0.Release();
        g_widgetMgr.m_w68F0.Func_D0890(false, 1, g_textBank->strings[0x8C4], 1, 0);
        if (g_widgetMgr.m_w0D80.m_active)
            g_widgetMgr.m_w0D80.Release();
        g_widgetMgr.m_w0D80.Func_D4700(0x109, 3);
    }
    g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
}

// FUNCTION: 0x0007e0d0
// Starts the save-delete screen (screen=ESI; called with g_screenMgr.m_s17D8 from 0x68980): makes
// it current, opens its widgets, in state 0 (normal) or 1 (g_game+0x2D09C set: starts the delete).
bool FeDeleteScreenStart(C_vt_003AC0B0 *screen)
{
    SSimpleScreenView *view = (SSimpleScreenView *)screen;
    if (g_feFade.m_screen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFade.m_19fd = false;
    }
    g_feFade.m_screen = screen;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
    g_widgetMgr.m_w0000.Open(1);
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x192]);
    unsigned short *text = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x100;
    view->text = text;
    if (!*(bool *)((char *)&g_game + 0x2D09C)) {
        view->state = 0;
        if (g_widgetMgr.m_w68F0.m_active)
            g_widgetMgr.m_w68F0.Release();
        g_widgetMgr.m_w68F0.Func_D0890(false, 1, g_textBank->strings[0x8C4], 1, 0);
        if (g_widgetMgr.m_w0D80.m_active)
            g_widgetMgr.m_w0D80.Release();
        g_widgetMgr.m_w0D80.Func_D4700(0x109, 3);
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
#include "game/input.h"
#include "audio/sfxplayer.h"
#include "frontend/loadscreen.h"                    // FeStartScreenForward (0x63A80)
#include "audio/sfxplayer.h"
void __stdcall LoadGame(int slot, int *loaded);     // 0x18910 (savegame.cpp; slot=ESI under LTCG)

// Shows the "loading" message box and starts the slave delete/load flow (states 0, 8, 9 below).
static __forceinline void FeLoadProfileBusy(int &state)
{
    state = 1;
    if (g_widgetMgr.m_w68F0.m_active)
        g_widgetMgr.m_w68F0.Release();
    g_widgetMgr.m_w68F0.Func_D0890(false, 0, g_textBank->strings[0x8C1], 0, 0);
    if (g_widgetMgr.m_w0D80.m_active)
        g_widgetMgr.m_w0D80.Release();
    StartDelete();
}

// Leaves the LOAD PROFILE screen forward (result r) with the start sound.
static __forceinline void FeLoadProfileExit(int r)
{
    g_feFade.m_result = r;
    g_feFade.m_phase = 3;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = g_feFadeDuration;
    PlayFeStartSound();
}

// Loads profile slot `slot` and shows the "profile loaded" box (state 4 -> 6).
static __forceinline void FeLoadProfileSlot(int &state, int slot)
{
    if (state == 4) {
        LoadGame(slot, (int *)&g_saveJob);
        if (g_widgetMgr.m_w68F0.m_active)
            g_widgetMgr.m_w68F0.Release();
        g_widgetMgr.m_w68F0.Func_D0890(false, 2, g_textBank->strings[0xB9], 0, 0);
        if (g_widgetMgr.m_w0D80.m_active)
            g_widgetMgr.m_w0D80.Release();
        g_widgetMgr.m_w0D80.Func_D4700(0x10, 3);
        state = 6;
        g_sfx.Func_141440();
    }
}

// FUNCTION: 0x0007e230 ?Slot0@C_vt_003AC0B0@@
// Per-frame update of the LOAD PROFILE screen (vtable 0x3AC0B0 slot 0, this=ECX; menu-flow state
// C_vt_003AC200), only in front-end phase 5: polls the message box and acts on the choice.
// 9..11 = profile slot 0..2 (in state 4: LoadGame, "profile loaded" box, state 6); 0/3/4 in states
// 0/8/9 restart the load flow; 1/2 leave forward (2 in state 6: result 4 after a profile reset);
// 12 = B leaves back.
void C_vt_003AC0B0::Slot0()
{
    if (g_feFade.m_phase != 5)
        return;
    int &state = *(int *)((char *)this + 4);
    int choice = g_widgetMgr.m_w68F0.Func_D1660(0, true);
    switch (choice) {
    case 12:
        switch (state) {
        case 0:
        case 2:
        case 4:
        case 8:
            g_feFade.m_result = 3;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 4;
            PlayFeBackSound();
            break;
        }
        break;
    case 9:
        FeLoadProfileSlot(state, 0);
        break;
    case 10:
        FeLoadProfileSlot(state, 1);
        break;
    case 11:
        FeLoadProfileSlot(state, 2);
        break;
    case 0:
        if (state == 0) {
            FeLoadProfileBusy(state);
            g_sfx.Func_141440();
        }
        break;
    case 1:
        if (state == 0)
            FeLoadProfileExit(3);
        break;
    case 2:
        switch (state) {
        case 2:
            FeLoadProfileExit(3);
            break;
        case 6:
            if (*(bool *)((char *)&g_game + 0x2D09C))
                FeLoadProfileExit(4);
            else
                FeLoadProfileExit(3);
            break;
        case 8:
            FeLoadProfileExit(3);
            break;
        }
        break;
    case 3:
        if (state == 8) {
            FeLoadProfileBusy(state);
            g_sfx.Func_141440();
        }
        break;
    case 4:
        if (state == 9)
            FeLoadProfileBusy(state);
        break;
    }
}

// (q38x) As in C_vt_003AC0E8.cpp: nothing reads them.
#include "core/vec2.h"
CVec2 g_unread403850(250.0f, 100.0f);                    // 0x00403850
CVec2 g_unread403858(350.0f, 280.0f);                    // 0x00403858
