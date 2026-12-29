// The screen that saves the profile (CB3MyBurnoutProfileSavePage): choose one of three slots, type a name on the on-screen keyboard,
// save. "NameEntry" in the names means this screen.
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
#include "frontend/fescreen.h"
#include "game/savegame.h"
#include "frontend/widgetmgr.h"
#include "core/textbank.h"
#include "cg1/wstring.h"
#include "cg1/unicode.h"
#include "audio/sfxplayer.h"
#include "frontend/online/boardinput.h"
#include "frontend/online/lobbypage.h"
#include <stdio.h>
#include "score/crashmessage.h"
#include "gamemodes/savestate.h"
#include "game/memoryblock.h"
#include "game/b3game.h"
#include "game/input.h"
#include "frontend/raceresults.h"               // FeStartScreenForward (0x63A80)
#include "frontend/online/signin.h"                     // FeStartScreenBack (0x63B00)
#include "audio/soundmgr.h"

// The file's own constants, in the game's order.
const float krMessageHoldSeconds = 1.0f;

const CVec2 kPicturePosition(250.0f, 100.0f);                           // 0x00403A40
const CVec2 kPictureSize(350.0f, 280.0f);                               // 0x00403A48

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants219(float r) { return r * krPopupWidth; }

typedef CB3MyBurnoutProfileSavePage CSavePage;     // its steps and messages, for the functions outside the class

// 0x7F040: opens the screen (keyboard and message box widgets).
bool PrepareProfileSavePage(CB3MyBurnoutProfileSavePage *s);

// 0x7FFE0: the typed name is confirmed; stores it and starts saving.
void ConfirmNameEntry(CB3MyBurnoutProfileSavePage *s);

// 0x80270: hides the button prompts.
void HideHintWidget();

// FUNCTION: 0x0007f040
// Becomes the current screen: asks first (m_askFirst), or looks for the saved games at once.
bool PrepareProfileSavePage(CB3MyBurnoutProfileSavePage *s)
{
    SetCurrentScreen(s);
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_MOVIE);
    g_widgetMgr.m_promptBar.Refresh();
    unsigned short *text = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += 0x100;
    s->m_text = text;
    unsigned short **row = s->m_rows;
    int n = 3;
    do {
        unsigned short *r = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 0x12;
        *row++ = r;
    } while (--n);
    if (s->m_askFirst)
        g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_AUTOSAVE_ON]);
    else
        g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_SAVE_PROFILE]);
    s->m_messageTime = 0.0f;
    if (s->m_askFirst) {
        s->m_step = CSavePage::STEP_ASK_AUTOSAVE_ON;
        if (g_widgetMgr.m_profileMessageBox.m_active)
            g_widgetMgr.m_profileMessageBox.Release();
        g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_YES_NO, g_textBank->strings[TEXT_ASK_AUTOSAVE_ON], 1, 0);
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_CONFIRM | HINT_CHANGE, PADARROW_UP_DOWN);
        g_widgetMgr.m_onScreenKeyboard.Prepare();
        return true;
    }
    s->m_step = CSavePage::STEP_SEARCH;
    if (g_widgetMgr.m_profileMessageBox.m_active)
        g_widgetMgr.m_profileMessageBox.Release();
    g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_TEXT, g_textBank->strings[TEXT_LOADING], 0, 0);
    if (g_widgetMgr.m_prompts.m_active)
        g_widgetMgr.m_prompts.Release();
    StartPreSaveCheck();
    g_widgetMgr.m_onScreenKeyboard.Prepare();
    return true;
}
void ShowSaveMessage(CB3MyBurnoutProfileSavePage *s, int kind);

