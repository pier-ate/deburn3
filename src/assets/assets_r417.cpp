// assets_r417. Part of assets_011.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/oldnames.h"
#include "assets/events.h"
#include "assets/trackregion.h"     // GetEventTrack/FindTrackIndex/GetTrackRegion inline twins
#include "assets/vehicledb.h"
#include "cg1/cgsid.h"
#include "core/conv.h"
#include "profile/calculateddata.h"

// The file's own constants, in the game's order (row 417 of config/xcu/header_profiles.csv; q7x): the ten milestones of the profile (takedowns,
// points and the like), indexed by milestone. Their readers are profile/profile_001.cpp and the front end.
extern const int g_modeTextIdsOn0[10] = {               // 0x0039DDF0 text id of what is asked
    1727, 1728, 1729, 1730, 1731, 1732, 1733, 1734, 1736, 1735,
};
extern const int kPlayText5b[10] = {                    // 0x0039DE18 the second text of the movie screen
    1245, 1246, 1247, 1248, 1249, 1250, 1251, 1252, 1254, 1253,
};
// 0x0039DE40 g_milestoneTrack[10], signed char { 0, 2, 4, 12, 14, 16, 18, 28, 30, 32 }: still defined in profile/profile_001.cpp
extern const unsigned int g_milestoneNeed[10] = {       // 0x0039DE4C the total that is needed
    900000, 650000, 600000, 800000, 900000, 750000, 850000, 750000, 1000000, 750000,
};

// FUNCTION: 0x00157c20
// Text ID for a cup number (0-99).
int EventText(int cup)
{
    switch (cup) {
    case 0: case 6: case 14: case 20: case 26: case 34: case 40: case 46: case 54: case 60:
    case 66: case 74: case 80: case 86: case 94:
        return 0xA79;
    case 5: case 25: case 45: case 65: case 85:
        return 0xA7B;
    case 13: case 33: case 53: case 73: case 93:
        return 0xA7C;
    case 19: case 39: case 59: case 79: case 89:
        return 0xA7D;
    case 99:
        return 0xA7E;
    }
    return 0xA7A;
}
