// CMenuFlow::EnterFromGame (config/tu_split.csv tu 123, 0x64490-0x644F7, .CRT$XCU segment 116:
// headers H1 H2 H3 H5 H4 H6 H7).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/flow.h"

// FUNCTION: 0x00064490
// Called by the race object (0x16A6B) when control comes back to the front end. Unless the
// front-end loader is the current task, picks the menu state to start in.
void CMenuFlow::EnterFromGame()
{
    if (g_game.current == (CLink *)&g_frontEnd)
        return;

    if (g_noFrontEndReturn) {
        if (g_fe_463AF0 == 3) {
            if (g_game.IsShowingReplay())
                SetState(kState_240, 0);
            else
                SetState(kState_228, 0);
        }
    } else
        SetState(kState_030, 0);
}
