// Stand-ins for the XAPI pool allocator (native code in the game: XMemAlloc 0x1D2879, XMemFree 0x1D2919) that
// d3d8ltcg.lib's inlined CreateTexture2 calls in InitCubeProbe 0x40B90. Undefined, both resolve to one address.
#include <xtl.h>

static LPVOID (*volatile g_xmemAlloc)(SIZE_T, DWORD);
static VOID (*volatile g_xmemFree)(PVOID, DWORD);

LPVOID WINAPI XMemAlloc(SIZE_T size, DWORD attributes) { return g_xmemAlloc(size, attributes); }
VOID WINAPI XMemFree(PVOID address, DWORD attributes) { g_xmemFree(address, attributes); }
