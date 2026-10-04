// Name-entry screen C_vt_003ABFDC (g_screenMgr+0x3194), part 1 (config/tu_split.csv tu 207,
// 0x7A6C0-0x7ADEF, .CRT$XCU segment 197: headers H1 H2 H3 H5 H4 H6). The text typed on the
// on-screen keyboard (widget g_widgetMgr+0xF40) lives in the buffer at 0x553F44. Not yet
// decompiled: Slot0 (0x7A6C0, 1220 bytes), 0x7AC40 (C_vt_003AC05C::Activate) and 0x7AD30.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "cg1/wstring.h"
#include "core/textbank.h"
#include "game/savegame.h"

extern const unsigned short *g_fe_553F44;       // 0x00553F44 the text being typed (UTF-16)

enum { NAME_CAPACITY = 9 };

// FUNCTION: 0x0007ab90  (NONMATCHING: layout identical up to the cdecl WStrNCpy calls; the game pops the call's 4 bytes once after the join (add esp,4 after the arms), we pop in each arm; tried: item assigned before/after the call, shared body with one branch)
// Copies the typed text (when there is any) into the field being edited and hides the keyboard.
void C_vt_003ABFDC::StoreName()
{
    if (m_keyboard != 1)
        return;

    int item;
    switch (m_field) {
    case 0: {
        int length = 0;
        while (g_fe_553F44[length] != 0)
            length++;
        if (length <= 0)
            return;
        WStrNCpy(m_name0, g_fe_553F44, NAME_CAPACITY);
        item = 0;
        break;
    }
    case 1: {
        int length = 0;
        while (g_fe_553F44[length] != 0)
            length++;
        if (length <= 0)
            return;
        WStrNCpy(m_name1, g_fe_553F44, NAME_CAPACITY);
        item = 1;
        break;
    }
    default:
        return;
    }
    g_widgetMgr.m_w0B9C.SetItemOn(item, false);
    m_keyboard = 0;
    g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
}

// FUNCTION: 0x0007ac20
void C_vt_003ABFDC::HideKeyboard()
{
    if (m_keyboard == 1) {
        m_keyboard = 0;
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
    }
}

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
    g_widgetMgr.m_w0D80.Func_D4700(0x109, 0, 3);
    return true;
}

// FUNCTION: 0x0007ad30 (NONMATCHING the game keeps the constant 1 in EBX (push ebx, mov [..],ebx, mov [g_sfx+0x11],bl) and this=EDI throughout; we push the immediates; tried: switch, if-chain, inline sfx cue, D1660 stand-in this=ESI/EDI)
// Slot 0: once the message box answers (phase 5), leaves the screen and plays the start cue.
void C_vt_003AC05C::Slot0()
{
    if (g_feScreenPhase != 5)
        return;
    switch (g_widgetMgr.m_w68F0.Func_D1660(0, 1)) {
    case 0:
        g_fe_557A6C = g_race.input.m_b38;
        g_options.pad3F = 0;
        break;
    case 1:
    case 12:
        g_fe_557A6C = g_race.input.m_b38;
        break;
    default:
        return;
    }
    g_fe_557A68 = 1;
    g_feFlag_55927F = false;
    g_feScreenTimer = g_fe_557838;
    g_feScreenPhase = 3;
    PlayFeStartSound();
}
