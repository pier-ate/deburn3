// E30: does the caller pop arguments of a function that never returns?
volatile int g0, g1;
void (*volatile g_fp)();
#if V == 1
__declspec(noreturn) void Die(int a, int b);
#else
void Die(int a, int b);
#endif
void Die(int a, int b)
{
    { const void *p = &a; (void)p; }
    { const void *q = &b; (void)q; }
    g0 = a;
    for (;;) { g_fp(); g1 = b; }
}
extern "C" __declspec(dllexport) int HarnessEntry(int k)
{
    if (k == 6)
        Die(g0, 0);
    return g1 + k;
}
