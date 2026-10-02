// Region availability (provisional; config/tu_split.csv tu 433, 0x158920-0x158A60, .CRT$XCU
// segment 414; header blocks H1 H2).
#include "core/hconst/h1.h"
#include "core/hconst/h2.h"
#include "cg1/cgsid.h"
#include "frontend/randomunlock.h"
#include "camera/tracktables.h"

// FUNCTION: 0x00158920  (NONMATCHING: the game inlines FindTrackIndex and GetTrackRegion (camera_001) here; the harness never inlines plain cross-TU functions. With them forced inline the diff drops from 96 to 35 lines)
// Whether any unlocked career event, or any unlocked bonus item, belongs to the region (by the
// first letter of the track or item name).
bool IsRegionAvailable(int region)
{
    for (int i = 0; i < kNumEvents; i++) {
        CgsID event = g_events[i];
        if (event < kNumEventGroups)
            event = *g_eventGroups[(int)event];
        if (region == GetTrackRegion(FindTrackIndex(GetEventTrack(event))) && !IsEventLocked(i))
            return true;
    }
    for (int i = 0; i < kNumUnlockables; i++) {
        char name[16];
        CgsIDToString(g_unlockableIds[i], name);
        switch (region) {
        case REGION_U:
            if (name[0] != 'U')
                continue;
            break;
        case REGION_E:
            if (name[0] != 'E')
                continue;
            break;
        case REGION_A:
            if (name[0] != 'A')
                continue;
            break;
        default:
            continue;
        }
        if (!IsLocked(i))
            return true;
    }
    return false;
}
