// What the driver asks the pad, part 3: single buttons, as 0 to 1. See paddriving.cpp.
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

// The file's own constants, in the game's order.
extern const float g_k384A80 = 0.15f; // 0x00384A80: the dead zone of every input (kPadDeadZone); all pad code reads this one

// FUNCTION: 0x00021030
float CPad::LeftThumbButton()
{
    float v = Value(kPadLeftThumb);
    if (v > 1.0f)
        v = 1.0f;
    return v;
}

// FUNCTION: 0x00021080
float CPad::ButtonB()
{
    float v = Value(kPadB);
    if (v > 1.0f)
        v = 1.0f;
    return v;
}

// FUNCTION: 0x000210e0
float CPad::ButtonX()
{
    float v = Value(kPadX);
    if (v > 1.0f)
        v = 1.0f;
    return v;
}

// FUNCTION: 0x00021140
// Unlike the others only in the frame in which the button goes down.
float CPad::ButtonYPress()
{
    float v = PressValue(kPadY, true);
    if (v > 1.0f)
        v = 1.0f;
    return v;
}
