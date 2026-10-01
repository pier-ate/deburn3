// Controller queries, part 2 (config/tu_split.csv tu 25, 0x20F50-0x21030). See app_003.cpp.
#include "game/input.h"

// FUNCTION: 0x00020f50
float CPad::Axis0()
{
    float v = Value(0) - Value(1);
    v += Value(25);
    if (v > 1.0f)
        v = 1.0f;
    else if (v < -1.0f)
        v = -1.0f;
    return v;
}
