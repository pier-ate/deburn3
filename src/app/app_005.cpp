// Controller queries, part 3 (config/tu_split.csv tu 26, 0x21030-0x211B0). See app_003.cpp.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "game/input.h"

// The file's own constants, in the game's order (row 28 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
extern const float g_k384208 = 0.000015258789f; // 0x00384208: 2^-16 (q34x: LTCG keeps this one copy for the program; no reader is known between game_009 and here)
extern const float g_k384A80 = 0.15f; // 0x00384A80: the dead zone of the sticks, the only one the code reads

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
