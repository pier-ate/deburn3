// Car id tables and track scene relocation (provisional; config/tu_split.csv tu 434,
// 0x158A60-0x158DE0).
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/oldnames.h"
#include <limits.h>
#include "camera/cartables.h"
#include "camera/trackscene.h"

// The file's own constants, in the game's order (row 424 of config/xcu/header_profiles.csv; q7x). Tables of the cars (index = the car's place in
// g_carIds) and of the traffic models (index = place in g_trafficIds). The long ones come from the XBE (tools/gentables.py).
// g_carIds is a const array whose initialiser the whole program sees: the game folds g_carIds[0] to immediates (GetCarId below, esc682).
extern const CgsID g_carIds[NUM_CARS] = {           // 0x0039FC90
#include "carids.inc"
};
extern const int g_vehicleCategory[NUM_CARS] = {    // 0x0039FEA8 category 0-6
#include "vehiclecategory.inc"
};
extern const int g_carTextIds[NUM_CARS] = {         // 0x0039FFB8 text id of the car's name
#include "cartextids.inc"
};
extern const int g_hudCarText[NUM_CARS] = {         // 0x003A00C8 text id on the tag over a car (0x18EF10)
#include "cartagids.inc"
};
extern const int g_carClass[NUM_CARS] = {           // 0x003A01D8 how the car is unlocked: the kind ..
#include "carclass.inc"
};
extern const int g_carRank[NUM_CARS] = {            // 0x003A02E8 .. and its argument
#include "carrank.inc"
};
extern const int g_carNameIds[NUM_CARS] = {         // 0x003A03F8 text ids of the unlock screen: name ..
#include "carnameids.inc"
};
extern const int g_carDescIds[NUM_CARS] = {         // 0x003A0508 .. and description
#include "cardescids.inc"
};
// Per car: force and range of the wave a wrecked car sends out (vehicle/surfaces.cpp 0x115130). The first 66 cars only: the last has no entry in
// the game either (0x5A8F28 holds 98.4985, a header constant). Steps of 0.5 and 10 over the basic car: the game fills the table in a start-up
// function (it lies in .bss), so every entry is computed from the two constants.
struct SBlastTune { float force, range; };          // vehicle/surfaces.cpp
const float krWreckWaveForce = 2.0f;                // 0x003A0614
const float krWreckWaveRange = 15.0f;               // 0x003A0618
#define WRECK_WAVE(step) { krWreckWaveForce + step * 0.5f, krWreckWaveRange + step * 10.0f }
extern SBlastTune g_blastTable[66];
SBlastTune g_blastTable[66] = {                     // 0x005A8D18
    WRECK_WAVE(0), WRECK_WAVE(0), WRECK_WAVE(0), WRECK_WAVE(0), WRECK_WAVE(0), WRECK_WAVE(0), WRECK_WAVE(0), WRECK_WAVE(0),
    WRECK_WAVE(0), WRECK_WAVE(1), WRECK_WAVE(0), WRECK_WAVE(0), WRECK_WAVE(0), WRECK_WAVE(0), WRECK_WAVE(0), WRECK_WAVE(0),
    WRECK_WAVE(0), WRECK_WAVE(0), WRECK_WAVE(0), WRECK_WAVE(1), WRECK_WAVE(0), WRECK_WAVE(0), WRECK_WAVE(0), WRECK_WAVE(0),
    WRECK_WAVE(0), WRECK_WAVE(0), WRECK_WAVE(0), WRECK_WAVE(0), WRECK_WAVE(0), WRECK_WAVE(1), WRECK_WAVE(0), WRECK_WAVE(0),
    WRECK_WAVE(0), WRECK_WAVE(0), WRECK_WAVE(0), WRECK_WAVE(0), WRECK_WAVE(0), WRECK_WAVE(0), WRECK_WAVE(0), WRECK_WAVE(1),
    WRECK_WAVE(0), WRECK_WAVE(0), WRECK_WAVE(0), WRECK_WAVE(0), WRECK_WAVE(0), WRECK_WAVE(0), WRECK_WAVE(0), WRECK_WAVE(0),
    WRECK_WAVE(0), WRECK_WAVE(1), WRECK_WAVE(0), WRECK_WAVE(0), WRECK_WAVE(0), WRECK_WAVE(0), WRECK_WAVE(5), WRECK_WAVE(0),
    WRECK_WAVE(0), WRECK_WAVE(1), WRECK_WAVE(1), WRECK_WAVE(1), WRECK_WAVE(2), WRECK_WAVE(2), WRECK_WAVE(2), WRECK_WAVE(3),
    WRECK_WAVE(3), WRECK_WAVE(3),
};
extern const CgsID g_carUnlockEvents[NUM_UNLOCK_EVENTS] = {     // 0x003A0620 the event that unlocks a car, by rank
#include "carunlockevents.inc"
};
extern const CgsID g_trafficIds[NUM_TRAFFIC_IDS] = {            // 0x003A06F0
#include "trafficids.inc"
};
extern const int g_trafficTextIds[NUM_TRAFFIC_IDS] = {          // 0x003A0830 as g_hudTrafficText; no reader found
    1873, 1874, 1875, 1876, 1877, 1878, 1879, 1880, 1881, 1882, 1883, 1884, 1885, 1886, 1887, 1888, 1889, 1890, 1891, 1892,
    1893, 1894, 1895, 1896, 1897, 1898, 1899, 1900, 1901, 1902, 1903, 1904, 1905, 1906, 1907, 1907, 1907, 1907, 1907, 1907,
};
extern const int g_trafficNameText[NUM_TRAFFIC_IDS] = {         // 0x003A08D0 text id of the model's name (0x17A6B0)
    1943, 1944, 1945, 1946, 1947, 1948, 1949, 1950, 1951, 1952, 1953, 1954, 1955, 1956, 1957, 1958, 1959, 1960, 1961, 1962,
    1963, 1964, 1965, 1966, 1967, 1968, 1969, 1970, 1971, 1972, 1973, 1974, 1975, 1976, 1977, 1977, 1977, 1977, 1977, 1977,
};
extern const int g_hudTrafficText[NUM_TRAFFIC_IDS] = {          // 0x003A0970 text id on the tag over a traffic car (0x18EF10)
    1873, 1874, 1875, 1876, 1877, 1878, 1879, 1880, 1881, 1882, 1883, 1884, 1885, 1886, 1887, 1888, 1889, 1890, 1891, 1892,
    1893, 1894, 1895, 1896, 1897, 1898, 1899, 1900, 1901, 1902, 1903, 1904, 1905, 1906, 1907, 1907, 1907, 1907, 1907, 1907,
};
extern const int g_unread3A0A10[5] = { 0, 1, 2, 3, 4 };         // 0x003A0A10 no reader found

