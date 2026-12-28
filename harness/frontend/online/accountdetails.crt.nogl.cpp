// Non-LTCG CRT stand-ins for eatos Slot0 (0x8F580): _snprintf 0x243816 and strncpy 0x243880 (cdecl, pointers escape).
static const void *volatile g_crEsc[4];
static void (*volatile g_crClob)();
extern "C" int __cdecl _snprintf(char *buf, unsigned int n, const char *fmt, ...)
{
    g_crEsc[0] = buf;
    g_crEsc[1] = fmt;
    buf[0] = fmt[0];
    buf[n - 1] = 0;
    g_crClob();
    return 0;
}
static volatile double g_crCeil;
extern "C" double __cdecl ceil(double x) { g_crCeil = x; g_crClob(); return g_crCeil; }
extern "C" char *__cdecl strncpy(char *dst, const char *src, unsigned int n)
{
    g_crEsc[2] = dst;
    g_crEsc[3] = src;
    g_crClob();
    return dst + n;
}
