// Menu input from a pad (config/tu_split.csv tu 17, 0x198E0-0x19FB0). MaxF is an out-of-line copy of a
// header inline; CPadRepeat::Update is a plain function whose inline twin is CPadRepeat::UpdateBody
// (include/game/input.h; RULES R6e, esc40).
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/oldnames.h"
#include "core/defs.h"
#include "game/input.h"

// The file's own constants, in the game's order (row 12 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krStickFullTilt = 0.75f;
extern const float g_k384148 = 0.03f; // 0x00384148: press threshold (include/game/input.h)
const float krRepeatRelease = 0.01f;
extern const float g_k384150 = 0.67f; // 0x00384150: seconds before the first repeat
const float krRepeatSlow    = 0.2f;
const float krRepeatFast    = 0.4f;
const float krRepeatPressed = 0.9f;
const float krRepeatSpeedUp = 3.0f;
const float krRepeatIdle    = 0.0f;
extern const int g_menuButtons[31] = {                   // 0x00384168
    2, 3, 0, 1, 16, 16, 13, 18, 21, 12, 19, 19, 22, 23, 20, 21, 22, 23, 18, 18, 18, 19, 18, 0, 1, 2, 3, 22, 23, 18, 19,
};

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants12(float r) { return r * krRepeatRelease + r * krRepeatSlow + r * krRepeatFast + r * krRepeatPressed + r * krRepeatSpeedUp + r * krRepeatIdle; }

// FUNCTION: 0x000198e0 ?MaxF@@
HEADER_INLINE(float MaxF(float a, float b))

// FUNCTION: 0x00019900 ?Update@CPadRepeat@@
// The plain copy of CPadRepeat::UpdateBody (the header inline expanded at the non-repeating sites).
void CPadRepeat::Update(float value, float dt, int repeat)
{
    UpdateBody(value, dt, repeat);
}

// Bends the stick past 3/4 into the digital value: (|s|-0.75)*4, squared. Updates `digital` in place: a
// by-value helper returning the result costs a fresh XMM for the clamp after it (esc407, 154 -> 28).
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

// FUNCTION: 0x00019a10  (MATCH m3c 2 -> 0: UpdateBody's 0.67f and 0.03f (include/game/input.h)
// read g_k384150 / g_k384148. These are real const objects of the game: 0x384148-0x38415C hold exactly the six pad-repeat constants
// next to g_menuButtons, outside the float pool (core/rdataconst.h's rule), and only this file expands UpdateBody. h15c 12 -> 2: CPadDevice::Get's test sits in a bool local, which works like f4b's
// (1) without a new member function (that one cost corona.cpp 0x186030, an ordering tie). Left: 0.67f and 0.01f load
// in the other order; only a named constant object moves them (f4b's (2), not used: a duplicate-constant symbol). f4b: MATCHes (3/3 in this TU) with two changes to the shared
// include/game/input.h, tested through a scratch copy of the header and left as a merge item (docs/research/
// batches/f4b.md): (1) a bool validity helper under Get, `bool Valid(int i) const { return i >= 0 && i <
// kPadNumButtons; }` + `float Get(int i) const { if (!Valid(i)) return 0.0f; return value[i]; }`, puts the zero arm
// before the load (12 -> 2; without the helper layer every form of the test stays 12, two separate `return 0.0f`
// 44); (2) UpdateBody's `timer = 0.67f` reads the const object at 0x384150 (`extern const float g_k384150`, defined
// in harness/game/game_009.consts.cpp), which gives the tail block's load order 0.67, 0.01, 0.03 (2 -> 0; 0.01
// stays a literal: g_k3A7ED8 for it keeps 2; 0.03 as g_k384148 or a literal both match). Neither moved the last 2
// alone: the press test nested, a named 0.03, a no-repeat body; other press store orders 10-30. esc620 28 -> 12: CPadRepeat::Update/UpdateBody take (value, dt,
// repeat): arguments are evaluated right to left, so dt is pushed before `0.0f - x` is computed, as in the game.
// Left (12): the variable-index Get() puts its zero arm before the load in the game (tried, all no change: `if (i < 0
// || i >= N) return 0; [else] return value[i];`, `float r; if (||) r = 0; else r = value[i];`, `(||) ? 0 : value[i]`,
// nested `i < 0 ? 0 : i >= N ? 0 : value[i]`, `if (i < 0) return 0; if (i < N) return value[i]; return 0;`;
// `float v = 0; if (&&) v = value[i]` 81), and the tail block loads 0.67 (XMM3) before 0.01 (XMM2) where ours loads
// 0.01 first (same registers; tried `0.01f < value`, the 0.03 test operands swapped (176), UpdateBody's parameter
// order: no change); a 300 s permuter run stayed at 12. esc407: 154 -> 28: StickBoost updates its value through a
// reference (a returned copy put the clamp result in a fresh XMM), both clamps as `if (< -1) = -1; else if (> 1) =
// 1;` (the game tail-merges the v arms through one constant register). Earlier esc40: with CPadRepeat::Update a plain function (R6e) pad now arrives in EDI, EBX is the zero register and EDX (this) survives the five out-of-line Update calls as in the game; left: the stick clamps (-1..1) keep the result in a fresh XMM (movaps xmm0,xmm1 before the branch) where the game clamps h in place in xmm1, which shifts the XMM numbering of the rest; earlier: noinline Update (COMDAT, clobbers all) put pad on the stack)
void CMenuInput::Update(CPad *pad, float dt)
{
    // Left stick: keep only the dominant axis.
    float sx = pad->Value(24);
    float sy = pad->Value(25);
    float ax = sx >= 0.0f ? sx : 0.0f - sx;
    float ay = sy >= 0.0f ? sy : 0.0f - sy;
    if (ax > ay)
        sy = 0.0f;
    else
        sx = 0.0f;

    float h = pad->Value(3) - pad->Value(2);
    StickBoost(h, sx);
    if (h < -1.0f)
        h = -1.0f;
    else if (h > 1.0f)
        h = 1.0f;
    x = h;

    float v = pad->Value(0) - pad->Value(1);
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
            if (i == 6)
                b = MaxF(b, pad->Value(17));
            else if (i == 4)
                b = MaxF(b, pad->Value(12));
            rep[i].Update(b, dt, i == 8);
        }
    }

    // Slots 23-26 are the axes again, without auto-repeat.
    rep[25].UpdateBody(0.0f - x, dt, false);
    rep[26].UpdateBody(x, dt, false);
    rep[23].UpdateBody(y, dt, false);
    rep[24].UpdateBody(0.0f - y, dt, false);
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
// ==== end of data ====
