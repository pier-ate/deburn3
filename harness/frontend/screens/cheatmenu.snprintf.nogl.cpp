// CRT _snprintf (0x243816) for src/frontend/screens/cheatmenu.cpp, compiled without /GL: as opaque to the LTCG
// callers as the library function (esc689 rule 1, harness/hud/timer.snprintf.nogl.cpp; esc690).
static void *volatile g_snpEscape;
extern "C" int __cdecl _snprintf(char *buf, unsigned int n, const char *fmt, ...)
{
    g_snpEscape = buf;
    g_snpEscape = (void *)fmt;
    buf[0] = fmt[0];
    buf[n - 1] = 0;
    return 0;
}
