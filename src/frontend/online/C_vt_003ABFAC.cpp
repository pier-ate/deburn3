// Online screen C_vt_003ABFAC (config/tu_split.csv tu 246, 0x90FC0-0x92160, .CRT$XCU segment 235:
// headers H1 H2 H3 H5 H4 H6 H7).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/online/screens_C_vt_003ABFAC.h"

// FUNCTION: 0x00092140 ?CloseCursor@COnlineScreen3ABFAC@@
// Called by Slot0 (this in EBP) and the flow state 0x6CC60 (this = g_screenMgr+0x...).
void COnlineScreen3ABFAC::CloseCursor()
{
    if (m_state == 1) {
        m_state = 0;
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
    }
}
