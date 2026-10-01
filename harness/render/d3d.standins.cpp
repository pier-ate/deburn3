// Stand-ins for d3d8ltcg.lib (XDK 5849), shared by the render harness drivers.
//
// d3d8ltcg.lib is LTCG intermediate code, so the game has its small functions inlined and its
// internal helpers on custom conventions. These copy the shape of what the game shows:
// - D3DDevice_GetRenderTarget2 / GetDepthStencilSurface2: inlined at 0x3C811 (render_015);
// - D3DVertexBuffer_Lock2 with flags 0: inlined at 0x3BFD3 (render_012), with the lib-internal
//   push-buffer reserve (0x3518E0, stdcall 2 args) and BlockOnTime (0x351770, time in EAX, flags
//   on the stack, ret 4);
// - D3DResource_AddRef (0x34C860): a copy of the real body. LTCG sees that it saves ESI and leaves
//   ECX and D3D__pDevice alone, and callers depend on that.
#include <xtl.h>

// The part of the device object (what D3D__pDevice points to) that the inlined code uses.
struct D3DDeviceState
{
    DWORD      *push;               // +0x0000 push-buffer write pointer
    DWORD      *pushLimit;          // +0x0004
    char        _pad8[0x2C - 0x8];
    DWORD       gpuTime;            // +0x002C
    DWORD      *gpuTimeRead;        // +0x0030
    char        _pad34[0xC60 - 0x34];
    D3DMATRIX   transform[10];      // +0x0C60 (D3DTS_WORLD at +0xDE0)
    char        _padEE0[0x1A04 - 0xEE0];
    D3DSurface *renderTarget;       // +0x1A04
    D3DSurface *zBuffer;            // +0x1A08
};

IDirect3DDevice8 *D3D__pDevice;                         // 0x0035FB48
DWORD g_d3dPushSize;                                    // 0x003609FC
#define DEV ((D3DDeviceState *)D3D__pDevice)

// 0x0034C860
ULONG WINAPI D3DResource_AddRef(D3DResource *pThis)
{
    D3DSurface *s = (D3DSurface *)pThis;
    if ((s->Common & 0xFFFF) == 0 && (s->Common & D3DCOMMON_TYPE_MASK) == D3DCOMMON_TYPE_SURFACE &&
        s->Parent != NULL)
        D3DResource_AddRef(s->Parent);
    DWORD c = ++s->Common;
    return c & 0xFFFF;
}

static inline void AddRefSurface(D3DSurface *s)
{
    if ((s->Common & 0xFFFF) == 0 && (s->Common & D3DCOMMON_TYPE_MASK) == D3DCOMMON_TYPE_SURFACE &&
        s->Parent != NULL)
        D3DResource_AddRef(s->Parent);
    s->Common++;
}

__forceinline D3DSurface *WINAPI D3DDevice_GetRenderTarget2()
{
    D3DSurface *s = DEV->renderTarget;
    if (s != NULL)
        AddRefSurface(s);
    return s;
}

__forceinline D3DSurface *WINAPI D3DDevice_GetDepthStencilSurface2()
{
    D3DSurface *s = DEV->zBuffer;
    if (s == NULL)
        return NULL;
    AddRefSurface(s);
    return s;
}

// 0x0034CBF0
void WINAPI D3DDevice_SetRenderTarget(D3DSurface *rt, D3DSurface *z) { DEV->renderTarget = rt; DEV->zBuffer = z; }

// 0x0034FBC0 (calls the allocator: clobbers the scratch registers)
void *(*g_allocHook)(DWORD);
D3DVertexBuffer *WINAPI D3DDevice_CreateVertexBuffer2(UINT length) { return (D3DVertexBuffer *)g_allocHook(length); }

// 0x003518E0: make room in the push buffer.
DWORD *(*g_spaceHook)(DWORD, DWORD);
DWORD *WINAPI D3D_MakeRequestedSpace(DWORD minimum, DWORD requested) { return g_spaceHook(minimum, requested); }

