// E41 (esc3): live inline asm in a function puts its float (and int) parameters on the stack (Q1-Q5);
// dead asm (CONV_STACK_THIS, if (0) { __asm ... }) doesn't (see build/agent_esc3/x07.cpp: A/C2 keep XMM3).
volatile float g0, g1, g2, g3, g4, g5, g6, g7;
static void (*volatile g_fp)();
#define XMM_BUSY5() __asm { xorps xmm0,xmm0 } __asm { xorps xmm1,xmm1 } __asm { xorps xmm2,xmm2 } __asm { xorps xmm3,xmm3 } __asm { xorps xmm4,xmm4 }
__declspec(noinline) void Q1(float w) { XMM_BUSY5(); g0 = w; }
__declspec(noinline) void Q2(float w) { XMM_BUSY5(); g0 = w; g_fp(); }
__declspec(noinline) void Q3(int a, float w) { XMM_BUSY5(); g0 = w; g1 = (float)a; g_fp(); }
__declspec(noinline) void Q4(float u, float w) { __asm { xorps xmm0,xmm0 } __asm { xorps xmm1,xmm1 } g0 = w; g1 = u; g_fp(); }
// only xmm3 busy: does it pick xmm0?
__declspec(noinline) void Q5(float w) { __asm { xorps xmm0,xmm0 } __asm { xorps xmm1,xmm1 } __asm { xorps xmm2,xmm2 } g0 = w; g_fp(); }
extern "C" __declspec(dllexport) void HarnessEntry(float x, float y, float z)
{
    Q1(x); Q2(y); Q3(3, z); Q4(x, y); Q5(z);
}
