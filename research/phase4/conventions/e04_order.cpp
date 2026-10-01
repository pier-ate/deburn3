// E04: does compile order (caller before callee, cycles) change the convention?
volatile int g0, g1, g2, g3;
#if V == 1   // caller defined first, callee declared only
void F3(int a, int b, int c);
extern "C" __declspec(dllexport) void HarnessEntry() { F3(0x301, 0x302, 0x303); }
__declspec(noinline) void F3(int a, int b, int c) { g0 = a; g1 = b; g2 = c; }
#elif V == 2 // mutual recursion: F3 -> G -> F3
void G(int n);
__declspec(noinline) void F3(int a, int b, int c) { g0 = a; g1 = b; g2 = c; if (g3) G(a); }
__declspec(noinline) void G(int n) { if (n > 0) F3(n - 1, 0x312, 0x313); g3 = n; }
extern "C" __declspec(dllexport) void HarnessEntry() { F3(0x301, 0x302, 0x303); G(5); }
#elif V == 3 // self recursion
__declspec(noinline) void F3(int a, int b, int c) { g0 = a; g1 = b; g2 = c; if (g3) F3(a - 1, b, c); }
extern "C" __declspec(dllexport) void HarnessEntry() { F3(0x301, 0x302, 0x303); }
#endif
