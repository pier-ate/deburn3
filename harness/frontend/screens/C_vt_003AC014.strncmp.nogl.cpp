// Non-LTCG CRT stand-ins for 0x77BC0: strncmp (0x2439B0) and atol (0x243A41): opaque to the caller
// (clobber EAX/ECX/EDX and XMM, pointer arguments escape).
static void (*volatile g_fp)();
static const char *volatile g_a, *volatile g_b;
static volatile int g_r;
extern "C" int __cdecl strncmp(const char *a, const char *b, unsigned int n)
{
    g_a = a;
    g_b = b;
    g_r = (int)n;
    g_fp();
    return g_r;
}
extern "C" long __cdecl atol(const char *s)
{
    g_a = s;
    g_fp();
    return g_r;
}
