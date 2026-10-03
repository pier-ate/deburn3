// An online settings screen C_vt_003ABF9C (config/tu_split.csv tu 272, 0xB0460-0xB2520, .CRT$XCU
// segment 257: headers H1 H2 H3 H5 H4 H6 H7).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/online/screens_C_vt_003ABF9C.h"
#include "net/netsession_min.h"

// FUNCTION: 0x000b2350 ?ShowResultPrompt@COnlineScreen3ABF9C@@ (NONMATCHING: annotated as matching but the harness differs (drift check 2026-10-04; never matched at its last edit, tools/driftbisect.py))
void COnlineScreen3ABF9C::ShowResultPrompt(int second)
{
    m_phase = 5;
    g_netSession.m_lobby.m_failed = false;
    g_netSession.m_lobby.m_busy = false;
    g_netSession.m_lobby.m_aborted = true;
    if (g_widgetMgr.m_w0E70.m_active)
        g_widgetMgr.m_w0E70.Func_CCC90();
    const unsigned short *text;
    if (second == 0)
        text = g_textBank->strings[0x4D9];
    else
        text = g_textBank->strings[0x4DA];
    FeSetPrompt(2, text, 0, false);
}
