// Non-LTCG CRT strncpy (0x243880) stand-in for src/frontend/online/C_vt_003ABE54.cpp: opaque to the caller, pointers escape.
static void (*volatile g_e54Fp)();
static const void *volatile g_e54Esc[4];
static volatile int g_e54R;
extern "C" char *__cdecl strncpy(char *dst, const char *src, unsigned int n)
{
    g_e54Esc[0] = dst;
    g_e54Esc[1] = src;
    g_e54R = (int)n;
    g_e54Fp();
    return dst;
}
