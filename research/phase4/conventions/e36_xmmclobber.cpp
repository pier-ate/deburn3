// E36 (esc3): which XMM register a float parameter takes = the callee's own allocation. x02: live across
// a call to a callee with a known XMM clobber set -> lowest register the callee leaves alone.
// x02: float param live across a call to a callee with a known small XMM clobber set
volatile float g0, g1, g2, g3, g4, g5, g6, g7;
static void (*volatile g_fp)();
// clobbers xmm0..xmm1 only
__declspec(noinline) void L2() { g0 = g1 * g2 + g3; }
// clobbers many: 5 simultaneously live
__declspec(noinline) void L5() { float a=g0,b=g1,c=g2,d=g3,e=g4; g5 = a*b; g6=c*d; g7=e*a; g0=b*c; g1=d*e; }
__declspec(noinline) void S0(float w) { g_fp(); g0 = w; g_fp(); g1 = w; }
__declspec(noinline) void S2(float w) { L2(); g0 = w; L2(); g1 = w; }
__declspec(noinline) void S5(float w) { L5(); g0 = w; L5(); g1 = w; }
__declspec(noinline) void S5b(float v, float w) { L5(); g0 = w; g2 = v; L5(); g1 = w; g3 = v; }
extern "C" __declspec(dllexport) void HarnessEntry(float x, float y, float z)
{
    S0(x); S2(y); S5(z); S5b(x, y);
}
