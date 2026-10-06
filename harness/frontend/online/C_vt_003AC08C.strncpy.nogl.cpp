// Non-LTCG CRT strncpy (0x243880) stand-in for src/frontend/online/C_vt_003AC08C.cpp: opaque, pointers escape.
static void (*volatile g_f8Fp)();
static const void *volatile g_f8Esc[4];
static volatile int g_f8R;
extern "C" char *__cdecl strncpy(char *dst, const char *src, unsigned int n)
{
    g_f8Esc[0] = dst;
    g_f8Esc[1] = src;
    g_f8R = (int)n;
    g_f8Fp();
    return dst;
}
