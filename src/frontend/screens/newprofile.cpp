// The new profile screen (CB3MyBurnoutProfileCreateNewPage): the name keyboard, "save your profile?", the choice of a save slot and the
// messages of the save itself.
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
#include "frontend/newprofile.h"
#include "frontend/widgetmgr.h"
#include "frontend/fescreen.h"
#include "frontend/openprofile.h"
#include "frontend/online/gameoptions.h"
#include "frontend/online/boardinput.h"
#include "game/savegame.h"
#include "cg1/wstring.h"
#include "core/textbank.h"
#include "game/b3game.h"
#include "score/scoremessage.h"
#include "gamemodes/savestate.h"
#include "game/locks.h"
#include "frontend/menuflow.h"
#include <string.h>

#include "game/input.h"
#include "audio/sfxplayer.h"
#include "frontend/loadscreen.h"                    // FeStartScreenForward (0x63A80)

// The file's own constants, in the game's order.
const float krStateHoldSeconds = 1.0f;

const CVec2 kPicturePosition(250.0f, 100.0f);                           // 0x004037A0
const CVec2 kPictureSize(350.0f, 280.0f);                               // 0x004037A8

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants215(float r) { return r * krPopupWidth; }

// FUNCTION: 0x0007cd40
// Makes this the current screen. With a profile in use it first warns that progress that is not saved will be lost (state 1),
// else it clears the profile and opens the name keyboard at once (state 0x11).
bool FeProfileScreenStart(CB3MyBurnoutProfileCreateNewPage *screen)
{
    if (g_feFade.m_screen == &g_screenMgr.m_loadingScreen) {
        g_feFade.Reset();
        g_feFade.m_loading = false;
    }
    g_feFade.m_screen = screen;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = CFeFade::PHASE_FADE_IN;
    g_widgetMgr.m_background.Open(1);
    g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[TEXT_NEW_PROFILE]);
    g_widgetMgr.m_promptBar.Refresh();
    g_widgetMgr.m_onScreenKeyboard.Prepare();
    unsigned short *text = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x100;
    screen->m_text = text;
    unsigned short **row = screen->m_rows;
    char n = 3;
    do {
        unsigned short *r = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x12;
        *row++ = r;
    } while (--n);
    screen->m_slot = -1;
    screen->m_messageTime = 0.0f;
    if (!g_frontEnd.m_profileResetPending) {
        screen->m_state = 1;
        if (g_widgetMgr.m_profileMessageBox.m_active)
            g_widgetMgr.m_profileMessageBox.Release();
        g_widgetMgr.m_profileMessageBox.Open(false, 1, g_textBank->strings[TEXT_ASK_LOSE_PROGRESS], 1, 0);
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        g_widgetMgr.m_prompts.Prepare(0x109, 3);
        return true;
    }
    ResetProfile(g_profile);
    screen->m_state = 0x11;
    if (g_widgetMgr.m_profileMessageBox.m_active)
        g_widgetMgr.m_profileMessageBox.Release();
    g_widgetMgr.m_onScreenKeyboard.Show(true, 0);
    g_widgetMgr.m_onScreenKeyboard.m_allowedTextId = TEXT_LETTERS_CHAT;
    g_widgetMgr.m_onScreenKeyboard.SetupKeys(g_widgetMgr.m_onScreenKeyboard.m_capsLock ^ g_widgetMgr.m_onScreenKeyboard.m_shift,    // m_capsLock must come first
                                    g_widgetMgr.m_onScreenKeyboard.m_symbols, g_widgetMgr.m_onScreenKeyboard.m_accents);
    g_widgetMgr.m_onScreenKeyboard.SetText(g_profile->name, true);
    g_widgetMgr.m_onScreenKeyboard.m_maxLength = 9;
    if (g_widgetMgr.m_prompts.m_active)
        g_widgetMgr.m_prompts.Release();
    g_widgetMgr.m_prompts.Prepare(0x104, 0xF);
    return true;
}
void HideHintWidget();                  // 0x00080270 (screens/saveprofile)
void FeStartScreenBack(CFeFade *fade, int result, bool flag);   // 0x63B00
void StartFormat();                               // 0x18AC0

