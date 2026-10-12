// esc50_slots lab4: outer-scope vs inner-scope locals that are live at the same time.
// Run: bash build/agent_esc50_slots/h.sh research/esc50_slots/lab4.cpp --dump Lab
#include <xmmintrin.h>
__declspec(noinline) void Take(int *p) { *p = 1; }
__declspec(noinline) void TakeF(float *p) { *p = 1.0f; }
__declspec(noinline) void TakeV(__m128 *p) { static volatile int s; s = 1; *p = _mm_setzero_ps(); }
__declspec(noinline) void Use(int v) { static volatile int s; s = v; }

// X: fn-scope a live across a block; block b gets the first direct reference
__declspec(noinline) int LabX() { int a; Take(&a); { int b; Take(&b); Use(b); } Use(a); return 31; }
// Y: same, b's block first and a declared before it but referenced first
__declspec(noinline) int LabY() { int a; Take(&a); Use(a); { int b; Take(&b); Use(b); } Use(a); return 32; }
// Z: aligned frame version of X
__declspec(noinline) int LabZ() { __m128 v; TakeV(&v); int a; Take(&a); { int b; Take(&b); Use(b); } Use(a); Use(((int *)&v)[1]); return 33; }
// X2: three: fn-scope a, c (c referenced first), block b first of all
__declspec(noinline) int LabX2() { int a, c; Take(&a); Take(&c); { int b; Take(&b); Use(b); } Use(c); Use(a); return 34; }
// X3: two sibling blocks each with a local, and a fn-scope a live across both, a referenced last
__declspec(noinline) int LabX3() { int a; Take(&a); { int b; Take(&b); Use(b); } { int c; Take(&c); Use(c); } Use(a); return 35; }
// X4: an inner block local referenced first, outer local referenced inside the block too
__declspec(noinline) int LabX4() { int a; Take(&a); { int b; Take(&b); Use(b); Use(a); } Use(a); return 36; }

extern "C" __declspec(dllexport) int HarnessEntry()
{
    return LabX() + LabY() + LabZ() + LabX2() + LabX3() + LabX4();
}
