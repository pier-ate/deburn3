// Non-LTCG CRT strncpy (0x243880) stand-in for src/frontend/online/C_vt_003ABE7C.cpp: opaque to the caller, pointers escape.
static void (*volatile g_e7cFp)();
static const void *volatile g_e7cEsc[4];
static volatile int g_e7cR;
extern "C" char *__cdecl strncpy(char *dst, const char *src, unsigned int n)
{
    g_e7cEsc[0] = dst;
    g_e7cEsc[1] = src;
    g_e7cR = (int)n;
    g_e7cFp();
    return dst;
}
