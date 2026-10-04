// Menu input from a pad (config/tu_split.csv tu 17, 0x198E0-0x19FB0). The first two functions are
// out-of-line copies of header inlines (include/game/input.h), placed at the start of the first
// module that calls them out of line.
#include "core/defs.h"
#include "game/input.h"

// FUNCTION: 0x000198e0 ?MaxF@@
HEADER_INLINE(float MaxF(float a, float b))

// FUNCTION: 0x00019900 ?Update@CPadRepeat@@
HEADER_INLINE(void CPadRepeat::Update(float dt, float value, int repeat))

// Bends the stick past 3/4 into the digital value: (|s|-0.75)*4, squared.
static inline float StickBoost(float digital, float stick)
{
    if (stick < -0.75f) {
        float t = (stick + 0.75f) * 4.0f;
        digital -= t * t;
    } else if (stick > 0.75f) {
        float t = (stick - 0.75f) * 4.0f;
        digital = t * t + digital;
    }
    return digital;
}

// FUNCTION: 0x00019a10  (NONMATCHING: the original takes pad in EDI and this in EDX with ebx=0 as a zero register; this build passes pad on the stack, so register allocation differs throughout. Logic and block order follow the original. p65_const: the original calls CPadRepeat::Update out of line (0x19900) for the 5 repeating sites and expands the 4 non-repeating ones inline (cmp word [edx+0x142],bx at 0x19E50): now Update is noinline + UpdateBody forceinline in input.h, which reproduces that split; remaining difference: pad arrives on the stack here (EBP) instead of EDI, so no EBX zero register (original: 9 byte compares of device->connected + range checks against bl/ebx); with all sites noinline pad lands in EBX instead)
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
    h = StickBoost(h, sx);
    if (h < -1.0f)
        h = -1.0f;
    else if (h > 1.0f)
        h = 1.0f;
    x = h;

    float v = pad->Value(0) - pad->Value(1);
    v = StickBoost(v, sy);
    if (v < -1.0f || v > 1.0f)
        v = v < -1.0f ? -1.0f : 1.0f;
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
