// Front-end screen C_vt_003AC014 (config/tu_split.csv tu 199, 0x778D0-0x77DC0, .CRT$XCU segment 191:
// headers H1 H2 H3 H5 H4 H6). Not yet decompiled here: Activate (0x778D0), 0x77BC0.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/flow.h"
#include "game/eventrequest.h"
#include "game/raceobj.h"
#include "core/conv.h"

void __stdcall RenderLoadingFrame(float t);         // 0x0002F650 (radialblur.cpp; ret 4)
void Func_77BC0();                                  // 0x00077BC0 (this TU, not yet decompiled)

// FUNCTION: 0x00077b20
// Per-frame update: applies waiting car slots, draws the loading frame, frees the entry widget.
void C_vt_003AC014::Slot0()
{
    CONV_STACK_THIS();
    if (g_feFlag_55927C) {
        if (g_carSlots.Func_62EE0()) {
            g_feFlag_55927C = false;
            Func_77BC0();
        }
    }
    if (g_fe_463AF0 == 0) {
        int count = *(int *)((char *)&g_race + 0x2D0A0);
        float f = (float)count * 0.142857f;
        f = f * 0.2f;
        f = f + 0.8f;
        if (f > 1.0f)
            f = 1.0f;
        RenderLoadingFrame(f);
    }
    if (g_widgetMgr.m_w5E20.m_active)
        g_widgetMgr.m_w5E20.Reset();
}
