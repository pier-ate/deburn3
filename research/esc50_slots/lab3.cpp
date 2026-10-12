// esc50_slots lab3: scope vs first-reference order; esp frame vs aligned (`and esp,-16`) frame.
// Run: bash build/agent_esc50_slots/h.sh research/esc50_slots/lab3.cpp --dump Lab
#include <xmmintrin.h>
__declspec(noinline) void Take(int *p) { *p = 1; }
__declspec(noinline) void TakeV(__m128 *p) { *p = _mm_setzero_ps(); }
__declspec(noinline) void Use(int v) { static volatile int s; s = v; }
volatile int g_v;

// R: function-scope a, block-scoped b referenced first
__declspec(noinline) int LabR() { int a; { int b; Take(&b); Use(b); } Take(&a); Use(a); return 21; }
// S: R plus an aligned vector -> and esp,-16 frame
__declspec(noinline) int LabS() { __m128 v; TakeV(&v); int a; { int b; Take(&b); Use(b); } Take(&a); Use(a); return 22; }
// T: aligned frame, same-scope a,b,c, first loads c,a,b (lab1 A)
__declspec(noinline) int LabT() { __m128 v; TakeV(&v); int a, b, c; Take(&a); Take(&b); Take(&c); return a + b * 2 + c * 3 + 23; }
// U: esp frame, block b referenced first, a declared after the block
__declspec(noinline) int LabU() { { int b; Take(&b); Use(b); } int a; Take(&a); Use(a); return 24; }
// V: esp frame: a declared and never referenced, b referenced (does a reserve a slot?)
__declspec(noinline) int LabV() { int a; int b; Take(&b); a = b; Use(a); { int c; Take(&c); Use(c); } return 25; }
// W: aligned frame, two vectors, second referenced first
__declspec(noinline) int LabW() { __m128 v, w; TakeV(&w); TakeV(&v); Use(((int *)&v)[0] + ((int *)&w)[1]); return 26; }

extern "C" __declspec(dllexport) int HarnessEntry()
{
    return LabR() + LabS() + LabT() + LabU() + LabV() + LabW();
}
