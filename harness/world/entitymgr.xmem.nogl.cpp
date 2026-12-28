// 0x1D2879 XMemAlloc and 0x1D2919 XMemFree (XAPI, native code) for d3d8ltcg.lib's CreateVertexBuffer2 in
// CB3World::Construct (h13v): undefined, both landed on one address.
#include <xtl.h>
static void *(*volatile g_xmAlloc)(DWORD);
static void (*volatile g_xmFree)(void *);
LPVOID WINAPI XMemAlloc(SIZE_T size, DWORD attributes) { return g_xmAlloc((DWORD)size + attributes); }
VOID WINAPI XMemFree(PVOID address, DWORD attributes) { g_xmFree(address); g_xmAlloc(attributes); }
