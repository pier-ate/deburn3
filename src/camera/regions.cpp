// Whether a region of the world tour is open yet; and the tables of the twenty goals.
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
#include "cg1/cgsid.h"
#include "frontend/randomunlock.h"
#include "camera/tracktables.h"
#include "assets/trackregion.h"         // TrackVariantRegion

// The file's own constants, in the game's order: the twenty takedown goals, five each of four kinds (the
// texts of g_goalGroupTextIds: "EASY TAKEDOWNS" ..), for example "2 WALL TAKEDOWNS IN A RACE". g_goalTypes says what is counted
// (EGoalType, gamemodes/racestats.h) and g_goalTargets how many it takes.
extern const int g_goalGroupTable[20] = { 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3 }; // 0x0039FB00
extern const int g_goalGroupTextIds[4] = { 1754, 1755, 1756, 1757 };    // 0x0039FB50 text ids (frontend/screens/mainmenuupdate.cpp)
extern const int g_takedownTargetTextIds[20] = {                  // 0x0039FB60
    2877, 2878, 2879, 2880, 2881, 2882, 2883, 2884, 2885, 2886, 2887, 2888, 2889, 2890, 2891, 2892, 2893, 2894, 2895,
    2896,
};
extern const int g_goalTypes[20] = { 0, 1, 10, 6, 11, 12, 13, 2, 3, 6, 8, 4, 5, 10, 7, 9, 14, 6, 7, 14 }; // 0x0039FBB0
extern const int g_goalTargets[20] = { 2, 1, 1, 5, 1, 1, 1, 1, 2, 10, 1, 2, 2, 3, 20, 1, 1500, 15, 40, 2000 }; // 0x0039FC00

// FUNCTION: 0x00158920
// Whether any unlocked event of g_events or any unlocked crash event lies in the region: the World Tour map greys out the others.
// The first letter of the track's name says the region, or the 7th letter of the crash event's. TrackVariantRegion is the inline
// form of FindTrackIndex and GetTrackRegion (0x158640 / 0x1586A0).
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
    for (int i = 0; i < kNumCrashEventIds; i++) {
        char buf[16];
        char *name = buf;               // must stay a pointer: it changes what the caller 0x74C60 reads again after the call
        CgsIDToString(g_crashEventIds[i], name);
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
        if (!IsCrashEventLocked(i))
            return true;
    }
    return false;
}
