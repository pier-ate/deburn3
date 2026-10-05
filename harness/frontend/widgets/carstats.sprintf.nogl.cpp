// 0x243215 sprintf (CRT; cdecl, outside LTCG): non-/GL stand-in for src/frontend/widgets/carstats.cpp.
static void (*volatile g_spFp)();
static const void *volatile g_spEscape;
extern "C" int __cdecl sprintf(char *buf, const char *fmt, ...)
{
    g_spEscape = buf;
    g_spEscape = fmt;
    g_spFp();
    buf[0] = 0;
    return 0;
}
