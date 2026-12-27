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
#include "score/scoremessage.h"
#include "gamemodes/savestate.h"
#include "game/locks.h"
#include "game/raceobj.h"
#include "game/input.h"
#include "frontend/loadscreen.h"                // FeStartScreenForward (0x63A80)
#include "frontend/online/signin.h"                     // FeStartScreenBack (0x63B00)
#include "audio/soundmgr.h"

// The file's own constants, in the game's order.
const float krMessageHoldSeconds = 1.0f;

const CVec2 kPicturePosition(250.0f, 100.0f);                           // 0x00403A40
const CVec2 kPictureSize(350.0f, 280.0f);                               // 0x00403A48

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants219(float r) { return r * krPopupWidth; }

// The screen objects touched below (two state words after the vtable).
struct SScreenState
{
    void *vtbl;
    int   state;                        // +0x04
    int   sub;                          // +0x08
};


// The name typed on the on-screen keyboard (0x553F44, owned by widgetmgr.cpp).

// The save screen's fields (the object at 0x55AB74).
struct SNameEntryFlow
{
    void   *vtbl;
    bool    m_askFirst;                       // +0x04 ask first, and switch autosave on when it has worked
    char    pad05[3];
    int     sub;                        // +0x08 the step
    int     slot;                       // +0x0C the chosen slot (0-2)
    unsigned short *text;               // +0x10 (g_feFade.m_strings.m_next block, 0x100 characters)
    unsigned short *rows[3];            // +0x14 (blocks of 0x12 characters)
    int     m_oldAutosave;                       // +0x20 the previous g_options+0x3F (autosave)
    float   m_messageTime;                       // +0x24 seconds the "saving" message has been shown
};

// 0x7F040: opens the screen (keyboard and message box widgets).
bool OpenNameEntry(SNameEntryFlow *s);

// 0x7FFE0: the typed name is confirmed; stores it and starts saving.
void ConfirmNameEntry(SNameEntryFlow *s);

// 0x80270: hides the button prompts.
void HideHintWidget();

// FUNCTION: 0x0007f040
// Becomes the current screen: asks first (m_askFirst), or looks for the saved games at once.
bool OpenNameEntry(SNameEntryFlow *s)
{
    SetCurrentScreen(s);
    g_widgetMgr.m_background.Open(1);
    g_widgetMgr.m_promptBar.Refresh();
    unsigned short *text = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x100;
    s->text = text;
    unsigned short **row = s->rows;
    int n = 3;
    do {
        unsigned short *r = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x12;
        *row++ = r;
    } while (--n);
    if (s->m_askFirst)
        g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[0x195]);
    else
        g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[0x193]);
    s->m_messageTime = 0.0f;
    if (s->m_askFirst) {
        s->sub = 0xF;
        if (g_widgetMgr.m_profileMessageBox.m_active)
            g_widgetMgr.m_profileMessageBox.Release();
        g_widgetMgr.m_profileMessageBox.Open(false, 1, g_textBank->strings[0xC00], 1, 0);
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        g_widgetMgr.m_prompts.Prepare(0x109, 3);
        g_widgetMgr.m_onScreenKeyboard.Func_CD7F0();
        return true;
    }
    s->sub = 0;
    if (g_widgetMgr.m_profileMessageBox.m_active)
        g_widgetMgr.m_profileMessageBox.Release();
    g_widgetMgr.m_profileMessageBox.Open(false, 0, g_textBank->strings[0x8C1], 0, 0);
    if (g_widgetMgr.m_prompts.m_active)
        g_widgetMgr.m_prompts.Release();
    StartPreSaveCheck();
    g_widgetMgr.m_onScreenKeyboard.Func_CD7F0();
    return true;
}
void ShowSaveMessage(SNameEntryFlow *s, int kind);

