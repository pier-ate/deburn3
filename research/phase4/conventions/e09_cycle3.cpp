// E09: 3-cycle F->G->H->F, plus a leaf L called from H (and from the entry).
volatile int g0, g1, g2, g3;
void G(int a, int b, int c);
void H(int a, int b, int c);
__declspec(noinline) void L(int a, int b, int c) { g0 = a; g1 = b; g2 = c; }
__declspec(noinline) void F(int a, int b, int c) { g0 = a; g1 = b; g2 = c; if (g3) G(a, b, c); }
__declspec(noinline) void G(int a, int b, int c) { g1 = a; g2 = b; g0 = c; if (g3 > 1) H(c, b, a); }
__declspec(noinline) void H(int a, int b, int c) { g2 = a; g0 = b; g1 = c; L(a, b, c); if (g3 > 2) F(c, b, a); }
extern "C" __declspec(dllexport) void HarnessEntry()
{
#if V == 1
    H(0x301, 0x302, 0x303);
#elif V == 2
    G(0x201, 0x202, 0x203);
#else
    F(0x101, 0x102, 0x103);
#endif
}
