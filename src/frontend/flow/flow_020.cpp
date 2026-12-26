// CScreen::MakeCurrent (config/tu_split.csv tu 173, 0x6FC90-0x6FCE2, .CRT$XCU segment 166:
// headers H1 H2 H3 H5 H4 H6 H7).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/screenmgr.h"

// FUNCTION: 0x0006fc90
// Callers 0x85F86 and 0x8790F (screens' activation, this pushed from EBX).
bool CScreen::MakeCurrent(bool instant)
{
    if (g_feFade.m_screen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFade.m_19fd = false;
    }
    g_feFade.m_screen = this;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = instant ? 0 : 2;
    return true;
}
