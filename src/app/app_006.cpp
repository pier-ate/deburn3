// Controller queries, part 4 (config/tu_split.csv tu 27, 0x211B0-0x214B0). See app_003.cpp.
#include "game/input.h"

// FUNCTION: 0x000211b0
float CPad::Button16()
{
    float v = Value(16);
    if (v > 1.0f)
        v = 1.0f;
    return v;
}

// FUNCTION: 0x00021210
// A fixed button combination: 18, 22 and 23 held, 12, 13, 17, 19, 20 and 21 released.
// Only called from 0x17B70 (loop over the four pads); probably a debug/cheat combo.
int CPad::IsComboHeld()
{
    if (Value(17) == 0.0f && Value(18) != 0.0f && Value(19) == 0.0f && Value(20) == 0.0f &&
        Value(21) == 0.0f && Value(12) == 0.0f && Value(13) == 0.0f && Value(22) != 0.0f &&
        Value(23) != 0.0f)
        return 1;
    return 0;
}
