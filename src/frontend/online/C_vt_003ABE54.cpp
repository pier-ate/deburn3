// The on-screen keyboard screen C_vt_003ABE54 (config/tu_split.csv tu 253, 0x98050-0x98E80,
// .CRT$XCU segment 241: headers H1 H2 H3 H5 H4 H6 H7).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/online/screens_C_vt_003ABE54.h"

// FUNCTION: 0x00098b70 ?ClearResult@COnlineScreen3ABE54@@
void COnlineScreen3ABE54::ClearResult()
{
    m_e0 = 0;
    g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
}

// FUNCTION: 0x00098b90 ?PollConfirm@COnlineScreen3ABE54@@
void COnlineScreen3ABE54::PollConfirm()
{
    if (g_widgetMgr.m_w0E70.Poll(0, true) == 0) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        m_e0 = 0;
    }
}

// FUNCTION: 0x00098370 ?Slot0@COnlineScreen3ABE54@@ (NONMATCHING game keeps push ebp/and esp,-8 with this in EBX and 988D0 this=EBX; our build has neither the frame nor EBX (988D0 stand-in homes this in EDI/ECX/stack); tried: aligned frames in callees, CScreen* call, dead CVec2 local, asm clobbers of ESI/EDI, 3-4 live locals); tried: aligned frames in HarnessEntry/callees, dead CVec2 local, asm xor esi/edi clobber, 3-4 live locals)
void COnlineScreen3ABE54::Slot0()
{
    if (g_feScreenPhase == 5) {
        switch (m_e0) {
        case 0:
            Func_983E0();
            break;
        case 1:
        case 2:
            Func_98680();
            break;
        case 3:
        case 4:
            Func_988D0();
            break;
        case 5:
            PollConfirm();
            break;
        }
    }
}