// 0x80170: replaces the message box with prompt 6 (style off).
void ShowPrompt6Off();
void ShowHintForKind(int kind);         // 0x801D0
void ScreenFinishLoadStep(SScreenState *s);     // 0x800C0
void CheckSaveFlow();                   // 0x18AC0
#define g_saveFromStart IN_OBJECT(g_game, 0x2d09d, bool *)  // 0x004D423D

// FUNCTION: 0x0007f1e0 ?Update@CB3MyBurnoutProfileSavePage@@UAEXXZ
// Per-frame update: in step 0xE the keyboard; otherwise the message box's result (0..12; 9-11 are the three
// slots) moves the screen on, and the "saving" message stays for at least krMessageHoldSeconds.
// The gotos, the arms written out twice, and the differences between results 9, 10 and 11 must stay.
void CB3MyBurnoutProfileSavePage::Update()
{
    SNameEntryFlow *s = (SNameEntryFlow *)this;
    if (g_feFade.m_phase != 5)
        return;
    if (s->sub == 0xE) {
        if (g_game.input.MenuLeft(0)) {
            g_widgetMgr.m_onScreenKeyboard.SelectNextLeft();
            g_sfx.Play(g_sfx.m_channelB, 0x880224A458A40000ui64, 0.3f, 1.0f, false, 0.0f);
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
            w.PressKey(w.m_page);
            g_sfx.PlayKbSelect();
            return;
        }
        if (g_game.input.MenuPressed12(0)) {
            g_widgetMgr.m_onScreenKeyboard.SelectShift();
            g_sfx.PlayKbSelect();
            return;
        }
        if (g_game.input.MenuPressed13(0)) {
            g_sfx.PlayKbSelect();
            g_widgetMgr.m_onScreenKeyboard.SelectCapsLock();
            return;
        }
        CPad *pads[kNumPads];
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *p = pads[i];
            bool hit = false;
            if (p)
                hit = p->menu.rep[14].pressed != 0;
            if (hit) {
                g_sfx.PlayKbSelect();
                g_widgetMgr.m_onScreenKeyboard.SelectSymbols();
                return;
            }
        }
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *p = pads[i];
            bool hit = false;
            if (p)
                hit = p->menu.rep[15].pressed != 0;
            if (hit) {
                g_sfx.PlayKbSelect();
                g_widgetMgr.m_onScreenKeyboard.SelectAccents();
                return;
            }
        }
        if (g_game.input.MenuBack(0)) {
            g_sfx.PlayKbDelete();
            ScreenFinishLoadStep((SScreenState *)s);
        }
        return;
    }
    switch (g_widgetMgr.m_profileMessageBox.GetAnswer(0, true)) {
    case 12:
        switch (s->sub) {
        case 9:
        case 12:
            s->sub = 0;
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            g_widgetMgr.m_profileMessageBox.Open(false, 0, g_textBank->strings[0x8C1], 0, 0);
            HideHintWidget();
            StartPreSaveCheck();
            g_sfx.PlayBack();
            break;
        case 2:
        case 4:
        case 13:
            if (!g_saveFromStart)
                goto back;
            s->sub = 0x10;
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            g_widgetMgr.m_profileMessageBox.Open(false, 1, g_textBank->strings[0x8BC], 1, 0);
            if (g_widgetMgr.m_prompts.m_active)
                g_widgetMgr.m_prompts.Release();
            g_widgetMgr.m_prompts.Prepare(0x108, 3);
            break;
        case 17:
            s->sub = 0x10;
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            g_widgetMgr.m_profileMessageBox.Open(false, 1, g_textBank->strings[0x8BC], 1, 0);
            if (g_widgetMgr.m_prompts.m_active)
                g_widgetMgr.m_prompts.Release();
            g_widgetMgr.m_prompts.Prepare(0x108, 3);
            g_sfx.PlayBack();
            break;
        case 15:
            goto back;
        }
        break;
    case 0:
        switch (s->sub) {
        case 9:
            s->sub = 10;
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            CheckSaveFlow();
            g_sfx.PlaySelect();
            break;
        case 12:
        have:
            s->sub = 0xE;
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            g_widgetMgr.m_onScreenKeyboard.Show(true, 0);
            g_widgetMgr.m_onScreenKeyboard.SetAllowableCharacters(0x27E);
            g_widgetMgr.m_onScreenKeyboard.SetText(g_profile->name, true);
            g_widgetMgr.m_onScreenKeyboard.Raw<int>(0x320C) = 9;
            g_sfx.PlaySelect();
            if (g_widgetMgr.m_prompts.m_active)
                g_widgetMgr.m_prompts.Release();
            g_widgetMgr.m_prompts.Prepare(0x105, 0xF);
            break;
        case 17:
            g_options.autosave = false;
        back:
            g_feFade.m_result = 3;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 4;
            if (!g_sfx.m_backStarted) {
                g_sfx.m_backStarted = true;
                if (g_sfx.m_enabled)
                    g_sfx.Play(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
                else
                    g_sfx.Play(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
            }
            break;
        case 15:
            g_sfx.PlaySelect();
        close:
            s->sub = 0;
            ShowSaveMessage(s, 0);
            StartPreSaveCheck();
            break;
        case 16:
            goto unit;
        }
        break;
    case 1:
        switch (s->sub) {
        case 9:
        case 12:
            goto close;
        case 16:
            if (g_options.autosave) {
                s->sub = 0x11;
                if (g_widgetMgr.m_profileMessageBox.m_active)
                    g_widgetMgr.m_profileMessageBox.Release();
                g_widgetMgr.m_profileMessageBox.OpenTextId(0x8BD, 1, 1, false, 0);
                ShowHintForKind(0);
                break;
            }
        case 15:
        leave:
            FeStartScreenBack(&g_feFade, 3, false);
            break;
        case 17:
            s->sub = 0x10;
            ShowSaveMessage(s, 14);
            break;
        }
        break;
    case 2:
        switch (s->sub) {
        case 7:
            FeStartScreenForward(&g_feFade, 3, false);
            break;
        case 8:
            g_saveDevice.SelectUnit(8);
        unit:
            ShowSaveMessage(s, 0);
            s->sub = 0;
            StartPreSaveCheck();
            g_sfx.PlaySelect();
            break;
        case 11:
            goto unit;
        case 13:
            FeStartScreenBack(&g_feFade, 3, false);
            break;
        }
        break;
    case 3:
        if (s->sub == 0xD) {
            s->sub = 0;
            ShowSaveMessage(s, 0);
            StartPreSaveCheck();
        }
        break;
    case 9:
        if (s->sub == 4) {
            if (g_saveGame.m_slots[0].profile.empty) {
                s->slot = 0;
                goto have;
            } else {
                s->slot = 0;
                s->sub = 0xC;
                ShowSaveMessage(s, 10);
                g_sfx.PlaySelect();
            }
        }
        break;
    case 10:
        if (s->sub == 4) {
            bool empty = g_saveGame.m_slots[1].profile.empty;
            s->slot = 1;
            if (!empty) {
                s->sub = 0xC;
                ShowSaveMessage(s, 10);
                break;
            }
            goto have;
        }
        break;
    case 11:
        if (s->sub == 4) {
            bool empty = g_saveGame.m_slots[2].profile.empty;
            s->slot = 2;
            if (empty) {
                s->sub = 0xE;
                if (g_widgetMgr.m_profileMessageBox.m_active)
                    g_widgetMgr.m_profileMessageBox.Release();
                g_widgetMgr.m_onScreenKeyboard.Show(true, 0);
                g_widgetMgr.m_onScreenKeyboard.SetAllowableCharacters(0x27E);
                g_widgetMgr.m_onScreenKeyboard.SetText(g_profile->name, true);
                g_widgetMgr.m_onScreenKeyboard.Raw<int>(0x320C) = 9;
                g_sfx.PlaySelect();
                if (g_widgetMgr.m_prompts.m_active)
                    g_widgetMgr.m_prompts.Release();
                g_widgetMgr.m_prompts.Prepare(0x105, 0xF);
            } else {
                s->sub = 0xC;
                ShowSaveMessage(s, 10);
            }
        }
        break;
    }
    switch (s->sub) {
    case 5:                             // ONLY-MATCHING: volatile, here and below
        s->m_messageTime = *(MATCH_VOLATILE float *)&g_timeStep + s->m_messageTime;
        break;
    case 6:
        s->m_messageTime = *(MATCH_VOLATILE float *)&g_timeStep + s->m_messageTime;
        if (s->m_messageTime > krMessageHoldSeconds) {
            s->sub = 7;
            s->m_messageTime = 0.0f;
            if (s->m_askFirst)
                g_options.autosave = true;
            ShowSaveMessage(s, 5);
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
// Shows the message box (and hint) for save-flow `kind` (0..15): the text from the text bank, the
// space shortfall formatted in for kind 2; most kinds end with the hint at 0x109.
void ShowSaveMessage(SNameEntryFlow *s, int kind)
{
    if (g_widgetMgr.m_profileMessageBox.m_active)
        g_widgetMgr.m_profileMessageBox.Release();
    switch (kind) {
    case 3:
        g_widgetMgr.m_profileMessageBox.Open(false, 1, g_textBank->strings[0x86], 1, 0);
        break;
    case 0:
        g_widgetMgr.m_profileMessageBox.Open(false, 0, g_textBank->strings[0x8C1], 0, 0);
        HideHintWidget();
        return;
    case 4:
        g_widgetMgr.m_profileMessageBox.Open(false, 0, g_textBank->strings[0x8C0], 0, 0);
        HideHintWidget();
        return;
    case 5:
        g_widgetMgr.m_profileMessageBox.Open(false, 2, g_textBank->strings[0x8BB], 0, 0);
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        g_widgetMgr.m_prompts.Prepare(0x10, 3);
        return;
    case 6:
        g_widgetMgr.m_profileMessageBox.Open(false, 2, g_textBank->strings[0x8AE], 0, 0);
    case 9:
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        g_widgetMgr.m_prompts.Prepare(0x10, 3);
        return;
    case 10:
        g_widgetMgr.m_profileMessageBox.Open(false, 1, g_textBank->strings[0x8BE], 1, 0);
        break;
    case 2: {
        g_saveJob.m_clustersFree = g_saveDevice.m_freeClusters;
        int missing = g_saveJob.m_clustersNeeded - g_saveDevice.m_freeClusters;
        FormatInt(&missing, s->text, g_textBank->strings[0x85]);
        g_widgetMgr.m_profileMessageBox.Open(false, 1, s->text, 1, 0);
        break;
    }
    case 11:
        g_widgetMgr.m_profileMessageBox.Open(false, 3, g_textBank->strings[0x88], 1, 0);
        break;
    case 14:
        g_widgetMgr.m_profileMessageBox.Open(false, 1, g_textBank->strings[0x8BC], 1, 0);
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        g_widgetMgr.m_prompts.Prepare(0x108, 3);
        return;
    case 15:
        g_widgetMgr.m_profileMessageBox.Open(false, 1, g_textBank->strings[0x8BD], 1, 0);
        break;
    case 13:
        g_widgetMgr.m_profileMessageBox.Open(false, 1, g_textBank->strings[0xC00], 1, 0);
        break;
    default:
        return;
    }
    if (g_widgetMgr.m_prompts.m_active)
        g_widgetMgr.m_prompts.Release();
    g_widgetMgr.m_prompts.Prepare(0x109, 3);
}

// FUNCTION: 0x0007fc60
// An event of the save system (`key`, not a key press): each step shows the message and the prompts that belong
// to it and moves on.
void NameEntryKey(SNameEntryFlow *s, int key)
{
    switch (s->sub) {
    case 0:
        switch (key) {
        case 0x31:
            s->sub = 1;
            if (g_widgetMgr.m_profileMessageBox.m_active) {
                g_widgetMgr.m_profileMessageBox.Release();
            }
            break;
        case 0x2E:
            ShowPrompt6Off();
            s->sub = 4;
            break;
        case 0x32:
            s->sub = 4;
            ShowPrompt6Off();
            break;
        case 0x37:
            s->sub = 4;
            ShowPrompt6Off();
            break;
        case 0x38:
            s->sub = 4;
            ShowPrompt6Off();
            break;
        case 0x39:
            s->sub = 4;
            ShowPrompt6Off();
            break;
        case 0x2F: {
            s->sub = 2;
            if (g_widgetMgr.m_profileMessageBox.m_active) {
                g_widgetMgr.m_profileMessageBox.Release();
            }
            g_saveJob.m_clustersFree = g_saveDevice.m_freeClusters;
            int missing = g_saveJob.m_clustersNeeded - g_saveDevice.m_freeClusters;
            FormatInt(&missing, s->text, g_textBank->strings[0x85]);
            g_widgetMgr.m_profileMessageBox.Open(false, 1, s->text, 1, 0);
            if (g_widgetMgr.m_prompts.m_active) {
                g_widgetMgr.m_prompts.Release();
            }
            g_widgetMgr.m_prompts.Prepare(0x109, 3);
            break;
        }
        case 0x3A:
            if (g_widgetMgr.m_profileMessageBox.m_active) {
                g_widgetMgr.m_profileMessageBox.Release();
            }
            g_widgetMgr.m_profileMessageBox.Open(false, 3, g_textBank->strings[0x88], 1, 0);
            if (g_widgetMgr.m_prompts.m_active) {
                g_widgetMgr.m_prompts.Release();
            }
            g_widgetMgr.m_prompts.Prepare(0x109, 3);
            s->sub = 0xD;
            break;
        case 0x33:
            if (g_widgetMgr.m_profileMessageBox.m_active) {
                g_widgetMgr.m_profileMessageBox.Release();
            }
            s->sub = 0xD;
            break;
        }
        break;
    case 4:
        if (key == 0x31) {
            s->sub = 1;
            if (g_widgetMgr.m_profileMessageBox.m_active) {
                g_widgetMgr.m_profileMessageBox.Release();
            }
        }
        break;
    case 1:
        switch (key) {
        case 0x32:
            s->sub = 0;
            ShowSaveMessage(s, 0);
            StartPreSaveCheck();
            break;
        case 0x30:
            s->sub = 0;
            if (g_widgetMgr.m_profileMessageBox.m_active) {
                g_widgetMgr.m_profileMessageBox.Release();
            }
            g_widgetMgr.m_profileMessageBox.Open(false, 0, g_textBank->strings[0x8C1], 0, 0);
            HideHintWidget();
            StartPreSaveCheck();
            break;
        }
        break;
    case 5:
        switch (key) {
        case 0x35:
            s->sub = 6;
            break;
        case 0x34:
            s->sub = 8;
            if (s->m_askFirst) {
                g_options.autosave = *(bool *)&s->m_oldAutosave;
            }
            ShowSaveMessage(s, 6);
            break;
        case 0x32:
            s->sub = 9;
            if (g_widgetMgr.m_profileMessageBox.m_active) {
                g_widgetMgr.m_profileMessageBox.Release();
            }
            break;
        }
        break;
    case 10:
        switch (key) {
        case 0x3C:
            s->sub = 5;
            s->m_messageTime = 0.0f;
            ShowSaveMessage(s, 4);
            SwitchSaveFlow();
            break;
        case 0x3B:
            s->sub = 0xB;
            ShowSaveMessage(s, 9);
            break;
        }
        break;
    case 2:
        if (key == 0x31) {
            s->sub = 1;
            if (g_widgetMgr.m_profileMessageBox.m_active) {
                g_widgetMgr.m_profileMessageBox.Release();
            }
        }
        break;
    case 9:
        if (key == 0x31) {
            s->sub = 1;
            if (g_widgetMgr.m_profileMessageBox.m_active) {
                g_widgetMgr.m_profileMessageBox.Release();
            }
        }
        break;
    case 12:
        if (key == 0x31) {
            s->sub = 1;
            if (g_widgetMgr.m_profileMessageBox.m_active) {
                g_widgetMgr.m_profileMessageBox.Release();
            }
        }
        break;
    case 13:
        if (key == 0x31) {
            s->sub = 1;
            if (g_widgetMgr.m_profileMessageBox.m_active) {
                g_widgetMgr.m_profileMessageBox.Release();
            }
        }
        break;
    case 14:
        if (key == 0x31) {
            s->sub = 1;
            ShowSaveMessage(s, 1);
            g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
        }
        break;
    }
}

// FUNCTION: 0x0007ffe0
// The name was typed: stores it in the profile and starts saving into the chosen slot.
void ConfirmNameEntry(SNameEntryFlow *s)
{
    if (s->sub == 0xE) {
        unsigned length = 0;
        while (g_widgetMgr.m_onScreenKeyboard.Raw<const unsigned short *>(0x30D4)[length] != 0)
            length++;
        if (length != 0) {
            if (g_widgetMgr.m_onScreenKeyboard.Raw<const unsigned short *>(0x30D4))
                WStrNCpy(g_profile->name, g_widgetMgr.m_onScreenKeyboard.Raw<const unsigned short *>(0x30D4), 9);
            s->sub = 5;
            s->m_messageTime = 0.0f;
            if (s->m_askFirst) {
                s->m_oldAutosave = (signed char)g_options.autosave;
                g_options.autosave = 1;
            }
            g_saveJob.StartSlot(s->slot, g_profile->name, 0);
            g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            g_widgetMgr.m_profileMessageBox.Open(false, 0, g_textBank->strings[0x8C0], 0, 0);
            HideHintWidget();
            g_sfx.PlaySelect();
        }
    }
}

// FUNCTION: 0x000800c0
// The keyboard (step 0xE) was left: back to step 0, which looks for the saved games again; plays the "back" sound
// and hides the keyboard (g_widgetMgr+0xF40).
void ScreenFinishLoadStep(SScreenState *s)
{
    if (s->sub != 0xE)
        return;
    s->sub = 0;
    if (g_widgetMgr.m_profileMessageBox.m_active)
        g_widgetMgr.m_profileMessageBox.Release();
    g_widgetMgr.m_profileMessageBox.Open(false, 0, g_textBank->strings[0x8C1], 0, 0);
    HideHintWidget();
    StartPreSaveCheck();
    if (!g_sfx.m_backStarted) {
        g_sfx.m_backStarted = true;
        if (g_sfx.m_enabled)
            g_sfx.Play(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
    }
    g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
}

// FUNCTION: 0x00080170
// Shows the choice of the three slots. Same as 0x7E8A0, but with false as the first argument.
void ShowPrompt6Off()
{
    if (g_widgetMgr.m_profileMessageBox.m_active)
        g_widgetMgr.m_profileMessageBox.Release();
    g_widgetMgr.m_profileMessageBox.Open(false, 6, 0, 0, 0);
    if (g_widgetMgr.m_prompts.m_active)
        g_widgetMgr.m_prompts.Release();
    g_widgetMgr.m_prompts.Prepare(0x105, 3);
}

// FUNCTION: 0x000801d0
// Shows the hint widget's text for `kind` (0..4) after releasing it.
void ShowHintForKind(int kind)
{
    if (g_widgetMgr.m_prompts.m_active)
        g_widgetMgr.m_prompts.Release();
    switch (kind) {
    case 1:
        g_widgetMgr.m_prompts.Prepare(0x108, 3);
        break;
    case 2:
        g_widgetMgr.m_prompts.Prepare(0x10, 3);
        break;
    case 4:
        g_widgetMgr.m_prompts.Prepare(0x105, 3);
        break;
    case 0:
    case 3:
        g_widgetMgr.m_prompts.Prepare(0x109, 3);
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
