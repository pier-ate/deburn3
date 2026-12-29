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
#include "score/crashmessage.h"
#include "gamemodes/savestate.h"
#include "game/memoryblock.h"
#include "frontend/menuflow.h"
#include <string.h>

#include "game/input.h"
#include "audio/sfxplayer.h"
#include "frontend/raceresults.h"                   // FeStartScreenForward (0x63A80)

// The file's own constants, in the game's order.
const float krStateHoldSeconds = 1.0f;

const CVec2 kPicturePosition(250.0f, 100.0f);                           // 0x004037A0
const CVec2 kPictureSize(350.0f, 280.0f);                               // 0x004037A8

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants215(float r) { return r * krPopupWidth; }

typedef CB3MyBurnoutProfileCreateNewPage CNewPage;     // its states and messages, for the functions outside the class

// FUNCTION: 0x0007cd40
// Makes this the current screen. With a profile in use it first warns that progress that is not saved will be lost,
// else it clears the profile and opens the name keyboard at once.
bool FeProfileScreenStart(CB3MyBurnoutProfileCreateNewPage *screen)
{
    if (g_frontEndShared.m_screen == &g_screenMgr.m_loadingScreen) {
        g_frontEndShared.Reset();
        g_frontEndShared.m_loading = false;
    }
    g_frontEndShared.m_screen = screen;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = 0.0f;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FADE_IN;
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_MOVIE);
    g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_NEW_PROFILE]);
    g_widgetMgr.m_promptBar.Refresh();
    g_widgetMgr.m_onScreenKeyboard.Prepare();
    unsigned short *text = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += 0x100;
    screen->m_text = text;
    unsigned short **row = screen->m_rows;
    char n = 3;
    do {
        unsigned short *r = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 0x12;
        *row++ = r;
    } while (--n);
    screen->m_slot = -1;
    screen->m_messageTime = 0.0f;
    if (!g_frontEnd.m_profileResetPending) {
        screen->m_state = CNewPage::STATE_WARN_LOSS;
        if (g_widgetMgr.m_profileMessageBox.m_active)
            g_widgetMgr.m_profileMessageBox.Release();
        g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_YES_NO, g_textBank->strings[TEXT_ASK_LOSE_PROGRESS], 1, 0);
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_CONFIRM | HINT_CHANGE, PADARROW_UP_DOWN);
        return true;
    }
    ResetProfile(g_profile);
    screen->m_state = CNewPage::STATE_TYPE_NAME;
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
    g_widgetMgr.m_prompts.Prepare(HINT_SELECT | HINT_CHANGE, PADARROW_ALL);
    return true;
}
void HideHintWidget();                  // 0x00080270 (screens/saveprofile)
void FeStartScreenBack(CFrontEndShared *fade, int result, bool flag);   // 0x63B00
void StartFormat();                               // 0x18AC0

