// Menu-flow helpers (config/tu_split.csv tu 124, 0x64500-0x66310, .CRT$XCU segment 117:
// headers H1 H2 H3 H5 H4 H6 H7). Only the leading helpers are decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/flow.h"
#include "frontend/screens_026.h"

// Bytes of g_frontEndRequest the flow helpers poll (+0xD0, +0xD3; not yet in CFrontEndRequest).
// MERGE ITEM: members of CFrontEndRequest (include/frontend/loadscreen.h).
extern bool g_fe_463D48;                // 0x00463D48
extern bool g_fe_463D4B;                // 0x00463D4B

// The object at 0x64920's EAX (flag at +0x2D); the type is not known yet.
struct CFlowCtx2D
{
    char pad00[0x2D];
    bool m_2d;                          // +0x2D
};

// FUNCTION: 0x00064500
// Picks the next menu-flow state from the request flags.
void FlowPickNext()
{
    if (g_fe_463D48) {
        g_menuFlow.SetState(kState_260, 0);
    } else if (g_fe_463D4E) {
        g_menuFlow.SetState(kState_630, 0);
    } else if (!g_fe_463D4D && !g_fe_463D51 && !g_fe_463D4F) {
        g_menuFlow.SetState(kState_260, 0);
    } else {
        g_menuFlow.SetState(kState_100, 0x3D);
    }
}

// FUNCTION: 0x00064920
void FlowRequestState(CFlowCtx2D *ctx)
{
    if (ctx->m_2d) {
        g_menuFlow.SetState(kState_0C0, 0);
        return;
    }
    if (g_fe_463D48) {
        g_menuFlow.SetState(kState_1A8, 0);
        return;
    }
    if (g_fe_463D4E) {
        g_fe_463D4B = false;
        g_menuFlow.SetState(kState_928, 0);
        return;
    }
    if (!g_fe_463D4D && !g_fe_463D51 && !g_fe_463D4F) {
        g_menuFlow.SetState(kState_0E0, 0x3D);
        return;
    }
    g_menuFlow.SetState(kState_100, 0x3D);
}
