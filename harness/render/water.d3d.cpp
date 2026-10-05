// d3d8ltcg.lib stand-ins for water: the shared set, the back-buffer getter that 0x402C0 inlines
// (no NULL test: the AddRef is the library's inline one) and an out-of-line D3DResource_Release.
// The shared SetTransform is force-inlined for every state; 0x405F0 inlines it for D3DTS_VIEW (the
// projection branch folds away) but calls the library copy for D3DTS_PROJECTION, so give it the
// real shape (0x34D410: matrix copy, dirty bits, then the projection special case) as a plain
// `inline`.
#define D3DDevice_SetTransform D3DDevice_SetTransformShared
#include "render/d3d.standins.cpp"
#undef D3DDevice_SetTransform
#include "common/pin.h"

__forceinline D3DSurface *WINAPI D3DDevice_GetBackBuffer2(INT index)
{
    D3DSurface *s = ((D3DSurface **)((char *)D3D__pDevice + 0x1A14))[index];
    AddRefSurface(s);
    return s;
}
void *volatile g_pinBackBuffer = (void *)&D3DDevice_GetBackBuffer2;

// 0x0034C8A0: not inlined here (it is recursive); opaque.
static void (*volatile g_releaseHook)(D3DResource *);
ULONG WINAPI D3DResource_Release(D3DResource *res) { g_releaseHook(res); return 0; }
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
