// Non-LTCG _stricmp stand-in: opaque to the caller (clobbers EAX/ECX/EDX and XMM).
static void (*volatile g_fp)();
static const char *volatile g_a, *volatile g_b;
static volatile int g_r;
extern "C" int __cdecl _stricmp(const char *a, const char *b)
{
    g_a = a;
    g_b = b;
    g_fp();
    return g_r;
}
