// Per-player flow state helper (config/tu_split.csv tu 452, 0x168360-0x168A40). Placeholder names.
#include "race/playerflow.h"

// FUNCTION: 0x00168360
// Called from the state at 0x168380 (flow in EAX): picks a sub-state from the mode field at
// +0xC3C (TODO(merge): CPlayerFlow +0xC38..0xC3F is unnamed padding).
void Flow_PickSubState(CPlayerFlow *flow)
{
    if (*(int *)((char *)flow + 0xC3C) == 2)
        flow->Func_167CE0(2);
    else
        flow->Func_167CE0(5);
}
