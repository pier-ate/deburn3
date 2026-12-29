// The screen for changing the profile's name on the on-screen keyboard (CB3MyBurnoutProfileRenamePage).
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

// The file's own constants, in the game's order: none.

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants218(float r) { return r * krPopupWidth; }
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

// FUNCTION: 0x0007eb60
// Opens the name-entry screen: the title text, the keyboard widget with the profile name, the hint.
bool CB3MyBurnoutProfileRenamePage::Show()
{
    SetCurrentScreen(this);
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_MOVIE);
    g_widgetMgr.m_promptBar.Refresh();
    g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_RENAME_PROFILE]);
    g_widgetMgr.m_onScreenKeyboard.Prepare();
    g_widgetMgr.m_onScreenKeyboard.Show(true, 0);
    g_widgetMgr.m_onScreenKeyboard.m_allowedTextId = TEXT_LETTERS_CHAT;
    g_widgetMgr.m_onScreenKeyboard.SetupKeys(g_widgetMgr.m_onScreenKeyboard.m_capsLock ^ g_widgetMgr.m_onScreenKeyboard.m_shift,
                                    g_widgetMgr.m_onScreenKeyboard.m_symbols, g_widgetMgr.m_onScreenKeyboard.m_accents);
    g_widgetMgr.m_onScreenKeyboard.SetText(g_profile->name, true);
    g_widgetMgr.m_onScreenKeyboard.m_maxLength = 9;
    if (g_widgetMgr.m_prompts.m_active)
        g_widgetMgr.m_prompts.Release();
    g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_SELECT | HINT_CHANGE, PADARROW_ALL);
    return true;
}

// FUNCTION: 0x0007ec80 ?Update@CB3MyBurnoutProfileRenamePage@@UAEXXZ
// The keyboard's input: the d-pad moves the cursor, accept types, the page buttons switch
// pages and back leaves the screen. Must stay one if / else if chain without `return` in its arms.
void CB3MyBurnoutProfileRenamePage::Update()
{
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;
    if (g_game.input.MenuLeft(0)) {
        g_widgetMgr.m_onScreenKeyboard.SelectNextLeft();
        g_sfx.Play(g_sfx.m_frontEndBank, SOUND_KBMOVE, 0.3f, 1.0f, false, 0.0f);
    } else if (g_game.input.MenuRight(0)) {
        g_widgetMgr.m_onScreenKeyboard.SelectNextRight();
        g_sfx.Play(g_sfx.m_frontEndBank, SOUND_KBMOVE, 0.3f, 1.0f, false, 0.0f);
    } else if (g_game.input.MenuUp(0)) {
        g_widgetMgr.m_onScreenKeyboard.SelectNextUp();
        g_sfx.PlayKbMove();
    } else if (g_game.input.MenuDown(0)) {
        g_widgetMgr.m_onScreenKeyboard.SelectNextDown();
        g_sfx.PlayKbMove();
    } else if (g_game.input.MenuAccept(0)) {
        CB3OnScreenKeyboardComponent &keyboard = g_widgetMgr.m_onScreenKeyboard;
        keyboard.PressKey(keyboard.m_selectedKey);
        g_sfx.PlayKbSelect();
    } else if (g_game.input.MenuPressedLeftTrigger(0)) {
        g_widgetMgr.m_onScreenKeyboard.PressShift();
        g_sfx.PlayKbSelect();
    } else if (g_game.input.MenuPressedRightTrigger(0)) {
        g_sfx.PlayKbSelect();
        g_widgetMgr.m_onScreenKeyboard.PressCapsLock();
    } else {
        // Black and white: the symbols and the accents.
        CPad *pads[kNumPads];
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *pad = pads[i];
            bool hit = false;
            if (pad)
                hit = pad->menu.rep[kMenuBlack].pressed != 0;
            if (hit) {
                g_sfx.PlayKbSelect();
                g_widgetMgr.m_onScreenKeyboard.PressSymbols();
                return;
            }
        }
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *pad = pads[i];
            bool hit = false;
            if (pad)
                hit = pad->menu.rep[kMenuWhite].pressed != 0;
            if (hit) {
                g_sfx.PlayKbSelect();
                g_widgetMgr.m_onScreenKeyboard.PressAccents();
                return;
            }
        }
        if (g_game.input.MenuBack(0)) {
            g_sfx.PlayKbDelete();
            OnKeyboardCancel();
        }
    }
}

// FUNCTION: 0x0007ee90
// Stores the typed name (when there is one) in the profile, hides the keyboard and leaves the screen.
void CB3MyBurnoutProfileRenamePage::OnKeyboardDone()
{
    unsigned length = 0;
    while (g_widgetMgr.m_onScreenKeyboard.m_text[length] != 0)
        length++;
    if (length == 0)
        return;
    WStrNCpy(g_profile->name, g_widgetMgr.m_onScreenKeyboard.m_text, 9);
    PlayFeStartSound();
    g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
    g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = g_feFadeDuration;
    PlayFeStartSound();
}

// FUNCTION: 0x0007ef80
// Backs out of the name entry: the back cue, the keyboard hidden, the screen left.
void CB3MyBurnoutProfileRenamePage::OnKeyboardCancel()
{
    PlayFeBackSound();
    g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
    g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = g_feFadeDuration;
    PlayFeStartSound();
}
