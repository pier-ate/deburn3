// E37 (esc3): XmmBusyN() recipe (harness/common/xmmparam.h); first-use order; member functions.
#include "common/xmmparam.h"
volatile float g0, g1, g2, g3;
static void (*volatile g_fp)();
__declspec(noinline) void T1(float w) { g0 = w; XmmBusy1(); g1 = w; g_fp(); }
__declspec(noinline) void T3(float w) { g0 = w; XmmBusy3(); g1 = w; g_fp(); }
__declspec(noinline) void T5(float w) { g0 = w; XmmBusy5(); g1 = w; g_fp(); }
__declspec(noinline) void T6(float a, float b) { g0 = a; g2 = b; XmmBusy6(); g1 = a; g3 = b; g_fp(); }
__declspec(noinline) void T6r(float a, float b) { g2 = b; g0 = a; XmmBusy6(); g1 = a; g3 = b; g_fp(); }
struct C { int x; void M(int i, float w); };
__declspec(noinline) void C::M(int i, float w) { g0 = w; x = i; XmmBusy5(); g1 = w; x = 0; g_fp(); }
C gc;
extern "C" __declspec(dllexport) void HarnessEntry(float x, float y, float z)
{
    T1(x); T3(y); T5(z); T6(x, y); T6r(x, y); gc.M(2, x);
}