// 0x00351770: wait until the GPU passes `time`.
void (*g_waitHook)(DWORD);
DWORD *(*g_fenceHook)(DWORD);
DWORD *D3D_FindFence(DWORD time) { return g_fenceHook(time); }    // 0x00351580 (time in EAX)
void WINAPI D3D_BlockOnTime(DWORD time, DWORD flags)
{
    D3DDeviceState *dev = DEV;
    DWORD now = dev->gpuTime;
    if (now - time >= now - *dev->gpuTimeRead)
        return;
    if (time == now)
        g_waitHook(0);
    DWORD *slot = D3D_FindFence(time);
    if (slot == NULL)
        return;
    if (slot[1] > (DWORD)dev->push) {
        g_waitHook(flags);
        g_waitHook(time);
    }
    g_waitHook(time + 1);
    dev->gpuTimeRead = slot;
}

static __forceinline void BlockUntilNotBusy(D3DResource *res)
{
    D3DDeviceState *dev = DEV;
    DWORD *p = dev->push;
    if (p >= dev->pushLimit)
        p = D3D_MakeRequestedSpace(g_d3dPushSize / 2, g_d3dPushSize);
    p[0] = 0x41710;
    p[1] = 0;
    dev->push = p + 2;
    if (DEV != NULL) {
        DWORD lock = res->Lock;
        if (res->Common & 0x780000)
            D3D_BlockOnTime(DEV->gpuTime, 2);
        else if (lock != 0)
            D3D_BlockOnTime(lock, 0x10);
    }
}

__forceinline BYTE *WINAPI D3DVertexBuffer_Lock2(D3DVertexBuffer *vb, DWORD flags)
{
    if (!(flags & D3DLOCK_NOOVERWRITE))
        BlockUntilNotBusy(vb);
    return (BYTE *)(vb->Data | 0x80000000);
}

DWORD D3D__DirtyFlags;                                  // 0x0035FB50
DWORD *volatile g_pinDirtyFlags = &D3D__DirtyFlags;      // the lib takes its address somewhere

// Shape of the real SetTransform (0x0034D410), inlined at 0x43229 with a constant state: copy the
// matrix into the device and set that state's dirty bits from a table (0x0035BEB4). The rest
// (projection special case) folds away for D3DTS_WORLD.
extern const DWORD g_d3dDirtyFromTransform[10] = { 0, 0, 0x100, 0x100, 0x100, 0x100, 0x200, 0x200, 0x200, 0x200 };
__forceinline void WINAPI D3DDevice_SetTransform(D3DTRANSFORMSTATETYPE state, CONST D3DMATRIX *m)
{
    D3DDeviceState *dev = DEV;
    memcpy((BYTE *)dev + 0xC60 + state * sizeof(D3DMATRIX), m, sizeof(D3DMATRIX));
    D3D__DirtyFlags |= g_d3dDirtyFromTransform[state];
    if (state == D3DTS_PROJECTION)
        dev->_pad8[0] = 0;
}

DWORD g_d3dLastShader[2];
void WINAPI D3DDevice_SetVertexShader(DWORD handle) { g_d3dLastShader[0] = handle; }     // 0x0034F6D0
void WINAPI D3DDevice_SetPixelShader(DWORD handle) { g_d3dLastShader[1] = handle; }      // 0x0034E790

DWORD g_d3dStream[3];
void WINAPI D3DDevice_SetStreamSource(UINT n, D3DVertexBuffer *vb, UINT stride) { g_d3dStream[n] = (DWORD)vb + stride; }   // 0x0034EDB0

void *volatile g_pinD3D[] = {
    (void *)&D3DDevice_SetStreamSource,
    (void *)&D3DDevice_SetVertexShader, (void *)&D3DDevice_SetPixelShader, (void *)&D3DDevice_SetTransform,
    (void *)&D3DResource_AddRef, (void *)&D3DDevice_SetRenderTarget,
    (void *)&D3DDevice_CreateVertexBuffer2, (void *)&D3D_MakeRequestedSpace,
    (void *)&D3DDevice_GetRenderTarget2, (void *)&D3DDevice_GetDepthStencilSurface2,
    (void *)&D3DVertexBuffer_Lock2,
};
