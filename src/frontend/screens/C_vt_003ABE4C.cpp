// Front-end screen C_vt_003ABE4C (config/tu_split.csv tu 174, 0x6FCF0-0x70B40, .CRT$XCU segment 167:
// headers H1 H2 H3 H5 H4 H6 H7). Slot 0 = 0x6FDA0; slot 1 is the shared 0x7F9C0.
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
#include "core/inobject.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/online/screens_C_vt_003ABF04.h"
#include "game/savegame.h"
#include "core/textbank.h"
#include "gamemodes/savestate.h"
#include "cg1/statemachine.h"

// The file's own constants, in the game's order (row 186 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krSavedMessageSeconds = 1.0f;
const float krLeaveDelaySeconds   = 3.0f;

const CVec2 kPicturePosition(250.0f, 100.0f);                           // 0x004024A0
const CVec2 kPictureSize(350.0f, 280.0f);                               // 0x004024A8

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants186(float r) { return r * krPopupWidth; }

extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_fe_46889C IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C
extern const unsigned short kFeBlankText[] = L"  ";     // 0x0038E8A8 (q37x: the last of the file's constants; C_vt_003AC10C.cpp reads it too)

// The screen's +0xC member: this screen's slice of the shared text heap (0x100 characters).
// MERGE ITEM: name it in the class (unsigned short *m_text).
static inline unsigned short *&TextSlice(C_vt_003ABE4C *s) { return *(unsigned short **)((char *)s + 0xC); }

// Back to the autosave question (the load-confirm prompt with the 0x8BC text): Screen_EnterState707E0(6)'s body, inline.
__forceinline void AutosaveBackToAsk()
{
    if (g_widgetMgr.m_w68F0.m_active)
        g_widgetMgr.m_w68F0.Release();
    if (g_widgetMgr.m_w0D08.m_active)
        g_widgetMgr.m_w0D08.Release();
    g_fe_46889C.list.pos = 0;
    g_fe_46889C.list.count = 1;
    g_fe_46889C.text = kFeBlankText;
    g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, krPopupTop, &g_fe_46889C.list, 0);
    g_widgetMgr.m_w68F0.Func_D0890(false, 1, g_textBank->strings[0x8BC], 1, 0);
    if (g_widgetMgr.m_w0D80.m_active)
        g_widgetMgr.m_w0D80.Release();
    g_widgetMgr.m_w0D80.Func_D4700(0x108, 3);
}

// ---- (p564: harness-visible) mvp_loop55: the autosave screen's update (race results CONTINUE -> AUTOSAVE -> front end) ----
#include "frontend/fescreen.h"          // BeginScreenExit
#include "game/input.h"                 // g_timeStep

// FUNCTION: 0x0006fcf0
// The SetText call is written in each arm; the compiler tail-merges the two calls.
bool C_vt_003ABE4C::Activate()
{
    if (g_feFade.m_screen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFade.m_19fd = false;
    }
    g_feFade.m_screen = this;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
    g_widgetMgr.m_w0000.Open(0);
    // g_options.autosave is a flag (SGameOptions::autosave).
    if (g_options.autosave)
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x19C]);
    else
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x193]);
    g_widgetMgr.m_w0A7C.Refresh();
    unsigned short *slice = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x100;
    TextSlice(this) = slice;
    Func_709E0();
    return true;
}
// This screen's own exit (w27d: 325 -> 24): the same stores as BeginScreenExit, but the pad index is
// written last (the game's order in every inlined copy here; the shared helper stores it before the timer).
static __forceinline void LeaveScreen(bool flag)
{
    g_feFade.m_result = 2;
    g_feFade.m_startFlag = flag;
    g_feFade.m_timer = g_feFadeDuration;
    g_feFade.m_phase = 3;
    g_feFade.m_pad = g_game.input.m_b38;
    PlayFeStartSound();
}
#define g_fe_4D423D IN_OBJECT(g_game, 0x2d09d, char *)  // 0x004D423D set when the screen is left from step 0 by the box's result 0

