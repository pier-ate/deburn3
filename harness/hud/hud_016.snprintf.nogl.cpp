// CRT _snprintf (0x243816) for src/hud/hud_016.cpp, compiled without /GL (HUD_SNPRINTF_NOGL in
// hud_016.standins.cpp): as opaque to the LTCG callers as the library function. esc689: with the /GL leaf
// stand-in of hud_text_standins.h CB3HUDTimer::Refresh 0x5A640 scored 6 (its m_shown store scheduled before the
// seconds subtraction); the whole-program link, which calls the real CRT, matched.
static void *volatile g_snpEscape;
extern "C" int __cdecl _snprintf(char *buf, unsigned int n, const char *fmt, ...)
{
    g_snpEscape = buf;
    g_snpEscape = (void *)fmt;
    buf[0] = fmt[0];
    buf[n - 1] = 0;
    return 0;
}
