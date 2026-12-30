// strncpy (libcmtd, non-LTCG) for src/cg1/online/xnetlink.cpp.
#include <string.h>
static void (*volatile g_ncpyFp)();
const void *volatile g_ncpyEsc;
