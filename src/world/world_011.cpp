// World streaming / traffic TU (config/tu_split.csv tu 510, 0x19E160-0x19E210, .CRT$XCU
// segment 491; header blocks H1 H2 H3 H4).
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
#include "world/distancetable.h"

// FUNCTION: 0x0019e160
// Inverse of DistanceAt: the parameter at which the path has covered `distance`. Guesses an
// entry from the average spacing, walks to the right one, then interpolates. Callers 0x1A5CEE,
// 0x1A62AE, 0x1A6AD6 (this EAX, distance XMM0).
// The walks must be do-while loops: plain for/while loops are unrolled x4 by VC 7.1. Each step
// is `i--; p--; d = p->distance;` (p[-1] reads rebase the pointer IV), and the tail is one
// `if (i > 0) {..} return 0;` so the fail path shares the early return block.
float CDistancePath::ParamAt(float distance) const
{
    const CDistanceTable *table = m_table;
    int count = table->count;
    const CDistanceEntry *entries = table->entries;
    float frac = distance / entries[count - 1].distance;
    int i = (int)(frac * count);
    float d = (i > 0) ? entries[i - 1].distance : entries[i].distance;

    if (d > distance) {
        if (i > 0) {
            const CDistanceEntry *p = &entries[i - 1];
            do {
                if (distance > d)
                    break;
                i--;
                p--;
                d = p->distance;
            } while (i > 0);
        }
    } else {
        if (i < count) {
            const CDistanceEntry *p = &entries[i - 1];
            do {
                if (d >= distance)
                    break;
                i++;
                p++;
                d = p->distance;
            } while (i < count);
        }
    }

    if (i > 0) {
        i--;
        float span = table->entries[i].distance - table->entries[i - 1].distance;
        return (span - (d - distance)) / span + (float)i;
    }
    return 0.0f;
}

// ---- world_012.cpp until q2x (tools/filemerge.py) ----
// FUNCTION: 0x0019e210
// Callers 0x19BFB1, 0x19C437, 0x1A0BDF, 0x1A0E1B. LTCG gives this=EAX, a=XMM2, b on the stack
// (ret 4).
float CDistancePath::DistanceBetween(float a, float b) const
{
    return DistanceAt(a) - DistanceAt(b);
}
