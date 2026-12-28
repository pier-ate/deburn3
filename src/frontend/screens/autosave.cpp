// The autosave screen, between the race results and the front-end: saves the profile, or asks whether to go on without
// saving. Its second virtual is the shared ResetSaveFlows (0x7F9C0).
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
#include "frontend/online/boardinput.h"
#include "game/savegame.h"
#include "core/textbank.h"
#include "gamemodes/savestate.h"
#include "cg1/statemachine.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename.
const float krSavedMessageSeconds = 1.0f;
const float krLeaveDelaySeconds   = 3.0f;

const CVec2 kPicturePosition(250.0f, 100.0f);                           // 0x004024A0
const CVec2 kPictureSize(350.0f, 280.0f);                               // 0x004024A8

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants186(float r) { return r * krPopupWidth; }

extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_singleHelp IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C
extern const unsigned short kFeBlankText[] = L"  ";     // 0x0038E8A8 (flow/autosave.cpp reads it too)

// Back to the autosave question (the load-confirm prompt with the 0x8BC text): EnterAutoSaveState(6)'s body, inline.
__forceinline void AutosaveBackToAsk()
{
    if (g_widgetMgr.m_profileMessageBox.m_active)
        g_widgetMgr.m_profileMessageBox.Release();
    if (g_widgetMgr.m_helpBar.m_active)
        g_widgetMgr.m_helpBar.Release();
    g_singleHelp.list.pos = 0;
    g_singleHelp.list.count = 1;
    g_singleHelp.text = kFeBlankText;
    g_widgetMgr.m_helpBar.SetHelp(&g_singleHelp, krPopupTop, &g_singleHelp.list, 0);
    g_widgetMgr.m_profileMessageBox.Open(false, 1, g_textBank->strings[0x8BC], 1, 0);
    if (g_widgetMgr.m_prompts.m_active)
        g_widgetMgr.m_prompts.Release();
    g_widgetMgr.m_prompts.Prepare(0x108, 3);
}

#include "frontend/fescreen.h"          // BeginScreenExit
#include "game/input.h"                 // g_timeStep

// FUNCTION: 0x0006fcf0
// Opens the screen: heading, a slice of the text heap, and the first step (Restart). SetText must be called in each
// arm.
bool CB3AutoSavePage::Activate()
{
    if (g_feFade.m_screen == &g_screenMgr.m_loadingScreen) {
        g_feFade.Reset();
        g_feFade.m_loading = false;
    }
    g_feFade.m_screen = this;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
    g_widgetMgr.m_background.Open(0);
    // g_options.autosave is a flag (SGameOptions::autosave).
    if (g_options.autosave)
        g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[0x19C]);
    else
        g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[0x193]);
    g_widgetMgr.m_promptBar.Refresh();
    unsigned short *slice = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x100;
    m_text = slice;
    Restart();
    return true;
}
// This screen's own exit: the same stores as BeginScreenExit, but the pad index must be written last.
static __forceinline void LeaveScreen(bool flag)
{
    g_feFade.m_result = 2;
    g_feFade.m_startFlag = flag;
    g_feFade.m_timer = g_feFadeDuration;
    g_feFade.m_phase = 3;
    g_feFade.m_pad = g_game.input.acceptPad;
    PlayFeStartSound();
}
#define g_saveFromStart IN_OBJECT(g_game, 0x2d09d, char *)  // 0x004D423D set when the screen is left from step 0 by the box's result 0

// The step-1/3/9 reset: back to step 0 with the 'save failed, continue?' box (text 0x8BC).
static inline void AutosaveBackToAsk(CB3AutoSavePage *s)
{
    s->m_state = 0;
    s->m_stateTime = 0.0f;
    if (g_widgetMgr.m_profileMessageBox.m_active)
        g_widgetMgr.m_profileMessageBox.Release();
    if (g_widgetMgr.m_helpBar.m_active)
        g_widgetMgr.m_helpBar.Release();
    g_singleHelp.list.pos = 0;
    g_singleHelp.list.count = 1;
    g_singleHelp.text = kFeBlankText;
    g_widgetMgr.m_helpBar.SetHelp(&g_singleHelp, 80.0f, &g_singleHelp.list, 0);
    g_widgetMgr.m_profileMessageBox.Open(false, 1, g_textBank->strings[0x8BC], 1, 0);
    if (g_widgetMgr.m_prompts.m_active)
        g_widgetMgr.m_prompts.Release();
    g_widgetMgr.m_prompts.Prepare(0x108, 3);
}

