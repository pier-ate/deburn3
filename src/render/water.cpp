// water (config/tu_split.csv tu 76, 0x3D9E0-0x42B00, .CRT$XCU segment 70): the water/off-screen
// view renderer of CGraphicsManager and its view-transform helpers. Only the small helpers are
// decompiled so far.
// Split note: the config extent of 0x41480 is 0x7F bytes; the function really runs to 0x41856
// (0x3D6 bytes; the `je 0x41856` at 0x415DD ends it), so 0x41480 is not decompiled here.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include <xtl.h>
#include <xgmath.h>
#include <xmmintrin.h>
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

// The camera block copied between the live and saved copies (0x174 bytes): four 4x4 matrices,
// a 24-byte record, five vectors and a trailing dword. Placeholder layout, member-wise copies.
struct SViewMat { float f[16]; };
struct SViewRec { int d[6]; };
struct SViewBlock
{
    SViewMat m0, m1, m2, m3;
    SViewRec rec;
    CVec4    v0, v1, v2, v3, v4;
    int      last;
};

// FUNCTION: 0x0003fe10 CopyViewBlock
void CopyViewBlock(const void *src, void *dst)
{
    SViewBlock *d = (SViewBlock *)dst;
    const SViewBlock *s = (const SViewBlock *)src;
    d->m0 = s->m0;
    d->m1 = s->m1;
    d->m2 = s->m2;
    d->m3 = s->m3;
    d->rec = s->rec;
    d->v0 = s->v0;
    d->v1 = s->v1;
    d->v2 = s->v2;
    d->v3 = s->v3;
    d->v4 = s->v4;
    d->last = s->last;
}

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

// FUNCTION: 0x000405f0 (NONMATCHING only with the real CopyViewBlock 0x3FE10 in the same program: LTCG learns that it never writes EAX and keeps this caller's pointer in EAX across the call, where the game keeps it in EBP as if the callee were opaque. Matched against an opaque stand-in (p69_rend). Same open question as the container constructors in ltcg-conventions.md "Open questions"; the whole-program link decides) 
// Copies the saved camera block over the live one and pushes its view and projection transforms
// and shader constants to the device.
void __stdcall SetViewTransforms(SWaterView *view)
{
    CONV_STACK(view);
    D3DMATRIX *m = (D3DMATRIX *)view->view;
    CopyViewBlock(view->saved, m);
    D3DDevice_SetTransform(D3DTS_VIEW, m);
    D3DDevice_SetTransform(D3DTS_PROJECTION, &m[1]);
    SetVSConstant4(0x70, view->vsConst);
    view->dirty = 0x900;
}

// Stores the transpose of a 4x4 matrix with SSE shuffles, as 64-bit halves (the destination isn't aligned).
static __forceinline void TransposeStore(float *dstArg, const float *srcArg)
{
    const float *volatile src;
    float *volatile dst;
    src = srcArg;
    dst = dstArg;
    const __m128 *s = (const __m128 *)src;
    __m64 *out = (__m64 *)dst;
    __m128 r0 = s[0], r1 = s[1], r2 = s[2], r3 = s[3];
    __m128 a = _mm_unpacklo_ps(r0, r1);
    __m128 b = _mm_unpackhi_ps(r0, r1);
    __m128 c = _mm_unpacklo_ps(r2, r3);
    __m128 d = _mm_unpackhi_ps(r2, r3);
    _mm_storel_pi(out + 0, a);
    _mm_storel_pi(out + 1, c);
    _mm_storeh_pi(out + 2, a);
    _mm_storeh_pi(out + 3, c);
    _mm_storel_pi(out + 4, b);
    _mm_storel_pi(out + 5, d);
    _mm_storeh_pi(out + 6, b);
    _mm_storeh_pi(out + 7, d);
}

