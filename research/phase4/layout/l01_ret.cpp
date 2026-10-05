// L01: placement of a constant early-return block after an || / && test (0x1785C0 shape).
volatile int g_sink; int g_t[16];
__declspec(noinline) bool F(int a) { g_sink = a; return g_t[a] != 0; }
__declspec(noinline) int G(int a, int b) { g_sink = a + b; return g_t[b]; }
__declspec(noinline) int L1(unsigned char s, int b) { if (s == 0xFF || !F(b)) return 4; return G(s, b); }
__declspec(noinline) int L2(unsigned char s, int b) { if (s != 0xFF && F(b)) return G(s, b); return 4; }
__declspec(noinline) int L3(unsigned char s, int b) { int r; if (s == 0xFF || !F(b)) r = 4; else r = G(s, b); return r; }
__declspec(noinline) int L4(unsigned char s, int b) { if (s == 0xFF) return 4; if (!F(b)) return 4; return G(s, b); }
__declspec(noinline) int L5(unsigned char s, int b) { if (s == 0xFF) goto fail; if (F(b)) return G(s, b); fail: return 4; }
__declspec(noinline) int L6(unsigned char s, int b) { if (s != 0xFF) { if (F(b)) return G(s, b); } return 4; }
__declspec(noinline) int L7(unsigned char s, int b) { if (s != 0xFF && F(b)) return G(s, b); else return 4; }
__declspec(noinline) int L8(unsigned char s, int b) { if (s == 0xFF) return 4; if (F(b)) return G(s, b); return 4; }
__declspec(noinline) int L9(unsigned char s, int b) { return (s == 0xFF || !F(b)) ? 4 : G(s, b); }
extern "C" __declspec(dllexport) void HarnessEntry() { g_sink = L1(1,2)+L2(1,2)+L3(1,2)+L4(1,2)+L5(1,2)+L6(1,2)+L7(1,2)+L8(1,2)+L9(1,2); }
