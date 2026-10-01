// Game-mode rules TU (config/tu_split.csv tu 42, 0x28440-0x28450, .CRT$XCU segment 36): the one
// unique override of C_vt_003A9280 (g_raceObj+0x2DED0) that the split puts in its own file.
// TODO(merge): include the H1 H2 H3 H5 H4 header-constant headers once include/core has them.
#include "gamemodes/moderules.h"

// FUNCTION: 0x00028440
// Slot 63.
bool C_vt_003A9280::Slot63()
{
    if (m_state == 8)
        return true;
    return false;
}
