// Non-LTCG CRT _snprintf (0x243816) and strncpy (0x243880) stand-ins for src/frontend/online/C_vt_003ABFAC.cpp:
// opaque to the caller, pointers escape, out-buffers written.
static void (*volatile g_fac_Fp)();
static const void *volatile g_fac_Esc[4];
static volatile int g_fac_R;
extern "C" int __cdecl _snprintf(char *buf, unsigned int n, const char *fmt, ...)
{
    g_fac_Esc[0] = buf;
    g_fac_Esc[1] = fmt;
    buf[0] = fmt[0];
    buf[n - 1] = 0;
    g_fac_Fp();
    return 0;
}
extern "C" char *__cdecl strncpy(char *dst, const char *src, unsigned int n)
{
    g_fac_Esc[2] = dst;
    g_fac_Esc[3] = src;
    g_fac_R = (int)n;
    g_fac_Fp();
    return dst;
}
