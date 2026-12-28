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
// A secret combination: X and both triggers held; B, Y, Black, White, Start and Back released (A, the sticks and the cross are
// not looked at). Held while the list of films opens, it unlocks the credits (PrepareVideosPage, frontend/screens/filmmenu.cpp).
bool CPad::IsComboHeld()
{
    return Value(kPadB) == 0.0f && Value(kPadX) != 0.0f && Value(kPadY) == 0.0f && Value(kPadBlack) == 0.0f &&
           Value(kPadWhite) == 0.0f && Value(kPadStart) == 0.0f && Value(kPadBack) == 0.0f && Value(kPadLeftTrigger) != 0.0f &&
           Value(kPadRightTrigger) != 0.0f;
}
