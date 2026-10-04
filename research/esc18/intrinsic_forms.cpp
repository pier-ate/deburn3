#include <math.h>
#include <xmmintrin.h>
#pragma intrinsic(fabs, sin, cos, atan2, sqrt)
extern float g_a, g_b, g_r; extern int g_i, g_j, g_k; extern unsigned g_u, g_v;
extern "C" void ext(float);
extern "C" void f_fabs(float x) { float a = (float)fabs(x); if (a > 2.0f) ext(a); }
extern "C" void f_fabsf(float x) { float a = fabsf(x); if (a > 2.0f) ext(a); }
extern "C" void f_sin(float x) { ext((float)sin(x)); ext((float)cos(x)); }
extern "C" void f_sinf(float x) { ext(sinf(x)); }
extern "C" void f_atan2(float y, float x) { ext((float)atan2(y, x)); }
extern "C" void f_sqrt(float x) { ext((float)sqrt(x)); }
extern "C" void f_minss(float a, float b) { _mm_store_ss(&g_r, _mm_min_ss(_mm_load_ss(&a), _mm_load_ss(&b))); }
extern "C" void f_ternf(float a, float b) { g_r = a < b ? a : b; }
extern "C" void f_mini(int a, int b) { g_i = a < b ? a : b; }
extern "C" void f_minu(unsigned a, unsigned b) { g_u = a < b ? a : b; }
extern "C" void f_absv(__m128 *d, const __m128 *a) { int m = 0x7fffffff; *d = _mm_and_ps(_mm_load1_ps((float*)&m), *a); }
extern "C" int f_ftoi(float f) { return (int)f; }
extern "C" int f_absi(int x) { return x < 0 ? -x : x; }
extern "C" int f_absi2(int x) { return abs(x); }
