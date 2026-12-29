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

// Back to "Would you like to save your profile?": EnterAutoSaveState(MESSAGE_ASK_SAVE)'s body, inline.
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
    g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_YES_NO, g_textBank->strings[TEXT_ASK_SAVE_PROFILE], 1, 0);
    if (g_widgetMgr.m_prompts.m_active)
        g_widgetMgr.m_prompts.Release();
    g_widgetMgr.m_prompts.Prepare(HINT_CONFIRM | HINT_CHANGE, PADARROW_UP_DOWN);
}

#include "frontend/fescreen.h"          // BeginScreenExit
#include "game/input.h"                 // g_timeStep

// FUNCTION: 0x0006fcf0
// Opens the screen: heading, a slice of the text heap, and the first step (Restart). SetText must be called in each
// arm.
bool CB3AutoSavePage::Activate()
{
    if (g_frontEndShared.m_screen == &g_screenMgr.m_loadingScreen) {
        g_frontEndShared.Reset();
        g_frontEndShared.m_loading = false;
    }
    g_frontEndShared.m_screen = this;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = 0.0f;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FADE_IN;
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    // g_options.autosave is a flag (SGameOptions::autosave).
    if (g_options.autosave)
        g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_AUTOSAVE]);
    else
        g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_SAVE_PROFILE]);
    g_widgetMgr.m_promptBar.Refresh();
    unsigned short *slice = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += 0x100;
    m_text = slice;
    Restart();
    return true;
}
// This screen's own exit: the same stores as BeginScreenExit, but the pad index must be written last.
static __forceinline void LeaveScreen(bool flag)
{
    g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE_2;
    g_frontEndShared.m_startFlag = flag;
    g_frontEndShared.m_timer = g_feFadeDuration;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
    g_frontEndShared.m_pad = g_game.input.acceptPad;
    PlayFeStartSound();
}
#define g_saveFromStart IN_OBJECT(g_game, 0x2d09d, char *)  // 0x004D423D the player wants to save (YES to the first question)

// Back to the first state with its question.
static inline void AutosaveBackToAsk(CB3AutoSavePage *s)
{
    s->m_state = CB3AutoSavePage::STATE_ASK_SAVE;
    s->m_stateTime = 0.0f;
    if (g_widgetMgr.m_profileMessageBox.m_active)
        g_widgetMgr.m_profileMessageBox.Release();
    if (g_widgetMgr.m_helpBar.m_active)
        g_widgetMgr.m_helpBar.Release();
    g_singleHelp.list.pos = 0;
    g_singleHelp.list.count = 1;
    g_singleHelp.text = kFeBlankText;
    g_widgetMgr.m_helpBar.SetHelp(&g_singleHelp, 80.0f, &g_singleHelp.list, 0);
    g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_YES_NO, g_textBank->strings[TEXT_ASK_SAVE_PROFILE], 1, 0);
    if (g_widgetMgr.m_prompts.m_active)
        g_widgetMgr.m_prompts.Release();
    g_widgetMgr.m_prompts.Prepare(HINT_CONFIRM | HINT_CHANGE, PADARROW_UP_DOWN);
}

// FUNCTION: 0x0006fda0 ?Update@CB3AutoSavePage@@
// Per-frame update while the screen is shown: the message box's answer moves the screen on, and some steps run by time. In the
// online menus the first question and "Autosave successful" leave by themselves after krLeaveDelaySeconds. The body is at the
// end of the file; there the timer must be used as `view->m_stateTime`, and the equal arms after NO must stay.

extern CStateMachine g_memCardSlave;  // 0x003F9A30 (vtable 0x3AAE00)

