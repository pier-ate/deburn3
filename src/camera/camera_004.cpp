// Region availability (provisional; config/tu_split.csv tu 433, 0x158920-0x158A60, .CRT$XCU
// segment 414; header blocks H1 H2).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/oldnames.h"
#include "cg1/cgsid.h"
#include "frontend/randomunlock.h"
#include "camera/tracktables.h"
#include "assets/trackregion.h"         // TrackVariantRegion

// The file's own constants, in the game's order (row 423 of config/xcu/header_profiles.csv; q7x): the twenty goals of the front end.
extern const int g_goalCarTable[20] = { 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3 }; // 0x0039FB00
extern const int kPlayText1[4] = { 1754, 1755, 1756, 1757 };    // 0x0039FB50 text ids (frontend/screens/C_vt_003ABFEC.cpp)
extern const int g_modeTextIds3[20] = {                  // 0x0039FB60
    2877, 2878, 2879, 2880, 2881, 2882, 2883, 2884, 2885, 2886, 2887, 2888, 2889, 2890, 2891, 2892, 2893, 2894, 2895,
    2896,
};
extern const int g_goalTypes[20] = { 0, 1, 10, 6, 11, 12, 13, 2, 3, 6, 8, 4, 5, 10, 7, 9, 14, 6, 7, 14 }; // 0x0039FBB0
extern const int g_goalTargets[20] = { 2, 1, 1, 5, 1, 1, 1, 1, 2, 10, 1, 2, 2, 3, 20, 1, 1500, 15, 40, 2000 }; // 0x0039FC00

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
