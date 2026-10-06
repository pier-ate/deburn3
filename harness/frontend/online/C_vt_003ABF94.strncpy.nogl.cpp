// Non-LTCG CRT strncpy (0x243880) stand-in for src/frontend/online/C_vt_003ABF94.cpp: opaque to the caller, pointers escape.
static void (*volatile g_f94Fp)();
static const void *volatile g_f94Esc[4];
static volatile int g_f94R;
extern "C" char *__cdecl strncpy(char *dst, const char *src, unsigned int n)
{
    g_f94Esc[0] = dst;
    g_f94Esc[1] = src;
    g_f94R = (int)n;
    g_f94Fp();
    return dst;
}