// Shows the name keyboard.
static __forceinline void FeProfileShowKeyboard(int &state)
{
    CB3OnScreenKeyboardComponent &kb = g_widgetMgr.m_onScreenKeyboard;
    state = CNewPage::STATE_TYPE_NAME;
    if (g_widgetMgr.m_profileMessageBox.m_active)
        g_widgetMgr.m_profileMessageBox.Release();
    kb.Show(true, 0);
    kb.SetAllowableCharacters(TEXT_LETTERS_CHAT);
    kb.SetText(g_profile->name, true);
    kb.m_maxLength = 9;
    if (g_widgetMgr.m_prompts.m_active)
        g_widgetMgr.m_prompts.Release();
    g_widgetMgr.m_prompts.Prepare(HINT_SELECT | HINT_CHANGE, PADARROW_ALL);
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
// Per-frame update, only while the screen is shown. With the keyboard open the pad moves its cursor and A presses the key
// under it; every other state acts on the answer in the message box.
// The question of STATE_NO_SPACE is answered nowhere here; the check before a save does not send SAVEEVENT_NO_ROOM.
// The repeated blocks (STATE_UNUSABLE, the ways back to the menu, the three save slots) must stay written out one by one.
void CB3MyBurnoutProfileCreateNewPage::Update()
{
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;
    int &state = m_state;
    int &slot = m_slot;
    int &savedAutosave = m_oldAutosave;
    float &timer = m_messageTime;
    CB3OnScreenKeyboardComponent &kb = g_widgetMgr.m_onScreenKeyboard;
    if (state == STATE_TYPE_NAME) {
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
            kb.PressKey(kb.m_selectedKey);
            g_sfx.PlayKbSelect();
            return;
        }
        if (g_game.input.MenuPressedLeftTrigger(0)) {
            kb.PressShift();
            g_sfx.PlayKbSelect();
            return;
        }
        if (g_game.input.MenuPressedRightTrigger(0)) {
            g_sfx.PlayKbSelect();
            kb.PressCapsLock();
            return;
        }
        CPad *pads[kNumPads];
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *p = pads[i];
            bool pressed = false;
            if (p)
                pressed = p->menu.rep[kMenuBlack].pressed != 0;
            if (pressed) {
                g_sfx.PlayKbSelect();
                kb.PressSymbols();
                return;
            }
        }
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *p = pads[i];
            bool pressed = false;
            if (p)
                pressed = p->menu.rep[kMenuWhite].pressed != 0;
            if (pressed) {
                g_sfx.PlayKbSelect();
                kb.PressAccents();
                return;
            }
        }
        return;
    }

    // What the player answers in the message box moves the screen on.
    switch (g_widgetMgr.m_profileMessageBox.GetAnswer(0, true)) {
    case PROFILEANSWER_BACK:
        switch (state) {
        case STATE_WARN_LOSS:
            g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
            PlayFeBackSound();
            break;
        case STATE_CHOOSE_SLOT:
        case STATE_ASK_AUTOSAVE_OFF:
        case STATE_ASK_OVERWRITE:
            state = STATE_ASK_SAVE;
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_YES_NO, g_textBank->strings[TEXT_ASK_SAVE_PROFILE], 1, 0);
            if (g_widgetMgr.m_prompts.m_active)
                g_widgetMgr.m_prompts.Release();
            g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_CONFIRM | HINT_CHANGE, PADARROW_UP_DOWN);
            g_sfx.PlayBack();
            break;
        case STATE_UNUSABLE:            // the same block again: must stay a second copy
            state = STATE_ASK_SAVE;
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_YES_NO, g_textBank->strings[TEXT_ASK_SAVE_PROFILE], 1, 0);
            if (g_widgetMgr.m_prompts.m_active)
                g_widgetMgr.m_prompts.Release();
            g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_CONFIRM | HINT_CHANGE, PADARROW_UP_DOWN);
            g_sfx.PlayBack();
            break;
        case STATE_ASK_SAVE:
            FeProfileShowKeyboard(state);
            g_sfx.PlayBack();
            break;
        }
        break;
    case PROFILEANSWER_YES:
        switch (state) {
        case STATE_WARN_LOSS:           // start a new profile: the name keyboard
            g_sfx.PlaySelect();
            ResetProfile(g_profile);
            FeProfileShowKeyboard(state);
            break;
        case STATE_ASK_SAVE:            // pick a save slot
            state = STATE_SEARCH;
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_TEXT, g_textBank->strings[TEXT_LOADING], 0, 0);
            HideHintWidget();
            StartPreSaveCheck();
            break;
        case STATE_ASK_AUTOSAVE_OFF:    // leave without saving
            g_options.autosave = false;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            if (g_frontEnd.m_profileResetPending) {
                g_frontEndShared.m_result = CFrontEndShared::RESULT_PROFILE_READY;
                g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
                PlayFeStartSound();
            } else {
                g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
                g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
                PlayFeStartSound();
            }
            break;
        case STATE_ASK_FORMAT:
            state = STATE_FORMATTING;
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            StartFormat();
            break;
        case STATE_ASK_OVERWRITE:       // save into the slot
            state = STATE_SAVING;
            timer = 0.0f;
            savedAutosave = (signed char)g_options.autosave;
            g_options.autosave = true;
            g_saveJob.StartSlot(slot, g_profile->name, 1);
            FeProfileMenuSetup(MESSAGE_SAVING, this);
            break;
        }
        break;
    case PROFILEANSWER_NO:
        switch (state) {
        case STATE_WARN_LOSS:
            FeStartScreenForward(&g_frontEndShared, CFrontEndShared::RESULT_BACK, false);
            break;
        case STATE_ASK_SAVE:
            state = STATE_ASK_AUTOSAVE_OFF;
            FeProfileMenuSetup(MESSAGE_AUTOSAVE_OFF, this);
            break;
        case STATE_ASK_AUTOSAVE_OFF:
            state = STATE_ASK_SAVE;
            FeProfileMenuSetup(MESSAGE_ASK_SAVE, this);
            break;
        case STATE_ASK_OVERWRITE:
            state = STATE_SEARCH;           // here and in the next case the state must be set first
            FeProfileMenuSetup(MESSAGE_LOADING, this);
            StartPreSaveCheck();
            break;
        case STATE_ASK_FORMAT:
            state = STATE_SEARCH;
            FeProfileMenuSetup(MESSAGE_LOADING, this);
            StartPreSaveCheck();
            break;
        }
        break;
    case PROFILEANSWER_CONTINUE:
        switch (state) {
        case STATE_SAVED:
            if (g_frontEnd.m_profileResetPending)
                FeStartScreenForward(&g_frontEndShared, CFrontEndShared::RESULT_PROFILE_READY, false);
            else
                FeStartScreenBack(&g_frontEndShared, CFrontEndShared::RESULT_BACK, false);
            break;
        case STATE_SAVE_FAILED:
            FeProfileMenuSetup(MESSAGE_LOADING, this);
            state = STATE_SEARCH;
            StartPreSaveCheck();
            break;
        case STATE_FORMAT_FAILED:
            FeProfileMenuSetup(MESSAGE_LOADING, this);
            state = STATE_SEARCH;
            StartPreSaveCheck();
            break;
        case STATE_UNUSABLE:
            FeStartScreenBack(&g_frontEndShared, CFrontEndShared::RESULT_BACK, false);
            break;
        }
        break;
    case PROFILEANSWER_RETRY:
        if (state == STATE_UNUSABLE) {
            state = STATE_SEARCH;
            FeProfileMenuSetup(MESSAGE_LOADING, this);
            StartPreSaveCheck();
        }
        break;
    // A slot was chosen: saves at once into a free one, asks before a used one is overwritten.
    case PROFILEANSWER_SLOT_1:
        if (state == STATE_CHOOSE_SLOT) {
            if (g_saveGame.m_slots[0].profile.empty) {
                state = STATE_SAVING;
                timer = 0.0f;
                savedAutosave = (signed char)g_options.autosave;
                g_options.autosave = true;
                g_saveJob.StartSlot(0, g_profile->name, 1);
                FeProfileMenuSetup(MESSAGE_SAVING, this);
            } else {
                slot = 0;
                state = STATE_ASK_OVERWRITE;
                FeProfileMenuSetup(MESSAGE_ASK_OVERWRITE, this);
            }
        }
        break;
    case PROFILEANSWER_SLOT_2:
        if (state == STATE_CHOOSE_SLOT) {
            if (g_saveGame.m_slots[1].profile.empty) {
                state = STATE_SAVING;
                timer = 0.0f;
                savedAutosave = (signed char)g_options.autosave;
                g_options.autosave = true;
                g_saveJob.StartSlot(1, g_profile->name, 1);
                FeProfileMenuSetup(MESSAGE_SAVING, this);
            } else {
                slot = 1;
                state = STATE_ASK_OVERWRITE;
                FeProfileMenuSetup(MESSAGE_ASK_OVERWRITE, this);
            }
        }
        break;
    case PROFILEANSWER_SLOT_3:
        if (state == STATE_CHOOSE_SLOT) {
            if (g_saveGame.m_slots[2].profile.empty) {
                state = STATE_SAVING;
                timer = 0.0f;
                savedAutosave = (signed char)g_options.autosave;
                g_options.autosave = true;
                g_saveJob.StartSlot(2, g_profile->name, 1);
                FeProfileMenuSetup(MESSAGE_SAVING, this);
            } else {
                slot = 2;
                state = STATE_ASK_OVERWRITE;
                FeProfileMenuSetup(MESSAGE_ASK_OVERWRITE, this);
            }
        }
        break;
    }

    // "Saving" stays on the screen for at least krStateHoldSeconds. The sums must not use the reference `timer`.
    switch (state) {
    case STATE_SAVING:
        m_messageTime = g_timeStep + m_messageTime;
        break;
    case STATE_SAVED_HOLD:
        m_messageTime = g_timeStep + m_messageTime;
        if (timer > krStateHoldSeconds)
            FeProfileEnterState(this, MESSAGE_SAVED, STATE_SAVED);
        break;
    }
}

