// E39 (esc3): calling an `inline` (COMDAT) function out of line: callers assume the full standard
// clobber set (A1 float on the stack, B1 pointer in ESI) although ICF folds it with LS/LP.
volatile float g0, g1, g2;
volatile int gi;
inline __declspec(noinline) void LI() { g0 = g1; }
static __declspec(noinline) void LS() { g0 = g1; }
__declspec(noinline) void LP() { g0 = g1; }
__declspec(noinline) void A1(float w) { g2 = w; LI(); g1 = w; }
__declspec(noinline) void A2(float w) { g2 = w; LS(); g1 = w; }
__declspec(noinline) void A3(float w) { g2 = w; LP(); g1 = w; }
__declspec(noinline) void B1(int *p) { gi = *p; LI(); gi = p[1]; }
__declspec(noinline) void B3(int *p) { gi = *p; LP(); gi = p[1]; }
extern "C" __declspec(dllexport) void HarnessEntry(float x, int *p)
{
    A1(x); A2(x); A3(x); B1(p); B3(p);
}
