// Non-LTCG CRT strncpy (0x243880) stand-in for src/frontend/online/online_002.cpp: opaque to the caller, pointers escape.
static void (*volatile g_o2Fp)();
static const void *volatile g_o2Esc[4];
static volatile int g_o2R;
extern "C" char *__cdecl strncpy(char *dst, const char *src, unsigned int n)
{
    g_o2Esc[0] = dst;
    g_o2Esc[1] = src;
    g_o2R = (int)n;
    g_o2Fp();
    return dst;
}
