// d3d8ltcg.lib's D3DResource_Release (0x34C8A0) and the D3D_DestroyResource it calls (0x34C750).
// Release is recursive (a surface releases its parent), so it keeps its declared WINAPI convention,
// yet LTCG still inlines its body into game code: force-inline plus a taken address reproduces that.
// DestroyResource takes the resource in EDI (custom convention): it holds the type in ESI across its
// calls and uses the resource after them.
#include <xtl.h>
#include "common/conv.h"

static void (*volatile g_d3dFree)(void *, DWORD);
volatile DWORD g_d3dDestroySink;

__declspec(noinline) void D3D_DestroyResource(D3DResource *res)
{
    DWORD type = res->Common & D3DCOMMON_TYPE_MASK;
    if (type != D3DCOMMON_TYPE_SURFACE || (int)res->Common < 0)
        g_d3dFree(res, 1);
    g_d3dFree(res, 2);
    if (type == D3DCOMMON_TYPE_SURFACE)
        g_d3dDestroySink = res->Data;
    g_d3dFree(res, 0x24800000);
}

__forceinline ULONG WINAPI D3DResource_Release(D3DResource *res)
{
    DWORD common = res->Common;
    if ((common & D3DCOMMON_REFCOUNT_MASK) == 1) {
        if ((common & D3DCOMMON_TYPE_MASK) == D3DCOMMON_TYPE_SURFACE) {
            D3DResource *parent = (D3DResource *)((DWORD *)res)[5];
            if (parent)
                D3DResource_Release(parent);
        }
        common = res->Common;
        if (!(common & D3DCOMMON_INTREFCOUNT_MASK)) {
            D3D_DestroyResource(res);
            return 0;
        }
    }
    res->Common = --common;
    return common & D3DCOMMON_REFCOUNT_MASK;
}
void *volatile g_pinRelease = (void *)&D3DResource_Release;
