// water (config/tu_split.csv tu 76, 0x3D9E0-0x42B00, .CRT$XCU segment 70): the water/off-screen
// view renderer of CGraphicsManager and its view-transform helpers. Only the small helpers are
// decompiled so far.
// Split note: the config extent of 0x41480 is 0x7F bytes; the function really runs to 0x41856
// (0x3D6 bytes; the `je 0x41856` at 0x415DD ends it), so 0x41480 is not decompiled here.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include <xtl.h>
#include "core/conv.h"
#include "core/matrix.h"
#include "game/eventrequest.h"
#include "render/graphicsmgr.h"
#include "render/water.h"
#include "vehicle/netsnapshot.h"

// From include/frontend/feview.h, which can't be included next to <xtl.h> (cg1/twod.h clash).
struct CFeViewRecord;
extern bool g_feViewPasses;                                      // 0x004D61D2
void FeViewPassA(CFeViewRecord *rec);                            // 0x41480 (record in EBX)
void FeViewPassB(CFeViewRecord *rec);                            // 0x41EC0 (record in ESI)

void SetVSConstant4(int reg, const void *data);         // 0x34F8F0 (reg in ECX, data in EDX; LTCG)
void CopyViewBlock(void *dst, const void *src);          // 0x3FE10 (dst in EAX, src in EDX; 0x174 bytes)

// FUNCTION: 0x000402c0
// Makes the back buffer the render target again, keeping the manager's depth buffer (the
// d3d8ltcg.lib getters/AddRef/Release are inlined here).
void __stdcall RestoreBackBuffer(CGraphicsManager *gm)
{
    CONV_STACK(gm);
    D3DSurface *backBuffer = D3DDevice_GetBackBuffer2(0);
    D3DDevice_SetRenderTarget(backBuffer, *(D3DSurface **)((char *)gm + 0x868));
    D3DResource_Release(backBuffer);
}

// FUNCTION: 0x000405f0
// Copies the saved camera block over the live one and pushes its view and projection transforms
// and shader constants to the device.
void __stdcall SetViewTransforms(SWaterView *view)
{
    CONV_STACK(view);
    D3DMATRIX *m = (D3DMATRIX *)view->view;
    CopyViewBlock(m, view->saved);
    D3DDevice_SetTransform(D3DTS_VIEW, m);
    D3DDevice_SetTransform(D3DTS_PROJECTION, &m[1]);
    SetVSConstant4(0x70, view->vsConst);
    view->dirty = 0x900;
}

// FUNCTION: 0x00040ae0
// Inverts a rigid camera matrix in place: the rotation is transposed (inline asm: integer moves of
// the six off-diagonal elements) and the translation becomes the negated, transposed-rotated one.
void __stdcall NormaliseLook(CMatrix *m)
{
    CMatrix t = *m;
    __asm {
        mov     esi, m
        lea     edi, t
        mov     eax, [edi + 0x10]
        mov     ecx, [edi + 0x20]
        mov     [esi + 4], eax
        mov     [esi + 8], ecx
        mov     eax, [edi + 4]
        mov     ecx, [edi + 0x24]
        mov     [esi + 0x10], eax
        mov     [esi + 0x18], ecx
        mov     eax, [edi + 8]
        mov     ecx, [edi + 0x18]
        mov     [esi + 0x20], eax
        mov     [esi + 0x24], ecx
        movss   xmm0, [esi + 0x30]
        movss   xmm1, [esi + 0x34]
        movss   xmm2, [esi + 0x38]
        shufps  xmm0, xmm0, 0
        shufps  xmm1, xmm1, 0
        shufps  xmm2, xmm2, 0
        mulps   xmm0, [esi]
        mulps   xmm1, [esi + 0x10]
        mulps   xmm2, [esi + 0x20]
        addps   xmm0, xmm1
        addps   xmm0, xmm2
        movaps  [esi + 0x30], xmm0
    }
    m->row[3] = -m->row[3];
}

// FUNCTION: 0x00042ad0 FeViewDrawPasses
// (esc5: the dead push ecx/pop ecx is the R7b alignment pad: both passes need an 8-aligned stack and the caller
// 0x1AE340 provides one; harness: ALIGN_NEED() in the pass stand-ins, ALIGN_PROVIDER() in the calling helper)
// Runs the front-end view's two 3D passes, unless the extra passes are off or this is the
// two-player crash set-up.
void FeViewDrawPasses(CFeViewRecord *rec)
{
    if (g_feViewPasses && (void *)g_session != (void *)&g_crashSetup2P) {
        FeViewPassA(rec);
        FeViewPassB(rec);
    }
}

// FUNCTION: 0x0003d9e0 (NONMATCHING 1 pair: lea edx,[esi+0x500] is emitted before push esi (game: push esi first); tried: passing 0 vs h as dummy ECX, this-cast vs self base, hoisted block local, stand-in read order)
// Starts view `pass` (0 = full screen); for the full-screen pass the viewport is the screen minus
// the letterbox bars. Then records the active render target's size, resets the view origin and
// refreshes the shader constants.
void CGraphicsManager::RenderWater(int pass)
{
    char *self = (char *)this;
    BeginView(pass);
    if (pass == 0) {
        D3DVIEWPORT8 vp;
        vp.X = *(DWORD *)(self + 0x9B0);
        vp.Y = *(DWORD *)(self + 0x9B8);
        vp.Width = *(DWORD *)(self + 0x9A8);
        vp.Height = *(DWORD *)(self + 0x3C0) - *(DWORD *)(self + 0x9B8) * 2;
        vp.MinZ = 0.0f;
        vp.MaxZ = 1.0f;
        D3DDevice_SetViewport(&vp);
    }
    char *target = *(char **)(self + 0x3B0);
    int w = *(int *)(*(char **)(target + 0x58) + 0x68);
    *(int *)(self + 0x9A0) = w;
    int h = *(int *)(*(char **)(target + 0x58) + 0x6C);
    *(int *)(self + 0x9A4) = h;
    *(int *)(self + 0x990) = 0;
    *(int *)(self + 0x994) = 0;
    *(int *)(self + 0x998) = *(int *)(target + 0x78);
    void *block = self + 0x500;
    *(int *)(self + 0x99C) = *(int *)(target + 0x7C);
    UpdateViewBlock(h, block, this);
}
