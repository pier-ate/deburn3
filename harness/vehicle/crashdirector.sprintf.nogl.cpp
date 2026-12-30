// 0x243215 sprintf (CRT; cdecl, outside LTCG): non-/GL stand-in for src/vehicle/crashdirector.cpp (0x10C5F0).
static void (*volatile g_spFp)();
static const void *volatile g_spEscape;
extern "C" int __cdecl sprintf(char *buf, const char *fmt, ...)
{
    double align_need_ = 0.0; (void)align_need_;
    g_spEscape = buf;
    g_spEscape = fmt;
    g_spFp();
    buf[0] = 0;
    return 0;
}
