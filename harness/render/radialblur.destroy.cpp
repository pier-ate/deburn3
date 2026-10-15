// D3D_DestroyResource (0x34C750, resource in EDI) for ResetBlurDeviceState 0x31800.
#include <xtl.h>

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
