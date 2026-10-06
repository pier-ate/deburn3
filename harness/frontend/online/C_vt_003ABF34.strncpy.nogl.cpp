// Non-LTCG CRT strncpy (0x243880) stand-in for src/frontend/online/C_vt_003ABF34.cpp: opaque to the caller, pointers escape.
static void (*volatile g_f34sFp)();
static const void *volatile g_f34sEsc[4];
static volatile int g_f34sR;
extern "C" char *__cdecl strncpy(char *dst, const char *src, unsigned int n)
{
    g_f34sEsc[0] = dst;
    g_f34sEsc[1] = src;
    g_f34sR = (int)n;
    g_f34sFp();
    return dst;
}
