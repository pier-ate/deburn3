// S01: case count threshold for a jump table, dense cases 0..N-1, int switch value, no default.
volatile int g_sink;
__declspec(noinline) void A(int x) { g_sink = x; }
__declspec(noinline) void B(int x) { g_sink = x + 1; }
__declspec(noinline) void C(int x) { g_sink = x + 2; }
__declspec(noinline) void D(int x) { g_sink = x + 3; }
__declspec(noinline) void E(int x) { g_sink = x + 4; }
int g_m;
__declspec(noinline) void N3(int a) { switch (g_m) { case 0: A(a); break; case 1: B(a); break; case 2: C(a); break; } }
__declspec(noinline) void N3e(int a) { switch (g_m) { case 0: A(a); break; case 1: B(a); break; case 2: C(a); break; case 3: break; } }
__declspec(noinline) void N4(int a) { switch (g_m) { case 0: A(a); break; case 1: B(a); break; case 2: C(a); break; case 3: D(a); break; } }
__declspec(noinline) void N3d(int a) { switch (g_m) { case 0: A(a); break; case 1: B(a); break; case 2: C(a); break; default: g_sink = 9; break; } }
__declspec(noinline) void N3e2(int a) { switch (g_m) { case 0: A(a); break; case 1: B(a); break; case 2: C(a); break; case 3: g_sink = 7; break; } }
__declspec(noinline) void N3u(int a) { switch ((unsigned)g_m) { case 0: A(a); break; case 1: B(a); break; case 2: C(a); break; case 3: break; } }
extern "C" __declspec(dllexport) void HarnessEntry() { N3(1); N3e(2); N4(3); N3d(4); N3e2(5); N3u(6); }
