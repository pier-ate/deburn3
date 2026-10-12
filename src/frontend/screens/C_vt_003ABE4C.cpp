// Front-end screen C_vt_003ABE4C (config/tu_split.csv tu 174, 0x6FCF0-0x70B40, .CRT$XCU segment 167:
// headers H1 H2 H3 H5 H4 H6 H7). Not yet decompiled here: Slot0/Slot1 and 0x709E0.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/online/screens_C_vt_003ABF04.h"
#include "game/savegame.h"
#include "core/textbank.h"
#include "gamemodes/savestate.h"
#include "cg1/statemachine.h"

extern CFeHelpText g_fe_46889C;         // 0x0046889C
#define kFeBlankText ((const unsigned short *)L"  ")      // 0x38E8A8 (pooled literal)

// The screen's +0xC member: this screen's slice of the shared text heap (0x100 characters).
// MERGE ITEM: name it in the class (unsigned short *m_text).
static inline unsigned short *&TextSlice(C_vt_003ABE4C *s) { return *(unsigned short **)((char *)s + 0xC); }

// FUNCTION: 0x0006fcf0 (NONMATCHING only register allocation of the SetText text arg: the game sets EAX=0xE and the flag in AL before the branch and picks the string into EDX, here the string takes EAX and the flag CL; tried: ternary, if/else, hoisted strings, flag local, slice local)
bool C_vt_003ABE4C::Activate()
{
    if (g_feCurrentScreen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFlag_55927D = false;
    }
    g_feCurrentScreen = this;
    g_feFlag_55927F = false;
    g_feScreenTimer = 0.0f;
    g_feScreenPhase = 2;
    g_widgetMgr.m_w0000.Open(0);
    // g_options.autosave is a flag (SGameOptions::autosave).
    const unsigned short *const *strings = g_textBank->strings;
    const unsigned short *text;
    if (g_options.autosave)
        text = strings[0x19C];
    else
        text = strings[0x193];
    g_widgetMgr.m_w0A98.SetText(0xE, text);
    g_widgetMgr.m_w0A7C.Refresh();
    unsigned short *slice = g_feTextHeap;
    g_feTextHeap += 0x100;
    TextSlice(this) = slice;
    Func_709E0();
    return true;
}

// FUNCTION: 0x000709e0 ?Func_709E0@C_vt_003ABE4C@@
// Sets up the screen's message box and help line; with the option flag set it then starts the load.
void C_vt_003ABE4C::Func_709E0()
{
    *(float *)((char *)this + 8) = 0.0f;
    if (g_options.autosave) {
        *(int *)((char *)this + 4) = 2;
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
        *(int *)((char *)this + 4) = 0;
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
        g_widgetMgr.m_w0D80.Func_D4700(0x108, 0, 3);
    }
}

void Screen_EnterState707E0(int state);

// FUNCTION: 0x000707e0 (NONMATCHING cases 8/6/1 (shared tail) load g_textBank string into EDX/EAX/ECX in the game, here EDX,EAX,ECX order differs (edx<-textBank, eax<-+0xc, ecx<-str); everything else matches; tried: cached strings local, case order c2 first/mid/last, shared 6/1 case with ternary, goto common label with text local)
// Enters sub-state `state` of the load-confirm screen: tears down the message box, help line and the
// widget at +0xD80, then rebuilds them for that state. The state is passed in ESI by both callers.
void Screen_EnterState707E0(int state)
{
    if (g_widgetMgr.m_w68F0.m_active)
        g_widgetMgr.m_w68F0.Release();
    if (g_widgetMgr.m_w0D08.m_active)
        g_widgetMgr.m_w0D08.Release();
    g_fe_46889C.list.pos = 0;
    g_fe_46889C.list.count = 1;
    g_fe_46889C.text = kFeBlankText;
    g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, 80.0f, &g_fe_46889C.list, 0);
    switch (state) {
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
        g_widgetMgr.m_w0D80.Func_D4700(0x10, 0, 3);
        break;
    case 8:
        g_widgetMgr.m_w68F0.Func_D0890(false, 3, g_textBank->strings[0x8C3], 0, 0);
        if (g_widgetMgr.m_w0D80.m_active)
            g_widgetMgr.m_w0D80.Release();
        g_widgetMgr.m_w0D80.Func_D4700(0x108, 0, 3);
        break;
    case 6:
        g_widgetMgr.m_w68F0.Func_D0890(false, 1, g_textBank->strings[0x8BC], 1, 0);
        if (g_widgetMgr.m_w0D80.m_active)
            g_widgetMgr.m_w0D80.Release();
        g_widgetMgr.m_w0D80.Func_D4700(0x108, 0, 3);
        break;
    case 1:
        g_widgetMgr.m_w68F0.Func_D0890(false, 1, g_textBank->strings[0x8BD], 1, 0);
        if (g_widgetMgr.m_w0D80.m_active)
            g_widgetMgr.m_w0D80.Release();
        g_widgetMgr.m_w0D80.Func_D4700(0x108, 0, 3);
        break;
    case 2:
        if (g_widgetMgr.m_w0D80.m_active)
            g_widgetMgr.m_w0D80.Release();
        g_widgetMgr.m_w0D80.Func_D4700(0x108, 0, 3);
        break;
    }
}

