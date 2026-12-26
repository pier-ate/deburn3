// Menu-flow state C_vt_003AC138 (g_menuFlow+0x318) (config/tu_split.csv tu 145, 0x692B0-0x69460,
// .CRT$XCU segment 138: headers H1 H2 H3 H5 H4 H6 H7). The extras menu: a list screen, and a
// sub-screen / movie for the chosen entry; m_phase says which one is open.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "core/consts/highlightfade.h"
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

// FUNCTION: 0x00069340
// A result from the list: "accept" opens the entry's screen, "back" returns to state +0x138.
// One shared `m_phase = 1` after the switch: `this` is used once after a call, so it stays in its
// stack slot; the compiler tail-duplicates the store into each case.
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
        break;
    case 1:
        ExtrasCredits().Show();
        break;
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

// FUNCTION: 0x000693f0
// (esc5: the push ecx pad is R7b alignment mode, already reproduced by the W4A stand-ins; the game's `sub/je` tests are a switch with case 3 first)
void C_vt_003AC138::ResultSub(int b)
{
    switch (b) {
    case 3:
        ExtrasList().Close();
        m_phase = 0;
        return;
    case 0:
    case 2:
        if (ExtrasList().m_cursor == 0) {
            MovieScreen().Play(ExtrasSlide().m_movie, 1, 1);
            m_phase = 2;
        }
        break;
    }
}

// FUNCTION: 0x00069440
// (esc5: `cmp eax,3; jg` is `b <= 3`; the push ecx pad is R7b alignment mode)
void C_vt_003AC138::ResultMovie(int b)
{
    if (b == 0 || (b > 1 && b <= 3)) {
        m_phase = 0;
        ResultMenu(0);
    }
}
