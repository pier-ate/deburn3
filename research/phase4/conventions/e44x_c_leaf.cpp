extern volatile int g0, g1, g2;
void (*volatile g_fp)();
__declspec(noinline) void L3(int a, int b, int c) { g0 = a; g1 = b; g2 = c; }
