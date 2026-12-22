// Region availability (provisional; config/tu_split.csv tu 433, 0x158920-0x158A60, .CRT$XCU
// segment 414; header blocks H1 H2).
#include "core/hconst/h1.h"
#include "core/hconst/h2.h"
#include "cg1/cgsid.h"
#include "frontend/randomunlock.h"
#include "camera/tracktables.h"
#include "assets/trackregion.h"         // TrackVariantRegion

// FUNCTION: 0x00158920
// FindTrackIndex and GetTrackRegion (0x158640/0x1586A0) are expanded here: they were header inlines that
// the game calls out of line elsewhere (inlining budget, esc9). The expanded copies are
// TrackVariantRegion (assets/trackregion.h, esc167); GetEventTrack stays a call.
// Whether any unlocked career event, or any unlocked bonus item, belongs to the region (by the
// first letter of the track name, or the 7th letter of the item name).
bool IsRegionAvailable(int region)
{
    for (int i = 0; i < kNumEvents; i++) {
        CgsID event = g_events[i];
        if (event < kNumEventGroups)
            event = *g_eventGroups[(int)event];
        CgsID track = GetEventTrack(event);
        if (region == TrackVariantRegion(track) && !IsEventLocked(i))
            return true;
    }
    for (int i = 0; i < kNumUnlockables; i++) {
        char buf[16];
        char *name = buf;               // h5f: a pointer local makes the call opaque to its callers (0x74C60 reloads after it)
        CgsIDToString(g_vehicleIds[i], name);
        switch (region) {
        case REGION_U:
            if (name[6] != 'U')
                continue;
            break;
        case REGION_E:
            if (name[6] == 'E')
                break;
            continue;
        case REGION_A:
            if (name[6] == 'A')
                break;
            continue;
        default:
            continue;
        }
        if (!IsLocked(i))
            return true;
    }
    return false;
}