// FUNCTION: 0x0006fda0 ?Update@CB3AutoSavePage@@
// Per-frame update while the screen is shown (phase 5): the message box's answer (0 YES, 1 NO, 2 CONTINUE, 3 RETRY)
// moves the screen on, and some steps run by time. The steps: 0 "Would you like to save your profile?", 1 go on without
// autosave?, 2 and 3 the save device is looked at, 6 saving, 7 saved but the message stays for krSavedMessageSeconds,
// 8 "Autosave successful", 9 failed (CONTINUE asks again, RETRY starts over), 0x10 waits until the save device is free.
// In the online menus steps 0 and 8 leave by themselves after krLeaveDelaySeconds. The body is at the
// end of the file; there the timer must be used as `view->m_timer`, and steps 1 and 3 must keep their equal arms.
struct CAutosaveView
{
    void *m_vtbl;
    int m_step;                         // +4
    float m_timer;                      // +8
};

extern CStateMachine g_memCardSlave;  // 0x003F9A30 (vtable 0x3AAE00)

// FUNCTION: 0x00070400 ?OnSaveEvent@CB3AutoSavePage@@QAEXH@Z
// An event of the save system (`key`). While the save device is looked at (steps 2 and 3), 0x38 starts the save; during
// the save (step 6), 0x35 = done and 0x34 = failed. The messages on the screen are made anew for the next step.
void CB3AutoSavePage::OnSaveEvent(int key)
{
    int *step = &m_state;
    switch (*step) {
    case 6:
        switch (key) {
        case 0x35:
            *step = 7;
            return;
        case 0x34:
            *step = 9;
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            if (g_widgetMgr.m_helpBar.m_active)
                g_widgetMgr.m_helpBar.Release();
            g_singleHelp.list.pos = 0;
            g_singleHelp.list.count = 1;
            g_singleHelp.text = kFeBlankText;
            g_widgetMgr.m_helpBar.SetHelp(&g_singleHelp, 80.0f, &g_singleHelp.list, 0);
            g_widgetMgr.m_profileMessageBox.Open(false, 3, g_textBank->strings[0x8C3], 0, 0);
            if (g_widgetMgr.m_prompts.m_active)
                g_widgetMgr.m_prompts.Release();
            g_widgetMgr.m_prompts.Prepare(0x108, 3);
            return;
        }
        return;
    case 3:
        if (key == 0x38) {
            *step = 6;
            g_saveJob.StartSlot(*(int *)&g_saveJob, 0, 0);
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            if (g_widgetMgr.m_helpBar.m_active)
                g_widgetMgr.m_helpBar.Release();
            g_singleHelp.list.pos = 0;
            g_singleHelp.list.count = 1;
            g_singleHelp.text = kFeBlankText;
            g_widgetMgr.m_helpBar.SetHelp(&g_singleHelp, 80.0f, &g_singleHelp.list, 0);
            g_widgetMgr.m_profileMessageBox.Open(false, 0, g_textBank->strings[0x8BF], 0, 0);
            if (g_widgetMgr.m_prompts.m_active)
                g_widgetMgr.m_prompts.Release();
            if (g_widgetMgr.m_helpBar.m_active)
                g_widgetMgr.m_helpBar.Release();
            g_widgetMgr.m_helpBar.SetHelpOne(g_textBank->strings[0x19F], 0, 80.0f);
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
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            if (g_widgetMgr.m_helpBar.m_active)
                g_widgetMgr.m_helpBar.Release();
            g_singleHelp.list.pos = 0;
            g_singleHelp.list.count = 1;
            g_singleHelp.text = kFeBlankText;
            g_widgetMgr.m_helpBar.SetHelp(&g_singleHelp, 80.0f, &g_singleHelp.list, 0);
            if (g_widgetMgr.m_prompts.m_active)
                g_widgetMgr.m_prompts.Release();
            g_widgetMgr.m_prompts.Prepare(0x108, 3);
            g_memCardMaster.SetState(0x93CB4D00AA95607Fui64, 0);
            g_memCardSlave.SetState(0x93D12267889D607Fui64, 0);
            return;
        }
        case 0x38:
            *step = 6;
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            if (g_widgetMgr.m_helpBar.m_active)
                g_widgetMgr.m_helpBar.Release();
            g_singleHelp.list.pos = 0;
            g_singleHelp.list.count = 1;
            g_singleHelp.text = kFeBlankText;
            g_widgetMgr.m_helpBar.SetHelp(&g_singleHelp, 80.0f, &g_singleHelp.list, 0);
            g_widgetMgr.m_profileMessageBox.Open(false, 0, g_textBank->strings[0x8BF], 0, 0);
            if (g_widgetMgr.m_prompts.m_active)
                g_widgetMgr.m_prompts.Release();
            if (g_widgetMgr.m_helpBar.m_active)
                g_widgetMgr.m_helpBar.Release();
            g_widgetMgr.m_helpBar.SetHelpOne(g_textBank->strings[0x19F], 0, 80.0f);
            g_saveJob.StartSlot(*(int *)&g_saveJob, 0, 0);
            m_stateTime = 0.0f;
            return;
        }
        return;
    }
}