// 0x80170: shows the choice of the three slots.
void ShowSaveSlotChoice();
enum { HINTS_YES_NO = 0, HINTS_CONFIRM = 1, HINTS_CONTINUE = 2, HINTS_CONTINUE_RETRY = 3, HINTS_SLOTS = 4 };
void ShowHintForKind(int kind);         // 0x801D0 (kind: HINTS_)
void CancelNameEntry(CB3MyBurnoutProfileSavePage *s);     // 0x800C0
void StartFormat();                   // 0x18AC0
#define g_saveFromStart IN_OBJECT(g_game, 0x2d09d, bool *)  // 0x004D423D

// FUNCTION: 0x0007f1e0 ?Update@CB3MyBurnoutProfileSavePage@@UAEXXZ
// Per-frame update: the keyboard while the name is typed, otherwise the answer in the message box moves the screen on.
// ProcessSavePageCardEvent below moves it on by the events of the save system.
// The gotos, the arms written out twice, and the differences between results 9, 10 and 11 must stay.
void CB3MyBurnoutProfileSavePage::Update()
{
    CB3MyBurnoutProfileSavePage *s = this;
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;
    // The keyboard is open: the pad moves over the keys and presses them, B closes it.
    if (s->m_step == STEP_TYPE_NAME) {
        if (g_game.input.MenuLeft(0)) {
            g_widgetMgr.m_onScreenKeyboard.SelectNextLeft();
            g_sfx.Play(g_sfx.m_frontEndBank, SOUND_KBMOVE, 0.3f, 1.0f, false, 0.0f);
            return;
        }
        if (g_game.input.MenuRight(0)) {
            g_widgetMgr.m_onScreenKeyboard.SelectNextRight();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuUp(0)) {
            g_widgetMgr.m_onScreenKeyboard.SelectNextUp();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuDown(0)) {
            g_widgetMgr.m_onScreenKeyboard.SelectNextDown();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuAccept(0)) {
            CB3OnScreenKeyboardComponent &w = g_widgetMgr.m_onScreenKeyboard;
            w.PressKey(w.m_selectedKey);
            g_sfx.PlayKbSelect();
            return;
        }
        if (g_game.input.MenuPressedLeftTrigger(0)) {
            g_widgetMgr.m_onScreenKeyboard.PressShift();
            g_sfx.PlayKbSelect();
            return;
        }
        if (g_game.input.MenuPressedRightTrigger(0)) {
            g_sfx.PlayKbSelect();
            g_widgetMgr.m_onScreenKeyboard.PressCapsLock();
            return;
        }
        CPad *pads[kNumPads];
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *p = pads[i];
            bool hit = false;
            if (p)
                hit = p->menu.rep[kMenuBlack].pressed != 0;
            if (hit) {
                g_sfx.PlayKbSelect();
                g_widgetMgr.m_onScreenKeyboard.PressSymbols();
                return;
            }
        }
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *p = pads[i];
            bool hit = false;
            if (p)
                hit = p->menu.rep[kMenuWhite].pressed != 0;
            if (hit) {
                g_sfx.PlayKbSelect();
                g_widgetMgr.m_onScreenKeyboard.PressAccents();
                return;
            }
        }
        if (g_game.input.MenuBack(0)) {
            g_sfx.PlayKbDelete();
            CancelNameEntry(s);
        }
        return;
    }
    // Any other step: what the player answers in the message box moves the screen on.
    switch (g_widgetMgr.m_profileMessageBox.GetAnswer(0, true)) {
    case PROFILEANSWER_BACK:
        switch (s->m_step) {
        case STEP_ASK_FORMAT:
        case STEP_ASK_OVERWRITE:
            s->m_step = STEP_SEARCH;
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_TEXT, g_textBank->strings[TEXT_LOADING], 0, 0);
            HideHintWidget();
            StartPreSaveCheck();
            g_sfx.PlayBack();
            break;
        case STEP_NO_SPACE:             // its YES and NO are answered nowhere; the Xbox never sends SAVEEVENT_NO_ROOM here
        case STEP_CHOOSE_SLOT:
        case STEP_UNUSABLE:
            if (!g_saveFromStart)
                goto back;
            s->m_step = STEP_ASK_SAVE;
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_YES_NO, g_textBank->strings[TEXT_ASK_SAVE_PROFILE], 1, 0);
            if (g_widgetMgr.m_prompts.m_active)
                g_widgetMgr.m_prompts.Release();
            g_widgetMgr.m_prompts.Prepare(HINT_CONFIRM | HINT_CHANGE, PADARROW_UP_DOWN);
            break;
        case STEP_ASK_AUTOSAVE_OFF:
            s->m_step = STEP_ASK_SAVE;
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_YES_NO, g_textBank->strings[TEXT_ASK_SAVE_PROFILE], 1, 0);
            if (g_widgetMgr.m_prompts.m_active)
                g_widgetMgr.m_prompts.Release();
            g_widgetMgr.m_prompts.Prepare(HINT_CONFIRM | HINT_CHANGE, PADARROW_UP_DOWN);
            g_sfx.PlayBack();
            break;
        case STEP_ASK_AUTOSAVE_ON:
            goto back;
        }
        break;
    case PROFILEANSWER_YES:
        switch (s->m_step) {
        case STEP_ASK_FORMAT:
            s->m_step = STEP_FORMATTING;
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            StartFormat();
            g_sfx.PlaySelect();
            break;
        case STEP_ASK_OVERWRITE:
        typeName:                       // the slot is free, or may be overwritten: open the keyboard
            s->m_step = STEP_TYPE_NAME;
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            g_widgetMgr.m_onScreenKeyboard.Show(true, 0);
            g_widgetMgr.m_onScreenKeyboard.SetAllowableCharacters(TEXT_LETTERS_CHAT);
            g_widgetMgr.m_onScreenKeyboard.SetText(g_profile->name, true);
            g_widgetMgr.m_onScreenKeyboard.m_maxLength = 9;
            g_sfx.PlaySelect();
            if (g_widgetMgr.m_prompts.m_active)
                g_widgetMgr.m_prompts.Release();
            g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_SELECT | HINT_CHANGE, PADARROW_ALL);
            break;
        case STEP_ASK_AUTOSAVE_OFF:
            g_options.autosave = false;
        back:                           // leave the screen backwards
            g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
            if (!g_sfx.m_backStarted) {
                g_sfx.m_backStarted = true;
                if (g_sfx.m_inGame)
                    g_sfx.Play(g_sfx.m_gameBank, SOUND_BACK, 0.2f, 1.0f, true, 0.0f);
                else
                    g_sfx.Play(g_sfx.m_frontEndBank, SOUND_BACK, 0.2f, 1.0f, false, 0.0f);
            }
            break;
        case STEP_ASK_AUTOSAVE_ON:
            g_sfx.PlaySelect();
        search:                         // look at the save device, then show the slots
            s->m_step = STEP_SEARCH;
            ShowSaveMessage(s, MESSAGE_LOADING);
            StartPreSaveCheck();
            break;
        case STEP_ASK_SAVE:
            goto searchWithSound;
        }
        break;
    case PROFILEANSWER_NO:
        switch (s->m_step) {
        case STEP_ASK_FORMAT:
        case STEP_ASK_OVERWRITE:
            goto search;
        case STEP_ASK_SAVE:
            if (g_options.autosave) {
                s->m_step = STEP_ASK_AUTOSAVE_OFF;
                if (g_widgetMgr.m_profileMessageBox.m_active)
                    g_widgetMgr.m_profileMessageBox.Release();
                g_widgetMgr.m_profileMessageBox.OpenTextId(TEXT_ASK_AUTOSAVE_OFF, PROFILEBOX_YES_NO, 1, false, 0);
                ShowHintForKind(HINTS_YES_NO);
                break;
            }
        case STEP_ASK_AUTOSAVE_ON:
        leave:
            FeStartScreenBack(&g_frontEndShared, CFrontEndShared::RESULT_BACK, false);
            break;
        case STEP_ASK_AUTOSAVE_OFF:
            s->m_step = STEP_ASK_SAVE;
            ShowSaveMessage(s, MESSAGE_ASK_SAVE);
            break;
        }
        break;
    case PROFILEANSWER_CONTINUE:
        switch (s->m_step) {
        case STEP_SAVED:
            FeStartScreenForward(&g_frontEndShared, CFrontEndShared::RESULT_BACK, false);
            break;
        case STEP_SAVE_FAILED:
            g_saveDevice.SelectUnit(CSaveDevice::HARD_DISK);
        searchWithSound:
            ShowSaveMessage(s, MESSAGE_LOADING);
            s->m_step = STEP_SEARCH;
            StartPreSaveCheck();
            g_sfx.PlaySelect();
            break;
        case STEP_FORMAT_FAILED:
            goto searchWithSound;
        case STEP_UNUSABLE:
            FeStartScreenBack(&g_frontEndShared, CFrontEndShared::RESULT_BACK, false);
            break;
        }
        break;
    case PROFILEANSWER_RETRY:
        if (s->m_step == STEP_UNUSABLE) {
            s->m_step = STEP_SEARCH;
            ShowSaveMessage(s, MESSAGE_LOADING);
            StartPreSaveCheck();
        }
        break;
    // A slot was chosen. A free one goes on to the name, a used one is only overwritten after a question.
    case PROFILEANSWER_SLOT_1:
        if (s->m_step == STEP_CHOOSE_SLOT) {
            if (g_saveGame.m_slots[0].profile.empty) {
                s->m_slot = 0;
                goto typeName;
            } else {
                s->m_slot = 0;
                s->m_step = STEP_ASK_OVERWRITE;
                ShowSaveMessage(s, MESSAGE_ASK_OVERWRITE);
                g_sfx.PlaySelect();
            }
        }
        break;
    case PROFILEANSWER_SLOT_2:
        if (s->m_step == STEP_CHOOSE_SLOT) {
            bool empty = g_saveGame.m_slots[1].profile.empty;
            s->m_slot = 1;
            if (!empty) {
                s->m_step = STEP_ASK_OVERWRITE;
                ShowSaveMessage(s, MESSAGE_ASK_OVERWRITE);
                break;
            }
            goto typeName;
        }
        break;
    case PROFILEANSWER_SLOT_3:
        if (s->m_step == STEP_CHOOSE_SLOT) {
            bool empty = g_saveGame.m_slots[2].profile.empty;
            s->m_slot = 2;
            if (empty) {
                s->m_step = STEP_TYPE_NAME;
                if (g_widgetMgr.m_profileMessageBox.m_active)
                    g_widgetMgr.m_profileMessageBox.Release();
                g_widgetMgr.m_onScreenKeyboard.Show(true, 0);
                g_widgetMgr.m_onScreenKeyboard.SetAllowableCharacters(TEXT_LETTERS_CHAT);
                g_widgetMgr.m_onScreenKeyboard.SetText(g_profile->name, true);
                g_widgetMgr.m_onScreenKeyboard.m_maxLength = 9;
                g_sfx.PlaySelect();
                if (g_widgetMgr.m_prompts.m_active)
                    g_widgetMgr.m_prompts.Release();
                g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_SELECT | HINT_CHANGE, PADARROW_ALL);
            } else {
                s->m_step = STEP_ASK_OVERWRITE;
                ShowSaveMessage(s, MESSAGE_ASK_OVERWRITE);
            }
        }
        break;
    }
    // "Saving" stays on the screen for at least krMessageHoldSeconds.
    switch (s->m_step) {
    case STEP_SAVING:                           // ONLY-MATCHING: volatile, here and below
        s->m_messageTime = *(MATCH_VOLATILE float *)&g_timeStep + s->m_messageTime;
        break;
    case STEP_SAVED_HOLD:
        s->m_messageTime = *(MATCH_VOLATILE float *)&g_timeStep + s->m_messageTime;
        if (s->m_messageTime > krMessageHoldSeconds) {
            s->m_step = STEP_SAVED;
            s->m_messageTime = 0.0f;
            if (s->m_askFirst)
                g_options.autosave = true;
            ShowSaveMessage(s, MESSAGE_SAVED);
        }
        break;
    }
}

