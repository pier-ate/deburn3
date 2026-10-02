// The Xbox Live sign-in / account screen C_vt_003ABE34 (config/tu_split.csv tu 274,
// 0xB2FA0-0xB4650 (the first 0x10 bytes are the tail of 0xB2E50), .CRT$XCU segment 259: headers
// H1 H2 H3 H5 H4 H6 H7).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/online/screens_C_vt_003ABE34.h"

// FUNCTION: 0x000b2fb0 ?OnlineMessageGroup@@
int OnlineMessageGroup(unsigned kind)
{
    switch (kind) {
    case 0:
        return 0;
    case 1:
        return 1;
    case 3:
        return 3;
    case 4:
        return 4;
    case 5:
        return 5;
    case 6:
        return 6;
    case 7:
        return 8;
    case 8:
        return 9;
    default:
        return 2;
    }
}

// FUNCTION: 0x000b4520 ?OnlineShowBackPrompt@@ (NONMATCHING: the game reserves an unused 4-byte frame slot (push ecx / pop ecx) and hoists the m_active load above the prologue pushes; same unexplained slot as 0x98B70; tried: plain shape only)
void OnlineShowBackPrompt()
{
    if (g_widgetMgr.m_w0E70.m_active)
        g_widgetMgr.m_w0E70.Func_CCC90();
    FeSetPrompt(7, g_textBank->strings[0x86], 5, false);
}