// FUNCTION: 0x00070400 ?OnSaveEvent@CB3AutoSavePage@@QAEXH@Z
// An event of the save system (`key`: SAVEEVENT_). When the slots are read the save starts; without a usable device the screen
// waits without a message. The messages on the screen are made anew for the next step.
void CB3AutoSavePage::OnSaveEvent(int key)
{
    int *step = &m_state;
    switch (*step) {
    case STATE_SAVING:
        switch (key) {
        case SAVEEVENT_SAVED:
            *step = STATE_SAVED_HOLD;
            return;
        case SAVEEVENT_SAVE_FAILED:
            *step = STATE_FAILED;
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            if (g_widgetMgr.m_helpBar.m_active)
                g_widgetMgr.m_helpBar.Release();
            g_singleHelp.list.pos = 0;
            g_singleHelp.list.count = 1;
            g_singleHelp.text = kFeBlankText;
            g_widgetMgr.m_helpBar.SetHelp(&g_singleHelp, 80.0f, &g_singleHelp.list, 0);
            g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_CONTINUE_RETRY, g_textBank->strings[TEXT_AUTOSAVE_FAILED], 0, 0);
            if (g_widgetMgr.m_prompts.m_active)
                g_widgetMgr.m_prompts.Release();
            g_widgetMgr.m_prompts.Prepare(HINT_CONFIRM | HINT_CHANGE, PADARROW_UP_DOWN);
            return;
        }
        return;
    case STATE_NOT_FOUND:
        if (key == SAVEEVENT_SLOTS_READ) {
            *step = STATE_SAVING;
            g_saveJob.StartSlot(*(int *)&g_saveJob, 0, 0);
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            if (g_widgetMgr.m_helpBar.m_active)
                g_widgetMgr.m_helpBar.Release();
            g_singleHelp.list.pos = 0;
            g_singleHelp.list.count = 1;
            g_singleHelp.text = kFeBlankText;
            g_widgetMgr.m_helpBar.SetHelp(&g_singleHelp, 80.0f, &g_singleHelp.list, 0);
            g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_TEXT, g_textBank->strings[TEXT_AUTOSAVING], 0, 0);
            if (g_widgetMgr.m_prompts.m_active)
                g_widgetMgr.m_prompts.Release();
            if (g_widgetMgr.m_helpBar.m_active)
                g_widgetMgr.m_helpBar.Release();
            g_widgetMgr.m_helpBar.SetHelpOne(g_textBank->strings[TEXT_AUTOSAVING_DOTS], 0, 80.0f);
        }
        return;
    case STATE_SEARCH:
        switch (key) {
        case SAVEEVENT_ROOM: case SAVEEVENT_NO_ROOM: case SAVEEVENT_NO_DEVICE: case SAVEEVENT_NOT_FORMATTED: case SAVEEVENT_DEVICE_ERROR:
        case 0x39: case SAVEEVENT_UNUSABLE_PROFILE: {           // 0x39 has no known meaning (gamemodes/savestate.h)
            int device = *(int *)&g_saveDevice;
            if (device != SAVESTATE_IDLE && device != SAVESTATE_ERROR) {
                *step = STATE_WAIT_DEVICE;
                return;
            }
            *step = STATE_NOT_FOUND;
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
            g_widgetMgr.m_prompts.Prepare(HINT_CONFIRM | HINT_CHANGE, PADARROW_UP_DOWN);
            g_memCardMaster.SetState(MCSTATE_MASTER_IDLE, 0);
            g_memCardSlave.SetState(MCSTATE_SLAVE_IDLE, 0);
            return;
        }
        case SAVEEVENT_SLOTS_READ:
            *step = STATE_SAVING;
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            if (g_widgetMgr.m_helpBar.m_active)
                g_widgetMgr.m_helpBar.Release();
            g_singleHelp.list.pos = 0;
            g_singleHelp.list.count = 1;
            g_singleHelp.text = kFeBlankText;
            g_widgetMgr.m_helpBar.SetHelp(&g_singleHelp, 80.0f, &g_singleHelp.list, 0);
            g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_TEXT, g_textBank->strings[TEXT_AUTOSAVING], 0, 0);
            if (g_widgetMgr.m_prompts.m_active)
                g_widgetMgr.m_prompts.Release();
            if (g_widgetMgr.m_helpBar.m_active)
                g_widgetMgr.m_helpBar.Release();
            g_widgetMgr.m_helpBar.SetHelpOne(g_textBank->strings[TEXT_AUTOSAVING_DOTS], 0, 80.0f);
            g_saveJob.StartSlot(*(int *)&g_saveJob, 0, 0);
            m_stateTime = 0.0f;
            return;
        }
        return;
    }
}

