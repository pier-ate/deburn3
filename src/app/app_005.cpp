// Controller queries, part 3 (config/tu_split.csv tu 26, 0x21030-0x211B0). See app_003.cpp.
#include "game/input.h"

// FUNCTION: 0x00021030
float CPad::Button14()
{
    float v = Value(14);
    if (v > 1.0f)
        v = 1.0f;
    return v;
}

// FUNCTION: 0x00021080
float CPad::Button17()
{
    float v = Value(17);
    if (v > 1.0f)
        v = 1.0f;
    return v;
}

// FUNCTION: 0x000210e0
float CPad::Button18()
{
    float v = Value(18);
    if (v > 1.0f)
        v = 1.0f;
    return v;
}

// FUNCTION: 0x00021140
float CPad::Button19Press()
{
    float v = PressValue(19, true);
    if (v > 1.0f)
        v = 1.0f;
    return v;
}
