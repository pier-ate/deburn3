// esc50_slots lab5: why 0x114F30 puts len (first referenced 2nd) below the r/t slot (first referenced 1st).
// Run: bash build/agent_esc50_slots/h.sh research/esc50_slots/lab5.cpp --dump Lab
#include <xmmintrin.h>
__declspec(noinline) float Len(const __m128 *v) { return ((const float *)v)[0] * 2.0f; }
__declspec(noinline) void Out(const __m128 *v) { static volatile float s; s = ((const float *)v)[1]; }
__m128 g_a, g_b;

// F1: 114F30 shape: block r (via store_ss), fn-scope len, block t (via load1)
__declspec(noinline) int LabF1()
{
    float len;
    __m128 d = g_a, n = g_b;
    float dot;
    { float r; _mm_store_ss(&r, _mm_mul_ss(d, n)); dot = r; }
    if (dot < -0.1f) {
        len = Len(&d);
        { float t = dot; d = _mm_sub_ps(d, _mm_mul_ps(n, _mm_load1_ps(&t))); }
        d = _mm_mul_ps(d, _mm_load1_ps(&len));
        Out(&d);
    }
    return 41;
}
// F2: same, but r is function-scope and stays the compared value (no dot copy)
__declspec(noinline) int LabF2()
{
    float len, r;
    __m128 d = g_a, n = g_b;
    _mm_store_ss(&r, _mm_mul_ss(d, n));
    if (r < -0.1f) {
        len = Len(&d);
        { float t = r; d = _mm_sub_ps(d, _mm_mul_ps(n, _mm_load1_ps(&t))); }
        d = _mm_mul_ps(d, _mm_load1_ps(&len));
        Out(&d);
    }
    return 42;
}
// F3: F1 without the t block (load1 of dot's copy directly in r's slot? no: of len only)
__declspec(noinline) int LabF3()
{
    float len;
    __m128 d = g_a, n = g_b;
    float dot;
    { float r; _mm_store_ss(&r, _mm_mul_ss(d, n)); dot = r; }
    if (dot < -0.1f) {
        len = Len(&d);
        d = _mm_mul_ps(d, _mm_load1_ps(&len));
        Out(&d);
    }
    return 43;
}

extern "C" __declspec(dllexport) int HarnessEntry()
{
    return LabF1() + LabF2() + LabF3();
}