// FUNCTION: 0x0007f9c0
// Slot 1 of another screen (vtable 0x3AC0E8, screen at 0x70BF0): just resets the save flows.
void CB3BootMemoryCardPage::Release()
{
    ResetSaveFlows();
}

// FUNCTION: 0x0007f9d0
// Shows message `kind` (MESSAGE_) with its button prompts; MESSAGE_NO_SPACE says how many blocks are missing.
void ShowSaveMessage(CB3MyBurnoutProfileSavePage *s, int kind)
{
    if (g_widgetMgr.m_profileMessageBox.m_active)
        g_widgetMgr.m_profileMessageBox.Release();
    switch (kind) {
    case CSavePage::MESSAGE_DASHBOARD:
        g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_YES_NO, g_textBank->strings[TEXT_DASHBOARD_LOSES_GAME], 1, 0);
        break;
    case CSavePage::MESSAGE_LOADING:
        g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_TEXT, g_textBank->strings[TEXT_LOADING], 0, 0);
        HideHintWidget();
        return;
    case CSavePage::MESSAGE_SAVING:
        g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_TEXT, g_textBank->strings[TEXT_SAVING], 0, 0);
        HideHintWidget();
        return;
    case CSavePage::MESSAGE_SAVED:
        g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_CONTINUE, g_textBank->strings[TEXT_SAVE_SUCCESSFUL], 0, 0);
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        g_widgetMgr.m_prompts.Prepare(HINT_CONTINUE, PADARROW_UP_DOWN);
        return;
    case CSavePage::MESSAGE_SAVE_FAILED:
        g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_CONTINUE, g_textBank->strings[TEXT_SAVE_FAILED], 0, 0);
    case CSavePage::MESSAGE_FORMAT_FAILED:
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        g_widgetMgr.m_prompts.Prepare(HINT_CONTINUE, PADARROW_UP_DOWN);
        return;
    case CSavePage::MESSAGE_ASK_OVERWRITE:
        g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_YES_NO, g_textBank->strings[TEXT_ASK_OVERWRITE_PROFILE], 1, 0);
        break;
    case CSavePage::MESSAGE_NO_SPACE: {
        g_saveJob.m_clustersFree = g_saveDevice.m_freeClusters;
        int missing = g_saveJob.m_clustersNeeded - g_saveDevice.m_freeClusters;
        FormatInt(&missing, s->m_text, g_textBank->strings[TEXT_NO_SPACE_FOR_GAME]);
        g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_YES_NO, s->m_text, 1, 0);
        break;
    }
    case CSavePage::MESSAGE_UNUSABLE:
        g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_CONTINUE_RETRY, g_textBank->strings[TEXT_UNUSABLE_PROFILE], 1, 0);
        break;
    case CSavePage::MESSAGE_ASK_SAVE:
        g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_YES_NO, g_textBank->strings[TEXT_ASK_SAVE_PROFILE], 1, 0);
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        g_widgetMgr.m_prompts.Prepare(HINT_CONFIRM | HINT_CHANGE, PADARROW_UP_DOWN);
        return;
    case CSavePage::MESSAGE_AUTOSAVE_OFF:
        g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_YES_NO, g_textBank->strings[TEXT_ASK_AUTOSAVE_OFF], 1, 0);
        break;
    case CSavePage::MESSAGE_ASK_AUTOSAVE_ON:
        g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_YES_NO, g_textBank->strings[TEXT_ASK_AUTOSAVE_ON], 1, 0);
        break;
    default:
        return;
    }
    if (g_widgetMgr.m_prompts.m_active)
        g_widgetMgr.m_prompts.Release();
    g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_CONFIRM | HINT_CHANGE, PADARROW_UP_DOWN);
}