// Shows the name keyboard (states 1 and 10 of the screen below).
static __forceinline void FeProfileShowKeyboard(int &state)
{
    CB3OnScreenKeyboardComponent &kb = g_widgetMgr.m_onScreenKeyboard;
    state = 0x11;
    if (g_widgetMgr.m_profileMessageBox.m_active)
        g_widgetMgr.m_profileMessageBox.Release();
    kb.Show(true, 0);
    kb.SetAllowableCharacters(TEXT_LETTERS_CHAT);
    kb.SetText(g_profile->name, true);
    kb.m_maxLength = 9;
    if (g_widgetMgr.m_prompts.m_active)
        g_widgetMgr.m_prompts.Release();
    g_widgetMgr.m_prompts.Prepare(0x104, 0xF);
}

// Moves the screen to a new state with its timer cleared and opens that state's prompt.
static __forceinline void FeProfileEnterState(CB3MyBurnoutProfileCreateNewPage *screen, int mode, int newState)
{
    screen->m_state = newState;
    screen->m_messageTime = 0.0f;
    FeProfileMenuSetup(mode, screen);
}
__declspec(noinline) void FeProfileMenuSetup(int mode, CB3MyBurnoutProfileCreateNewPage *screen);

// FUNCTION: 0x0007cf30 ?Update@CB3MyBurnoutProfileCreateNewPage@@
// Per-frame update, only while the screen is shown (phase 5 of the fade). State 0x11 is the name keyboard
// (g_widgetMgr.m_onScreenKeyboard): the pad moves its cursor and A presses the key under it. Every other state polls the message
// box (m_profileMessageBox) and acts on its answer: 0 = YES, 1 = NO, 2 = CONTINUE, 3 = RETRY,
// 9..11 = save slot 0..2, 12 = back (B). State 6 counts the save time, 7 waits 1 s then shows the result (mode 4).
// The repeated blocks (state 16, the ways back to the menu, the three save slots) must stay written out one by one.
void CB3MyBurnoutProfileCreateNewPage::Update()
{
    if (g_feFade.m_phase != CFeFade::PHASE_SHOWN)
        return;
    int &state = m_state;
    int &slot = m_slot;
    int &savedAutosave = m_oldAutosave;
    float &timer = m_messageTime;
    CB3OnScreenKeyboardComponent &kb = g_widgetMgr.m_onScreenKeyboard;
    if (state == 0x11) {
        if (g_game.input.MenuLeft(0)) {
            kb.SelectNextLeft();
            g_sfx.Play(g_sfx.m_frontEndBank, SOUND_KBMOVE, 0.3f, 1.0f, false, 0.0f);
            return;
        }
        if (g_game.input.MenuRight(0)) {
            kb.SelectNextRight();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuUp(0)) {
            kb.SelectNextUp();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuDown(0)) {
            kb.SelectNextDown();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuAccept(0)) {
            kb.PressKey(kb.m_page);
            g_sfx.PlayKbSelect();
            return;
        }
        if (g_game.input.MenuPressedLeftTrigger(0)) {
            kb.SelectShift();
            g_sfx.PlayKbSelect();
            return;
        }
        if (g_game.input.MenuPressedRightTrigger(0)) {
            g_sfx.PlayKbSelect();
            kb.SelectCapsLock();
            return;
        }
        CPad *pads[kNumPads];
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *p = pads[i];
            bool pressed = false;
            if (p)
                pressed = p->menu.rep[14].pressed != 0;
            if (pressed) {
                g_sfx.PlayKbSelect();
                kb.SelectSymbols();
                return;
            }
        }
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *p = pads[i];
            bool pressed = false;
            if (p)
                pressed = p->menu.rep[15].pressed != 0;
            if (pressed) {
                g_sfx.PlayKbSelect();
                kb.SelectAccents();
                return;
            }
        }
        return;
    }

    switch (g_widgetMgr.m_profileMessageBox.GetAnswer(0, true)) {
    case 12:                            // B
        switch (state) {
        case 1:
            g_feFade.m_result = 3;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = CFeFade::PHASE_BACK;
            PlayFeBackSound();
            break;
        case 5:
        case 11:
        case 12:
            state = 0xA;
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            g_widgetMgr.m_profileMessageBox.Open(false, 1, g_textBank->strings[TEXT_ASK_SAVE_PROFILE], 1, 0);
            if (g_widgetMgr.m_prompts.m_active)
                g_widgetMgr.m_prompts.Release();
            g_widgetMgr.m_prompts.Prepare(0x109, 3);
            g_sfx.PlayBack();
            break;
        case 16:                        // the same block again: must stay a second copy
            state = 0xA;
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            g_widgetMgr.m_profileMessageBox.Open(false, 1, g_textBank->strings[TEXT_ASK_SAVE_PROFILE], 1, 0);
            if (g_widgetMgr.m_prompts.m_active)
                g_widgetMgr.m_prompts.Release();
            g_widgetMgr.m_prompts.Prepare(0x109, 3);
            g_sfx.PlayBack();
            break;
        case 10:
            FeProfileShowKeyboard(state);
            g_sfx.PlayBack();
            break;
        }
        break;
    case 0:
        switch (state) {
        case 1:                         // start a new profile: the name keyboard
            g_sfx.PlaySelect();
            ResetProfile(g_profile);
            FeProfileShowKeyboard(state);
            break;
        case 10:                        // "save your profile?" YES: pick a save slot
            state = 0;
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            g_widgetMgr.m_profileMessageBox.Open(false, 0, g_textBank->strings[TEXT_LOADING], 0, 0);
            HideHintWidget();
            StartPreSaveCheck();
            break;
        case 11:                        // "autosave will be disabled" YES: leave without saving
            g_options.autosave = false;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            if (g_frontEnd.m_profileResetPending) {
                g_feFade.m_result = 4;
                g_feFade.m_phase = CFeFade::PHASE_FORWARD;
                PlayFeStartSound();
            } else {
                g_feFade.m_result = 3;
                g_feFade.m_phase = CFeFade::PHASE_FORWARD;
                PlayFeStartSound();
            }
            break;
        case 13:
            state = 0xE;
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            StartFormat();
            break;
        case 12:                        // overwrite confirmed: save into the slot
            state = 6;
            timer = 0.0f;
            savedAutosave = (signed char)g_options.autosave;
            g_options.autosave = true;
            g_saveJob.StartSlot(slot, g_profile->name, 1);
            FeProfileMenuSetup(3, this);
            break;
        }
        break;
    case 1:
        switch (state) {
        case 1:
            FeStartScreenForward(&g_feFade, 3, false);
            break;
        case 10:
            state = 0xB;
            FeProfileMenuSetup(7, this);
            break;
        case 11:
            state = 0xA;
            FeProfileMenuSetup(6, this);
            break;
        case 12:
            state = 0;                      // here and in case 13 the state must be set first
            FeProfileMenuSetup(0, this);
            StartPreSaveCheck();
            break;
        case 13:
            state = 0;
            FeProfileMenuSetup(0, this);
            StartPreSaveCheck();
            break;
        }
        break;
    case 2:
        switch (state) {
        case 8:
            if (g_frontEnd.m_profileResetPending)
                FeStartScreenForward(&g_feFade, 4, false);
            else
                FeStartScreenBack(&g_feFade, 3, false);
            break;
        case 9:
            FeProfileMenuSetup(0, this);
            state = 0;
            StartPreSaveCheck();
            break;
        case 15:
            FeProfileMenuSetup(0, this);
            state = 0;
            StartPreSaveCheck();
            break;
        case 16:
            FeStartScreenBack(&g_feFade, 3, false);
            break;
        }
        break;
    case 3:
        if (state == 0x10) {
            state = 0;
            FeProfileMenuSetup(0, this);
            StartPreSaveCheck();
        }
        break;
    case 9:                             // save slots 0..2, written out per slot (constant slot numbers)
        if (state == 5) {
            if (g_saveGame.m_slots[0].profile.empty) {
                state = 6;
                timer = 0.0f;
                savedAutosave = (signed char)g_options.autosave;
                g_options.autosave = true;
                g_saveJob.StartSlot(0, g_profile->name, 1);
                FeProfileMenuSetup(3, this);
            } else {
                slot = 0;
                state = 0xC;
                FeProfileMenuSetup(8, this);
            }
        }
        break;
    case 10:
        if (state == 5) {
            if (g_saveGame.m_slots[1].profile.empty) {
                state = 6;
                timer = 0.0f;
                savedAutosave = (signed char)g_options.autosave;
                g_options.autosave = true;
                g_saveJob.StartSlot(1, g_profile->name, 1);
                FeProfileMenuSetup(3, this);
            } else {
                slot = 1;
                state = 0xC;
                FeProfileMenuSetup(8, this);
            }
        }
        break;
    case 11:
        if (state == 5) {
            if (g_saveGame.m_slots[2].profile.empty) {
                state = 6;
                timer = 0.0f;
                savedAutosave = (signed char)g_options.autosave;
                g_options.autosave = true;
                g_saveJob.StartSlot(2, g_profile->name, 1);
                FeProfileMenuSetup(3, this);
            } else {
                slot = 2;
                state = 0xC;
                FeProfileMenuSetup(8, this);
            }
        }
        break;
    }

    switch (state) {
    // The sums must not use the reference `timer`.
    case 6:
        m_messageTime = g_timeStep + m_messageTime;
        break;
    case 7:
        m_messageTime = g_timeStep + m_messageTime;
        if (timer > krStateHoldSeconds)
            FeProfileEnterState(this, 4, 8);
        break;
    }
}

