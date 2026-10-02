// Car debris/effects helpers (config/tu_split.csv tu 383, 0x127080-0x127340). Placeholder names.
// Decompiled so far: CarOwnerId. Not yet: 0x1270D0 (spawns one debris piece, this=ESI, dir=EAX,
// two stack arguments) and 0x127180 (five pieces).
#include "core/defs.h"
#include "vehicle/carentity.h"
#include "game/racers.h"

// Traffic vehicles' ids, by traffic index (CCarEntity +0x242A). TODO(merge): CCarEntity field.
extern CgsID g_trafficCarIds[];         // 0x00647B70

// FUNCTION: 0x00127080
// The id of the car's owner: the racer's for player/AI cars (control 1-3), the traffic slot's for
// traffic (4, 5), 0 otherwise.
CgsID CarOwnerId(const CCarEntity *car)
{
    char control = car->m_control;
    if (control == 4 || control == 5)
        return g_trafficCarIds[*((const unsigned char *)car + 0x242A)];
    if (control == 1 || control == 2 || control == 3)
        return *(const CgsID *)&car->m_racer->progress.snapA;
    return 0;
}
