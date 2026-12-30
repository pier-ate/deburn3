// Menu input from a pad: the stick and the direction buttons as two axes, and press and auto-repeat for every menu button.
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/defs.h"
#include "game/input.h"

// The file's own constants, in the game's order.
const float krStickFullTilt = 0.75f;
extern const float g_k384148 = 0.03f; // 0x00384148: press threshold (include/game/input.h)
const float krRepeatRelease = 0.01f;
extern const float g_k384150 = 0.67f; // 0x00384150: seconds before the first repeat
const float krRepeatSlow    = 0.2f;
const float krRepeatFast    = 0.4f;
const float krRepeatPressed = 0.9f;
const float krRepeatSpeedUp = 3.0f;
const float krRepeatIdle    = 0.0f;
// The input of each menu slot (kPadUp ..): 0-3 the cross, 4 A (or Start), 5 A, 6 Back (or B), 7 X, 8 White, 9 Start, 10 and 11 Y,
// 12 and 13 the triggers, 14 Black, 15 White, 16 and 17 the triggers, 18-20 X, 21 Y, 22 X, 23-26 the cross without repeat,
// 27 and 28 the triggers, 29 X, 30 Y. The slots with the same input are pressed together.
extern const int g_menuButtons[31] = {                  // 0x00384168
    2, 3, 0, 1, 16, 16, 13, 18, 21, 12, 19, 19, 22, 23, 20, 21, 22, 23, 18, 18, 18, 19, 18, 0, 1, 2, 3, 22, 23, 18, 19,
};

// CPadRepeat::UpdateBody (game/input.h) works with these numbers too, but has them written out; no code reads them here. This function
// only keeps them in the file.
inline float UnplacedConstants12(float r) { return r * krRepeatRelease + r * krRepeatSlow + r * krRepeatFast + r * krRepeatPressed + r * krRepeatSpeedUp + r * krRepeatIdle; }

// FUNCTION: 0x000198e0 ?MaxF@@
HEADER_INLINE(float MaxF(float a, float b))

// FUNCTION: 0x00019900 ?Update@CPadRepeat@@
// The called copy of CPadRepeat::UpdateBody (include/game/input.h). Both must stay: some places call it, others inline it.
void CPadRepeat::Update(float value, float dt, int repeat)
{
    UpdateBody(value, dt, repeat);
}

// Adds the stick to the direction buttons (-1, 0 or 1): nothing up to 3/4 of its way, then the rest squared, 1 at the end. Must stay
// updating `digital` in place.
static inline void StickBoost(float &digital, float stick)
{
    if (stick < -krStickFullTilt) {
        float t = (stick + krStickFullTilt) * 4.0f;
        digital -= t * t;
    } else if (stick > krStickFullTilt) {
        float t = (stick - krStickFullTilt) * 4.0f;
        digital = t * t + digital;
    }
}

// FUNCTION: 0x00019a10
// One frame of the menu input: x and y from the direction buttons and the left stick, then every menu slot's press and
// auto-repeat. The screens then read rep[..].pressed, mostly through CInput::MenuAccept and its neighbours (menuinput.cpp). The two
// clamps must stay if / else if.
void CMenuInput::Update(CPad *pad, float dt)
{
    // Left stick: keep only the dominant axis.
    float sx = pad->Value(kPadLeftStickX);
    float sy = pad->Value(kPadLeftStickY);
    float ax = sx >= 0.0f ? sx : 0.0f - sx;
    float ay = sy >= 0.0f ? sy : 0.0f - sy;
    if (ax > ay)
        sy = 0.0f;
    else
        sx = 0.0f;

    float h = pad->Value(kPadRight) - pad->Value(kPadLeft);
    StickBoost(h, sx);
    if (h < -1.0f)
        h = -1.0f;
    else if (h > 1.0f)
        h = 1.0f;
    x = h;

    float v = pad->Value(kPadUp) - pad->Value(kPadDown);
    StickBoost(v, sy);
    if (v < -1.0f)
        v = -1.0f;
    else if (v > 1.0f)
        v = 1.0f;
    y = v;

    rep[kMenuLeft].Update(0.0f - x, dt, true);
    rep[kMenuRight].Update(x, dt, true);
    rep[kMenuUp].Update(y, dt, true);
    rep[kMenuDown].Update(0.0f - y, dt, true);

    for (int i = 4; i < 31; i++) {
        float b = pad->Value(g_menuButtons[i]);
        if (i < 23 || i > 26) {
            if (i == kMenuBack)
                b = MaxF(b, pad->Value(kPadB));
            else if (i == kMenuAccept)
                b = MaxF(b, pad->Value(kPadStart));
            rep[i].Update(b, dt, i == kMenuWhiteRepeat);
        }
    }

    // Slots 23-26 (up, down, left, right) are the axes again, without auto-repeat.
    rep[25].UpdateBody(0.0f - x, dt, false);
    rep[26].UpdateBody(x, dt, false);
    rep[23].UpdateBody(y, dt, false);
    rep[24].UpdateBody(0.0f - y, dt, false);
}