// The step-1/3/9 reset: back to step 0 with the 'save failed, continue?' box (text 0x8BC).
static inline void AutosaveBackToAsk(C_vt_003ABE4C *s)
{
    *(int *)((char *)s + 4) = 0;
    *(float *)((char *)s + 8) = 0.0f;
    if (g_widgetMgr.m_w68F0.m_active)
        g_widgetMgr.m_w68F0.Release();
    if (g_widgetMgr.m_w0D08.m_active)
        g_widgetMgr.m_w0D08.Release();
    g_fe_46889C.list.pos = 0;
    g_fe_46889C.list.count = 1;
    g_fe_46889C.text = kFeBlankText;
    g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, 80.0f, &g_fe_46889C.list, 0);
    g_widgetMgr.m_w68F0.Func_D0890(false, 1, g_textBank->strings[0x8BC], 1, 0);
    if (g_widgetMgr.m_w0D80.m_active)
        g_widgetMgr.m_w0D80.Release();
    g_widgetMgr.m_w0D80.Func_D4700(0x108, 3);
}

// b3x: slot 0 of the game's vtable 0x3ABE4C (it was named Slot1); slot 1 is the shared 0x7F9C0 (ResetSaveFlows).
// FUNCTION: 0x0006fda0 ?Slot0@C_vt_003ABE4C@@ (f14 24 -> MATCH: the timer is read and written as the member `view->m_timer` (`view->m_timer += g_timeStep; if (view->m_timer > 3.0f)`), with no `float *timer = &view->m_timer` local: the four sums then load g_timeStep first as the game does (`movss xmm0,[g_timeStep]; addss xmm0,[this+8]`). The sum AND its compare must both go through the member: member everywhere except the four sum/compare pairs, or the pointer local everywhere, stay 24; a block-scope pointer per sum 18; raw `*(float *)((char *)this + 8)` 24; inline helpers (pointer, reference, member Advance, FrameTime()) 24; a `dt` local at the top 88. w27d 325 -> 24 levers: this screen's own LeaveScreen (pad index stored LAST, unlike the shared BeginScreenExit), the blank text in the 0x10 arm, and the result-1 steps 1 and 3 as two arms with the same body (the second copy's uses make the blank-text constant win edi over 2))
// Per-frame update while the screen is shown (phase 5): step 0x10 (device not ready) waits for the save
// device, then starts the save flows; otherwise the message box's result (0..3) drives the steps, and the
// timed steps (0/8: leave after 3 s in an online game, 6: count, 7: 1 s then step 8) run.
struct CAutosaveView
{
    void *m_vtbl;
    int m_step;                         // +4
    float m_timer;                      // +8
};

extern CStateMachine g_saveFlowMaster;  // 0x003F9A30 (vtable 0x3AAE00)

