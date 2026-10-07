// Front-end screen C_vt_003ABE1C (g_screenMgr+0x214; config/tu_split.csv 0x76740-0x769F0, provisional name
// "cheats"): a menu of up to ten items, e.g. the SINGLE EVENT mode pick (C_vt_003AC1F0::ResetPick fills it).
// Activation 0x765E0 lives elsewhere; 0x769F0 (the second function of the range) is not decompiled yet.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"

#ifdef B3_MVP   // MVP draft: not tried in a harness
// FUNCTION: 0x00076740 (NONMATCHING MVP draft from the Ghidra pseudo-C (mvploop10); the shape of
// C_vt_003ABE2C::Slot1 0x7A1C0 without its pad-20 exit)
// Slot 0, the per-frame update: re-enables the multi-pad items when the pad count changes, then in phase 5
// handles accept (leave forward with m_cursor = the item; `enabled` is really a disabled flag), back and
// up/down.
void C_vt_003ABE1C::Slot0()
{
    char active = 0;
    CPad *pad = g_race.input.pads;
    for (short n = 4; n != 0; n--, pad++) {
        if (pad->device->port != -1)
            active++;
    }
    bool single = active <= 1;
    if (single != m_singlePad) {
        m_singlePad = single;
        for (int i = 0; i < m_count; i++) {
            if (m_multiOnly[i]) {
                g_widgetMgr.m_w0AC4.Items()[i].enabled = (m_singlePad || m_alwaysEnabled[i]) ? 1 : 0;
                g_widgetMgr.m_w0AC4.RefreshItem(i, g_widgetMgr.m_w0AC4.Selected() == i, g_widgetMgr.m_w0AC4.Width());
            }
        }
    }
    if (g_feScreenPhase != 5)
        return;
    CPad *pads[kNumPads];
    g_race.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        if (pads[i] && pads[i]->menu.rep[4].pressed) {
            int pos = m_list.pos;
            g_race.input.m_b38 = i;
            if (m_items[pos].enabled)
                return;
            if (m_singlePad && m_multiOnly[pos])
                return;
            m_cursor = pos;
            g_fe_557A6C = g_race.input.m_b38;
            g_fe_557A68 = 0;
            g_feFlag_55927F = false;
            g_feScreenTimer = g_fe_557838;
            g_feScreenPhase = 3;
            PlayFeStartSound();
            return;
        }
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
    if (g_race.input.MenuDown(0) && m_list.pos + 1 < m_list.count)
        m_list.pos++;
}

// Slot 1 is NullFunction (0x20CD0) in the vtable.
void C_vt_003ABE1C::Slot1()
{
}
#endif // B3_MVP
