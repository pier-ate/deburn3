// E32: argument types: float/double (XMM?), bool/char, short, __int64, struct by value, struct return.
#include <xmmintrin.h>
volatile float gf0, gf1, gf2, gf3; volatile double gd; volatile int g0, g1, g2; volatile __int64 g64;
volatile char gc; volatile short gs;
struct V2 { float x, y; };
struct V3 { float x, y, z; };
struct BigS { int a[8]; };
volatile V2 gv2; volatile V3 gv3; BigS gbig;
__declspec(noinline) void F1(float a) { gf0 = a; }
__declspec(noinline) void F2(float a, float b) { gf0 = a; gf1 = b; }
__declspec(noinline) void F4(float a, float b, float c, float d) { gf0 = a; gf1 = b; gf2 = c; gf3 = d; }
__declspec(noinline) float FR(float a, float b) { return a * b + 1.0f; }
__declspec(noinline) void FI(int i, float a, int j, float b) { g0 = i; gf0 = a; g1 = j; gf1 = b; }
__declspec(noinline) void D1(double a) { gd = a; }
__declspec(noinline) double DR(double a, double b) { return a * b; }
__declspec(noinline) void B3(bool a, char b, short c) { g0 = a; gc = b; gs = c; }
__declspec(noinline) void Q1(__int64 a) { g64 = a; }
__declspec(noinline) __int64 QR(__int64 a, int b) { return a * b; }
__declspec(noinline) void S2(V2 v) { gv2.x = v.x; gv2.y = v.y; }
__declspec(noinline) void S3(V3 v) { gv3.x = v.x; gv3.y = v.y; gv3.z = v.z; }
__declspec(noinline) V2 RV2(float a) { V2 r; r.x = a; r.y = a + 1; return r; }
__declspec(noinline) V3 RV3(float a) { V3 r = { a, a, a }; return r; }
__declspec(noinline) BigS RB(int a) { BigS r = gbig; r.a[0] = a; return r; }
__declspec(noinline) void SB(BigS b) { g0 = b.a[3]; }
__declspec(noinline) void CR(const V3 &v) { gf0 = v.x; }
__declspec(noinline) __m128 M1(__m128 a, __m128 b) { return _mm_add_ps(a, b); }
extern "C" __declspec(dllexport) void HarnessEntry(float x, int k)
{
    F1(x); F2(x, x + 1); F4(x, x + 1, x + 2, x + 3); gf0 = FR(x, gf1); FI(k, x, k + 1, gf1);
    D1(x); gd = DR(gd, x); B3(k != 0, (char)k, (short)k); Q1(g64 + k); g64 = QR(g64, k);
    V2 v = { x, x }; S2(v); V3 w = { x, x, x }; S3(w); V2 r = RV2(x); gf0 = r.y; V3 r3 = RV3(x); gf1 = r3.z;
    BigS b = RB(k); g1 = b.a[2]; SB(gbig); CR(w);
    __m128 m = _mm_set1_ps(x); m = M1(m, _mm_set1_ps(gf2)); _mm_store_ss((float *)&gf3, m);
}
extern "C" __declspec(naked) void _allmul() { __asm ret 16 }
