// Menu-flow helpers (config/tu_split.csv tu 124, 0x64500-0x66310, .CRT$XCU segment 117:
// headers H1 H2 H3 H5 H4 H6 H7). Only the leading helpers are decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/flow.h"
#include "frontend/screens_026.h"
#include "frontend/flowscreens.h"       // g_fe_463CE5, g_fe_463D50, g_fe_463C98
#include "frontend/loadscreen.h"        // g_frontEndRequest
#include "frontend/online/screens_C_vt_003ABECC.h"      // g_vehicleUnlocked
#include "game/eventrequest.h"
#include "game/savegame.h"
#include <string.h>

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

// The state's own fields (C_vt_003AC15C keeps them as padding behind CState): a three-way mode and
// the step counter of each mode.
struct CFlowAwardView
{
    char pad00[0x18];
    int  m_mode;                        // +0x18 which step machine runs: 0 = A, 1 = B, 2 = C
    int  m_stepA;                       // +0x1C
    int  m_stepB;                       // +0x20
    int  m_stepC;                       // +0x24
    int  m_28;                          // +0x28
    char m_2c;                          // +0x2C
    bool m_2d;                          // +0x2D
    bool m_2e;                          // +0x2E the screens finished
};

// Flags and tables the state polls (not yet in a header).
extern bool g_fe_463CE8;                // 0x00463CE8
extern bool g_fe_463CE9;                // 0x00463CE9
extern bool g_fe_464015;                // 0x00464015
extern bool g_fe_4A1D44;                // 0x004A1D44
extern bool g_profileCopyB[0x58 * 4 + 2];   // 0x0044D4B8 the copy of the unlocked tables
extern char g_raceSetupPlayer;          // 0x004D426B

// The three step machines (not decompiled yet; each realigns the stack to 16).
void __stdcall FlowStepA(C_vt_003AC15C *state);     // 0x64BD0 (switch on m_stepA)
void __stdcall FlowStepB(C_vt_003AC15C *state);     // 0x655A0 (switch on m_stepB)
void __stdcall FlowStepC(C_vt_003AC15C *state);     // 0x65BF0 (switch on m_stepC)

// FUNCTION: 0x000649e0 ?OnMessage@C_vt_003AC15C@@UAEXHHHH@Z (NONMATCHING all code matches except block layout: the game keeps the shared FlowRequestState(this) tail right after the NOTIFY arm (the ENTER arm's !g_fe_463CE5 test jumps back to it), we merge the two calls into the last copy at the end of the ENTER arm; tried: case order swapped, goto label in the NOTIFY copy, trailing call after the switch (moves this to ESI), dispatch if-chain vs switch)
// The race-award flow state (g_menuFlow+0x260). Entering it (from the awards, +0x948, or from any
// other state) picks which step machine runs; a finished one applies the profile and moves on.
void C_vt_003AC15C::OnMessage(int msg, int a, int b, int c)
{
    CFlowAwardView *s = (CFlowAwardView *)this;
    switch (msg) {
    case STATEMSG_ENTER:
        if (b == (int)&g_menuFlow + 0x948) {
            if (g_fe_464015) {
                g_menuFlow.SetState(kState_0C0, 0);
                return;
            }
            s->m_2d = true;
        } else {
            s->m_2d = false;
        }
        g_fe_464015 = true;
        if (!g_fe_463CE5) {
            FlowRequestState((CFlowCtx2D *)this);
            return;
        }
        if (g_fe_463D50 || g_fe_463CE9)
            s->m_mode = 2;
        else if ((g_fe_463C98 & 8) || g_fe_463CE8)
            s->m_mode = 0;
        else
            s->m_mode = 1;
        s->m_stepA = 0;
        s->m_stepB = 0;
        s->m_stepC = 0;
        s->m_28 = -1;
        s->m_2c = 0;
        s->m_2e = 0;
        switch (s->m_mode) {
        case 2:
            FlowStepC(this);
            break;
        case 1:
            FlowStepB(this);
            break;
        default:
            FlowStepA(this);
            break;
        }
        break;

    case STATEMSG_NOTIFY:
        switch (b) {
        case 0:
        case 2:
            switch (s->m_mode) {
            case 2:
                FlowStepC(this);
                if (!s->m_2e)
                    return;
                if (g_fe_463CE8) {
                    s->m_28 = -1;
                    s->m_2c = 0;
                    s->m_2e = 0;
                    s->m_mode = 0;
                    FlowStepA(this);
                }
                break;
            case 1:
                FlowStepB(this);
                break;
            default:
                FlowStepA(this);
                break;
            }
            if (s->m_2e) {
                ApplyProfile(g_profile);
                bool hud = g_fe_4A1D44;
                memcpy(g_profileCopyB, g_vehicleUnlocked, 0x162);
                g_fe_463D4B = false;
                if (hud) {
                    g_fe_4A1D44 = false;
                    g_menuFlow.SetState(kState_3B0, 0);
                    return;
                }
                ApplyProfile(g_profile);
                if (g_raceSetupPlayer > 0)
                    g_eventRequest.Start();
                else
                    FlowRequestState((CFlowCtx2D *)this);
            }
            break;
        }
        break;
    }
}
