// esc50_slots lab2: first-load vs last-load order, direct stores, scope, spills.
// Run: bash build/agent_esc50_slots/h.sh research/esc50_slots/lab2.cpp --dump Lab
__declspec(noinline) void Take(int *p) { *p = 1; }
__declspec(noinline) void TakeF(float *p) { *p = 1.0f; }
__declspec(noinline) int Get() { return 3; }
__declspec(noinline) void Use(int v) { static volatile int s; s = v; }
volatile int g_v;

// J: first loads x then y; last loads y then x (x read again after a call)
__declspec(noinline) int LabJ() { int x, y; Take(&y); Take(&x); Use(x); Use(y); Take(&y); return x * 5 + 11; }
// K: first loads y then x; last loads x then y
__declspec(noinline) int LabK() { int x, y; Take(&y); Take(&x); Use(y); Use(x); Take(&x); return y * 5 + 12; }
// L: x stored directly before its address is taken (first touch = store), y loaded first
__declspec(noinline) int LabL() { int x, y; x = g_v; Take(&y); Take(&x); Use(y); Use(x); return 13; }
// M: a first-touched by a direct store late in the function, b only via Take
__declspec(noinline) int LabM() { int a, b; Take(&b); a = g_v; Take(&a); Use(b); Use(a); return 14; }
// N: two sibling blocks, then a function-scope local
__declspec(noinline) int LabN() { int c; { int a; Take(&a); Use(a); } { int b; Take(&b); Use(b); } Take(&c); Use(c); return 15; }
// O: function-scope local first used, then a block local
__declspec(noinline) int LabO() { int c; Take(&c); Use(c); { int a; Take(&a); Use(a); } return 16; }
// P: spills: 6 values live across calls
__declspec(noinline) int LabP() { int a = Get(), b = Get(), c = Get(), d = Get(), e = Get(), f = Get(); Use(a); Use(b); Use(c); Use(d); Use(e); Use(f); Use(a + b + c + d + e + f); return 17; }
// Q: same as P but the uses are reversed
__declspec(noinline) int LabQ() { int a = Get(), b = Get(), c = Get(), d = Get(), e = Get(), f = Get(); Use(f); Use(e); Use(d); Use(c); Use(b); Use(a); Use(a + b + c + d + e + f); return 18; }

extern "C" __declspec(dllexport) int HarnessEntry()
{
    return LabJ() + LabK() + LabL() + LabM() + LabN() + LabO() + LabP() + LabQ();
}
