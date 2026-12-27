// C_vt_003AC05C: the game's source file of row 210 of config/xcu/header_profiles.csv. Part of screens_014.cpp until q2x (tools/filesplit.py; the evidence is in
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

// The file's own constants, in the game's order: the tables and texts further down, or none (row 210 of config/xcu/header_profiles.csv).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants210(float r) { return r * krPopupWidth; }
#include "core/inobject.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "cg1/wstring.h"
#include "core/textbank.h"
#include "core/conv.h"
#include "game/savegame.h"
#include "audio/sfxplayer.h"
#include "frontend/felist.h"
#include "game/gameobj.h"
#include "game/input.h"
#include "game/raceobj.h"

// FUNCTION: 0x0007ac40
// Opens the name entry screen: the message box with the title text and the hint widget.
bool C_vt_003AC05C::Activate()
{
    SetCurrentScreen(this);
    g_widgetMgr.m_w0000.Open(1);
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x196]);
    g_widgetMgr.m_w0A7C.Refresh();
    if (g_widgetMgr.m_w68F0.m_active)
        g_widgetMgr.m_w68F0.Release();
    g_widgetMgr.m_w68F0.Func_D0890(false, 1, g_textBank->strings[0x8BD], 1, 0);
    if (g_widgetMgr.m_w0D80.m_active)
        g_widgetMgr.m_w0D80.Release();
    g_widgetMgr.m_w0D80.Func_D4700(0x109, 3);
    return true;
}

// FUNCTION: 0x0007ad30
// Slot 0: once the message box answers (phase 5), leaves the screen and plays the start cue.
// Each case arm carries the whole exit tail (merged by the compiler); the duplicated 1-uses put 1 in EBX.
void C_vt_003AC05C::Slot0()
{
    if (g_feFade.m_phase != 5)
        return;
    switch (g_widgetMgr.m_w68F0.Func_D1660(0, 1)) {
    case 0: {
        int cursor = g_game.input.m_b38;
        g_options.autosave = 0;
        g_feFade.m_pad = cursor;
        g_feFade.m_result = 1;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 3;
        PlayFeStartSound();
        break;
    }
    case 1:
    case 12:
        g_feFade.m_pad = g_game.input.m_b38;
        g_feFade.m_result = 1;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 3;
        PlayFeStartSound();
        break;
    }
}

// (q38x) As in C_vt_003AC0E8.cpp: nothing reads them.
#include "core/vec2.h"
CVec2 g_unread4033C0(250.0f, 100.0f);                    // 0x004033C0
CVec2 g_unread4033C8(350.0f, 280.0f);                    // 0x004033C8
