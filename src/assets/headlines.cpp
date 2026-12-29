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

// The places of g_crashEventIds: five ranks of 20 events, and in each rank first the USA, then Europe, then the Far East (the
// names of the events say it: 1G0<rank><0 to J>USC3V1).
enum
{
    CRASHRANK_1 = 0,
    CRASHRANK_2 = 20,
    CRASHRANK_3 = 40,
    CRASHRANK_4 = 60,
    CRASHRANK_5 = 80,

    // within a rank
    CRASHEVENT_FIRST_USA      = 0,
    CRASHEVENT_LAST_USA       = 5,
    CRASHEVENT_FIRST_EUROPE   = 6,
    CRASHEVENT_LAST_EUROPE    = 13,
    CRASHEVENT_FIRST_FAR_EAST = 14,
    CRASHEVENT_LAST_FAR_EAST  = 19
};

// FUNCTION: 0x00157c20
// The line of text the map shows for the crash event `event` (0-99, an index in g_crashEventIds): what a bronze medal there
// opens. The first event of a region in each rank opens several junctions, the last one a junction in the next region, and the
// very last completes the crash tour. (Event 89, in the middle of rank 5's Europe, says "in the USA" like the last of the ranks
// before it.)
int CrashEventHelpTextId(int event)
{
    switch (event) {
    case CRASHRANK_1 + CRASHEVENT_FIRST_USA: case CRASHRANK_1 + CRASHEVENT_FIRST_EUROPE: case CRASHRANK_1 + CRASHEVENT_FIRST_FAR_EAST:
    case CRASHRANK_2 + CRASHEVENT_FIRST_USA: case CRASHRANK_2 + CRASHEVENT_FIRST_EUROPE: case CRASHRANK_2 + CRASHEVENT_FIRST_FAR_EAST:
    case CRASHRANK_3 + CRASHEVENT_FIRST_USA: case CRASHRANK_3 + CRASHEVENT_FIRST_EUROPE: case CRASHRANK_3 + CRASHEVENT_FIRST_FAR_EAST:
    case CRASHRANK_4 + CRASHEVENT_FIRST_USA: case CRASHRANK_4 + CRASHEVENT_FIRST_EUROPE: case CRASHRANK_4 + CRASHEVENT_FIRST_FAR_EAST:
    case CRASHRANK_5 + CRASHEVENT_FIRST_USA: case CRASHRANK_5 + CRASHEVENT_FIRST_EUROPE: case CRASHRANK_5 + CRASHEVENT_FIRST_FAR_EAST:
        return TEXT_BRONZE_OPENS_JUNCTIONS;
    case CRASHRANK_1 + CRASHEVENT_LAST_USA: case CRASHRANK_2 + CRASHEVENT_LAST_USA: case CRASHRANK_3 + CRASHEVENT_LAST_USA:
    case CRASHRANK_4 + CRASHEVENT_LAST_USA: case CRASHRANK_5 + CRASHEVENT_LAST_USA:
        return TEXT_BRONZE_OPENS_JUNCTION_EUROPE;
    case CRASHRANK_1 + CRASHEVENT_LAST_EUROPE: case CRASHRANK_2 + CRASHEVENT_LAST_EUROPE: case CRASHRANK_3 + CRASHEVENT_LAST_EUROPE:
    case CRASHRANK_4 + CRASHEVENT_LAST_EUROPE: case CRASHRANK_5 + CRASHEVENT_LAST_EUROPE:
        return TEXT_BRONZE_OPENS_JUNCTION_FAR_EAST;
    case CRASHRANK_1 + CRASHEVENT_LAST_FAR_EAST: case CRASHRANK_2 + CRASHEVENT_LAST_FAR_EAST:
    case CRASHRANK_3 + CRASHEVENT_LAST_FAR_EAST: case CRASHRANK_4 + CRASHEVENT_LAST_FAR_EAST:
    case CRASHRANK_5 + 9:
        return TEXT_BRONZE_OPENS_JUNCTION_USA;
    case CRASHRANK_5 + CRASHEVENT_LAST_FAR_EAST:
        return TEXT_BRONZE_COMPLETES_CRASH_TOUR;
    }
    return TEXT_BRONZE_OPENS_JUNCTION;
}
