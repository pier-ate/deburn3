// Game-mode rules TU (config/tu_split.csv tu 46, 0x2C070-0x2C080, .CRT$XCU segment 40): the last
// unique override of C_vt_003A98A0 (g_raceObj+0x2DF44; its overrides run 0x2B5C0-0x2C070).
// TODO(merge): include the H1 H2 H3 H5 H4 header-constant headers once include/core has them.
#include "gamemodes/moderules.h"

// FUNCTION: 0x0002c070
// Slot 63.
bool C_vt_003A98A0::Slot63()
{
    if (m_state == 8)
        return true;
    return false;
}
