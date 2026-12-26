// Menu-flow state C_vt_003AC124 (g_menuFlow+0x1C8) (config/tu_split.csv tu 127,
// 0x66B70-0x66BFE, .CRT$XCU segment 120: headers H1 H2 H3 H5 H4 H6 H7).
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
#include "frontend/femode.h"

// 0x722C0 is C_vt_003AC054::Open (screenmgr.h), called directly (esc54: was OpenPauseMenu, an alias).

// FUNCTION: 0x00066b70
// The in-game pause/results menu state: shows screen C_vt_003AC054 (g_screenMgr+0xC0C) and
// forwards its "quit" result to the game mode.
void C_vt_003AC124::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case STATEMSG_LEAVE:
        if (g_game.feLocalPlayer != -1)
            g_game.fe2E1E4 = 0;
        break;

    case STATEMSG_ENTER: {
        CB3GameMode *mode = FeCurrentMode();
        if (!g_fe_5A3759 && !mode->CanRestart())
            g_screenMgr.m_s0C0C.Open(false, true);
        else {
            bool canRestart = mode->CanRestart();
            g_screenMgr.m_s0C0C.Open(canRestart, false);
        }
        break;
    }

    case STATEMSG_NOTIFY:
        switch (b) {
        case 2:
            FeCurrentMode()->OnQuit();
            break;
        }
        break;
    }
}
