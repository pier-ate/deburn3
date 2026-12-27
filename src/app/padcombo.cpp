// What the driver asks the pad, part 4: one more button and a secret combination. See paddriving.cpp.
#include "core/defs.h"
#include "game/input.h"

// FUNCTION: 0x000211b0 ?ClampedButton16@CPad@@
// The plain copy of the header inline CPad::Button16 (include/game/input.h).
float CPad::ClampedButton16()
{
    float v = Value(16);
    if (v > 1.0f)
        v = 1.0f;
    return v;
}

// FUNCTION: 0x00021210
// A fixed button combination: 18, 22 and 23 held, 12, 13, 17, 19, 20 and 21 released.
// Only called from 0x17B70 (loop over the four pads); probably a debug/cheat combo.
bool CPad::IsComboHeld()
{
    return Value(17) == 0.0f && Value(18) != 0.0f && Value(19) == 0.0f && Value(20) == 0.0f &&
           Value(21) == 0.0f && Value(12) == 0.0f && Value(13) == 0.0f && Value(22) != 0.0f &&
           Value(23) != 0.0f;
}
