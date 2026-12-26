// world_r510. Part of world_013.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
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
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "world/roadnet.h"
#include "world/trafficlight.h"

// CDistancePath::DistanceAt with the clamp written as one selection (`i` is defined once) instead of the header's
// `if (i > count) i = count;`. Same instructions; NearestNeighbour's register homes need this form (f9a).
static __forceinline float ClampedDistanceAt(const CDistancePath &curve, float t)
{
    int count = curve.m_table->count;
    const CDistanceEntry *entries = curve.m_table->entries;
    int whole = (int)t;
    int i = (whole > count) ? count : whole;
    int prev = i - 1;
    float d = (prev >= 0) ? entries[prev].distance : 0.0f;
    if (i < count)
        d = (entries[i].distance - d) * (t - (float)i) + d;
    return d;
}

// FUNCTION: 0x0019e430
// f9a: MATCH (50 -> 0) with the four distances through ClampedDistanceAt above: with `i` defined once, i / prev
// take ESI / EBX and the table's entries / count stay in ECX / EDX, as the game has them.
// (history, when NONMATCHING: register allocation only (ahead car in ESI vs EDI, curve table in EBX vs ECX); blocks and instruction order match; tried: ahead computed later (167), local curve copy/ref (50), nearest=ahead single return (57); suspect: DistanceAt inline allocation; best score 50; esc671: game ahead=EDI, i=ESI, prev=EBX, entries=ECX (the curve pointer's own register), count=EDX; ours ahead=ESI, i=EDX, prev=EDI, entries=EBX, count=ECX; a 420 s permuter run (432 variants) stayed at 50)
// f9a, on the way: the caller's form does not matter (named float locals, the difference inside the test, negated
// test, curve pointer, path->curve at each use: 50; ternary return 57). The inlinee's form does: `int i = (int)t;`
// ahead of the count / entries locals 41 (ahead=EDI, prev=EBX; i / entries / count still exchanged), entries
// before count 49, no count or entries local 100, a table pointer local 131, entries after the clamp 72, `d` by
// if instead of ?: 104.
// Caller 0x1A0BC3.
CTrafficCar *CTraffic::NearestNeighbour(const CTrafficPath *path, const CTrafficCar *car)
{
    if (car->behind == TRAFFICCAR_NONE)
        return GetTrafficCar(car->ahead);
    CTrafficCar *nearest = &g_trafficCars[car->behind];
    if (car->ahead != TRAFFICCAR_NONE) {
        CTrafficCar *ahead = &g_trafficCars[car->ahead];
        const CDistancePath &curve = path->curve;
        float toBehind = ClampedDistanceAt(curve, nearest->pathParam) - ClampedDistanceAt(curve, car->pathParam);
        float toAhead = ClampedDistanceAt(curve, car->pathParam) - ClampedDistanceAt(curve, ahead->pathParam);
        if (toAhead > toBehind)
            return nearest;
        return ahead;
    }
    return nearest;
}
