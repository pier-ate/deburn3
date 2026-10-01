// Phase 1.4 harness case 8: vec4 * float with the float passed in xmm0 (0x11610).
// TARGET 0x00011610 ?CopyLocal@@
// TARGET 0x00011610 ?SetPs1@@
// TARGET 0x00011610 ?RefHelper@@
// TARGET 0x00011610 ?Ctor@@
#include <xmmintrin.h>
struct CVec4 { __m128 v; };
inline __m128 Splat(const float &f) { return _mm_load1_ps(&f); }
struct CSplat { __m128 v; CSplat(const float &f) { v = _mm_load1_ps(&f); } };

CVec4 CopyLocal(const CVec4 &a, float s)
{ float t = s; CVec4 r; r.v = _mm_mul_ps(a.v, _mm_load1_ps(&t)); return r; }
CVec4 SetPs1(const CVec4 &a, float s)
{ CVec4 r; r.v = _mm_mul_ps(a.v, _mm_set_ps1(s)); return r; }
CVec4 RefHelper(const CVec4 &a, float s)
{ CVec4 r; r.v = _mm_mul_ps(a.v, Splat(s)); return r; }
CVec4 Ctor(const CVec4 &a, float s)
{ CVec4 r; r.v = _mm_mul_ps(a.v, CSplat(s).v); return r; }

CVec4 g_in[4], g_out[4];
float g_a, g_b;
extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    float s = g_a * g_b + 1.0f;
    g_out[0] = CopyLocal(g_in[i], s);
    g_out[1] = SetPs1(g_in[i], s * 2.0f);
    g_out[2] = RefHelper(g_in[i], s * 3.0f);
    g_out[3] = Ctor(g_in[i], s * 4.0f);
}
