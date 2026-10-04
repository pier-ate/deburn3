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

// FUNCTION: 0x000b95b0 (NONMATCHING only the scheduling of `mov dl,1`: orig emits it after the 0x65 byte store, we hoist it above the 0x20 store; tried: chained bool assign, char/unsigned char stores, a local `one`)
// Registers the widget (6 layers) and clears its state; the layout is still raw offsets.
void C_vt_003AB478::Init()
{
    Register(6);
    Raw<int>(0x20) = 0;
    Raw<int>(0x4C) = 0;
    Raw<int>(0x50) = 0;
    Raw<int>(0x54) = 0;
    Raw<int>(0x58) = 0;
    Raw<bool>(0x65) = false;
    Raw<bool>(0x66) = Raw<bool>(0x67) = true;
    Raw<int>(0x24) = 0;
    Raw<int>(0x38) = 0;
    Raw<int>(0x28) = 0;
    Raw<int>(0x3C) = 0;
    Raw<int>(0x2C) = 0;
    Raw<int>(0x40) = 0;
    Raw<int>(0x30) = 0;
    Raw<int>(0x44) = 0;
    Raw<int>(0x34) = 0;
    Raw<int>(0x48) = 0;
}