void EnterAutoSaveState(int state);

// FUNCTION: 0x000707e0
// Shows message `subState`: one of CB3AutoSavePage's MESSAGE_, not a number of m_state.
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
    case CB3AutoSavePage::MESSAGE_AUTOSAVING:
        g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_TEXT, g_textBank->strings[TEXT_AUTOSAVING], 0, 0);
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        break;
    case CB3AutoSavePage::MESSAGE_AUTOSAVING_HELP:
        g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_TEXT, g_textBank->strings[TEXT_AUTOSAVING], 0, 0);
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        if (g_widgetMgr.m_helpBar.m_active)
            g_widgetMgr.m_helpBar.Release();
        g_widgetMgr.m_helpBar.SetHelpOne(g_textBank->strings[TEXT_AUTOSAVING_DOTS], 0, 80.0f);
        break;
    case CB3AutoSavePage::MESSAGE_SAVED:
        g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_CONTINUE, g_textBank->strings[TEXT_AUTOSAVE_SUCCESSFUL], 0, 0);
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        g_widgetMgr.m_prompts.Prepare(HINT_CONTINUE, PADARROW_UP_DOWN);
        break;
    case CB3AutoSavePage::MESSAGE_FAILED:
        g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_CONTINUE_RETRY, g_textBank->strings[TEXT_AUTOSAVE_FAILED], 0, 0);
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        g_widgetMgr.m_prompts.Prepare(HINT_CONFIRM | HINT_CHANGE, PADARROW_UP_DOWN);
        break;
    case CB3AutoSavePage::MESSAGE_ASK_SAVE:
        g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_YES_NO, g_textBank->strings[TEXT_ASK_SAVE_PROFILE], 1, 0);
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        g_widgetMgr.m_prompts.Prepare(HINT_CONFIRM | HINT_CHANGE, PADARROW_UP_DOWN);
        break;
    case CB3AutoSavePage::MESSAGE_AUTOSAVE_OFF:
        g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_YES_NO, g_textBank->strings[TEXT_ASK_AUTOSAVE_OFF], 1, 0);
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        g_widgetMgr.m_prompts.Prepare(HINT_CONFIRM | HINT_CHANGE, PADARROW_UP_DOWN);
        break;
    case CB3AutoSavePage::MESSAGE_HINTS_ONLY:
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        g_widgetMgr.m_prompts.Prepare(HINT_CONFIRM | HINT_CHANGE, PADARROW_UP_DOWN);
        break;
    }
}

// FUNCTION: 0x000709e0 ?Restart@CB3AutoSavePage@@
// Starts with the first step: with autosave on, shows "Autosaving" and looks at the save device; otherwise asks
// whether to save.
void CB3AutoSavePage::Restart()
{
    const int kStateAsk = STATE_ASK_SAVE, kStateLoading = STATE_SEARCH;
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
        g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_TEXT, g_textBank->strings[TEXT_AUTOSAVING], 0, 0);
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
        g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_YES_NO, g_textBank->strings[TEXT_ASK_SAVE_PROFILE], 1, 0);
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        g_widgetMgr.m_prompts.Prepare(HINT_CONFIRM | HINT_CHANGE, PADARROW_UP_DOWN);
    }
}

