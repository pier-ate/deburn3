// S02: which "case 3" bodies keep a 4th label (jump table) although the case does nothing in the output?
volatile int g_sink;
__declspec(noinline) void A(int x) { g_sink = x; }
__declspec(noinline) void B(int x) { g_sink = x + 1; }
__declspec(noinline) void C(int x) { g_sink = x + 2; }
inline void Nop(int) {}
struct S { int m; };
int g_m;
__declspec(noinline) void R1(int a) { switch (g_m) { case 0: A(a); break; case 1: B(a); break; case 2: C(a); break; case 3: return; } }
__declspec(noinline) void R2(int a) { switch (g_m) { case 0: A(a); break; case 1: B(a); break; case 2: C(a); break; case 3: Nop(a); break; } }
__declspec(noinline) void R3(int a) { int t = 0; switch (g_m) { case 0: A(a); break; case 1: B(a); break; case 2: C(a); break; case 3: t = 1; break; } }
__declspec(noinline) void R4(int a) { switch (g_m) { case 0: A(a); break; case 1: B(a); break; case 2: C(a); break; case 3: ; } g_sink = 5; }
__declspec(noinline) void R5(int a) { switch (g_m) { case 0: A(a); return; case 1: B(a); return; case 2: C(a); return; case 3: return; } }
__declspec(noinline) void R6(int a) { switch (g_m) { case 0: A(a); break; case 1: B(a); break; case 2: C(a); break; case 3: break; default: break; } }
__declspec(noinline) void R7(int a) { switch (g_m) { case 3: break; case 0: A(a); break; case 1: B(a); break; case 2: C(a); break; } }
__declspec(noinline) void R8(int a) { switch (g_m) { case 0: A(a); break; case 1: B(a); break; case 2: C(a); break; case 3: break; case 4: break; } }
extern "C" __declspec(dllexport) void HarnessEntry() { R1(1); R2(2); R3(3); R4(4); R5(5); R6(6); R7(7); R8(8); }
