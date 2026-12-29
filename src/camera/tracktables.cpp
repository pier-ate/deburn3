// Tables of the tracks, and the functions that look a track's map data up in them.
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
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "camera/tracktables.h"
#include "camera/trackpointslot.h"

// The file's own constants, in the game's order: tables by track variant, 36 of each. The functions of tracklookup.cpp read
// them too.
extern const CgsID g_trackVariants[NUM_TRACKS] = {      // 0x0039EBC0
#include "trackvariants.inc"
};
extern const int g_trackVariantNameIds[NUM_TRACKS] = {  // 0x0039ECE0 text ids, "WATERFRONT WESTBOUND"
#include "trackvariantnameids.inc"
};
extern const int g_trackTextIds[36] = {                 // 0x0039ED70 the same in small letters, "Waterfront Westbound"
    1316, 1317, 1318, 1319, 1314, 1315, 1324, 1325, 1320, 1321, 1322, 1323, 1326, 1327, 1328, 1329, 1332, 1333, 1330,
    1331, 1338, 1339, 1340, 1341, 1334, 1335, 1336, 1337, 1346, 1347, 1344, 1345, 1342, 1343, 1348, 1349,
};
extern const int g_trackNameIds[NUM_TRACKS] = {         // 0x0039EE00 text ids without the direction, "WATERFRONT": GetTrackNameId
#include "tracknameids.inc"
};
extern const unsigned char g_trackTrailerLoads[NUM_TRACKS][3] = {       // 0x0039EE90 no lanes: the three loads its trailers carry (world/trafficsystem.cpp)
    { 0, 2, 6 }, { 0, 2, 6 }, { 0, 1, 6 }, { 0, 1, 6 }, { 2, 3, 7 }, { 2, 3, 7 }, { 0, 1, 6 }, { 0, 1, 6 }, { 0, 1, 6 },
    { 0, 1, 6 }, { 0, 1, 6 }, { 0, 1, 6 }, { 1, 4, 6 }, { 1, 4, 6 }, { 0, 4, 6 }, { 0, 4, 6 }, { 1, 2, 4 }, { 1, 2, 4 },
    { 3, 5, 7 }, { 3, 5, 7 }, { 1, 4, 6 }, { 1, 4, 6 }, { 1, 4, 6 }, { 1, 4, 6 }, { 1, 4, 6 }, { 1, 4, 6 }, { 1, 4, 6 },
    { 1, 4, 6 }, { 0, 4, 6 }, { 0, 4, 6 }, { 0, 1, 4 }, { 0, 1, 4 }, { 0, 1, 2 }, { 0, 1, 2 }, { 0, 4, 6 }, { 0, 4, 6 },
};
extern const CTrackMapMarks g_trackInfo[NUM_TRACKS] = {     // 0x0039EF00 the start flag and up to four takedown icons on the map, GetTrackMapMarks
#include "trackinfo.inc"
};
extern const float g_startFlagAngle[NUM_TRACKS] = {        // 0x0039F4A0 the direction of the start flag on the map, degrees, GetStartFlagAngle
    0.0f, 0.0f, 75.0f, 75.0f, 65.0f, 65.0f, 15.0f, 15.0f, -20.0f, 85.0f, 15.0f, -15.0f, 10.0f, 10.0f, -30.0f, -30.0f,
    45.0f, 45.0f, 0.0f, 105.0f, -15.0f, 15.0f, 80.0f, 80.0f, 45.0f, 45.0f, -45.0f, -60.0f, -60.0f, -60.0f, 80.0f, 80.0f,
    -50.0f, 35.0f, -55.0f, 45.0f,
};
extern const float g_trackSideTable[NUM_TRACKS] = {     // 0x0039F530 1 or -1: which way the glow runs round the track's outline on the map
    1.0f, -1.0f, -1.0f, 1.0f, -1.0f, 1.0f, -1.0f, 1.0f, -1.0f, 1.0f, -1.0f, 1.0f, 1.0f, -1.0f, -1.0f, 1.0f, 1.0f, -1.0f,
    1.0f, -1.0f, 1.0f, -1.0f, -1.0f, 1.0f, 1.0f, -1.0f, -1.0f, 1.0f, 1.0f, -1.0f, 1.0f, -1.0f, -1.0f, 1.0f, -1.0f, 1.0f,
};
struct STrackPoint { float x, y; };                     // a CVec2 without constructors: the table is constant data in the game
extern const STrackPoint g_trackPointTable[NUM_TRACKS] = {      // 0x0039F5C0 map point, GetTrackPoint
#include "trackpoints.inc"
};
// The names the readers declare them by: `extern float g_trackOutlineSides[]` (frontend/satnav.h), `extern const CVec2 g_trackPoints[]`
#pragma comment(linker, "/alternatename:?g_trackOutlineSides@@3PAMA=?g_trackSideTable@@3QBMB")
#pragma comment(linker, "/alternatename:?g_trackPoints@@3QBUCVec2@@B=?g_trackPointTable@@3QBUSTrackPoint@@B")

// FUNCTION: 0x001586f0
// The five marks of a track on the map (CTrackMapMarks).
void GetTrackMapMarks(CgsID id, CTrackMapMarks *out)
{
    int i = FindTrackIndex(id);
    out->data[0] = g_trackInfo[i].data[0];
    out->data[1] = g_trackInfo[i].data[1];
    out->data[2] = g_trackInfo[i].data[2];
    out->data[3] = g_trackInfo[i].data[3];
    out->data[4] = g_trackInfo[i].data[4];
    out->data[5] = g_trackInfo[i].data[5];
    out->data[6] = g_trackInfo[i].data[6];
    out->data[7] = g_trackInfo[i].data[7];
    out->data[8] = g_trackInfo[i].data[8];
    out->data[9] = g_trackInfo[i].data[9];
}

// FUNCTION: 0x00158770
// The direction of the start flag on the map. Must stay written through a pointer, or the compiler moves the call in its only caller 0xDB4E0.
float GetStartFlagAngle(CgsID id)
{
    float value;
    float *result = &value;
    *result = g_startFlagAngle[FindTrackIndex(id)];
    return value;
}

// FUNCTION: 0x00158790
// Where the panel with the event's name opens on the map; the point is good until the next call.
const CVec2 *GetTrackPoint(CgsID id)
{
    int i = FindTrackIndex(id);
    CVec2 &s_point = TrackPointSlot();  // 0x007547F0 (guard 0x007547F8)
    s_point.x = g_trackPoints[i].x;
    s_point.y = g_trackPoints[i].y;
    return &s_point;
}
