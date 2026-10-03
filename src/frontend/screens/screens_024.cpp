// Front-end screens C_vt_003ABFE4 (g_screenMgr+0x2324) and C_vt_003AC0E0 (g_screenMgr+0xB40)
// (config/tu_split.csv tu 231, 0x85590-0x85F70, .CRT$XCU segment 220: headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "frontend/felist.h"
#include "cg1/wstring.h"
#include "core/textbank.h"

enum { MENU_UP = 2, MENU_DOWN = 3, MENU_ACCEPT = 4, MENU_BACK = 6 };

template <class T> static inline T &At(void *base, int offset) { return *(T *)((char *)base + offset); }

static const int kValues[3] = { 4, 6, 8 };       // 0x391CB4

// FUNCTION: 0x00085590
// Idle input of the pick list: accept stores the highlighted entry, back leaves, up/down move.
void C_vt_003ABFE4::Slot0()
{
    if (g_feScreenPhase != 5)
        return;
    CPad *pad = &g_race.input.pads[g_race.input.padOfPlayer[0]];
    if (pad->menu.rep[MENU_ACCEPT].pressed) {
        m_selection = At<CFeListPos>(this, 8).pos;
        g_fe_557A6C = g_race.input.m_b38;
        g_fe_557A68 = 1;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 3;
        PlayFeStartSound();
        return;
    }
    if (pad->menu.rep[MENU_BACK].pressed) {
        g_fe_557A68 = 3;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 4;
        PlayFeBackSound();
        return;
    }
    if (pad->menu.rep[MENU_UP].pressed) {
        unsigned short p = At<CFeListPos>(this, 8).pos;
        if (p) {
            At<CFeListPos>(this, 8).pos = p - 1;
            return;
        }
    }
    if (pad->menu.rep[MENU_DOWN].pressed)
        At<CFeListPos>(this, 8).Next();
}

// FUNCTION: 0x00085700 ?Activate@C_vt_003AC0E0@@ (NONMATCHING this=EBX and everything else match; the game stores the three pointers' bases (lea esi/ebp, mov edi,table) after the phase store, here they are scheduled before the jne; tried: locals before/after SetCurrentScreen, pointer-walk loop, index loop, uninitialised-then-assigned locals)
// Activation (this in EBX; called from the flow state at 0x6B590): formats the three numbers,
// counts the connected pads and opens the title and widgets.
bool C_vt_003AC0E0::Activate()
{
    UTF16 *text;
    UTF16 **ptrs;
    SetCurrentScreen(this);

    text = &At<UTF16>(this, 0x80);
    ptrs = &At<UTF16 *>(this, 0x94);
    for (int i = 0; i < 3; i++) {
        int value = kValues[i];
        UTF16 *dst = text;
        if (value < 0) {
            UTF16 sign = g_minusSign;
            value = -value;
            *dst++ = sign;
        }
        IntToWStr(dst, value, 0, 0);
        *ptrs++ = text;
        text += 3;
    }

    char active = 0;
    CPad *pad = g_race.input.pads;
    for (int n = 4; n != 0; n--, pad++)
        if (pad->device->port != -1)
            active++;
    At<bool>(this, 0xB8) = active > 1;

    At<unsigned short>(this, 0x78) = 2;
    At<unsigned short>(this, 0x7A) = 8;
    At<unsigned short>(this, 0x7C) = 1;
    At<unsigned short>(this, 0x7E) = 5;

    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x14F]);
    Func_85880(0);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x111, 0, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    At<int>(this, 0xB4) = 0;
    return true;
}

// FUNCTION: 0x00085840 ?Slot0@C_vt_003AC0E0@@ (NONMATCHING the game has an 8-aligned EBP frame (push ebp / and esp,-8) and saves ESI+EDI up front; same open R7b case as 0x8CDB0 (a Slot0 with two callees that realigns); tried: aligned locals in the callee stand-ins, aligned caller helpers, dead CVec2 / volatile double local)
// Idle update: state 0 and 1 hand over to their handlers once the screen is up.
void C_vt_003AC0E0::Slot0()
{
    if (g_feScreenPhase != 5)
        return;

    switch (At<int>(this, 0xB4)) {
    case 0:
        Func_85AC0();
        break;
    case 1:
        Func_85DB0();
        break;
    }
}
