// Non-LTCG stand-in for the CRT strncpy 0x243880 (called by HandlePlayerResult 0xFDBA0): opaque to the caller, pointers escape.
static void (*volatile g_joinNFp)();
static const void *volatile g_joinNEsc[4];
static volatile int g_joinNR;
extern "C" char *__cdecl strncpy(char *dst, const char *src, unsigned int n)
{
    g_joinNEsc[0] = dst;
    g_joinNEsc[1] = src;
    g_joinNR = (int)n;
    g_joinNFp();
    return dst;
}
