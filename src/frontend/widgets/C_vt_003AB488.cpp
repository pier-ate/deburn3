// Front-end widget C_vt_003AB488 (config/tu_split.csv tu 282, 0xB5770-0xB5D80, .CRT$XCU segment
// 267: headers H1 H2 H3 H5 H4 H6). (W4D)
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/widgetmgr.h"

// FUNCTION: 0x000b5a40 (NONMATCHING the game's frame is `push ebp; and esp,-8; push ecx` because the callee 0xB7E60 has an 8-aligned frame without `and esp`, so Slot0 realigns and pads; the loop body and registers are identical; needs the real 0xB7E60 (widgets_002) in the harness; tried: a CVec2 local and two aligned callers in the stand-in)
// Slot 0: update the tally and advance the clock of every row sprite.
void C_vt_003AB488::Slot0(int arg)
{
    float dt = *(float *)&arg;
    m_tally.Update(dt);
    for (int row = 0; row < 2; row++) {
        for (int i = 0; i < 5; i++) {
            CFeSprite *spr = m_rows[row][i];
            if (spr)
                spr->time += dt;
        }
    }
}
