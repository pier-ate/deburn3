// Car id tables and track scene relocation (provisional; config/tu_split.csv tu 434,
// 0x158A60-0x158DE0).
#include <limits.h>
#include "camera/cartables.h"
#include "camera/trackscene.h"

// 0x0039FC90: the car ids. The game folds g_carIds[0] to immediates (GetCarId below, frontend_001,
// widgets_007), so the table is a const array whose initialiser the whole program sees. The values come
// from the XBE through tools/gentables.py (esc682).
extern const CgsID g_carIds[NUM_CARS] = {
#include "carids.inc"
};

// The per-car int tables next to it in .rdata (g7: defined here so the whole-program link reads the real
// objects; they were `extern` only). Category 0-6 per car, and the text bank ids of its name and description.
extern const int g_vehicleCategory[NUM_CARS] = {    // 0x0039FEA8
#include "vehiclecategory.inc"
};
extern const int g_carNameIds[NUM_CARS] = {         // 0x003A03F8
#include "carnameids.inc"
};
extern const int g_carDescIds[NUM_CARS] = {         // 0x003A0508
#include "cardescids.inc"
};
// How each car is unlocked (h8p, the same reason): the kind, its argument, and the events by rank.
extern const int g_carClass[NUM_CARS] = {           // 0x003A01D8
#include "carclass.inc"
};
extern const int g_carRank[NUM_CARS] = {            // 0x003A02E8
#include "carrank.inc"
};
extern const int g_carTextIds[NUM_CARS] = {         // 0x0039FFB8
#include "cartextids.inc"
};
extern const CgsID g_carUnlockEvents[NUM_UNLOCK_EVENTS] = {     // 0x003A0620
#include "carunlockevents.inc"
};
extern const CgsID g_trafficIds[NUM_TRAFFIC_IDS] = {            // 0x003A06F0
#include "trafficids.inc"
};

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