// FUNCTION: 0x00070400 ?Func_70400@C_vt_003ABE4C@@QAEXH@Z
// (esc242, from decompdecomp: the body is unchanged; it matches with ddc's driver: a larger SetState
// stand-in (a loop before the arg store), plus the Slot1 callees Func_D1660 / BeginScreenExit (SS_PLAY).)
// Key handler of the save-confirm screen (this+4 = its step: 2 asks, 3 saves, 6 reports): moves the screen
// to the next step and rebuilds the help/message widgets for it.
void C_vt_003ABE4C::Func_70400(int key)
{
    int *step = (int *)((char *)this + 4);
    switch (*step) {
    case 6:
        switch (key) {
        case 0x35:
            *step = 7;
            return;
        case 0x34:
            *step = 9;
            if (g_widgetMgr.m_w68F0.m_active)
                g_widgetMgr.m_w68F0.Release();
            if (g_widgetMgr.m_w0D08.m_active)
                g_widgetMgr.m_w0D08.Release();
            g_fe_46889C.list.pos = 0;
            g_fe_46889C.list.count = 1;
            g_fe_46889C.text = kFeBlankText;
            g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, 80.0f, &g_fe_46889C.list, 0);
            g_widgetMgr.m_w68F0.Func_D0890(false, 3, g_textBank->strings[0x8C3], 0, 0);
            if (g_widgetMgr.m_w0D80.m_active)
                g_widgetMgr.m_w0D80.Release();
            g_widgetMgr.m_w0D80.Func_D4700(0x108, 3);
            return;
        }
        return;
    case 3:
        if (key == 0x38) {
            *step = 6;
            g_saveJob.StartSlot(*(int *)&g_saveJob, 0, 0);
            if (g_widgetMgr.m_w68F0.m_active)
                g_widgetMgr.m_w68F0.Release();
            if (g_widgetMgr.m_w0D08.m_active)
                g_widgetMgr.m_w0D08.Release();
            g_fe_46889C.list.pos = 0;
            g_fe_46889C.list.count = 1;
            g_fe_46889C.text = kFeBlankText;
            g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, 80.0f, &g_fe_46889C.list, 0);
            g_widgetMgr.m_w68F0.Func_D0890(false, 0, g_textBank->strings[0x8BF], 0, 0);
            if (g_widgetMgr.m_w0D80.m_active)
                g_widgetMgr.m_w0D80.Release();
            if (g_widgetMgr.m_w0D08.m_active)
                g_widgetMgr.m_w0D08.Release();
            g_widgetMgr.m_w0D08.SetHelpOne(g_textBank->strings[0x19F], 0, 80.0f);
        }
        return;
    case 2:
        switch (key) {
        case 0x2e: case 0x2f: case 0x31: case 0x32: case 0x33: case 0x39: case 0x3a: {
            int device = *(int *)&g_saveDevice;
            if (device != 0 && device != 0xd) {
                *step = 0x10;
                return;
            }
            *step = 3;
            if (g_widgetMgr.m_w68F0.m_active)
                g_widgetMgr.m_w68F0.Release();
            if (g_widgetMgr.m_w0D08.m_active)
                g_widgetMgr.m_w0D08.Release();
            g_fe_46889C.list.pos = 0;
            g_fe_46889C.list.count = 1;
            g_fe_46889C.text = kFeBlankText;
            g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, 80.0f, &g_fe_46889C.list, 0);
            if (g_widgetMgr.m_w0D80.m_active)
                g_widgetMgr.m_w0D80.Release();
            g_widgetMgr.m_w0D80.Func_D4700(0x108, 3);
            g_saveFlow.SetState(0x93CB4D00AA95607Fui64, 0);
            g_saveFlowMaster.SetState(0x93D12267889D607Fui64, 0);
            return;
        }
        case 0x38:
            *step = 6;
            if (g_widgetMgr.m_w68F0.m_active)
                g_widgetMgr.m_w68F0.Release();
            if (g_widgetMgr.m_w0D08.m_active)
                g_widgetMgr.m_w0D08.Release();
            g_fe_46889C.list.pos = 0;
            g_fe_46889C.list.count = 1;
            g_fe_46889C.text = kFeBlankText;
            g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, 80.0f, &g_fe_46889C.list, 0);
            g_widgetMgr.m_w68F0.Func_D0890(false, 0, g_textBank->strings[0x8BF], 0, 0);
            if (g_widgetMgr.m_w0D80.m_active)
                g_widgetMgr.m_w0D80.Release();
            if (g_widgetMgr.m_w0D08.m_active)
                g_widgetMgr.m_w0D08.Release();
            g_widgetMgr.m_w0D08.SetHelpOne(g_textBank->strings[0x19F], 0, 80.0f);
            g_saveJob.StartSlot(*(int *)&g_saveJob, 0, 0);
            *(float *)((char *)this + 8) = 0.0f;
            return;
        }
        return;
    }
}

void Screen_EnterState707E0(int state);

