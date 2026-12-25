// Random pick among unlocked items (wave 1, screens_031, 0x0008D630). Names are placeholders.
#ifndef FRONTEND_RANDOMUNLOCK_H
#define FRONTEND_RANDOMUNLOCK_H

#include "core/inobject.h"
#include "core/random.h"
#include "profile/calculateddata.h"

#include "core/defs.h"                // CgsID
#include "assets/vehicledb.h"           // g_vehicleIds: the id of each entry (0x0039D870)

// The unlockables are the vehicle slots: one id per entry in g_vehicleIds.
enum { kNumUnlockables = kNumVehicleIds };

// Which entries are open: g_calculatedData.m_crashUnlocked (profile/calculateddata.h).
// 0x004D1FD8: the front end's random generator.
#define g_feRandom IN_OBJECT(g_game, 0x2ae38, CRandom *)  // 0x004D1FD8

// Index -1 means "none" and is never locked.
inline bool IsLocked(int index)
{
    if (index == -1)
        return false;
    return g_calculatedData.m_crashUnlocked[index] == 0;
}

CgsID PickRandomUnlocked();             // 0x0008D630 (8 callers, no arguments, u64 in EDX:EAX)

#endif
