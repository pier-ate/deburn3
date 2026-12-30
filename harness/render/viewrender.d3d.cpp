// D3D for src/render/viewrender.cpp: the real d3d8ltcg.lib (HARNESS-LINK in viewrender.drv.cpp; h1f), except the
// immediate-mode functions below (the library's drawprim.obj).
// h1f: the library's own SetTransform / GetTransform bodies load the device pointer once into a register,
// ahead of the caller's preceding matrix copy (`mov eax,[dev]; .. rep movsd; lea edi,[eax+0xc60]`); no stand-in
// form gave that and UpdateViewBlock 0x40660's shared load at once. 0x3FEE0 and 0x3FA20 MATCH with it,
// 0x40B90 270 -> 79.
// The threshold: XGMatrixTranspose expands in ReflectView 0x40500 from T56, SetVertexData2f splits as in
// CompositeView 0x3DA90 (20 expanded / 15 calls, esc492) and SetScreenSpaceOffset expands in 0x3FEE0 at T61-T64.
// HARNESS-LINK: /d2:"-inlT62 -inlfcsw20"
#include <xtl.h>
#include "common/pin.h"

namespace D3D {
volatile DWORD *WINAPI MakeRequestedSpace(DWORD minimum, DWORD requested);
}

// Address-taken so the library functions keep their declared conventions, as in the full program, where the
// RenderWare objects call them (config/ltcgfull_native_refs.txt).
void *volatile g_keepD3D[] = {
    (void *)D3DDevice_Clear, (void *)D3DResource_Release, (void *)D3DDevice_SetRenderTarget,
    (void *)D3DDevice_SetTransform, (void *)D3DDevice_SetViewport, (void *)D3DDevice_SetTexture,
    (void *)D3DDevice_SetPixelShader, (void *)D3DDevice_SetVertexShader, (void *)D3DDevice_SetStreamSource,
    (void *)D3DDevice_SetVertexShaderConstant1, (void *)D3DDevice_SetVertexShaderConstant4,
    (void *)&D3D::MakeRequestedSpace,
    (void *)D3DDevice_CreateTexture2, (void *)D3DDevice_CreateSurface2, (void *)D3DCubeTexture_GetCubeMapSurface2,
    (void *)D3DSurface_LockRect,            // 0x40B90 79 -> 65
};
extern "C" DWORD D3D__DirtyFlags;
void *volatile g_pinDirtyFlags = (void *)&D3D__DirtyFlags;

// ---- immediate mode ------------------------------------------------------------------------------------
// RenderBloom 0x3E520 and CompositeView 0x3DA90 match with these bodies, not with the library's.
struct D3DDeviceState
{
    DWORD *push;                    // +0x0000 push-buffer write pointer
    DWORD *pushLimit;               // +0x0004
    DWORD  stateFlags;              // +0x0008 (0x800: inside Begin/End; 0x1000: kick at End)
};
#define DEV ((D3DDeviceState *)D3D__pDevice)
static DWORD g_d3dPushSize;
static DWORD *(*volatile g_spaceHook)(DWORD, DWORD);
DWORD *WINAPI D3D_MakeRequestedSpace(DWORD minimum, DWORD requested) { return g_spaceHook(minimum, requested); }
static __forceinline DWORD *D3D_ReservePush(D3DDeviceState *dev)
{
    DWORD *p = dev->push;
    if (p >= dev->pushLimit)
        p = D3D_MakeRequestedSpace(g_d3dPushSize / 2, g_d3dPushSize);
    return p;
}
static void (*volatile g_setStateHook)(DWORD);
void D3D_SetStateUP() { if (D3D__DirtyFlags) g_setStateHook(D3D__DirtyFlags); }
static void (*volatile g_kickHook)(int);
void WINAPI D3D_KickOff(BOOL wait) { g_kickHook(wait); }
void *volatile g_pinPush[] = { (void *)&D3D_MakeRequestedSpace, (void *)&D3D_SetStateUP, (void *)&D3D_KickOff,
                               (void *)&g_d3dPushSize };

