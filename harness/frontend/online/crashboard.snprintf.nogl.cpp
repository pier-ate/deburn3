// Non-LTCG CRT stand-in for FillCrashBoardColumn 0x96FE0 (src/frontend/online/crashboard.cpp): _snprintf 0x243816
// (cdecl, pointers escape, out-buffer written, clobbers).
static const void *volatile g_sfEsc[2];
static void (*volatile g_sfClob)();
extern "C" int __cdecl _snprintf(char *buf, unsigned int n, const char *fmt, ...)
{
    g_sfEsc[0] = buf;
    g_sfEsc[1] = fmt;
    buf[0] = fmt[0];
    buf[n - 1] = 0;
    g_sfClob();
    return 0;
}
