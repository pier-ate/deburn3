// rand (CRT, 0x243D95) compiled without /GL: a call that clobbers EAX/ECX/EDX and the SSE registers.
static void (*volatile g_rnFp)();
static volatile int g_rnSeed;
extern "C" int __cdecl rand(void)
{
    g_rnFp();
    g_rnSeed = g_rnSeed * 214013 + 2531011;
    return (g_rnSeed >> 16) & 0x7FFF;
}