// FUNCTION: 0x00040500 ?ReflectView@CGraphicsManager@@QAEXM@Z (NONMATCHING only the transpose differs: game spills src/dst pointers to [esp+0xc]/[esp+8] then loads rows into xmm0,2,3,5 before the unpacks, ours has them swapped and different xmm allocation; tried: plain pointers, volatile ptr locals, row locals, decl/assign order)
// Mirrors the view about the horizontal plane y = height (XGMatrixReflect, plane (0,1,0,-height))
// and pushes the new view-projection, transposed, as the vertex-shader constants.
void CGraphicsManager::ReflectView(float height)
{
    SWaterView *view = (SWaterView *)this;
    D3DMATRIX *m = (D3DMATRIX *)view->view;
    CopyViewBlock(m, view->saved);
    XGPLANE plane(0.0f, 1.0f, 0.0f, -height);
    XGMATRIX reflect;
    XGMatrixReflect(&reflect, &plane);
    XGMatrixMultiply((XGMATRIX *)m, &reflect, (XGMATRIX *)m);
    XGMATRIX *vp = (XGMATRIX *)((char *)view + 0x580);
    XGMatrixMultiply(vp, (XGMATRIX *)m, (XGMATRIX *)view->proj);
    TransposeStore(view->vsConst, (const float *)vp);
    SetVSConstant4(0x70, view->vsConst);
    view->dirty = 0x901;
}

// FUNCTION: 0x00040ae0
// Inverts a rigid camera matrix in place: the rotation is transposed (inline asm: integer moves of
// the six off-diagonal elements) and the translation becomes the negated, transposed-rotated one.
// HAND-ASM: 0x40AFE reloads `lea edi,[esp+0x20]` right after the rep movsd that left EDI past the
// copy, and moves floats through EAX/ECX pairs; the compiler would reuse the copy's registers.
void __stdcall NormaliseLook(CMatrix *m)
{
#if defined(_M_IX86)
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
#else
    CMatrix t = *m;
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            (&m->row[i].x)[j] = (&t.row[j].x)[i];
    CVec4 p = t.row[3];
    m->row[3].v = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(p.x), m->row[0].v),
                                        _mm_mul_ps(_mm_set1_ps(p.y), m->row[1].v)),
                             _mm_mul_ps(_mm_set1_ps(p.z), m->row[2].v));
    m->row[3] = -m->row[3];
#endif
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

// FUNCTION: 0x00040b90 (NONMATCHING not checkable in this TU's harness: the real d3d8ltcg.lib is needed for the inlined CreateTexture2/GetCubeMapSurface2/LockRect, and the TU's d3d.standins.cpp set conflicts with it; in a scratch harness with the real lib (+ pin on D3DDevice_CreateSurface2) the call structure matches and only register homes differ (probe in EDI/face counter EBX/slot pointer EBP vs the game's EBP/ESI/EBX) and one extra 4-byte frame slot with the locked.pBits store dropped; tried: or-0xF0000000 on pBits)
// Creates the 128x128 cube-map probe: its projection, the cube texture, a depth surface and the
// six face surfaces, each locked once and cleared (d3d8ltcg.lib's inlined CreateTexture2,
// GetCubeMapSurface2 and LockRect).
void __stdcall InitCubeProbe(SCubeProbe *probe)
{
    XGMatrixPerspectiveFovLH((XGMATRIX *)probe->proj, XG_PI / 2, 1.0f, 0.2f, 10000.0f);
    probe->cube = (D3DCubeTexture *)D3DDevice_CreateTexture2(128, 128, 1, 1, 0, D3DFMT_A8R8G8B8,
                                                             D3DRTYPE_CUBETEXTURE);
    probe->depth = D3DDevice_CreateSurface2(128, 128, D3DUSAGE_DEPTHSTENCIL, D3DFMT_LIN_D24S8);
    for (int i = 0; i < 6; i++) {
        D3DSurface *face = D3DCubeTexture_GetCubeMapSurface2(probe->cube, (D3DCUBEMAP_FACES)i, 0);
        probe->faces[i] = face;
        D3DLOCKED_RECT locked;
        D3DSurface_LockRect(face, &locked, NULL, 0);
        locked.pBits = (void *)((DWORD)locked.pBits | 0xF0000000);     // the uncached alias
        memset(locked.pBits, 0, 0x8000);
    }
}