// FUNCTION: 0x0007fc60
// An event of the save system (`event`): each step shows the message and the prompts that belong
// to it and moves on.
void ProcessSavePageCardEvent(CB3MyBurnoutProfileSavePage *s, int event)
{
    switch (s->m_step) {
    case CSavePage::STEP_SEARCH:
        switch (event) {
        case SAVEEVENT_NO_DEVICE:
            s->m_step = CSavePage::STEP_NO_DEVICE;
            if (g_widgetMgr.m_profileMessageBox.m_active) {
                g_widgetMgr.m_profileMessageBox.Release();
            }
            break;
        case SAVEEVENT_ROOM:
            ShowSaveSlotChoice();
            s->m_step = CSavePage::STEP_CHOOSE_SLOT;
            break;
        case SAVEEVENT_NOT_FORMATTED:
            s->m_step = CSavePage::STEP_CHOOSE_SLOT;
            ShowSaveSlotChoice();
            break;
        case 0x37:                      // this and 0x39 have no known meaning (gamemodes/savestate.h)
            s->m_step = CSavePage::STEP_CHOOSE_SLOT;
            ShowSaveSlotChoice();
            break;
        case SAVEEVENT_SLOTS_READ:
            s->m_step = CSavePage::STEP_CHOOSE_SLOT;
            ShowSaveSlotChoice();
            break;
        case 0x39:
            s->m_step = CSavePage::STEP_CHOOSE_SLOT;
            ShowSaveSlotChoice();
            break;
        case SAVEEVENT_NO_ROOM: {
            s->m_step = CSavePage::STEP_NO_SPACE;
            if (g_widgetMgr.m_profileMessageBox.m_active) {
                g_widgetMgr.m_profileMessageBox.Release();
            }
            g_saveJob.m_clustersFree = g_saveDevice.m_freeClusters;
            int missing = g_saveJob.m_clustersNeeded - g_saveDevice.m_freeClusters;
            FormatInt(&missing, s->m_text, g_textBank->strings[TEXT_NO_SPACE_FOR_GAME]);
            g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_YES_NO, s->m_text, 1, 0);
            if (g_widgetMgr.m_prompts.m_active) {
                g_widgetMgr.m_prompts.Release();
            }
            g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_CONFIRM | HINT_CHANGE, PADARROW_UP_DOWN);
            break;
        }
        case SAVEEVENT_UNUSABLE_PROFILE:
            if (g_widgetMgr.m_profileMessageBox.m_active) {
                g_widgetMgr.m_profileMessageBox.Release();
            }
            g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_CONTINUE_RETRY, g_textBank->strings[TEXT_UNUSABLE_PROFILE], 1, 0);
            if (g_widgetMgr.m_prompts.m_active) {
                g_widgetMgr.m_prompts.Release();
            }
            g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_CONFIRM | HINT_CHANGE, PADARROW_UP_DOWN);
            s->m_step = CSavePage::STEP_UNUSABLE;
            break;
        case SAVEEVENT_DEVICE_ERROR:
            if (g_widgetMgr.m_profileMessageBox.m_active) {
                g_widgetMgr.m_profileMessageBox.Release();
            }
            s->m_step = CSavePage::STEP_UNUSABLE;
            break;
        }
        break;
    case CSavePage::STEP_CHOOSE_SLOT:
        if (event == SAVEEVENT_NO_DEVICE) {
            s->m_step = CSavePage::STEP_NO_DEVICE;
            if (g_widgetMgr.m_profileMessageBox.m_active) {
                g_widgetMgr.m_profileMessageBox.Release();
            }
        }
        break;
    case CSavePage::STEP_NO_DEVICE:
        switch (event) {
        case SAVEEVENT_NOT_FORMATTED:
            s->m_step = CSavePage::STEP_SEARCH;
            ShowSaveMessage(s, CSavePage::MESSAGE_LOADING);
            StartPreSaveCheck();
            break;
        case SAVEEVENT_DEVICE_READY:
            s->m_step = CSavePage::STEP_SEARCH;
            if (g_widgetMgr.m_profileMessageBox.m_active) {
                g_widgetMgr.m_profileMessageBox.Release();
            }
            g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_TEXT, g_textBank->strings[TEXT_LOADING], 0, 0);
            HideHintWidget();
            StartPreSaveCheck();
            break;
        }
        break;
    case CSavePage::STEP_SAVING:
        switch (event) {
        case SAVEEVENT_SAVED:
            s->m_step = CSavePage::STEP_SAVED_HOLD;
            break;
        case SAVEEVENT_SAVE_FAILED:
            s->m_step = CSavePage::STEP_SAVE_FAILED;
            if (s->m_askFirst) {
                g_options.autosave = *(bool *)&s->m_oldAutosave;
            }
            ShowSaveMessage(s, CSavePage::MESSAGE_SAVE_FAILED);
            break;
        case SAVEEVENT_NOT_FORMATTED:
            s->m_step = CSavePage::STEP_ASK_FORMAT;
            if (g_widgetMgr.m_profileMessageBox.m_active) {
                g_widgetMgr.m_profileMessageBox.Release();
            }
            break;
        }
        break;
    case CSavePage::STEP_FORMATTING:
        switch (event) {
        case SAVEEVENT_FORMATTED:
            s->m_step = CSavePage::STEP_SAVING;
            s->m_messageTime = 0.0f;
            ShowSaveMessage(s, CSavePage::MESSAGE_SAVING);
            RestartSave();
            break;
        case SAVEEVENT_FORMAT_FAILED:
            s->m_step = CSavePage::STEP_FORMAT_FAILED;
            ShowSaveMessage(s, CSavePage::MESSAGE_FORMAT_FAILED);
            break;
        }
        break;
    // The device was taken out while the screen waits for an answer.
    case CSavePage::STEP_NO_SPACE:
        if (event == SAVEEVENT_NO_DEVICE) {
            s->m_step = CSavePage::STEP_NO_DEVICE;
            if (g_widgetMgr.m_profileMessageBox.m_active) {
                g_widgetMgr.m_profileMessageBox.Release();
            }
        }
        break;
    case CSavePage::STEP_ASK_FORMAT:
        if (event == SAVEEVENT_NO_DEVICE) {
            s->m_step = CSavePage::STEP_NO_DEVICE;
            if (g_widgetMgr.m_profileMessageBox.m_active) {
                g_widgetMgr.m_profileMessageBox.Release();
            }
        }
        break;
    case CSavePage::STEP_ASK_OVERWRITE:
        if (event == SAVEEVENT_NO_DEVICE) {
            s->m_step = CSavePage::STEP_NO_DEVICE;
            if (g_widgetMgr.m_profileMessageBox.m_active) {
                g_widgetMgr.m_profileMessageBox.Release();
            }
        }
        break;
    case CSavePage::STEP_UNUSABLE:
        if (event == SAVEEVENT_NO_DEVICE) {
            s->m_step = CSavePage::STEP_NO_DEVICE;
            if (g_widgetMgr.m_profileMessageBox.m_active) {
                g_widgetMgr.m_profileMessageBox.Release();
            }
        }
        break;
    case CSavePage::STEP_TYPE_NAME:
        if (event == SAVEEVENT_NO_DEVICE) {
            s->m_step = CSavePage::STEP_NO_DEVICE;
            ShowSaveMessage(s, CSavePage::MESSAGE_NONE);
            g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
        }
        break;
    }
}

