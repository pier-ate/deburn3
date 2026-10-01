// D3D stand-ins for the cg1 harness drivers. The real functions are d3d8ltcg.lib CIL, so LTCG
// gives them register conventions (the resource arrives in ECX).
#include "cg1/packedtexture.h"

// Shaped like 0x351B50 / 0x34C970: a device global, the resource's Common in EDX/EAX, a surface's
// parent at +0x14, then a wait helper that takes EAX plus a pushed argument.
struct CD3DDeviceStub { char m_pad[0x2C]; DWORD m_fence; };
CD3DDeviceStub *g_d3dDevice;
int g_d3dSink;
volatile DWORD g_d3dHwFence;           // the GPU's read-back fence (IsBusy is not pure)
void D3DWait(DWORD fence, int flags)
{
    g_d3dSink += fence + flags;
}
#define D3D_GPUREFS 0x780000
static inline D3DResource *D3DParent(D3DResource *res) { return (D3DResource *)((DWORD *)res)[5]; }

__declspec(noinline) void WINAPI D3DResource_BlockUntilNotBusy(D3DResource *res)
{
    CD3DDeviceStub *dev = g_d3dDevice;
    if (!dev)
        return;
    DWORD common = res->Common;
    if ((common & D3DCOMMON_TYPE_MASK) == D3DCOMMON_TYPE_SURFACE) {
        D3DResource *parent = D3DParent(res);
        if (parent) {
            if ((common & D3D_GPUREFS) || (parent->Common & D3D_GPUREFS)) {
                D3DWait(dev->m_fence, 2);
                return;
            }
            res = parent;
        }
    }
    common = res->Common;
    DWORD lock = res->Lock;
    if (common & D3D_GPUREFS) {
        D3DWait(dev->m_fence, 2);
        return;
    }
    if (lock)
        D3DWait(lock, 0x10);
}

__declspec(noinline) BOOL WINAPI D3DResource_IsBusy(D3DResource *res)
{
    CD3DDeviceStub *dev = g_d3dDevice;
    DWORD common = res->Common;
    if ((common & D3DCOMMON_TYPE_MASK) == D3DCOMMON_TYPE_SURFACE) {
        D3DResource *parent = D3DParent(res);
        if (parent) {
            if ((common & D3D_GPUREFS) || (parent->Common & D3D_GPUREFS))
                return TRUE;
            res = parent;
        }
    }
    if (res->Common & D3D_GPUREFS)
        return TRUE;
    if (res->Lock && dev && res->Lock > g_d3dHwFence) {
        dev->m_fence = g_d3dHwFence;    // refresh the cached fence
        return TRUE;
    }
    return FALSE;
}

// d3d8ltcg.lib's D3DResource_Register, which LTCG inlines into its callers: offset -> address;
// push-buffer data stays virtual, everything else becomes a physical address.
__forceinline void WINAPI D3DResource_Register(D3DResource *pThis, void *pBase)
{
    DWORD type = pThis->Common & D3DCOMMON_TYPE_MASK;
    DWORD data = pThis->Data + (DWORD)pBase;
    if (type != D3DCOMMON_TYPE_PUSHBUFFER)
        data &= 0x0FFFFFFF;
    pThis->Data = data;
}
// Taking the address emits an external copy; LTCG still inlines the force-inline body across
// modules, as the real d3d8ltcg.lib code is inlined into the game.
void *volatile g_pinRegister = (void *)&D3DResource_Register;
