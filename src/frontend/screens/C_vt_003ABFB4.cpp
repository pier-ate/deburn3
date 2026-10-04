// Front-end screen C_vt_003ABFB4 (config/tu_split.csv tu 219, 0x809D0-0x80DE0, no .CRT$XCU
// segment; g_screenMgr+0xFF8): a menu with a < name > selector (the C_vt_003AB568 widget at
// g_widgetMgr+0x6EF0) that cycles through tracks or vehicles, and a list widget (+0x5B58) that is
// rebuilt for the shown entry.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "game/raceobj.h"
#include "audio/sfxplayer.h"
#include "frontend/online/screens_C_vt_003ABF04.h"      // RawAt

// FUNCTION: 0x000809d0 ?Slot0@C_vt_003ABFB4@@UAEXXZ
// Per-frame update (phase 5 only): back leaves, left/right step the selector and rebuild the list
// for the screen's mode (+0x04), up/down move the list's highlight.
void C_vt_003ABFB4::Slot0()
{
    if (g_feScreenPhase != 5)
        return;
    CgsID id;
    if (g_race.input.MenuBack(0)) {
        g_fe_557A68 = 3;
        g_feScreenPhase = 3;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        if (!g_sfx.m_started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
        }
        return;
    }
    if (g_race.input.MenuLeft(0)) {
        if (g_widgetMgr.m_w5B58.m_active)
            g_widgetMgr.m_w5B58.Release();
        if (--g_widgetMgr.m_w6EF0.m_index < 0)
            g_widgetMgr.m_w6EF0.m_index = g_widgetMgr.m_w6EF0.m_count - 1;
        id = g_widgetMgr.m_w6EF0.Refresh();
    } else if (g_race.input.MenuRight(0)) {
        if (g_widgetMgr.m_w5B58.m_active)
            g_widgetMgr.m_w5B58.Release();
        id = g_widgetMgr.m_w6EF0.Next();
    } else {
        if (g_race.input.MenuUp(0)) {
            g_widgetMgr.m_w5B58.SelectPrev();
            return;
        }
        if (g_race.input.MenuDown(0))
            g_widgetMgr.m_w5B58.SelectNext();
        return;
    }
    switch (RawAt<int>(this, 4)) {
    case 2:
        g_widgetMgr.m_w5B58.Setup(2, (int)id, (int)(id >> 32), RawAt<int>(&g_widgetMgr.m_w5B58, 0x64), 0, 0);
        break;
    case 1:
        g_widgetMgr.m_w5B58.Setup(1, (int)id, (int)(id >> 32), RawAt<int>(&g_widgetMgr.m_w5B58, 0x64), 0, 0);
        break;
    case 0:
        g_widgetMgr.m_w5B58.Setup(0, (int)id, (int)(id >> 32), RawAt<int>(&g_widgetMgr.m_w5B58, 0x64), 0, 0);
        break;
    }
}
