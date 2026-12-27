// Stand-ins for d3d8ltcg.lib (XDK 5849), shared by the render harness drivers.
//
// d3d8ltcg.lib is LTCG intermediate code, so the game has its small functions inlined and its
// internal helpers on custom conventions. These copy the shape of what the game shows:
// - D3DDevice_GetRenderTarget2 / GetDepthStencilSurface2: inlined at 0x3C811 (render/pushrendertarget);
// - D3DVertexBuffer_Lock2 with flags 0: inlined at 0x3BFD3 (render/createshape), with the lib-internal
//   push-buffer reserve (0x3518E0, stdcall 2 args) and BlockOnTime (0x351770, time in EAX, flags
//   on the stack, ret 4);
// - D3DResource_AddRef (0x34C860): a copy of the real body. LTCG sees that it saves ESI and leaves
//   ECX and D3D__pDevice alone, and callers depend on that.
#include <xtl.h>
#include "core/conv.h"

// The part of the device object (what D3D__pDevice points to) that the inlined code uses.
struct D3DDeviceState
{
    DWORD      *push;               // +0x0000 push-buffer write pointer
    DWORD      *pushLimit;          // +0x0004
    DWORD       stateFlags;         // +0x0008 (0x800: inside Begin/End; 0x1000: kick at End)
    char        _padC[0x2C - 0xC];
    DWORD       gpuTime;            // +0x002C
    DWORD      *gpuTimeRead;        // +0x0030
    char        _pad34[0xC60 - 0x34];
    D3DMATRIX   transform[10];      // +0x0C60 (D3DTS_WORLD at +0xDE0)
    char        _padEE0[0x1A04 - 0xEE0];
    D3DSurface *renderTarget;       // +0x1A04
    D3DSurface *zBuffer;            // +0x1A08
    char        _pad1A0C[0x1AC0 - 0x1A0C];
    D3DTILE     tiles[D3DTILE_MAXTILES];    // +0x1AC0
    char        _pad1B80[0x1C28 - 0x1B80];
    DWORD       tagAllocator[1];    // +0x1C28 (Z-compression tag allocator)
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
        ((char *)dev)[8] = 0;
}

DWORD g_d3dLastShader[2];
void WINAPI D3DDevice_SetVertexShader(DWORD handle) { g_d3dLastShader[0] = handle; }     // 0x0034F6D0
void WINAPI D3DDevice_SetPixelShader(DWORD handle) { g_d3dLastShader[1] = handle; }      // 0x0034E790

DWORD g_d3dStream[3];
void WINAPI D3DDevice_SetStreamSource(UINT n, D3DVertexBuffer *vb, UINT stride) { g_d3dStream[n] = (DWORD)vb + stride; }   // 0x0034EDB0

// Immediate mode (Begin/End and the SetVertexData family), inlined from the library at
// 0x3BBFA-0x3BF89 (render/skids.cpp DrawSkids). Each write reserves push-buffer space the same way.
static __forceinline DWORD *D3D_ReservePush(D3DDeviceState *dev)
{
    DWORD *p = dev->push;
    if (p >= dev->pushLimit)
        p = D3D_MakeRequestedSpace(g_d3dPushSize / 2, g_d3dPushSize);
    return p;
}

// 0x00358FB0: brings the lazily-set device state up to date before drawing (reads the dirty flags
// and the device itself; no arguments).
void (*g_setStateHook)(DWORD);
void D3D_SetStateUP() { if (D3D__DirtyFlags) g_setStateHook(D3D__DirtyFlags); }

// 0x00351490: stdcall, one argument (a BYTE flag).
void (*g_kickHook)(int);
void WINAPI D3D_KickOff(BOOL wait) { g_kickHook(wait); }

__forceinline void WINAPI D3DDevice_Begin(D3DPRIMITIVETYPE type)
{
    D3DDeviceState *dev = DEV;
    D3D_SetStateUP();
    DWORD *p = D3D_ReservePush(dev);
    p[0] = 0x417FC;                         // NV097_SET_BEGIN_END
    p[1] = type;
    dev->stateFlags |= 0x800;
    dev->push = p + 2;
}

// esc488: D3D_END_OUTOFLINE (defined by a TU's driver before including this file) keeps End a call,
// for TUs whose game functions call 0x00350320 (RenderBloom 0x3E520 x3, CompositeView 0x3DA90).
#ifdef D3D_END_OUTOFLINE
__declspec(noinline) void WINAPI D3DDevice_End()
#else
__forceinline void WINAPI D3DDevice_End()
#endif
{
    D3DDeviceState *dev = DEV;
    DWORD *p = D3D_ReservePush(dev);
    p[0] = 0x417FC;
    p[1] = 0;
    dev->push = p + 2;
    DWORD flags = dev->stateFlags;
    dev->stateFlags = flags & ~0x1800;
    if (flags & 0x1000)
        D3D_KickOff(TRUE);
}

