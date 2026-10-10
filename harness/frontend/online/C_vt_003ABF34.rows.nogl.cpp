// Non-LTCG CRT stand-ins for ShowRows 0x9FC20 (src/frontend/online/C_vt_003ABF34.cpp): ceil 0x243373,
// _snprintf 0x243816 (cdecl, pointers escape, out-buffer written, clobbers) and _ftol2 0x244DF0.
static volatile double g_rowsCeil;
static void (*volatile g_rowsCrtClob)();
extern "C" double __cdecl ceil(double x) { g_rowsCeil = x; g_rowsCrtClob(); return g_rowsCeil; }
static const void *volatile g_rowsEsc[2];
extern "C" int __cdecl _snprintf(char *buf, unsigned int n, const char *fmt, ...)
{
    g_rowsEsc[0] = buf;
    g_rowsEsc[1] = fmt;
    buf[0] = fmt[0];
    buf[n - 1] = 0;
    g_rowsCrtClob();
    return 0;
}
#include "../../audio/vehicleaudio.ftol2.nogl.cpp"
