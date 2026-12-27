// 0x243215 sprintf (CRT; cdecl, outside LTCG): non-/GL stand-in for Start 0x73CE0.
static void (*volatile g_sbSpFp)();
static const void *volatile g_sbSpEscape;
extern "C" int __cdecl sprintf(char *buf, const char *fmt, ...)
{
    double align_need_ = 0.0; (void)align_need_;
    g_sbSpEscape = buf;
    g_sbSpEscape = fmt;
    g_sbSpFp();
    buf[0] = 0;
    return 0;
}
