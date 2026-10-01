// Game-mode rules TU (config/tu_split.csv tu 38, 0x243A0-0x243D0, .CRT$XCU segment 32): a slot
// shared by the group-B modes 0x3A9B18 and 0x3A9FB8, just before 0x3A9B18's unique overrides.
// TODO(merge): include the H1 H2 H3 H5 H4 header-constant headers once include/core has them.
#include "gamemodes/moderules.h"

// FUNCTION: 0x000243a0
// Slot 65. `this` is unused, so LTCG drops it but keeps thiscall's callee pop (ret 8).
int CGameModeB::BothKindZero(const CRacer *a, const CRacer *b)
{
    if (a->m_kind == 0 && b->m_kind == 0)
        return 1;
    return 0;
}