// The rest of drawprim.obj, so that the library's object is not pulled in (it would redefine Begin / End).
extern "C" void WINAPI D3DDevice_DrawVertices(D3DPRIMITIVETYPE, UINT, UINT) { g_kickHook(0); }
extern "C" void WINAPI D3DDevice_DrawVerticesUP(D3DPRIMITIVETYPE, UINT, CONST void *, UINT) { g_kickHook(0); }
extern "C" void WINAPI D3DDevice_DrawIndexedVertices(D3DPRIMITIVETYPE, UINT, CONST WORD *) { g_kickHook(0); }
extern "C" void WINAPI D3DDevice_DrawIndexedVerticesUP(D3DPRIMITIVETYPE, UINT, CONST void *, CONST void *, UINT) { g_kickHook(0); }
extern "C" void WINAPI D3DDevice_SetVertexData2s(INT, SHORT, SHORT) { g_kickHook(0); }
extern "C" void WINAPI D3DDevice_SetVertexData4s(INT, SHORT, SHORT, SHORT, SHORT) { g_kickHook(0); }
extern "C" void WINAPI D3DDevice_SetVertexData4ub(INT, BYTE, BYTE, BYTE, BYTE) { g_kickHook(0); }
extern "C" void WINAPI D3DDevice_PrimeVertexCache(UINT, CONST WORD *) { g_kickHook(0); }
namespace D3D {
void WINAPI FastCopyToWC(volatile DWORD *, DWORD *, DWORD) { g_kickHook(0); }
}

// w4a: RenderBloom's three inline Begin expansions store the push pointer before the state flags
// (`mov [esi],eax` then `mov [esi+8],edx`).
extern "C" __forceinline void WINAPI D3DDevice_Begin(D3DPRIMITIVETYPE type)
{
    D3DDeviceState *dev = DEV;
    D3D_SetStateUP();
    DWORD *p = D3D_ReservePush(dev);
    p[0] = 0x417FC;                         // NV097_SET_BEGIN_END
    p[1] = type;
    dev->push = p + 2;
    dev->stateFlags |= 0x800;
}
PIN_FUNC(D3DDevice_Begin);

// esc488: RenderBloom and CompositeView call End 0x350320.
extern "C" __declspec(noinline) void WINAPI D3DDevice_End()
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
PIN_FUNC(D3DDevice_End);

// esc492: a plain `inline`, so the threshold decides per site.
extern "C" inline void WINAPI D3DDevice_SetVertexData2f(INT reg, float a, float b)
{
    D3DDeviceState *dev = DEV;
    DWORD *p = D3D_ReservePush(dev);
    p[0] = (2 << 18) | (0x1880 + reg * 8);  // NV097_SET_VERTEX_DATA2F_M
    ((float *)p)[1] = a;
    ((float *)p)[2] = b;
    dev->push = p + 3;
}
PIN_FUNC(D3DDevice_SetVertexData2f);

extern "C" __forceinline void WINAPI D3DDevice_SetVertexData4f(INT reg, float a, float b, float c, float d)
{
    D3DDeviceState *dev = DEV;
    DWORD *p = D3D_ReservePush(dev);
    if (reg == D3DVSDE_VERTEX)
        reg = 0;
    p[0] = (4 << 18) | (0x1A00 + reg * 16); // NV097_SET_VERTEX_DATA4F_M
    ((float *)p)[1] = a;
    ((float *)p)[2] = b;
    ((float *)p)[3] = c;
    ((float *)p)[4] = d;
    dev->push = p + 5;
}
PIN_FUNC(D3DDevice_SetVertexData4f);

extern "C" __forceinline void WINAPI D3DDevice_SetVertexDataColor(INT reg, D3DCOLOR c)
{
    D3DDeviceState *dev = DEV;
    DWORD *p = D3D_ReservePush(dev);
    p[0] = (1 << 18) | (0x1940 + reg * 4);  // NV097_SET_VERTEX_DATA4UB
    p[1] = (c & 0xFF00FF00) | ((c >> 16) & 0xFF) | ((c & 0xFF) << 16);
    dev->push = p + 2;
}
PIN_FUNC(D3DDevice_SetVertexDataColor);
