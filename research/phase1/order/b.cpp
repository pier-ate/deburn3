// Phase 1.5 ordering test: unit b
extern volatile int g_b;
volatile int g_b;
int c_f0(int);
int c_f1(int);
int c_f2(int);
int c_f3(int);
__declspec(noinline) int b_f0(int x) { g_b += x * 3; if (x > 0) return c_f1(x - 1) + g_b; return g_b ^ 0; }
__declspec(noinline) int b_f1(int x) { g_b += x * 4; if (x > 1) return c_f2(x - 1) + g_b; return g_b ^ 1; }
__declspec(noinline) int b_f2(int x) { g_b += x * 5; if (x > 2) return c_f3(x - 1) + g_b; return g_b ^ 2; }
__declspec(noinline) int b_f3(int x) { g_b += x * 6; if (x > 3) return c_f0(x - 1) + g_b; return g_b ^ 3; }
