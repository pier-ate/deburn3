// Verification case (not a TU driver): the maths helpers matched earlier in
// research/phase1/harness/flags/ and case08, rebuilt from the shared include/core headers.
// Run by hand:
//   python tools/harness.py harness/core/verify_maths.cpp --flags "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL"
// Floor, AtanDeg and the CVec2 operators are header inlines whose out-of-line copies sit at the
// start of other modules (0x1AF40, 0xBFAE0, 0x2DD80/0x2DDC0); `#pragma inline_depth(0)` makes the
// calls here use out-of-line copies. IsNearZero (0x19FB0, src/app/oneplayerstage.cpp's range) is an
// ordinary function, kept here only to exercise the inline-asm Abs.
// TARGET 0x0001af40 ?Floor@@
// TARGET 0x000bfae0 ?AtanDeg@@
// TARGET 0x0002ddc0 ??DCVec2@@
// TARGET 0x0002dd80 ??GCVec2@@
// TARGET 0x00019fb0 ?IsNearZero@@
// TARGET 0x00011610 ??DCVec4@@
#include "core/maths.h"
#include "core/vec2.h"
#include "core/vec4.h"

volatile int g_sink;
float g_f[8];
int   g_i;
CVec4 g_in[4], g_out[4];

bool IsNearZero(float v)
{
    if (Abs(v) <= 1.52587890625e-05f)
        return true;
    return false;
}

struct CBody  { CVec2 pos; CVec2 vel; };
struct COwner { char pad[0x2c]; CBody *body; char pad2[0x3c - 0x30]; float rate; };
COwner g_owners[4];

#pragma inline_depth(0)

extern "C" __declspec(dllexport) void HarnessEntry(int i, float a, float x)
{
    // Floor (flags_asmfloor)
    float t = (a - g_f[0]) * g_f[1];
    g_i = (int)Floor(t);
    g_f[2] = g_f[3] - (float)g_i;

    // AtanDeg (flags_ftol)
    float r = 1.0f / g_f[0];
    g_f[4] = 0.0f - AtanDeg(r * x);

    // CVec2 (flags_vec2): two `p - v * s` chains
    COwner *w = &g_owners[i];
    float s = w->rate * 0.5f;
    CBody *b = w->body;
    b->pos = b->pos - b->vel * s;
    g_f[5] = s + 1.0f;
    CBody *c = g_owners[0].body;
    c->pos = c->pos - c->vel * g_f[5];

    // IsNearZero (flags_pad)
    if (!IsNearZero(g_f[0])) g_sink = 1;
    if (!IsNearZero(g_f[1] * g_f[2])) g_sink = 2;

    // CVec4 * float (case08)
    float k = g_f[6] * g_f[7] + 1.0f;
    g_out[0] = g_in[i] * k;
}

#pragma inline_depth()