void CB3AutoSavePage::Update()
{
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;
    CB3AutoSavePage *view = this;
    int *step = &view->m_state;
    // Waiting for the save device: when it is free, stop the save system and take the message away.
    if (*step == STATE_WAIT_DEVICE) {
        int device = *(int *)&g_saveDevice;
        if (device != SAVESTATE_IDLE && device != SAVESTATE_ERROR)
            return;
        *step = STATE_NOT_FOUND;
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
        g_widgetMgr.m_prompts.Prepare(HINT_CONFIRM | HINT_CHANGE, PADARROW_UP_DOWN);
        g_memCardMaster.SetState(MCSTATE_MASTER_IDLE, 0);
        g_memCardSlave.SetState(MCSTATE_SLAVE_IDLE, 0);
        return;
    }
    // What the player answers in the message box.
    switch (g_widgetMgr.m_profileMessageBox.GetAnswer(0, true)) {
    case PROFILEANSWER_YES:
        switch (*step) {
        case STATE_ASK_SAVE:
            g_saveFromStart = 1;
            LeaveScreen(false);
            break;
        case STATE_ASK_AUTOSAVE_OFF:
            g_options.autosave = false;
            LeaveScreen(false);
            break;
        case STATE_NOT_FOUND:
            *step = STATE_SEARCH;
            EnterAutoSaveState(MESSAGE_AUTOSAVING);
            StartPreSaveCheck();
            break;
        }
        break;
    case PROFILEANSWER_CONTINUE:
        switch (*step) {
        case STATE_SAVED:
            LeaveScreen(false);
            break;
        case STATE_FAILED:
            *step = STATE_ASK_SAVE;
            view->m_stateTime = 0.0f;
            AutosaveBackToAsk();
            break;
        }
        break;
    case PROFILEANSWER_RETRY:
        if (*step == STATE_FAILED)
            Restart();
        break;
    case PROFILEANSWER_NO:
        switch (*step) {
        case STATE_ASK_SAVE:
            if (g_options.autosave) {
                *step = STATE_ASK_AUTOSAVE_OFF;
                EnterAutoSaveState(MESSAGE_AUTOSAVE_OFF);
            } else
                LeaveScreen(false);
            break;
        case STATE_ASK_AUTOSAVE_OFF:
            view->m_stateTime = 0.0f;
            *step = STATE_ASK_SAVE;
            AutosaveBackToAsk();
            break;
        case STATE_NOT_FOUND:
            view->m_stateTime = 0.0f;
            *step = STATE_ASK_SAVE;
            AutosaveBackToAsk();
            break;
        }
        break;
    }
    // The steps that run by time.
    switch (*step) {
    case STATE_SAVING:
        view->m_stateTime += g_timeStep;
        return;
    case STATE_SAVED_HOLD:
        view->m_stateTime += g_timeStep;
        if (view->m_stateTime > krSavedMessageSeconds) {
            *step = STATE_SAVED;
            view->m_stateTime = 0.0f;
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            if (g_widgetMgr.m_helpBar.m_active)
                g_widgetMgr.m_helpBar.Release();
            g_singleHelp.list.pos = 0;
            g_singleHelp.list.count = 1;
            g_singleHelp.text = kFeBlankText;
            g_widgetMgr.m_helpBar.SetHelp(&g_singleHelp, 80.0f, &g_singleHelp.list, 0);
            g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_CONTINUE, g_textBank->strings[TEXT_AUTOSAVE_SUCCESSFUL], 0, 0);
            if (g_widgetMgr.m_prompts.m_active)
                g_widgetMgr.m_prompts.Release();
            g_widgetMgr.m_prompts.Prepare(HINT_CONTINUE, PADARROW_UP_DOWN);
        }
        return;
    case STATE_SAVED:
        if (!g_onlineMenus)
            return;
        view->m_stateTime += g_timeStep;
        if (view->m_stateTime > krLeaveDelaySeconds)
            LeaveScreen(false);
        return;
    case STATE_ASK_SAVE:
        if (!g_onlineMenus)
            return;
        view->m_stateTime += g_timeStep;
        if (view->m_stateTime > krLeaveDelaySeconds)
            LeaveScreen(false);
        return;
    }
}
