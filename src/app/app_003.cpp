// Controller queries, part 1 (config/tu_split.csv tu 24, 0x20CD0-0x20F50).
// The CPad methods are split over app_003..app_006 by the .CRT$XCU segmentation; they probably
// come from one pad source file. All of them inline CPad::Value (include/game/input.h).
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "game/input.h"

// FUNCTION: 0x00020ce0
bool CPad::AnyButton()
{
    if (device->connected) {
        for (int i = 0; i < kPadNumButtons; i++)
            if (fabsf((float)Down(i)) != 0.0f)  // intrinsic fabs here, not Abs()
                return true;
    }
    return false;
}

// FUNCTION: 0x00020d40
int CPad::Button12(bool edge)
{
    float v = PressValue(12, edge);
    if (v > 0.0f)
        return 1;
    return 0;
}

// FUNCTION: 0x00020db0
float CPad::Accelerate()
{
    float v = Value(23);
    if (v > 1.0f)
        v = 1.0f;
    return v;
}

// FUNCTION: 0x00020e10
float CPad::Brake()
{
    float v = Value(22);
    if (v > 1.0f)
        v = 1.0f;
    return v;
}

// FUNCTION: 0x00020e70
float CPad::SteerX()
{
    float right = Value(3);
    float left = Value(2);
    float stick = Value(24);
    float v = right - left + stick;
    if (v > 1.0f)
        v = 1.0f;
    else if (v < -1.0f)
        v = -1.0f;
    return v;
}