// FUNCTION: 0x000707e0
// (esc146: matches once SetHelpOne/SetHelp take `b` as bool, the game's `xor cl,cl`; the textBank
// register order came from the driver stand-in taking b on the stack, fixed by a shift-count use of b.)
// Enters sub-state `subState` of the load-confirm screen: tears down the message box, help line and the
// widget at +0xD80, then rebuilds them for that state. The state is passed in ESI by both callers.
void Screen_EnterState707E0(int subState)
{
    if (g_widgetMgr.m_w68F0.m_active)
        g_widgetMgr.m_w68F0.Release();
    if (g_widgetMgr.m_w0D08.m_active)
        g_widgetMgr.m_w0D08.Release();
    g_fe_46889C.list.pos = 0;
    g_fe_46889C.list.count = 1;
    g_fe_46889C.text = kFeBlankText;
    g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, 80.0f, &g_fe_46889C.list, 0);
    switch (subState) {
    case 0:
        g_widgetMgr.m_w68F0.Func_D0890(false, 0, g_textBank->strings[0x8BF], 0, 0);
        if (g_widgetMgr.m_w0D80.m_active)
            g_widgetMgr.m_w0D80.Release();
        break;
    case 5:
        g_widgetMgr.m_w68F0.Func_D0890(false, 0, g_textBank->strings[0x8BF], 0, 0);
        if (g_widgetMgr.m_w0D80.m_active)
            g_widgetMgr.m_w0D80.Release();
        if (g_widgetMgr.m_w0D08.m_active)
            g_widgetMgr.m_w0D08.Release();
        g_widgetMgr.m_w0D08.SetHelpOne(g_textBank->strings[0x19F], 0, 80.0f);
        break;
    case 7:
        g_widgetMgr.m_w68F0.Func_D0890(false, 2, g_textBank->strings[0x8C2], 0, 0);
        if (g_widgetMgr.m_w0D80.m_active)
            g_widgetMgr.m_w0D80.Release();
        g_widgetMgr.m_w0D80.Func_D4700(0x10, 3);
        break;
    case 8:
        g_widgetMgr.m_w68F0.Func_D0890(false, 3, g_textBank->strings[0x8C3], 0, 0);
        if (g_widgetMgr.m_w0D80.m_active)
            g_widgetMgr.m_w0D80.Release();
        g_widgetMgr.m_w0D80.Func_D4700(0x108, 3);
        break;
    case 6:
        g_widgetMgr.m_w68F0.Func_D0890(false, 1, g_textBank->strings[0x8BC], 1, 0);
        if (g_widgetMgr.m_w0D80.m_active)
            g_widgetMgr.m_w0D80.Release();
        g_widgetMgr.m_w0D80.Func_D4700(0x108, 3);
        break;
    case 1:
        g_widgetMgr.m_w68F0.Func_D0890(false, 1, g_textBank->strings[0x8BD], 1, 0);
        if (g_widgetMgr.m_w0D80.m_active)
            g_widgetMgr.m_w0D80.Release();
        g_widgetMgr.m_w0D80.Func_D4700(0x108, 3);
        break;
    case 2:
        if (g_widgetMgr.m_w0D80.m_active)
            g_widgetMgr.m_w0D80.Release();
        g_widgetMgr.m_w0D80.Func_D4700(0x108, 3);
        break;
    }
}

// FUNCTION: 0x000709e0 ?Func_709E0@C_vt_003ABE4C@@
// Resets the load prompt to its first state: with autosave on, shows the "loading" message box (state 2) and starts the load;
// otherwise shows the autosave question (state 0) with its confirm widget.
void C_vt_003ABE4C::Func_709E0()
{
    const int kStateAsk = 0, kStateLoading = 2;
    *(float *)((char *)this + 8) = 0.0f;     // state timer
    if (g_options.autosave) {
        *(int *)((char *)this + 4) = kStateLoading;  // state
        if (g_widgetMgr.m_w68F0.m_active)
            g_widgetMgr.m_w68F0.Release();
        if (g_widgetMgr.m_w0D08.m_active)
            g_widgetMgr.m_w0D08.Release();
        g_fe_46889C.list.pos = 0;
        g_fe_46889C.list.count = 1;
        g_fe_46889C.text = kFeBlankText;
        g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, 80.0f, &g_fe_46889C.list, 0);
        g_widgetMgr.m_w68F0.Func_D0890(false, 0, g_textBank->strings[0x8BF], 0, 0);
        if (g_widgetMgr.m_w0D80.m_active)
            g_widgetMgr.m_w0D80.Release();
        StartLoad();
    } else {
        *(int *)((char *)this + 4) = kStateAsk;
        if (g_widgetMgr.m_w68F0.m_active)
            g_widgetMgr.m_w68F0.Release();
        if (g_widgetMgr.m_w0D08.m_active)
            g_widgetMgr.m_w0D08.Release();
        g_fe_46889C.list.pos = 0;
        g_fe_46889C.list.count = 1;
        g_fe_46889C.text = kFeBlankText;
        g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, 80.0f, &g_fe_46889C.list, 0);
        g_widgetMgr.m_w68F0.Func_D0890(false, 1, g_textBank->strings[0x8BC], 1, 0);
        if (g_widgetMgr.m_w0D80.m_active)
            g_widgetMgr.m_w0D80.Release();
        g_widgetMgr.m_w0D80.Func_D4700(0x108, 3);
    }
}

