// Harness driver for src/render/render_022.cpp: call sites shaped like those in 0x459C0.
#include "render/radialblur.h"

CVec4 g_blurDir;                        // 0x0054F230
CVec4 g_vecs[4];
float g_sink;

float LengthV(const CVec4 &v);          // stand-in for 0x13C10 (v in EAX, result in XMM0)
float LengthV(const CVec4 &v)
{
    return v.x * v.x + v.y * v.y + v.z * v.z;
}

extern "C" __declspec(dllexport) float HarnessEntry(float s, float t)
{
    // 0x45AC0: k = g_blurDir * t; c = CosV(k); the result is used straight away.
    CVec4 k;
    float tt = t;
    k.v = _mm_mul_ps(g_blurDir.v, _mm_load1_ps(&tt));
    CVec4 c = CosV(k);
    g_vecs[1] = c;

    // 0x45CB8: v.z -= 10; DivideInPlace(v, s); LengthV(v)
    CVec4 v = g_vecs[0];
    v.z -= 10.0f;
    CVec4 r = DivideInPlace(v, s);
    g_vecs[2] = r;
    return LengthV(v);
}