// FUNCTION: 0x00158a60
int FindCarIndex(CgsID id)
{
    for (int i = 0; i < NUM_CARS; i++) {
        if (g_carIds[i] == id)
            return i;
    }
    return -1;
}

// FUNCTION: 0x00158aa0
// Out-of-range indices give the first car's id (the constant is folded from the table).
CgsID GetCarId(int index)
{
    if (index == -1 || index >= NUM_CARS)
        return g_carIds[0];
    return g_carIds[index];
}

// FUNCTION: 0x00158ad0
int FindTrafficIndex(CgsID id)
{
    for (int i = 0; i < NUM_TRAFFIC_IDS; i++) {
        if (g_trafficIds[i] == id)
            return i;
    }
    return -1;
}

// FUNCTION: 0x00158b10
// The highest rank in (current, limit] among cars of class cls; failing that, the lowest rank
// above limit; -1 if there is none.
int FindNextCar(int current, int limit, int cls)
{
    int best = -1;
    int over = INT_MAX;
    for (int i = 0; i < NUM_CARS; i++) {
        if (g_carClass[i] == cls) {
            int rank = g_carRank[i];
            if (rank > current) {
                if (rank <= limit) {
                    if (rank > best)
                        best = rank;
                } else if (rank < over) {
                    over = rank;
                }
            }
        }
    }
    if (best > 0)
        return best;
    if (over < INT_MAX)
        return over;
    return -1;
}

