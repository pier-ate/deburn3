// Front-end exit helper (config/tu_split.csv tu 188, 0x73C60-0x73CD7, .CRT$XCU segment 181:
// headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/fescreen.h"

// FUNCTION: 0x00073c60
// Called from the game-mode code at 0x2628C.
void FeExitScreen()
{
    BeginScreenExit(true);
}
