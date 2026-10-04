// Non-LTCG strncmp stand-in (0x2439B0): opaque to the caller (clobbers EAX/ECX/EDX and XMM).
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