// FUNCTION: 0x00158b70
// this in ESI, base in EDX. The statement order inside each batch of top-level fix-ups
// (p2C/recsA, pAC/p9C/recsC) is what reproduces the game's register assignment.
void CTrackScene::Relocate(int base)
{
    p2C = (char *)((int)p2C + base);
    recsA = (CSceneRec18 *)((int)recsA + base);
    for (int i = 0; i < numRecsA; i++) {
        CSceneRec18 &r = recsA[i];
        r.c = (char *)((int)r.c + base);
        r.d = (char *)((int)r.d + base);
        r.a = (char *)((int)r.a + base);
        r.b = (char *)((int)r.b + base);
    }
    recsB = (CSceneRec10 *)((int)recsB + base);
    for (int i = 0; i < numRecsB; i++) {
        CSceneRec10 &r = recsB[i];
        r.a = (char *)((int)r.a + base);
        r.b = (char *)((int)r.b + base);
    }
    p44 = (char *)((int)p44 + base);
    items = (CTrackSceneItem *)((int)items + base);
    for (int i = 0; i < numItems; i++)
        items[i].Relocate(base);
    p54 = (char *)((int)p54 + base);
    p60 = (char *)((int)p60 + base);
    p6C = (char *)((int)p6C + base);
    p78 = (char *)((int)p78 + base);
    p84 = (char *)((int)p84 + base);
    p90 = (char *)((int)p90 + base);
    pAC = (char *)((int)pAC + base);
    p9C = (char *)((int)p9C + base);
    recsC = (CSceneRecB18 *)((int)recsC + base);
    for (int i = 0; i < numRecsC; i++) {
        CSceneRecB18 &r = recsC[i];
        r.a = (char *)((int)r.a + base);
        r.b = (char *)((int)r.b + base);
        r.c = (char *)((int)r.c + base);
    }
}

// FUNCTION: 0x00158cc0
// this in ECX, base in EDX.
void CTrackSplines::Relocate(int base)
{
    recs = (CSplineRec *)((int)recs + base);
    p04 = (char *)((int)p04 + base);
    for (int i = 0; i < numRecs; i++) {
        CSplineRec &r = recs[i];
        r.a = (char *)((int)r.a + base);
        r.b = (char *)((int)r.b + base);
        r.c = (char *)((int)r.c + base);
        recs[i].owner = p04;
    }
}

// FUNCTION: 0x00158d10
// this in EAX, base in EDX.
void CTrackSceneItem::Relocate(int base)
{
    p00 = (char *)((int)p00 + base);
    p34 = (char *)((int)p34 + base);
    p14 = (char *)((int)p14 + base);
    p18 = (char *)((int)p18 + base);
    p20 = (char *)((int)p20 + base);
    p24 = (char *)((int)p24 + base);
    p08 = (char *)((int)p08 + base);
    p0C = (char *)((int)p0C + base);
    p2C = (char *)((int)p2C + base);
    p30 = (char *)((int)p30 + base);
    p10 = (char *)((int)p10 + base);
    recs = (CSceneRec14 *)((int)recs + base);
    for (int i = 0; i < numRecs; i++) {
        CSceneRec14 &r = recs[i];
        r.a = (char *)((int)r.a + base);
        r.b = (char *)((int)r.b + base);
        r.c = (char *)((int)r.c + base);
    }
    p04 = (char *)((int)p04 + base);
    p28 = (char *)((int)p28 + base);
    refs = (CSceneRec0C *)((int)refs + base);
    for (int i = 0; i < numRefs; i++)
        refs[i].a = (char *)((int)refs[i].a + base);
}
