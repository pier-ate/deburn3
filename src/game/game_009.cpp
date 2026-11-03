// Menu input from a pad (config/tu_split.csv tu 17, 0x198E0-0x19FB0). MaxF is an out-of-line copy of a
// header inline; CPadRepeat::Update is a plain function whose inline twin is CPadRepeat::UpdateBody
// (include/game/input.h; RULES R6e, esc40).
#include "core/defs.h"
#include "game/input.h"

// FUNCTION: 0x000198e0 ?MaxF@@
HEADER_INLINE(float MaxF(float a, float b))

// FUNCTION: 0x00019900 ?Update@CPadRepeat@@
// The plain copy of CPadRepeat::UpdateBody (the header inline expanded at the non-repeating sites).
void CPadRepeat::Update(float dt, float value, int repeat)
{
    UpdateBody(dt, value, repeat);
}

// Bends the stick past 3/4 into the digital value: (|s|-0.75)*4, squared. Updates `digital` in place: a
// by-value helper returning the result costs a fresh XMM for the clamp after it (esc407, 154 -> 28).
static inline void StickBoost(float &digital, float stick)
{
    if (stick < -0.75f) {
        float t = (stick + 0.75f) * 4.0f;
        digital -= t * t;
    } else if (stick > 0.75f) {
        float t = (stick - 0.75f) * 4.0f;
        digital = t * t + digital;
    }
}

// FUNCTION: 0x00019a10  (NONMATCHING esc407: 154 -> 28: StickBoost updates its value through a reference (a
// returned copy put the clamp result in a fresh XMM), both clamps as `if (< -1) = -1; else if (> 1) = 1;` (the
// game tail-merges the v arms through one constant register). Left (28): dt is pushed before `0.0f - x` is
// computed for the first two Update calls (ours after), the variable-index Get() puts its zero arm before the
// load in the game (Get rewritten as `if (i < 0 || i >= N) return 0` or as a ternary: no change), and 0.67/0.01
// sit in XMM2/XMM3 swapped before the UpdateBody block. Earlier esc40: with CPadRepeat::Update a plain function (R6e) pad now arrives in EDI, EBX is the zero register and EDX (this) survives the five out-of-line Update calls as in the game; left: the stick clamps (-1..1) keep the result in a fresh XMM (movaps xmm0,xmm1 before the branch) where the game clamps h in place in xmm1, which shifts the XMM numbering of the rest; earlier: noinline Update (COMDAT, clobbers all) put pad on the stack)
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

    rep[kMenuLeft].Update(dt, 0.0f - x, true);
    rep[kMenuRight].Update(dt, x, true);
    rep[kMenuUp].Update(dt, y, true);
    rep[kMenuDown].Update(dt, 0.0f - y, true);

    for (int i = 4; i < 31; i++) {
        float b = pad->Value(g_menuButtons[i]);
        if (i < 23 || i > 26) {
            if (i == 6)
                b = MaxF(b, pad->Value(17));
            else if (i == 4)
                b = MaxF(b, pad->Value(12));
            rep[i].Update(dt, b, i == 8);
        }
    }

    // Slots 23-26 are the axes again, without auto-repeat.
    rep[25].UpdateBody(dt, 0.0f - x, false);
    rep[26].UpdateBody(dt, x, false);
    rep[23].UpdateBody(dt, y, false);
    rep[24].UpdateBody(dt, 0.0f - y, false);
}
