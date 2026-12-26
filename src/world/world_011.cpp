// World streaming / traffic TU (config/tu_split.csv tu 510, 0x19E160-0x19E210, .CRT$XCU
// segment 491; header blocks H1 H2 H3 H4).
#include "core/hconst/h1.h"
#include "core/hconst/h2.h"
#include "core/hconst/h3.h"
#include "core/hconst/h4.h"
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
