// What the driver asks the pad, part 1: any button, accelerate, brake, steer. The game has these CPad members in several
// source files (app/paddriving to app/padcombo). The pad's inputs are listed in include/game/input.h (kPadUp ..).
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "game/input.h"

// FUNCTION: 0x00020ce0
// Is anything on the pad pressed or moved? The triggers and the sticks count too, beyond the dead zone.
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
// 1 while Start is down; with `edge` only in the frame in which it goes down.
int CPad::StartButton(bool edge)
{
    float v = PressValue(kPadStart, edge);
    if (v > 0.0f)
        return 1;
    return 0;
}

// FUNCTION: 0x00020db0
// The right trigger, 0 to 1. Brake is the left one.
float CPad::Accelerate()
{
    float v = Value(kPadRightTrigger);
    if (v > 1.0f)
        v = 1.0f;
    return v;
}

// FUNCTION: 0x00020e10
float CPad::Brake()
{
    float v = Value(kPadLeftTrigger);
    if (v > 1.0f)
        v = 1.0f;
    return v;
}

// FUNCTION: 0x00020e70
// The cross and the left stick together: -1 is full left, 1 full right. The mirrored tracks turn the sign afterwards
// (vehicle/localplayercar.cpp).
float CPad::SteerX()
{
    float right = Value(kPadRight);
    float left = Value(kPadLeft);
    float stick = Value(kPadLeftStickX);
    float v = right - left + stick;
    if (v > 1.0f)
        v = 1.0f;
    else if (v < -1.0f)
        v = -1.0f;
    return v;
}
