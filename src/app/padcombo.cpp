// What the driver asks the pad, part 4: one more button and a secret combination. See paddriving.cpp.
#include "core/defs.h"
#include "game/input.h"

// FUNCTION: 0x000211b0 ?ClampedButtonA@CPad@@
// The plain copy of the header inline CPad::ButtonA (include/game/input.h).
float CPad::ClampedButtonA()
{
    float v = Value(kPadA);
    if (v > 1.0f)
        v = 1.0f;
    return v;
}

// FUNCTION: 0x00021210
// A fixed button combination: X and both triggers held, the other buttons but A released.
// Only called from 0x17B70 (loop over the four pads); probably a debug/cheat combo.
bool CPad::IsComboHeld()
{
    return Value(kPadB) == 0.0f && Value(kPadX) != 0.0f && Value(kPadY) == 0.0f && Value(kPadBlack) == 0.0f &&
           Value(kPadWhite) == 0.0f && Value(kPadStart) == 0.0f && Value(kPadBack) == 0.0f && Value(kPadLeftTrigger) != 0.0f &&
           Value(kPadRightTrigger) != 0.0f;
}
