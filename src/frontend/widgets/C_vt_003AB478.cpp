// Front-end widget C_vt_003AB478 (config/tu_split.csv tu 284, 0xB8850-0xB9620, .CRT$XCU segment
// 269: headers H1 H2 H3 H5 H4 H6). Only slot 0 is decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/C_vt_003AB478.h"
#include "frontend/femisc.h"

// FUNCTION: 0x000b89e0
// Slot 0: advance the timer and re-lay out in mode 7, or while 0x4D4244 is 0x17.
// The I11 slot 0 argument is a float frame time (CFeWidget declares it int; merge item).
void C_vt_003AB478::Slot0(int arg)
{
    if (m_mode == 7 || g_fe_4D4244 == 0x17) {
        m_time += *(float *)&arg;
        Layout();
    }
}
