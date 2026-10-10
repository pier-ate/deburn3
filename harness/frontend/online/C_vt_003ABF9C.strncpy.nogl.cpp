// Non-LTCG CRT strncpy (0x243880) stand-in for src/frontend/online/C_vt_003ABF9C.cpp: opaque to the caller, pointers escape.
static void (*volatile g_b9cStrFp)();
static const void *volatile g_b9cStrEsc[4];
static volatile int g_b9cStrR;
extern "C" char *__cdecl strncpy(char *dst, const char *src, unsigned int n)
{
    g_b9cStrEsc[0] = dst;
    g_b9cStrEsc[1] = src;
    g_b9cStrR = (int)n;
    g_b9cStrFp();
    return dst;
}