void EnterAutoSaveState(int state);

// FUNCTION: 0x000707e0
// Enters sub-state `subState` of the load-confirm screen: tears down the message box, help line and the
// widget at +0xD80, then rebuilds them for that state.
void EnterAutoSaveState(int subState)
{
    if (g_widgetMgr.m_profileMessageBox.m_active)
        g_widgetMgr.m_profileMessageBox.Release();
    if (g_widgetMgr.m_helpBar.m_active)
        g_widgetMgr.m_helpBar.Release();
    g_singleHelp.list.pos = 0;
    g_singleHelp.list.count = 1;
    g_singleHelp.text = kFeBlankText;
    g_widgetMgr.m_helpBar.SetHelp(&g_singleHelp, 80.0f, &g_singleHelp.list, 0);
    switch (subState) {
    case 0:
        g_widgetMgr.m_profileMessageBox.Open(false, 0, g_textBank->strings[0x8BF], 0, 0);
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        break;
    case 5:
        g_widgetMgr.m_profileMessageBox.Open(false, 0, g_textBank->strings[0x8BF], 0, 0);
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        if (g_widgetMgr.m_helpBar.m_active)
            g_widgetMgr.m_helpBar.Release();
        g_widgetMgr.m_helpBar.SetHelpOne(g_textBank->strings[0x19F], 0, 80.0f);
        break;
    case 7:
        g_widgetMgr.m_profileMessageBox.Open(false, 2, g_textBank->strings[0x8C2], 0, 0);
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        g_widgetMgr.m_prompts.Prepare(0x10, 3);
        break;
    case 8:
        g_widgetMgr.m_profileMessageBox.Open(false, 3, g_textBank->strings[0x8C3], 0, 0);
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        g_widgetMgr.m_prompts.Prepare(0x108, 3);
        break;
    case 6:
        g_widgetMgr.m_profileMessageBox.Open(false, 1, g_textBank->strings[0x8BC], 1, 0);
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        g_widgetMgr.m_prompts.Prepare(0x108, 3);
        break;
    case 1:
        g_widgetMgr.m_profileMessageBox.Open(false, 1, g_textBank->strings[0x8BD], 1, 0);
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        g_widgetMgr.m_prompts.Prepare(0x108, 3);
        break;
    case 2:
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        g_widgetMgr.m_prompts.Prepare(0x108, 3);
        break;
    }
}

