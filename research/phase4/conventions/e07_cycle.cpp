// E07: functions in a call-graph cycle. Which one loses its register convention?
volatile int g0, g1, g2, g3;
void G(int a, int b, int c);
__declspec(noinline) void F(int a, int b, int c) { g0 = a; g1 = b; g2 = c; if (g3) G(a, b, c); }
__declspec(noinline) void G(int a, int b, int c) { g1 = a; g2 = b; g0 = c; if (g3 > 1) F(c, b, a); }
#if V == 2
__declspec(noinline) void K(int a, int b, int c);
__declspec(noinline) void J(int a, int b, int c) { g0 = a; g1 = b; g2 = c; if (g3) K(a, b, c); }
__declspec(noinline) void K(int a, int b, int c) { g1 = a; g2 = b; g0 = c; if (g3 > 1) J(c, b, a); }
#endif
extern "C" __declspec(dllexport) void HarnessEntry()
{
#if V == 1
    G(0x201, 0x202, 0x203);
    F(0x101, 0x102, 0x103);
#else
    F(0x101, 0x102, 0x103);
    G(0x201, 0x202, 0x203);
#endif
#if V == 2
    K(0x401, 0x402, 0x403);
#endif
}