// FUNCTION: 0x0007ffe0
// The name was typed: stores it in the profile and starts saving into the chosen slot.
void ConfirmNameEntry(CB3MyBurnoutProfileSavePage *s)
{
    if (s->m_step == CSavePage::STEP_TYPE_NAME) {
        unsigned length = 0;
        while (g_widgetMgr.m_onScreenKeyboard.m_text[length] != 0)
            length++;
        if (length != 0) {
            if (g_widgetMgr.m_onScreenKeyboard.m_text)
                WStrNCpy(g_profile->name, g_widgetMgr.m_onScreenKeyboard.m_text, 9);
            s->m_step = CSavePage::STEP_SAVING;
            s->m_messageTime = 0.0f;
            if (s->m_askFirst) {
                s->m_oldAutosave = (signed char)g_options.autosave;
                g_options.autosave = 1;
            }
            g_saveJob.StartSlot(s->m_slot, g_profile->name, 0);
            g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_TEXT, g_textBank->strings[TEXT_SAVING], 0, 0);
            HideHintWidget();
            g_sfx.PlaySelect();
        }
    }
}

// FUNCTION: 0x000800c0
// The keyboard was left: looks for the saved games again, plays the "back" sound and hides the keyboard (g_widgetMgr+0xF40).
void CancelNameEntry(CB3MyBurnoutProfileSavePage *s)
{
    if (s->m_step != CSavePage::STEP_TYPE_NAME)
        return;
    s->m_step = CSavePage::STEP_SEARCH;
    if (g_widgetMgr.m_profileMessageBox.m_active)
        g_widgetMgr.m_profileMessageBox.Release();
    g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_TEXT, g_textBank->strings[TEXT_LOADING], 0, 0);
    HideHintWidget();
    StartPreSaveCheck();
    if (!g_sfx.m_backStarted) {
        g_sfx.m_backStarted = true;
        if (g_sfx.m_inGame)
            g_sfx.Play(g_sfx.m_gameBank, SOUND_BACK, 0.2f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(g_sfx.m_frontEndBank, SOUND_BACK, 0.2f, 1.0f, false, 0.0f);
    }
    g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
}

