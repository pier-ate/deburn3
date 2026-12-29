// The distance table of a traffic path: from a distance along the path to the path parameter, and the distance between two
// parameters.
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
// 0x1A62AE, 0x1A6AD6. The walks must stay do-while loops with these steps.
// It is not exact, in the original either. After the walk down, `d` is the distance at the point before the place and not after it, so
// the part of the segment comes from the length of the segment before; for a place in the second segment that reads an entry in front
// of the table. Every place in the first segment gives 0.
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

// FUNCTION: 0x0019e210
// Metres from parameter b to parameter a, negative if a lies before b. Callers 0x19BFB1, 0x19C437, 0x1A0BDF, 0x1A0E1B.
float CDistancePath::DistanceBetween(float a, float b) const
{
    return DistanceAt(a) - DistanceAt(b);
}
