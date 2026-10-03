// Front-end screen C_vt_003ABE2C (g_screenMgr+0x30D0): the per-frame update (config/tu_split.csv
// tu 205, 0x7A1C0-0x7A43F, .CRT$XCU segment 196: headers H1 H2 H3 H5 H4 H6). A menu of up to ten
// items like C_vt_003ABE1C (activation 0x7A030 in screens_012).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"

enum { PAD_BUTTON_MENU20 = 20 };        // menu repeat slot 20: pad+0x100

// FUNCTION: 0x0007a1c0  (NONMATCHING: first 90 lines identical (char enabled temp needed for the cmp/setne); RefreshItem width=XMM5 now reproduced (esc3: XmmBusy5 stand-in); the game schedules the Accept/0x3E exit blocks as separate copies with the timer load hoisted; tried: store order, bool/char temps, three exit shapes)
// Re-enables the items that depend on the number of pads when a pad is plugged in or out, then
// handles the menu input while idle.
void C_vt_003ABE2C::Slot1()
{
    char active = 0;
    CPad *pad = g_race.input.pads;
    for (int n = 4; n != 0; n--, pad++)
        if (pad->device->port != -1)
            active++;
    bool single = active <= 1;
    if (single != m_singlePad) {
        m_singlePad = single;
        C_vt_003AB558 &menu = g_widgetMgr.m_w0AC4;
        for (int i = 0; i < m_count; i++) {
            if (m_multiOnly[i]) {
                char enabled;
                if (!m_singlePad && !m_alwaysEnabled[i])
                    enabled = 0;
                else
                    enabled = 1;
                menu.Items()[i].enabled = enabled;
                menu.RefreshItem(i, menu.Selected() == i, menu.Width());
            }
        }
    }

    if (g_feScreenPhase != 5)
        return;

    CPad *pads[kNumPads];
    g_race.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        CPad *p = pads[i];
        if (p && p->menu.rep[PAD_BUTTON_MENU20].pressed) {
            g_fe_557A68 = 0x3E;
            g_feFlag_55927F = false;
            g_feScreenTimer = g_fe_557838;
            g_feScreenPhase = 3;
            PlayFeStartSound();
            return;
        }
    }

    if (g_race.input.MenuAccept(0)) {
        int pos = m_list.pos;
        if (!m_items[pos].enabled && (!m_singlePad || !m_multiOnly[pos])) {
            m_cursor = pos;
            g_fe_557A6C = g_race.input.m_b38;
            g_fe_557A68 = 0;
            g_feFlag_55927F = false;
            g_feScreenTimer = g_fe_557838;
            g_feScreenPhase = 3;
            PlayFeStartSound();
        }
        return;
    }
    if (g_race.input.MenuBack(0)) {
        g_fe_557A68 = 3;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 4;
        PlayFeBackSound();
        return;
    }
    if (g_race.input.MenuUp(0) && m_list.pos != 0) {
        m_list.pos--;
        return;
    }
    if (g_race.input.MenuDown(0))
        m_list.Next();
}