extern CStateMachine g_saveFlowMaster;  // 0x003F9A30 (vtable 0x3AAE00)

// FUNCTION: 0x00070400 ?Func_70400@C_vt_003ABE4C@@QAEXH@Z (NONMATCHING the dispatch order and shared setup blocks are written, but the game is an aligned-mode function (push ecx pad, push edi for the SetState arg = 0) and has the layout [state 6][state 3][state 2]; our build has no pad/edi and the 0x34 arm and the repeated release/help setup are placed differently (the harness alignment context of the driver HarnessEntry4 is probably wrong, no ALIGN_NEED on the Func_D0890/SetHelp stand-ins in this run); tried: switch-order for state 6 (0x35 before 0x34), case order 6/3/2)
// Key handler of the save-confirm screen (this+4 = its step: 2 asks, 3 saves, 6 reports).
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
            g_widgetMgr.m_w0D80.Func_D4700(0x108, 0, 3);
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
            g_widgetMgr.m_w0D80.Func_D4700(0x108, 0, 3);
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

// ---- (p564: harness-visible) mvp_loop55: the autosave screen's update (race results CONTINUE -> AUTOSAVE -> front end) ----
#include "frontend/fescreen.h"          // BeginScreenExit
#include "game/input.h"                 // g_timeStep
extern bool g_fe_5A375A;                // 0x005A375A (in an online game)
extern char g_fe_4D423D;                // 0x004D423D set when the screen is left from step 0 by the box's result 0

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
    g_widgetMgr.m_w0D80.Func_D4700(0x108, 0, 3);
}

// FUNCTION: 0x0006fda0 ?Slot1@C_vt_003ABE4C@@ (NONMATCHING MVP draft (p564: harness-visible) from the disassembly, mvp_loop55; not harness-iterated)
// Per-frame update while the screen is shown (phase 5): step 0x10 (device not ready) waits for the save
// device, then starts the save flows; otherwise the message box's result (0..3) drives the steps, and the
// timed steps (0/8: leave after 3 s in an online game, 6: count, 7: 1 s then step 8) run.
void C_vt_003ABE4C::Slot1()
{
    int &step = *(int *)((char *)this + 4);
    float &timer = *(float *)((char *)this + 8);
    if (g_feScreenPhase != 5)
        return;
    if (step == 0x10) {
        int device = *(int *)&g_saveDevice;
        if (device != 0 && device != 0xd)
            return;
        step = 3;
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
        g_widgetMgr.m_w0D80.Func_D4700(0x108, 0, 3);
        g_saveFlow.SetState(0x93CB4D00AA95607Fui64, 0);
        g_saveFlowMaster.SetState(0x93D12267889D607Fui64, 0);
        return;
    }
    switch (g_widgetMgr.m_w68F0.Func_D1660(0, true)) {
    case 0:
        if (step == 0) {
            g_fe_4D423D = 1;
            BeginScreenExit(false);
        } else if (step == 1) {
            g_options.autosave = false;
            BeginScreenExit(false);
        } else if (step == 3) {
            step = 2;
            Screen_EnterState707E0(0);
            StartLoad();
        }
        break;
    case 1:
        if (step == 0) {
            if (!g_options.autosave)
                BeginScreenExit(false);
            else {
                step = 1;
                Screen_EnterState707E0(1);
            }
        } else if (step == 1 || step == 3)
            AutosaveBackToAsk(this);
        break;
    case 2:
        if (step == 8)
            BeginScreenExit(false);
        else if (step == 9)
            AutosaveBackToAsk(this);
        break;
    case 3:
        if (step == 9)
            Func_709E0();
        break;
    }
    switch (step) {
    case 0:
    case 8:
        if (!g_fe_5A375A)
            return;
        timer += g_timeStep;
        if (timer > 3.0f)
            BeginScreenExit(false);
        return;
    case 6:
        timer += g_timeStep;
        return;
    case 7:
        timer += g_timeStep;
        if (timer > 1.0f) {
            step = 8;
            timer = 0.0f;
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
            g_widgetMgr.m_w0D80.Func_D4700(0x10, 0, 3);
        }
        return;
    }
}