__forceinline void WINAPI D3DDevice_SetVertexDataColor(INT reg, D3DCOLOR c)
{
    D3DDeviceState *dev = DEV;
    DWORD *p = D3D_ReservePush(dev);
    p[0] = (1 << 18) | (0x1940 + reg * 4);  // NV097_SET_VERTEX_DATA4UB
    p[1] = (c & 0xFF00FF00) | ((c >> 16) & 0xFF) | ((c & 0xFF) << 16);
    dev->push = p + 2;
}

__forceinline void WINAPI D3DDevice_SetVertexData2f(INT reg, float a, float b)
{
    D3DDeviceState *dev = DEV;
    DWORD *p = D3D_ReservePush(dev);
    p[0] = (2 << 18) | (0x1880 + reg * 8);  // NV097_SET_VERTEX_DATA2F_M
    ((float *)p)[1] = a;
    ((float *)p)[2] = b;
    dev->push = p + 3;
}

__forceinline void WINAPI D3DDevice_SetVertexData4f(INT reg, float a, float b, float c, float d)
{
    D3DDeviceState *dev = DEV;
    DWORD *p = D3D_ReservePush(dev);
    // esc493: NOT the library's behaviour for D3DVSDE_VERTEX (-1): d3d8ltcg.lib writes NV097_SET_VERTEX4F
    // (header 0x101518) for it. The game's trail/skid quads pass D3DVSDE_POSITION (0x101A00 at 0x372B6,
    // 0x3BE5C); write that in the source. Left as is so no includer's code size changes.
    if (reg == D3DVSDE_VERTEX)
        reg = 0;
    p[0] = (4 << 18) | (0x1A00 + reg * 16); // NV097_SET_VERTEX_DATA4F_M
    ((float *)p)[1] = a;
    ((float *)p)[2] = b;
    ((float *)p)[3] = c;
    ((float *)p)[4] = d;
    dev->push = p + 5;
}

void *volatile g_pinD3D[] = {
    (void *)&D3D_SetStateUP, (void *)&D3D_KickOff, (void *)&D3DDevice_Begin, (void *)&D3DDevice_End,
    (void *)&D3DDevice_SetVertexDataColor, (void *)&D3DDevice_SetVertexData2f, (void *)&D3DDevice_SetVertexData4f,
    (void *)&D3DDevice_SetStreamSource,
    (void *)&D3DDevice_SetVertexShader, (void *)&D3DDevice_SetPixelShader, (void *)&D3DDevice_SetTransform,
    (void *)&D3DResource_AddRef, (void *)&D3DDevice_SetRenderTarget,
    (void *)&D3DDevice_CreateVertexBuffer2, (void *)&D3D_MakeRequestedSpace,
    (void *)&D3DDevice_GetRenderTarget2, (void *)&D3DDevice_GetDepthStencilSurface2,
    (void *)&D3DVertexBuffer_Lock2,
};

// 0x003568C5: releases a tile's Z-compression tags (tile index in EBX, two stack args, ret 8).
// The index is homed in EBX by giving the stand-in two earlier-created long-lived locals (ESI,
// EDI) and using it twice after an opaque call.
void (*g_tagHook)(DWORD);
DWORD g_tagA, g_tagB;
void WINAPI D3D_FreeTileTags(DWORD index, DWORD *allocator, DWORD zOffset)
{
    CONV_STACK(allocator); CONV_STACK(zOffset);
    DWORD a = g_tagA, b = g_tagB;
    g_tagHook(*allocator + zOffset);
    g_tagHook(a + index);
    g_tagHook(b + index);
    g_tagHook(a + b);
}

// 0x0034E0E0: index in EAX, tile in ECX, caller-pop.
void (*g_tileHook)(DWORD);
void D3D_SetTileNoWait(DWORD index, const D3DTILE *tile)
{
    g_tagA = index;
    g_tagB = tile->Pitch;
    g_tileHook(0);
}

// D3DDevice_SetTile (0x0034E1B0-ish), inlined by the game at 0x3D57A.
__forceinline void WINAPI D3DDevice_SetTile(DWORD index, CONST D3DTILE *tile)
{
    D3D_BlockOnTime(DEV->gpuTime, 2);
    if (tile == NULL) {
        D3DDeviceState *dev = DEV;
        D3D_FreeTileTags(index, dev->tagAllocator, dev->tiles[index].ZOffset);
        memset(&dev->tiles[index], 0, sizeof(D3DTILE));
    } else {
        D3D_SetTileNoWait(index, tile);
    }
}
void *volatile g_pinSetTile = (void *)&D3DDevice_SetTile;
