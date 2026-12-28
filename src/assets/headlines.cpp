// The ten crash headlines ("milestones" in our names) and the map's text for each crash event.
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/textids.h"
#include "assets/events.h"
#include "assets/trackregion.h"     // GetEventTrack/FindTrackIndex/GetTrackRegion inline twins
#include "assets/progressiondata.h"
#include "cg1/cgsid.h"
#include "core/conv.h"
#include "profile/calculateddata.h"

// The file's own constants, in the game's order: the ten headlines, one for each place with crash events. A single crash that
// does enough damage there earns it (AddCrashDamage, profile/profile.cpp); the movie screen and the collection show them.
extern const int g_headlineTextIds[10] = {               // 0x0039DDF0 text id of the headline
    1727, 1728, 1729, 1730, 1731, 1732, 1733, 1734, 1736, 1735,
};
extern const int g_headlineHelpTextIds[10] = {                    // 0x0039DE18 text id of what is needed: "$.. IN <place>"
    1245, 1246, 1247, 1248, 1249, 1250, 1251, 1252, 1254, 1253,
};
extern const signed char g_headlineTracks[10] = { 0, 2, 4, 12, 14, 16, 18, 28, 30, 32 }; // 0x0039DE40 place in g_trackVariants (this or the next)
extern const unsigned int g_headlineCrashDamage[10] = {       // 0x0039DE4C the damage that is needed, dollars
    900000, 650000, 600000, 800000, 900000, 750000, 850000, 750000, 1000000, 750000,
};

// FUNCTION: 0x00157c20
// The line of text the map shows for the crash event `event` (0-99, an index in g_crashEventIds): what a bronze medal there
// opens. The first event of a region in each rank of 20 opens several junctions, the last one a junction in the next region,
// and the very last completes the crash tour. (89 says "in the USA" like 19 to 79, although the last of its rank is 99.)
int CrashEventHelpTextId(int event)
{
    switch (event) {
    case 0: case 6: case 14: case 20: case 26: case 34: case 40: case 46: case 54: case 60:
    case 66: case 74: case 80: case 86: case 94:
        return TEXT_BRONZE_OPENS_JUNCTIONS;
    case 5: case 25: case 45: case 65: case 85:
        return TEXT_BRONZE_OPENS_JUNCTION_EUROPE;
    case 13: case 33: case 53: case 73: case 93:
        return TEXT_BRONZE_OPENS_JUNCTION_FAR_EAST;
    case 19: case 39: case 59: case 79: case 89:
        return TEXT_BRONZE_OPENS_JUNCTION_USA;
    case 99:
        return TEXT_BRONZE_COMPLETES_CRASH_TOUR;
    }
    return TEXT_BRONZE_OPENS_JUNCTION;
}
