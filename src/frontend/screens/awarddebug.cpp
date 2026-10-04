// Award debug menu helpers (config/tu_split.csv, 0x7ADF0-0x7B730). Only the counter step is
// decompiled so far.
#include "frontend/p17_fe.h"
#include "core/maths.h"

// FUNCTION: 0x0007b6c0 ?Adjust@CAwardCounter@@QAEXH@Z
// Adds `delta` to the counter, scaled by tens while the counter has more digits than the step,
// and keeps the add from wrapping (the step falls to a tenth when it would overflow).
void CAwardCounter::Adjust(int delta)
{
    for (unsigned step = 10; step < 0xFFFFFFFF; step *= 10) {
        if (m_value < step)
            break;
        delta *= 10;
    }
    unsigned inc = delta;
    if (AbsInt(delta) + m_value < m_value) {
        inc = delta / 10;
    }
    m_value += inc;
}
