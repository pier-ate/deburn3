// XAPI XPhysicalAlloc (non-LTCG stand-in, standard stdcall, result escapes).
#include <xtl.h>
#include "common/pin.h"

static void (*volatile g_xpaFp)();
static volatile DWORD g_xpaSink[2];

LPVOID WINAPI XPhysicalAlloc(SIZE_T size, ULONG_PTR highest, ULONG_PTR align, DWORD protect)
{
    g_xpaSink[0] = size + highest + align + protect;
    g_xpaFp();
    return (LPVOID)g_xpaSink[1];
}
PIN_FUNC(XPhysicalAlloc);