// FUNCTION: 0x000709e0 ?Restart@CB3AutoSavePage@@
// Resets the load prompt to its first state: with autosave on, shows the "loading" message box (state 2) and starts the load;
// otherwise shows the autosave question (state 0) with its confirm widget.
void CB3AutoSavePage::Restart()
{
    const int kStateAsk = 0, kStateLoading = 2;
    m_stateTime = 0.0f;
    if (g_options.autosave) {
        m_state = kStateLoading;
        if (g_widgetMgr.m_profileMessageBox.m_active)
            g_widgetMgr.m_profileMessageBox.Release();
        if (g_widgetMgr.m_helpBar.m_active)
            g_widgetMgr.m_helpBar.Release();
        g_singleHelp.list.pos = 0;
        g_singleHelp.list.count = 1;
        g_singleHelp.text = kFeBlankText;
        g_widgetMgr.m_helpBar.SetHelp(&g_singleHelp, 80.0f, &g_singleHelp.list, 0);
        g_widgetMgr.m_profileMessageBox.Open(false, 0, g_textBank->strings[0x8BF], 0, 0);
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        StartPreSaveCheck();
    } else {
        m_state = kStateAsk;
        if (g_widgetMgr.m_profileMessageBox.m_active)
            g_widgetMgr.m_profileMessageBox.Release();
        if (g_widgetMgr.m_helpBar.m_active)
            g_widgetMgr.m_helpBar.Release();
        g_singleHelp.list.pos = 0;
        g_singleHelp.list.count = 1;
        g_singleHelp.text = kFeBlankText;
        g_widgetMgr.m_helpBar.SetHelp(&g_singleHelp, 80.0f, &g_singleHelp.list, 0);
        g_widgetMgr.m_profileMessageBox.Open(false, 1, g_textBank->strings[0x8BC], 1, 0);
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        g_widgetMgr.m_prompts.Prepare(0x108, 3);
    }
}

void CB3AutoSavePage::Update()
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
        if (g_widgetMgr.m_profileMessageBox.m_active)
            g_widgetMgr.m_profileMessageBox.Release();
        if (g_widgetMgr.m_helpBar.m_active)
            g_widgetMgr.m_helpBar.Release();
        g_singleHelp.list.pos = 0;
        g_singleHelp.list.count = 1;
        g_singleHelp.text = kFeBlankText;
        g_widgetMgr.m_helpBar.SetHelp(&g_singleHelp, 80.0f, &g_singleHelp.list, 0);
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        g_widgetMgr.m_prompts.Prepare(0x108, 3);
        g_memCardMaster.SetState(0x93CB4D00AA95607Fui64, 0);
        g_memCardSlave.SetState(0x93D12267889D607Fui64, 0);
        return;
    }
    switch (g_widgetMgr.m_profileMessageBox.GetAnswer(0, true)) {
    case 0:
        switch (*step) {
        case 0:
            g_saveFromStart = 1;
            LeaveScreen(false);
            break;
        case 1:
            g_options.autosave = false;
            LeaveScreen(false);
            break;
        case 3:
            *step = 2;
            EnterAutoSaveState(0);
            StartPreSaveCheck();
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
            Restart();
        break;
    case 1:
        switch (*step) {
        case 0:
            if (g_options.autosave) {
                *step = 1;
                EnterAutoSaveState(1);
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
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            if (g_widgetMgr.m_helpBar.m_active)
                g_widgetMgr.m_helpBar.Release();
            g_singleHelp.list.pos = 0;
            g_singleHelp.list.count = 1;
            g_singleHelp.text = kFeBlankText;
            g_widgetMgr.m_helpBar.SetHelp(&g_singleHelp, 80.0f, &g_singleHelp.list, 0);
            g_widgetMgr.m_profileMessageBox.Open(false, 2, g_textBank->strings[0x8C2], 0, 0);
            if (g_widgetMgr.m_prompts.m_active)
                g_widgetMgr.m_prompts.Release();
            g_widgetMgr.m_prompts.Prepare(0x10, 3);
        }
        return;
    case 8:
        if (!g_onlineMenus)
            return;
        view->m_timer += g_timeStep;
        if (view->m_timer > krLeaveDelaySeconds)
            LeaveScreen(false);
        return;
    case 0:
        if (!g_onlineMenus)
            return;
        view->m_timer += g_timeStep;
        if (view->m_timer > krLeaveDelaySeconds)
            LeaveScreen(false);
        return;
    }
}
