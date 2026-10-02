// Menu-flow state C_vt_003AC138 (g_menuFlow+0x318) (config/tu_split.csv tu 145, 0x692B0-0x69460,
// .CRT$XCU segment 138: headers H1 H2 H3 H5 H4 H6 H7). The extras menu: a list screen, and a
// sub-screen / movie for the chosen entry; m_phase says which one is open.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/flow.h"
#include "frontend/flowscreens.h"
#include "core/conv.h"

// FUNCTION: 0x000692b0
// The `push ebp; and esp,-8; push ecx` frame comes from the callees: 0x813B0 and 0x81090 reach a
// function with an 8-aligned local (harness/frontend/flow/w4a_align.h).
void C_vt_003AC138::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_INIT:
        ExtrasList().m_cursor = 0;
        break;

    case FLOW_MSG_ENTER:
        ExtrasList().Close();
        m_phase = 0;
        break;

    case FLOW_MSG_RESULT:
        switch (m_phase) {
        case 0:
            ResultMenu(b);
            return;
        case 1:
            ResultSub(b);
            return;
        case 2:
            ResultMovie(b);
            return;
        }
        break;
    }
}

// FUNCTION: 0x00069340  (NONMATCHING: the game keeps `this` only in its stack slot, with a spare `push ecx` pad for stack alignment, and reloads it per path; here `this` is loaded into ESI at entry even with CONV_STACK_THIS)
// A result from the list: "accept" opens the entry's screen, "back" returns to state +0x138.
void C_vt_003AC138::ResultMenu(int b)
{
    CONV_STACK_THIS();                  // the game keeps `this` in its stack slot
    if (b != 0) {
        if (b != 3)
            return;
        g_menuFlow.SetState(kState_138, 0);
        return;
    }
    switch (ExtrasList().m_cursor) {
    case 0:
        ExtrasSlide().Show();
        m_phase = 1;
        return;
    case 1:
        ExtrasCredits().Show();
        m_phase = 1;
        return;
    case 2:
        ExtrasMode().Show(2);
        break;
    case 3:
        ExtrasMode().Show(1);
        break;
    case 4:
        ExtrasMode().Show(0);
        break;
    }
    m_phase = 1;
}

// FUNCTION: 0x000693f0  (NONMATCHING: the game pads the frame with `push ecx`/`pop ecx` (callee chain needs an aligned stack) and tests the result with sub/je; here no pad)
void C_vt_003AC138::ResultSub(int b)
{
    if (b == 0 || b == 2) {
        if (ExtrasList().m_cursor == 0) {
            MovieScreen().Play(ExtrasSlide().m_movie, 1, 1);
            m_phase = 2;
        }
    } else if (b == 3) {
        ExtrasList().Close();
        m_phase = 0;
        return;
    }
}

// FUNCTION: 0x00069440  (NONMATCHING: the game calls 0x69340 with this on the stack inside a push ecx pad; here it is a tail jump)
void C_vt_003AC138::ResultMovie(int b)
{
    if (b == 0 || (b > 1 && b < 4)) {
        m_phase = 0;
        ResultMenu(0);
    }
}
