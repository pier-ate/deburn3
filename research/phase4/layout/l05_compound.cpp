// L05: where the then-arm of a single, && and || condition goes (non-return bodies, then a common tail).
volatile int g_sink; int g_a, g_b;
__declspec(noinline) void T() { g_sink = 1; }
__declspec(noinline) void E() { g_sink = 2; }
__declspec(noinline) void C1() { if (g_a) T(); g_sink = 9; }
__declspec(noinline) void C2() { if (g_a && g_b) T(); g_sink = 9; }
__declspec(noinline) void C3() { if (g_a || g_b) T(); g_sink = 9; }
__declspec(noinline) void C4() { if (g_a || g_b) T(); else E(); g_sink = 9; }
__declspec(noinline) void C5() { if (g_a && g_b) T(); else E(); g_sink = 9; }
__declspec(noinline) int R1() { if (g_a) return 4; T(); return 5; }
__declspec(noinline) int R2() { if (g_a && g_b) return 4; T(); return 5; }
__declspec(noinline) int R3() { if (g_a || g_b) return 4; T(); return 5; }
__declspec(noinline) void G3() { if (g_a || g_b) goto x; T(); return; x: E(); }
__declspec(noinline) void G4() { if (g_a) goto x; if (g_b) goto x; T(); return; x: E(); }
extern "C" __declspec(dllexport) void HarnessEntry() { C1(); C2(); C3(); C4(); C5(); g_sink = R1() + R2() + R3(); G3(); G4(); }
