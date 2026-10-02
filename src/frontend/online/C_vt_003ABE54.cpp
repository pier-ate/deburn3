// The on-screen keyboard screen C_vt_003ABE54 (config/tu_split.csv tu 253, 0x98050-0x98E80,
// .CRT$XCU segment 241: headers H1 H2 H3 H5 H4 H6 H7).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/online/screens_C_vt_003ABE54.h"

// FUNCTION: 0x00098b70 ?ClearResult@COnlineScreen3ABE54@@ (NONMATCHING: the game has an unused 4-byte frame slot (push ecx / pop ecx) that ours lacks; tried: unused volatile / address-taken locals)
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
