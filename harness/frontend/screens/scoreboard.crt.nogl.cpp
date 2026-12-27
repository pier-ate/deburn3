// 0x243816 _snprintf: CRT code the game's link couldn't see into, so compiled without /GL (esc251, from
// decompdecomp's harness).
void *volatile g_snprintfEsc[2];
extern "C" int __cdecl _snprintf(char *buf, unsigned int n, const char *fmt, ...)
{
    g_snprintfEsc[0] = buf;
    g_snprintfEsc[1] = (void *)fmt;
    buf[0] = fmt[0];
    buf[n - 1] = 0;
    return 0;
}
