// Front-end screen C_vt_003AC03C (g_screenMgr+0x1090) (config/tu_split.csv tu 221, 0x81090-0x813B0,
// .CRT$XCU segment 210: headers H1 H2 H3 H5 H4 H6). Not yet decompiled: Slot0/Slot1 (0x81140...).
// The "extras" mode screen: m_mode (+4) picks the title (three strings) and the lobby list shown.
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

// The file's own constants, in the game's order: the tables and texts further down, or none (row 223 of config/xcu/header_profiles.csv).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants223(float r) { return r * krPopupWidth; }
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/felobby.h"
#include "core/textbank.h"
#include "core/conv.h"
#include "frontend/C_vt_003AB4E0.h"
#include "frontend/fecommon.h"
#include "audio/sfxplayer.h"
#include "game/raceobj.h"

// This screen's +4 member (the private m_data of C_vt_003AC03C starts there).
// MERGE ITEM: name it in the class (int m_mode).
static inline int &Mode(C_vt_003AC03C *s) { return *(int *)((char *)s + 4); }

// 0xD6160 / 0xD61E0 (C_vt_003AB570.cpp, not decompiled): the text for list entry `index` in `mode`.
// index=EAX, mode=ECX; the second also takes the widget on the stack (ret 4).
const unsigned short *ModeTextOn(int index, int mode);
const unsigned short * __stdcall ModeTextOff(int index, int mode, C_vt_003AB570 *widget);

// FUNCTION: 0x00081090
bool C_vt_003AC03C::Show(int mode)
{
    CONV_STACK_THIS();
    CONV_STACK(mode);
    if (g_feFade.m_screen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFade.m_19fd = false;
    }
    g_feFade.m_screen = this;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
    Func_812A0(mode);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x103, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    g_widgetMgr.m_w0D08.Func_C9F50();
    g_widgetMgr.m_w61C0.Func_BD180(0, 1, Mode(this), 1);
    Func_81320(0);
    return true;
}

// FUNCTION: 0x00081140 ?Slot0@C_vt_003AC03C@@UAEXXZ (esc674 MATCH 91 -> 0, harness only: the driver /EXPORTs this vtable-only function (as ltcgfull does) and is linked before the TU (HARNESS-ORDER: drv-first), Play's ALIGN_NEED dropped: neither this nor Func_81320 realigns; history: body identical, only the frame: ours gets push ebp/and esp,-8 when Func_81320 is kept aligned in the harness; without that Slot0 matches but Func_81320 loses its pad; tried: ALIGN_NEED on Play/Func_141400/MenuSink/Release stand-ins, UNTRUSTED_CALL, noinline helper; esc375: without Play's ALIGN_NEED this MATCHes and 0x81320 realigns itself (20), so our link aligns a callee only when every caller does (the game's 0x81320 is aligned via Show while Slot0 is not); a vtable-free driver (storage alias, qualified direct call) gives this frame but this=ESI direct (28); a harness-only problem, the src body is right)
// Per-frame update (phase 5 only): back leaves, up/down step the lobby list by one entry.
void C_vt_003AC03C::Slot0()
{
    if (g_feFade.m_phase != 5)
        return;
    if (g_game.input.MenuBack(0)) {
        g_feFade.m_result = 3;
        g_feFade.m_phase = 3;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        if (!g_sfx.m_started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
        }
        return;
    }
    if (g_game.input.MenuUp(0)) {
        if (g_feLobby.m_state == 0 && g_feLobby.m_selected > 0) {
            g_sfx.Func_141400();
            int index = g_feLobby.m_selected - 1;
            ((CB3CarouselComponent *)&g_feLobby)->BeginStepBack();
            g_widgetMgr.m_w5D20.Release();
            Func_81320(index);
        }
    } else if (g_game.input.MenuDown(0)) {
        if (((CB3CarouselComponent *)&g_feLobby)->CanStepForward()) {
            g_sfx.Func_141400();
            int index = g_feLobby.m_selected + 1;
            ((CB3CarouselComponent *)&g_feLobby)->BeginStepForward();
            g_widgetMgr.m_w5D20.Release();
            Func_81320(index);
        }
    }
}

// FUNCTION: 0x00081290
// Slot 1: clears the word at g_widgetMgr+0x5D38 (inside m_w5D20, 0x18 past its start).
void C_vt_003AC03C::Slot1()
{
    *(int *)((char *)&g_widgetMgr + 0x5D38) = 0;
}

// FUNCTION: 0x000812a0
void C_vt_003AC03C::Func_812A0(int mode)
{
    Mode(this) = mode;
    switch (mode) {
    case 2:
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[1753]);    // +0x1B64
        break;
    case 1:
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[1752]);    // +0x1B60
        break;
    case 0:
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[1751]);    // +0x1B5C
        break;
    }
}

// FUNCTION: 0x00081320
void C_vt_003AC03C::Func_81320(int index)
{
    unsigned char flag;
    if (g_feLobby.m_234 == 4 && (g_feLobby.m_state == 3 || g_feLobby.m_state == 4))
        flag = g_feLobby.m_entries[index + 20].flag;
    else
        flag = g_feLobby.m_entries[index].flag;
    const unsigned short *text;
    if (flag) {
        g_widgetMgr.m_w5D20.Func_D6320(0, index, 0, Mode(this));
        text = ModeTextOn(index, Mode(this));
    } else {
        g_widgetMgr.m_w5D20.Func_D6320(0, index, 1, Mode(this));
        text = ModeTextOff(index, Mode(this), &g_widgetMgr.m_w5D20);
    }
    g_widgetMgr.m_w0D08.SetText(text, 1, 0, krPopupTop);
}
