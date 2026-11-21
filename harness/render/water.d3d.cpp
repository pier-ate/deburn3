// d3d8ltcg.lib stand-ins for water: the shared set, the back-buffer getter that 0x402C0 inlines
// (no NULL test: the AddRef is the library's inline one) and an out-of-line D3DResource_Release.
// The shared SetTransform is force-inlined for every state; 0x405F0 inlines it for D3DTS_VIEW (the
// projection branch folds away) but calls the library copy for D3DTS_PROJECTION, so give it the
// real shape (0x34D410: matrix copy, dirty bits, then the projection special case) as a plain
// `inline`.
#define D3DDevice_SetTransform D3DDevice_SetTransformShared
#define D3D_END_OUTOFLINE                   // esc488: RenderBloom / CompositeView call End 0x350320
#define D3DDevice_SetVertexData2f D3DDevice_SetVertexData2fShared
#define D3DDevice_Begin D3DDevice_BeginShared
#include "render/d3d.standins.cpp"
#undef D3DDevice_SetTransform
#undef D3DDevice_SetVertexData2f
#undef D3DDevice_Begin
#include "common/pin.h"

// w4a: RenderBloom 0x3E520's three inline Begin expansions store the push pointer before the state flags
// (`mov [esi],eax` then `mov [esi+8],edx`); the shared stand-in stores them the other way round.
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

// esc492: CompositeView 0x3DA90 expands SetVertexData2f 0x3502E0 at 20 sites (every call whose floats are
// constants, plus the whole non-split quad) and calls it at 15. A plain `inline` body (the d3d8ltcg one) with
// the link threshold below gives the same 20/15 split; the shared __forceinline expands all 35. tsweep:
// T44 loses 0x40500, T46-50 1118, T52-55 999, T56 1226, default 1383; no other water function moves.
// HARNESS-LINK: /d2:"-inlT55 -inlfcsw20"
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

__forceinline D3DSurface *WINAPI D3DDevice_GetBackBuffer2(INT index)
{
    D3DSurface *s = ((D3DSurface **)((char *)D3D__pDevice + 0x1A14))[index];
    AddRefSurface(s);
    return s;
}
void *volatile g_pinBackBuffer = (void *)&D3DDevice_GetBackBuffer2;

// 0x0034C8A0 D3DResource_Release (recursive: its own recursion is the out-of-line D3DResourceReleaseOut).
// w49a: FeViewPassA 0x41480 expands the head of the real body (the 23 instructions at 0x41E6D-0x41EB1, its
// recursive call and the destroy call 0x34C750 stay calls); RestoreBackBuffer 0x402C0 calls 0x34C8A0.
static void (*volatile g_destroyHook)();
void D3DDestroyOut() { g_destroyHook(); }            // 0x0034C750 (no arguments, result unused)
PIN_FUNC(D3DDestroyOut);
static void (*volatile g_releaseHook)(D3DResource *);
ULONG WINAPI D3DResourceReleaseOut(D3DResource *res) { g_releaseHook(res); return 0; }
PIN_FUNC(D3DResourceReleaseOut);
extern "C" inline ULONG WINAPI D3DResource_Release(D3DResource *res)
{
    DWORD c = res->Common;
    if ((c & 0xFFFF) == 1) {
        if ((c & 0x70000) == 0x50000 && ((D3DSurface *)res)->Parent != NULL)
            D3DResourceReleaseOut((D3DResource *)((D3DSurface *)res)->Parent);
        c = res->Common;
        if ((c & 0x780000) == 0) {
            D3DDestroyOut();
            return 0;
        }
    }
    res->Common = c - 1;
    return (c - 1) & 0xFFFF;
}
PIN_FUNC(D3DResource_Release);