// FUNCTION: 0x00080170
// Shows the choice of the three slots. Same as 0x7E8A0, but with false as the first argument.
void ShowSaveSlotChoice()
{
    if (g_widgetMgr.m_profileMessageBox.m_active)
        g_widgetMgr.m_profileMessageBox.Release();
    g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_SAVE_SLOTS, 0, 0, 0);
    if (g_widgetMgr.m_prompts.m_active)
        g_widgetMgr.m_prompts.Release();
    g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_SELECT | HINT_CHANGE, PADARROW_UP_DOWN);
}

// FUNCTION: 0x000801d0
// Shows the button prompts for a kind of message (HINTS_).
void ShowHintForKind(int kind)
{
    if (g_widgetMgr.m_prompts.m_active)
        g_widgetMgr.m_prompts.Release();
    switch (kind) {
    case HINTS_CONFIRM:
        g_widgetMgr.m_prompts.Prepare(HINT_CONFIRM | HINT_CHANGE, PADARROW_UP_DOWN);
        break;
    case HINTS_CONTINUE:
        g_widgetMgr.m_prompts.Prepare(HINT_CONTINUE, PADARROW_UP_DOWN);
        break;
    case HINTS_SLOTS:
        g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_SELECT | HINT_CHANGE, PADARROW_UP_DOWN);
        break;
    case HINTS_YES_NO:
    case HINTS_CONTINUE_RETRY:
        g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_CONFIRM | HINT_CHANGE, PADARROW_UP_DOWN);
        break;
    }
}

// FUNCTION: 0x00080270
// Hides the button prompts.
void HideHintWidget()
{
    if (g_widgetMgr.m_prompts.m_active)
        g_widgetMgr.m_prompts.Release();
}
