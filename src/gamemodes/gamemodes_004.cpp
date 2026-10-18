// Game-mode rules TU (config/tu_split.csv tu 36, 0x241A0-0x241E0, .CRT$XCU segment 30).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "gamemodes/gamemode.h"

// FUNCTION: 0x000241a0
// Racer in EDX; the slot-3 call is a tail jump.
void RefillBoost(CRacer *racer)
{
    CRacerSlotObject *object = g_racerSlots[racer->progress.slot].m_object;
    racer->progress.boost = 1.0f;
    object->OnBoostRefilled();
}

// FUNCTION: 0x000241d0
// Slot 57 of most modes. `this` and `unused` are dropped by LTCG (ret 0xC).
void CB3GameMode::GetQueryValue(int unused, const CModeQuery *query, int *out)
{
    *out = query->m_value;
}
