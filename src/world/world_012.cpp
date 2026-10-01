// World streaming / traffic TU (config/tu_split.csv tu 511, 0x19E210-0x19E2A0, .CRT$XCU
// segment 492; header blocks H1 H2 H3 H4).
// TODO(merge): include the header-constant headers once include/core has them.
#include "world/distancetable.h"

// FUNCTION: 0x0019e210
// Callers 0x19BFB1, 0x19C437, 0x1A0BDF, 0x1A0E1B. LTCG gives this=EAX, a=XMM2, b on the stack
// (ret 4).
float CDistancePath::DistanceBetween(float a, float b) const
{
    return DistanceAt(a) - DistanceAt(b);
}
