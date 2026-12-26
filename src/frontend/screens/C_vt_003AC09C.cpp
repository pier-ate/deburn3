// C_vt_003AC09C: the game's source file of row 218 of config/xcu/header_profiles.csv. Part of screens_019.cpp until q2x (tools/filesplit.py; the evidence is in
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
#include "core/consts/oldnames.h"

// The file's own constants, in the game's order: the tables and texts further down, or none (row 218 of config/xcu/header_profiles.csv).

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
#include "frontend/online/screens_C_vt_003ABF04.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include <stdio.h>
#include "score/scoremessage.h"
#include "gamemodes/savestate.h"
#include "game/locks.h"
#include "game/raceobj.h"
#include "game/input.h"
#include "frontend/loadscreen.h"                // FeStartScreenForward (0x63A80)
#include "frontend/online/screens_C_vt_003ABE34.h"      // FeStartScreenBack (0x63B00)
#include "audio/soundmgr.h"

// FUNCTION: 0x0007eb60
// Opens the name-entry screen: the title text, the keyboard widget with the profile name, the hint.
bool C_vt_003AC09C::Show()
{
    SetCurrentScreen(this);
    g_widgetMgr.m_w0000.Open(1);
    g_widgetMgr.m_w0A7C.Refresh();
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x194]);
    g_widgetMgr.m_w0F40.Func_CD7F0();
    g_widgetMgr.m_w0F40.Func_CDDD0(true, 0);
    g_widgetMgr.m_w0F40.m_3208 = 0x27E;
    g_widgetMgr.m_w0F40.Func_CED80B(g_widgetMgr.m_w0F40.m_19 ^ g_widgetMgr.m_w0F40.m_18,
                                    g_widgetMgr.m_w0F40.m_1A, g_widgetMgr.m_w0F40.m_1B);
    g_widgetMgr.m_w0F40.SetText(g_profile->name, true);
    g_widgetMgr.m_w0F40.Raw<int>(0x320C) = 9;
    if (g_widgetMgr.m_w0D80.m_active)
        g_widgetMgr.m_w0D80.Release();
    g_widgetMgr.m_w0D80.Func_D4700(0x105, 0xF);
    return true;
}

// FUNCTION: 0x0007ec80 ?Slot0@C_vt_003AC09C@@UAEXXZ
// The game merges the left/right cue tails at the FIRST copy (the CE140 arm jumps back): one if / else if
// chain with no `return` in the arms (esc108 rule; esc109).
// The page menu of the name-entry keyboard (screen phase 5): the d-pad moves the page cursor,
// accept selects, the page buttons switch pages and back leaves the screen.
void C_vt_003AC09C::Slot0()
{
    if (g_feFade.m_phase != 5)
        return;
    if (g_game.input.MenuLeft(0)) {
        g_widgetMgr.m_w0F40.Func_CE080();
        g_sfx.Play(g_sfx.m_channelB, 0x880224A458A40000ui64, 0.3f, 1.0f, false, 0.0f);
    } else if (g_game.input.MenuRight(0)) {
        g_widgetMgr.m_w0F40.Func_CE140();
        g_sfx.Play(g_sfx.m_channelB, 0x880224A458A40000ui64, 0.3f, 1.0f, false, 0.0f);
    } else if (g_game.input.MenuUp(0)) {
        g_widgetMgr.m_w0F40.Func_CE200();
        g_sfx.PlayKbMove();
    } else if (g_game.input.MenuDown(0)) {
        g_widgetMgr.m_w0F40.Func_CE250();
        g_sfx.PlayKbMove();
    } else if (g_game.input.MenuAccept(0)) {
        CB3OnScreenKeyboardComponent &w = g_widgetMgr.m_w0F40;
        w.Func_CF2E0(w.m_page);
        g_sfx.PlayKbSelect();
    } else if (g_game.input.MenuPressed12(0)) {
        g_widgetMgr.m_w0F40.Func_CDF80();
        g_sfx.PlayKbSelect();
    } else if (g_game.input.MenuPressed13(0)) {
        g_sfx.PlayKbSelect();
        g_widgetMgr.m_w0F40.SelectPage2();
    } else {
        CPad *pads[kNumPads];
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *p = pads[i];
            bool hit = false;
            if (p)
                hit = p->menu.rep[14].pressed != 0;
            if (hit) {
                g_sfx.PlayKbSelect();
                g_widgetMgr.m_w0F40.SelectPage3();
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
                g_widgetMgr.m_w0F40.SelectPage4();
                return;
            }
        }
        if (g_game.input.MenuBack(0)) {
            g_sfx.PlayKbDelete();
            Func_7EF80();
        }
    }
}

// FUNCTION: 0x0007ee90
// Stores the typed name (when there is one) in the profile, hides the keyboard and leaves the screen.
void C_vt_003AC09C::Func_7EE90()
{
    unsigned length = 0;
    while (g_widgetMgr.m_w0F40.Raw<const unsigned short *>(0x30D4)[length] != 0)
        length++;
    if (length == 0)
        return;
    WStrNCpy(g_profile->name, g_widgetMgr.m_w0F40.Raw<const unsigned short *>(0x30D4), 9);
    PlayFeStartSound();
    g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
    g_feFade.m_result = 3;
    g_feFade.m_phase = 3;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = g_feFadeDuration;
    PlayFeStartSound();
}

// FUNCTION: 0x0007ef80
// Backs out of the name entry: the back cue, the keyboard hidden, the screen left.
void C_vt_003AC09C::Func_7EF80()
{
    PlayFeBackSound();
    g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
    g_feFade.m_result = 3;
    g_feFade.m_phase = 3;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = g_feFadeDuration;
    PlayFeStartSound();
}
