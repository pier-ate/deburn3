// Front-end exit helper (config/tu_split.csv tu 180, 0x72480-0x72500, .CRT$XCU segment 173:
// headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/fescreen.h"

// FUNCTION: 0x00072480
// Called from the game-mode code at 0x2A5C2: leave once the current screen is idle (phase 5).
void FeExitScreenWhenIdle()
{
    if (g_feFade.m_phase == 5)
        BeginScreenExit(true);
}
