// Phase 1.5 ordering test: unit a
extern volatile int g_a;
volatile int g_a;
int b_f0(int);
int b_f1(int);
int b_f2(int);
int b_f3(int);
__declspec(noinline) int a_f0(int x) { g_a += x * 3; if (x > 0) return b_f1(x - 1) + g_a; return g_a ^ 0; }
__declspec(noinline) int a_f1(int x) { g_a += x * 4; if (x > 1) return b_f2(x - 1) + g_a; return g_a ^ 1; }
__declspec(noinline) int a_f2(int x) { g_a += x * 5; if (x > 2) return b_f3(x - 1) + g_a; return g_a ^ 2; }
__declspec(noinline) int a_f3(int x) { g_a += x * 6; if (x > 3) return b_f0(x - 1) + g_a; return g_a ^ 3; }