// FUNCTION: 0x0007d880
// Stops what the save system is doing, works out again what the profile has open, and notes that as already seen (g_profileCopyB).
void CB3MyBurnoutProfileCreateNewPage::Release()
{
    ResetSaveFlows();
    ApplyProfile(g_profile);
    memcpy(&g_profileCopyB, &g_calculatedData, sizeof(SProfileUnlocks));
}

void ShowSaveSlotChoice();                  // 0x00080170 (screens/saveprofile)

#define PROFILE_PROMPT(IDX)     g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_YES_NO, g_textBank->strings[IDX], 1, 0);     if (g_widgetMgr.m_prompts.m_active)         g_widgetMgr.m_prompts.Release();     g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_CONFIRM | HINT_CHANGE, PADARROW_UP_DOWN);     return;
// FUNCTION: 0x0007d8b0
// Shows the message box and the button help for a message (`mode`: MESSAGE_). m_state is never 0x12, so the bar of the save
// slots is not used here.
__declspec(noinline) void FeProfileMenuSetup(int mode, CB3MyBurnoutProfileCreateNewPage *screen)
{
    int &state = screen->m_state;
    if (g_widgetMgr.m_profileMessageBox.m_active)
        g_widgetMgr.m_profileMessageBox.Release();
    int value;
    switch (mode) {
    case CNewPage::MESSAGE_WARN_LOSS:
        PROFILE_PROMPT(TEXT_ASK_LOSE_PROGRESS)
    case CNewPage::MESSAGE_ASK_SAVE:
        PROFILE_PROMPT(TEXT_ASK_SAVE_PROFILE)
    case CNewPage::MESSAGE_DASHBOARD:
        PROFILE_PROMPT(TEXT_DASHBOARD_LOSES_GAME)
    case CNewPage::MESSAGE_AUTOSAVE_OFF:
        PROFILE_PROMPT(TEXT_ASK_AUTOSAVE_OFF)
    case CNewPage::MESSAGE_LOADING:
        g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_TEXT, g_textBank->strings[TEXT_LOADING], 0, 0);
        HideHintWidget();
        return;
    case CNewPage::MESSAGE_SAVING:
        g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_TEXT, g_textBank->strings[TEXT_SAVING], 0, 0);
        HideHintWidget();
        return;
    case CNewPage::MESSAGE_SAVED:
        g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_CONTINUE, g_textBank->strings[TEXT_SAVE_SUCCESSFUL], 0, 0);
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        g_widgetMgr.m_prompts.Prepare(HINT_CONTINUE, PADARROW_UP_DOWN);
        g_menuFlow.m_preEventVideos.m_racesHintSeen = false;
        g_menuFlow.m_preEventVideos.m_crashHintSeen = false;
        return;
    case CNewPage::MESSAGE_SAVE_FAILED:
        g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_CONTINUE, g_textBank->strings[TEXT_SAVE_FAILED], 0, 0);
    case CNewPage::MESSAGE_FORMAT_FAILED:
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        g_widgetMgr.m_prompts.Prepare(HINT_CONTINUE, PADARROW_UP_DOWN);
        return;
    case CNewPage::MESSAGE_ASK_OVERWRITE:
        PROFILE_PROMPT(TEXT_ASK_OVERWRITE_PROFILE)
    case CNewPage::MESSAGE_NO_SPACE:
        g_saveJob.m_clustersFree = g_saveDevice.m_freeClusters;
        value = g_saveJob.m_clustersNeeded - g_saveJob.m_clustersFree;
        FormatInt(&value, screen->m_text, g_textBank->strings[TEXT_NO_SPACE_FOR_GAME]);
        g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_YES_NO, screen->m_text, 1, 0);
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_CONFIRM | HINT_CHANGE, PADARROW_UP_DOWN);
        return;
    case CNewPage::MESSAGE_UNUSABLE:
        g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_CONTINUE_RETRY, g_textBank->strings[TEXT_UNUSABLE_PROFILE], 1, 0);
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        if (state == 0x12)
            g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_SELECT | HINT_CHANGE, PADARROW_UP_DOWN);
        else
            g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_CONFIRM | HINT_CHANGE, PADARROW_UP_DOWN);
        return;
    case CNewPage::MESSAGE_PROFILE_NEEDED:
        g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_CONTINUE_RETRY, g_textBank->strings[TEXT_PROFILE_REQUIRED], 1, 0);
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        if (state == 0x12) {
            g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_SELECT | HINT_CHANGE, PADARROW_UP_DOWN);
            return;
        }
        g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_CONFIRM | HINT_CHANGE, PADARROW_UP_DOWN);
        return;
    default:
        return;
    }
}