void C_vt_003ABE4C::Slot0()
{
    if (g_feFade.m_phase != 5)
        return;
    CAutosaveView *view = (CAutosaveView *)this;
    int *step = &view->m_step;
    if (*step == 0x10) {
        int device = *(int *)&g_saveDevice;
        if (device != 0 && device != 0xd)
            return;
        *step = 3;
        if (g_widgetMgr.m_w68F0.m_active)
            g_widgetMgr.m_w68F0.Release();
        if (g_widgetMgr.m_w0D08.m_active)
            g_widgetMgr.m_w0D08.Release();
        g_fe_46889C.list.pos = 0;
        g_fe_46889C.list.count = 1;
        g_fe_46889C.text = kFeBlankText;
        g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, 80.0f, &g_fe_46889C.list, 0);
        if (g_widgetMgr.m_w0D80.m_active)
            g_widgetMgr.m_w0D80.Release();
        g_widgetMgr.m_w0D80.Func_D4700(0x108, 3);
        g_saveFlow.SetState(0x93CB4D00AA95607Fui64, 0);
        g_saveFlowMaster.SetState(0x93D12267889D607Fui64, 0);
        return;
    }
    switch (g_widgetMgr.m_w68F0.Func_D1660(0, true)) {
    case 0:
        switch (*step) {
        case 0:
            g_fe_4D423D = 1;
            LeaveScreen(false);
            break;
        case 1:
            g_options.autosave = false;
            LeaveScreen(false);
            break;
        case 3:
            *step = 2;
            Screen_EnterState707E0(0);
            StartLoad();
            break;
        }
        break;
    case 2:
        switch (*step) {
        case 8:
            LeaveScreen(false);
            break;
        case 9:
            *step = 0;
            view->m_timer = 0.0f;
            AutosaveBackToAsk();
            break;
        }
        break;
    case 3:
        if (*step == 9)
            Func_709E0();
        break;
    case 1:
        switch (*step) {
        case 0:
            if (g_options.autosave) {
                *step = 1;
                Screen_EnterState707E0(1);
            } else
                LeaveScreen(false);
            break;
        case 1:
            view->m_timer = 0.0f;
            *step = 0;
            AutosaveBackToAsk();
            break;
        case 3:
            view->m_timer = 0.0f;
            *step = 0;
            AutosaveBackToAsk();
            break;
        }
        break;
    }
    switch (*step) {
    case 6:
        view->m_timer += g_timeStep;
        return;
    case 7:
        view->m_timer += g_timeStep;
        if (view->m_timer > krSavedMessageSeconds) {
            *step = 8;
            view->m_timer = 0.0f;
            if (g_widgetMgr.m_w68F0.m_active)
                g_widgetMgr.m_w68F0.Release();
            if (g_widgetMgr.m_w0D08.m_active)
                g_widgetMgr.m_w0D08.Release();
            g_fe_46889C.list.pos = 0;
            g_fe_46889C.list.count = 1;
            g_fe_46889C.text = kFeBlankText;
            g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, 80.0f, &g_fe_46889C.list, 0);
            g_widgetMgr.m_w68F0.Func_D0890(false, 2, g_textBank->strings[0x8C2], 0, 0);
            if (g_widgetMgr.m_w0D80.m_active)
                g_widgetMgr.m_w0D80.Release();
            g_widgetMgr.m_w0D80.Func_D4700(0x10, 3);
        }
        return;
    case 8:
        if (!g_fe_5A375A)
            return;
        view->m_timer += g_timeStep;
        if (view->m_timer > krLeaveDelaySeconds)
            LeaveScreen(false);
        return;
    case 0:
        if (!g_fe_5A375A)
            return;
        view->m_timer += g_timeStep;
        if (view->m_timer > krLeaveDelaySeconds)
            LeaveScreen(false);
        return;
    }
}
