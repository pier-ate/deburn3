// Harness driver for src/core/vec4.cpp: the out-of-line copies of the maths header inlines.
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
//
// The game calls these copies from big functions that ran out of inlining budget. Here
// `#pragma inline_depth(0)` stops inlining in the driver instead, so every call below goes to
// the out-of-line copy, which keeps its LTCG register convention (e.g. CVec4::GetX: this=EAX,
// result in XMM0). Call sites are shaped like the originals (cited per line).
#include "core/consts/unitscale.h"        // Normalise's 1.0f: the game's copy comes from a file that has this header (row 2, 0x3832AC)
#include "core/maths.h"
#include "core/vec4.h"
#include "core/matrix.h"
#include "core/colour.h"

CVec4         g_v[8];
CMatrix       g_m[4];
float         g_f[8];
int           g_i[8];
unsigned char g_rgba[4];

void UseVec(const CVec4 &a, const CVec4 &b);

#pragma inline_depth(0)

void UseVec(const CVec4 &a, const CVec4 &b)
{
    g_v[7].v = _mm_add_ps(a.v, b.v);
}

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    // Min(x, 255) on converted colour channels (0x11F4B); Max on ints (0x12FCB).
    g_rgba[0] = (unsigned char)Min((int)g_f[0], 255);
    g_rgba[1] = (unsigned char)Min((int)g_f[1], 255);
    g_i[2] = Max(g_i[i], 0);
    g_i[3] = Max(g_i[i + 1], g_i[4]);

    // Getters/setter on stack vectors, this in EAX (0x1A0179, 0x1AC63F).
    CVec4 a = g_v[i], b = g_v[i + 1], c;
    g_f[2] = a.GetX() * g_f[3];
    b.SetY(b.GetY() * g_f[4]);
    g_f[5] = b.GetZ() + a.GetY();

    // dst = -v; then operator= with the temporary (0x349DF, 0x45D2B).
    if (g_f[0] > 0.0f)
        c = -a;
    else
        c = -b;
    UseVec(c, -a);

    // v *= s used as a value (0x33A30); v * s (0x106E3C); Normalise (0x1192C).
    g_v[2] = (g_v[i] *= g_f[6]);
    g_v[3] = g_v[i + 1] * g_f[7];
    g_v[4].Normalise();
    c.Normalise();
    UseVec(c, b);

    // m = a * b; through the out-of-line operator= (0xC05FB/0xC0604, 0x126BC4/0x126BD1).
    g_m[0] = g_m[i] * g_m[1];
    g_m[2] = g_m[3] * g_m[i];

    // m = CMatrix::Rotation(axis, -angle): ret slot pushed, axis in EAX, angle in XMM0 (0x130D9, 0xC05B3).
    g_m[1] = CMatrix::Rotation(g_v[i], -g_f[1]);
    g_m[i] = CMatrix::Rotation(g_v[5], g_f[2] * g_f[3]);

    // m.GetQuat(q): matrix in EAX, quaternion in ECX (0x13294).
    g_m[i].GetQuat(g_v[6]);
    g_m[2].GetQuat(c);
    UseVec(c, a);

    // Rows from a quaternion (0x12D3E, 0x12E33).
    g_v[1] = QuatLeft(g_v[i]);
    g_v[2] = QuatUp(g_v[i]);

    // rgba.Set(colour): lea ecx,[colour]; lea esi,[rgba]; call (0x2C6AC/0x2C6B9).
    CRGBA rgba[2];
    rgba[0].Set(g_v[i]);
    rgba[1].Set(c);
    *(CRGBA *)g_rgba = rgba[i & 1];

    // m *= b; result unused (0x13399, 0x118DD0).
    g_m[i] *= g_m[2];
    g_m[3] *= g_m[0];
}

// Restore the default so the header inlines compiled at the end of the module still inline
// into each other (e.g. CMatrix::operator*= uses operator* and operator=).
#pragma inline_depth()
