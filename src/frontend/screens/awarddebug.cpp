// Award debug menu helpers (config/tu_split.csv, 0x7ADF0-0x7B730). Only the counter step is
// decompiled so far.
#include "frontend/p17_fe.h"
#include "core/maths.h"

// FUNCTION: 0x0007b6c0 ?Adjust@CAwardCounter@@QAEXH@Z (NONMATCHING: loop, abs and both arms match; the game computes the wrap check as `lea edx,[esi+eax]; cmp edx,esi` and adds the delta/10 into the value's register (`add esi,eax`), ours does `add eax,esi` and adds into a fresh register; tried: while/do loop shapes, for-loop with the step test last (fixed the loop), local copy of the value, sum in a variable, v += delta/10 forms, early return, 11 variants)
// Adds `delta` to the counter, scaled by tens while the counter has more digits than the step,
// and keeps the add from wrapping (the step falls to a tenth when it would overflow).
void CAwardCounter::Adjust(int delta)
{
    for (unsigned step = 10; step < 0xFFFFFFFF; step *= 10) {
        if (m_value < step)
            break;
        delta *= 10;
    }
    unsigned mag = AbsInt(delta);
    unsigned v = m_value;
    unsigned inc = delta;
    if (v + mag < v)
        inc = delta / 10;
    m_value = v + inc;
}