// FUNCTION: 0x0007d880
// Reloads the profile and the unlock tables after the saves were reset.
void CB3MyBurnoutProfileCreateNewPage::Release()
{
    ResetSaveFlows();
    ApplyProfile(g_profile);
    memcpy(&g_profileCopyB, &g_calculatedData, sizeof(SProfileUnlocks));
}

void ShowPrompt6Off();                  // 0x00080170 (screens/saveprofile)

#define PROFILE_PROMPT(IDX)     g_widgetMgr.m_profileMessageBox.Open(false, 1, g_textBank->strings[IDX], 1, 0);     if (g_widgetMgr.m_prompts.m_active)         g_widgetMgr.m_prompts.Release();     g_widgetMgr.m_prompts.Prepare(0x109, 3);     return;
// FUNCTION: 0x0007d8b0
// Shows the message box and the button help for one of the 16 modes.
__declspec(noinline) void FeProfileMenuSetup(int mode, CB3MyBurnoutProfileCreateNewPage *screen)
{
    int &state = screen->m_state;
    if (g_widgetMgr.m_profileMessageBox.m_active)
        g_widgetMgr.m_profileMessageBox.Release();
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
        g_widgetMgr.m_profileMessageBox.Open(false, 0, g_textBank->strings[TEXT_LOADING], 0, 0);
        HideHintWidget();
        return;
    case 3:
        g_widgetMgr.m_profileMessageBox.Open(false, 0, g_textBank->strings[TEXT_SAVING], 0, 0);
        HideHintWidget();
        return;
    case 4:
        g_widgetMgr.m_profileMessageBox.Open(false, 2, g_textBank->strings[TEXT_SAVE_SUCCESSFUL], 0, 0);
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        g_widgetMgr.m_prompts.Prepare(0x10, 3);
        g_menuFlow.m_preEventVideos.m_racesHintSeen = false;
        g_menuFlow.m_preEventVideos.m_crashHintSeen = false;
        return;
    case 5:
        g_widgetMgr.m_profileMessageBox.Open(false, 2, g_textBank->strings[TEXT_SAVE_FAILED], 0, 0);
    case 12:
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        g_widgetMgr.m_prompts.Prepare(0x10, 3);
        return;
    case 8:
        PROFILE_PROMPT(0x22F8 / 4)
    case 9:
        g_saveJob.m_clustersFree = g_saveDevice.m_freeClusters;
        value = g_saveJob.m_clustersNeeded - g_saveJob.m_clustersFree;
        FormatInt(&value, screen->m_text, g_textBank->strings[TEXT_NO_SPACE_FOR_GAME]);
        g_widgetMgr.m_profileMessageBox.Open(false, 1, screen->m_text, 1, 0);
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        g_widgetMgr.m_prompts.Prepare(0x109, 3);
        return;
    case 14:
        g_widgetMgr.m_profileMessageBox.Open(false, 3, g_textBank->strings[TEXT_UNUSABLE_PROFILE], 1, 0);
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        if (state == 0x12)
            g_widgetMgr.m_prompts.Prepare(0x105, 3);
        else
            g_widgetMgr.m_prompts.Prepare(0x109, 3);
        return;
    case 15:
        g_widgetMgr.m_profileMessageBox.Open(false, 3, g_textBank->strings[TEXT_PROFILE_REQUIRED], 1, 0);
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        if (state == 0x12) {
            g_widgetMgr.m_prompts.Prepare(0x105, 3);
            return;
        }
        g_widgetMgr.m_prompts.Prepare(0x109, 3);
        return;
    default:
        return;
    }
}