// FUNCTION: 0x0007dbd0 ?ProcessNewProfileCardEvent@@YAXPAVCB3MyBurnoutProfileCreateNewPage@@H@Z
// The save system reports what happened (`event`, from the flow state at 0x68620): moves the screen to the next state and
// opens its message. `mode` is reused: a state in the first case, else a message.
// The arms must end in `break`, not `return`, and equal arms must stay separate.
void ProcessNewProfileCardEvent(CB3MyBurnoutProfileCreateNewPage *screen, int event)
{
    int &state = screen->m_state;
    int mode = CNewPage::STATE_UNUSABLE;
    switch (state) {
    case CNewPage::STATE_SEARCH:
        switch (event) {
        case SAVEEVENT_NO_DEVICE:
            state = CNewPage::STATE_NO_DEVICE;
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            break;
        case SAVEEVENT_ROOM:
            ShowSaveSlotChoice();
            state = CNewPage::STATE_CHOOSE_SLOT;
            break;
        case SAVEEVENT_NOT_FORMATTED:
            state = CNewPage::STATE_CHOOSE_SLOT;
            ShowSaveSlotChoice();
            break;
        case SAVEEVENT_LOAD_FAILED:
        case 0x37:                      // this and 0x39 have no known meaning (gamemodes/savestate.h)
        case SAVEEVENT_SLOTS_READ:
        case 0x39:
            state = CNewPage::STATE_CHOOSE_SLOT;
            ShowSaveSlotChoice();
            break;
        case SAVEEVENT_NO_ROOM: {
            state = CNewPage::STATE_NO_SPACE;
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            g_saveJob.m_clustersFree = g_saveDevice.m_freeClusters;
            int missing = g_saveJob.m_clustersNeeded - g_saveDevice.m_freeClusters;
            FormatInt(&missing, screen->m_text, g_textBank->strings[TEXT_NO_SPACE_FOR_GAME]);
            g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_YES_NO, screen->m_text, 1, 0);
            if (g_widgetMgr.m_prompts.m_active)
                g_widgetMgr.m_prompts.Release();
            g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_CONFIRM | HINT_CHANGE, PADARROW_UP_DOWN);
            break;
        }
        case SAVEEVENT_UNUSABLE_PROFILE:
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_CONTINUE_RETRY, g_textBank->strings[TEXT_UNUSABLE_PROFILE], 1, 0);
            if (g_widgetMgr.m_prompts.m_active)
                g_widgetMgr.m_prompts.Release();
            if (state == 0x12)          // never, as in FeProfileMenuSetup
                g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_SELECT | HINT_CHANGE, PADARROW_UP_DOWN);
            else
                g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_CONFIRM | HINT_CHANGE, PADARROW_UP_DOWN);
            state = mode;
            break;
        case SAVEEVENT_DEVICE_ERROR:
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            state = mode;
            break;
        }
        break;
    case CNewPage::STATE_CHOOSE_SLOT:
        switch (event) {
        case SAVEEVENT_NO_DEVICE:
            state = CNewPage::STATE_NO_DEVICE;
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            break;
        }
        break;
    case CNewPage::STATE_NO_DEVICE:
        switch (event) {
        case SAVEEVENT_DEVICE_READY:
        case SAVEEVENT_NOT_FORMATTED:
            mode = 0;                   // STATE_SEARCH and MESSAGE_LOADING
            state = mode;
            FeProfileMenuSetup(mode, screen);
            StartPreSaveCheck();
        }
        break;
    case CNewPage::STATE_SAVING:
        switch (event) {
        case SAVEEVENT_SAVED:
            state = CNewPage::STATE_SAVED_HOLD;
            break;
        case SAVEEVENT_SAVE_FAILED: {
            // must not go through the reference `state`
            screen->m_state = CNewPage::STATE_SAVE_FAILED;
            g_options.autosave = *(bool *)&screen->m_oldAutosave;
            mode = CNewPage::MESSAGE_SAVE_FAILED;
            FeProfileMenuSetup(mode, screen);
            break;
        }
        case SAVEEVENT_NOT_FORMATTED:
            state = CNewPage::STATE_ASK_FORMAT;
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            break;
        }
        break;
    case CNewPage::STATE_FORMATTING:
        switch (event) {
        case SAVEEVENT_FORMATTED:
            state = CNewPage::STATE_SAVING;
            mode = CNewPage::MESSAGE_SAVING;
            FeProfileMenuSetup(mode, screen);
            RestartSave();
            break;
        case SAVEEVENT_FORMAT_FAILED: {
            bool autosave = *(bool *)&screen->m_oldAutosave;
            state = CNewPage::STATE_FORMAT_FAILED;
            g_options.autosave = autosave;
            mode = CNewPage::MESSAGE_FORMAT_FAILED;
            FeProfileMenuSetup(mode, screen);
            break;
        }
        }
        break;
    case CNewPage::STATE_NO_SPACE:
    case CNewPage::STATE_ASK_OVERWRITE:
    case CNewPage::STATE_ASK_FORMAT:
    case CNewPage::STATE_UNUSABLE:
        if (event == SAVEEVENT_NO_DEVICE) {
            mode = CNewPage::STATE_NO_DEVICE;   // as a message it only closes the box
            state = mode;
            FeProfileMenuSetup(mode, screen);
        }
        break;
    }
}

#include "audio/sfxplayer.h"
