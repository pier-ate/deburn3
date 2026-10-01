// Phase 1.5 ordering test: unit c
extern volatile int g_c;
volatile int g_c;
int a_f0(int);
int a_f1(int);
int a_f2(int);
int a_f3(int);
__declspec(noinline) int c_f0(int x) { g_c += x * 3; if (x > 0) return a_f1(x - 1) + g_c; return g_c ^ 0; }
__declspec(noinline) int c_f1(int x) { g_c += x * 4; if (x > 1) return a_f2(x - 1) + g_c; return g_c ^ 1; }
__declspec(noinline) int c_f2(int x) { g_c += x * 5; if (x > 2) return a_f3(x - 1) + g_c; return g_c ^ 2; }
__declspec(noinline) int c_f3(int x) { g_c += x * 6; if (x > 3) return a_f0(x - 1) + g_c; return g_c ^ 3; }