// FUNCTION: 0x0007dbd0 ?ProcessNewProfileCardEvent@@YAXPAVCB3MyBurnoutProfileCreateNewPage@@H@Z
// The save system reports what happened (`event`, from the flow state at 0x68620): moves the screen to the next state and
// opens its message. The arms must end in `break`, not `return`, and equal arms must stay separate.
void ProcessNewProfileCardEvent(CB3MyBurnoutProfileCreateNewPage *screen, int event)
{
    int &state = screen->m_state;
    int mode = 0x10;
    switch (state) {
    case 0:
        switch (event) {
        case 0x31:
            state = 2;
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            break;
        case 0x2E:
            ShowPrompt6Off();
            state = 5;
            break;
        case 0x32:
            state = 5;
            ShowPrompt6Off();
            break;
        case 0x36:
        case 0x37:
        case 0x38:
        case 0x39:
            state = 5;
            ShowPrompt6Off();
            break;
        case 0x2F: {
            state = 3;
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            g_saveJob.m_clustersFree = g_saveDevice.m_freeClusters;
            int missing = g_saveJob.m_clustersNeeded - g_saveDevice.m_freeClusters;
            FormatInt(&missing, screen->m_text, g_textBank->strings[TEXT_NO_SPACE_FOR_GAME]);
            g_widgetMgr.m_profileMessageBox.Open(false, 1, screen->m_text, 1, 0);
            if (g_widgetMgr.m_prompts.m_active)
                g_widgetMgr.m_prompts.Release();
            g_widgetMgr.m_prompts.Prepare(0x109, 3);
            break;
        }
        case 0x3A:
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            g_widgetMgr.m_profileMessageBox.Open(false, 3, g_textBank->strings[TEXT_UNUSABLE_PROFILE], 1, 0);
            if (g_widgetMgr.m_prompts.m_active)
                g_widgetMgr.m_prompts.Release();
            if (state == 0x12)
                g_widgetMgr.m_prompts.Prepare(0x105, 3);
            else
                g_widgetMgr.m_prompts.Prepare(0x109, 3);
            state = mode;
            break;
        case 0x33:
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            state = mode;
            break;
        }
        break;
    case 5:
        switch (event) {
        case 0x31:
            state = 2;
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            break;
        }
        break;
    case 2:
        switch (event) {
        case 0x30:
        case 0x32:
            mode = 0;
            state = mode;
            FeProfileMenuSetup(mode, screen);
            StartPreSaveCheck();
        }
        break;
    case 6:
        switch (event) {
        case 0x35:
            state = 7;
            break;
        case 0x34: {
            // must not go through the reference `state`
            screen->m_state = 9;
            g_options.autosave = *(bool *)&screen->m_oldAutosave;
            mode = 5;
            FeProfileMenuSetup(mode, screen);
            break;
        }
        case 0x32:
            state = 0xD;
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            break;
        }
        break;
    case 0xE:
        switch (event) {
        case 0x3C:
            state = 6;
            mode = 3;
            FeProfileMenuSetup(mode, screen);
            SwitchSaveFlow();
            break;
        case 0x3B: {
            bool autosave = *(bool *)&screen->m_oldAutosave;
            state = 0xF;
            g_options.autosave = autosave;
            mode = 0xC;
            FeProfileMenuSetup(mode, screen);
            break;
        }
        }
        break;
    case 3:
    case 0xC:
    case 0xD:
    case 0x10:
        if (event == 0x31) {
            mode = 2;
            state = mode;
            FeProfileMenuSetup(mode, screen);
        }
        break;
    }
}

#include "audio/sfxplayer.h"
