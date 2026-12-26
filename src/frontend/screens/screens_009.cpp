// Menu screen C_vt_003ABE1C activation (config/tu_split.csv tu 195, 0x765E0-0x76740,
// .CRT$XCU segment 188: headers H1 H2 H3 H5 H4 H6).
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

// The file's own constants, in the game's order: the tables and texts further down, or none (row 201 of config/xcu/header_profiles.csv).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants201(float r) { return r * krPopupWidth; }
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "frontend/fescreen.h"

// FUNCTION: 0x000765e0
// Activates this menu screen: counts connected pads, builds the item list (enabled flags and texts), then sets up the list widget, title and refreshes the screen widgets.
// Called (this in EAX) by the flow states after they set m_cursor (e.g. 0x6A0A0).
bool C_vt_003ABE1C::Activate()
{
    SetCurrentScreen(this);
    char connectedPads = 0;
    CPad *pad = g_game.input.pads;
    for (int padsLeft = 4; padsLeft != 0; padsLeft--, pad++)
        if (pad->device->port != -1)
            connectedPads++;
    m_singlePad = connectedPads <= 1;
    for (int i = 0; i < m_count; i++) {
        bool enabled = ((m_singlePad && m_multiOnly[i]) || m_alwaysEnabled[i]) ? true : false;
        CMenuItem *item = &m_items[i];
        item->text = g_textBank->strings[m_textIds[i]];
        item->enabled = enabled;
        item->highlight = false;
    }
    int itemCount = m_count;
    unsigned short cursor = (unsigned short)m_cursor;
    CFeListPos *list = &m_list;
    list->pos = cursor;
    list->count = itemCount;
    g_widgetMgr.m_w0AC4.Setup(84.0f, 240.0f, 30.0f, 40.0f, list, m_items, false, kScreenWidth, false);
    g_widgetMgr.m_w0A98.SetText(0xe, g_textBank->strings[m_titleId]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x105, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    return true;
}

// ---- cheats.cpp until q2x (tools/filemerge.py) ----
// FUNCTION: 0x00076740 ?Slot0@C_vt_003ABE1C@@UAEXXZ
// (from the Ghidra pseudo-C (mvploop10); the shape of C_vt_003ABE2C::Slot1 0x7A1C0 without its pad-20 exit)
// Slot 0, the per-frame update: re-enables the multi-pad items when the pad count changes, then in phase 5
// handles accept (leave forward with m_cursor = the item; `enabled` is really a disabled flag), back and
// up/down.
void C_vt_003ABE1C::Slot0()
{
    char active = 0;
    CPad *pad = g_game.input.pads;
    for (short n = 4; n != 0; n--, pad++) {
        if (pad->device->port != -1)
            active++;
    }
    bool single = active <= 1;
    if (single != m_singlePad) {
        m_singlePad = single;
        for (int i = 0; i < m_count; i++) {
            if (m_multiOnly[i]) {
                char en = (m_singlePad || m_alwaysEnabled[i]) ? true : false;
                g_widgetMgr.m_w0AC4.Items()[i].enabled = en != 0;
                g_widgetMgr.m_w0AC4.RefreshItem(i, g_widgetMgr.m_w0AC4.Selected() == i, g_widgetMgr.m_w0AC4.Width());
            }
        }
    }
    if (g_feFade.m_phase != 5)
        return;
    CPad *pads[kNumPads];
    g_game.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        if (pads[i] && pads[i]->menu.rep[4].pressed) {
            g_game.input.m_b38 = i;
            int pos = m_list.pos;
            if (m_items[pos].enabled)
                return;
            if (m_singlePad && m_multiOnly[pos])
                return;
            m_cursor = pos;
            g_feFade.m_pad = g_game.input.m_b38;
            g_feFade.m_result = 0;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 3;
            PlayFeStartSound();
            return;
        }
    }
    if (g_game.input.MenuBack(0)) {
        g_feFade.m_result = 3;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 4;
        PlayFeBackSound();
        return;
    }
    if (g_game.input.MenuUp(0) && m_list.pos != 0) {
        m_list.pos--;
        return;
    }
    if (g_game.input.MenuDown(0) && m_list.pos + 1 < m_list.count)
        m_list.pos++;
}

// Slot 1 is NullFunction (0x20CD0) in the vtable.
void C_vt_003ABE1C::Slot1()
{
}