static void (*volatile g_projHook)();
static const DWORD kDirtyFromTransform[10] = { 0xFF0200, 0, 0x100, 0x100, 0x100, 0x100, 0x200, 0x200, 0x200, 0x200 };
extern "C" inline void WINAPI D3DDevice_SetTransform(D3DTRANSFORMSTATETYPE state, CONST D3DMATRIX *m)
{
    D3DDeviceState *dev = DEV;
    memcpy((BYTE *)dev + 0xC60 + state * sizeof(D3DMATRIX), m, sizeof(D3DMATRIX));
    D3D__DirtyFlags |= kDirtyFromTransform[state];
    if (state == D3DTS_PROJECTION) {
        float *f = (float *)((BYTE *)dev + 0x93C);
        if (m->_33 != 0.0f && m->_34 != 0.0f) {
            f[0] = m->_43 - m->_43 / m->_33 * m->_34;
            f[1] = m->_44 - m->_43 / m->_33;
            f[2] = (m->_44 - m->_43) / m->_33;
        } else {
            f[0] = 0.0f;
            f[1] = 1.0f;
        }
        f[2] = 1.0f / f[1];
        dev->stateFlags &= ~2u;
        if (m->_14 == 0.0f && m->_24 == 0.0f && m->_34 == 0.0f && m->_44 == 1.0f)
            dev->stateFlags |= 2;
        g_projHook();
        g_projHook();
    }
}
void *volatile g_pinSetTransform = (void *)&D3DDevice_SetTransform;

// 0x34D530 D3DDevice_SetViewport: out of line in RenderWater (ret 4), reads the viewport the caller built.
static const void *volatile g_vpSink;
void WINAPI D3DDevice_SetViewport(CONST D3DVIEWPORT8 *pViewport)
{
    g_vpSink = pViewport;
    g_projHook();
}
PIN_FUNC(D3DDevice_SetViewport);

// 0x40660 inlines D3DDevice_GetTransform (matrix copied out of the device state) and
// D3DDevice_GetViewport (six dwords at device+0xEE0).
__forceinline void WINAPI D3DDevice_GetTransform(D3DTRANSFORMSTATETYPE state, D3DMATRIX *m)
{
    memcpy(m, (BYTE *)DEV + 0xC60 + state * sizeof(D3DMATRIX), sizeof(D3DMATRIX));
}
void *volatile g_pinGetTransform = (void *)&D3DDevice_GetTransform;
__forceinline void WINAPI D3DDevice_GetViewport(D3DVIEWPORT8 *vp)
{
    memcpy(vp, (BYTE *)DEV + 0xEE0, sizeof(D3DVIEWPORT8));
}
void *volatile g_pinGetViewport = (void *)&D3DDevice_GetViewport;

// 0x3FEE0 inlines D3DDevice_Get/SetScreenSpaceOffset: the offset floats live at device+0xEF8 (stored
// +0.53125, the pixel-centre bias), then two lib-internal helpers refresh the pass-through
// program (0x34F5B0, device in ESI) and the viewport (0x3558A0, push pointer in EAX, device in ESI,
// returns the new push pointer).
static void (*volatile g_ssoHook)();
static volatile DWORD g_ssoSink, g_ssoSink2;
__declspec(noinline) void D3D_CommonSetPassthroughProgram(D3DDeviceState *dev)
{
    g_ssoHook();
    g_ssoSink = (DWORD)dev;
    g_ssoHook();
    g_ssoSink2 = (DWORD)dev;
}
__declspec(noinline) DWORD *D3D_CommonSetViewport(DWORD *p, D3DDeviceState *dev)
{
    g_ssoSink = (DWORD)p;
    g_ssoHook();
    g_ssoSink = (DWORD)dev;
    g_ssoHook();
    g_ssoSink2 = (DWORD)dev;
    return (DWORD *)g_ssoSink2;
}
__forceinline void WINAPI D3DDevice_GetScreenSpaceOffset(float *pX, float *pY)
{
    const float *o = (const float *)((BYTE *)DEV + 0xEF8);
    *pX = o[0] - 0.53125f;
    *pY = o[1] - 0.53125f;
}
__forceinline void WINAPI D3DDevice_SetScreenSpaceOffset(float x, float y)
{
    D3DDeviceState *dev = DEV;
    float *o = (float *)((BYTE *)dev + 0xEF8);
    o[0] = x + 0.53125f;
    o[1] = y + 0.53125f;
    D3D_CommonSetPassthroughProgram(dev);
    DWORD *p = dev->push;
    if (p >= dev->pushLimit)
        p = D3D_MakeRequestedSpace(g_d3dPushSize / 2, g_d3dPushSize);
    dev->push = D3D_CommonSetViewport(p, dev);
}
void *volatile g_pinScreenSpaceOffset[] = { (void *)&D3DDevice_GetScreenSpaceOffset,
                                            (void *)&D3DDevice_SetScreenSpaceOffset };
