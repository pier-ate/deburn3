// strncpy (libcmtd, non-LTCG) for src/cg1/online/xnetlink.cpp.
#include <string.h>
static void (*volatile g_ncpyFp)();
const void *volatile g_ncpyEsc;
extern "C" char *strncpy(char *dst, const char *src, size_t n)
{
    g_ncpyEsc = dst;
    g_ncpyEsc = src;
    g_ncpyFp();
    dst[0] = src[n];
    return dst;
}
