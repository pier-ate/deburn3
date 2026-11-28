// water (config/tu_split.csv tu 76, 0x3D9E0-0x42B00, .CRT$XCU segment 70): the water/off-screen
// view renderer of CGraphicsManager and its view-transform helpers. Only the small helpers are
// decompiled so far.
// Split note: the config extent of 0x41480 is 0x7F bytes; the function really runs to 0x41856
// (0x3D6 bytes; the `je 0x41856` at 0x415DD ends it), so 0x41480 is not decompiled here.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include <xtl.h>
#include <xgmath.h>
#include <xgraphics.h>
#include <xmmintrin.h>
#include "core/conv.h"
#include "core/ftoi.h"                  // FloatToInt (BloomRect's scissor truncation)
#include "core/matrix.h"
#include "game/raceobj.h"               // g_race.crashSetup2P
#include "cg1/lightconsts.h"
#include "game/eventrequest.h"
#include "render/graphicsmgr.h"
#include "render/water.h"
#include "rw/rwcore.h"
#include "vehicle/netsnapshot.h"
#include "track/texdict.h"
#include "core/loadqueue.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
extern CTexDict *g_hudTextures;                                  // 0x004D1FE0

// From include/frontend/feview.h, which can't be included next to <xtl.h> (cg1/twod.h clash).
struct CFeViewRecord;
extern bool g_feViewPasses;                                      // 0x004D61D2
void FeViewPassA(CFeViewRecord *rec);                            // 0x41480 (record in EBX)
void FeViewPassB(CFeViewRecord *rec);                            // 0x41EC0 (record in ESI)

// (esc230) SetVSConstant4 was a src name with no body outside B3_MVP for d3d8ltcg's
// D3DDevice_SetVertexShaderConstant4 0x34F8F0 (reg in ECX, data in EDX): call that by its own name.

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
    SViewBlock &operator=(const SViewBlock &s);
};

// The view-constant block of the manager at +0x500 as 0x40660 fills it (placeholder names).
struct SViewConstBlock
{
    float          view[16];            // +0x00 device view matrix
    float          proj[16];            // +0x40 device projection matrix
    float          viewProj[16];        // +0x80 view * proj
    float          viewProjT[16];       // +0xC0 its transpose (the vertex-shader constants)
    D3DVIEWPORT8   viewport;            // +0x100 device viewport
    char           pad118[8];
    CMatrix        texMatrix;           // +0x120 texture-projection matrix (BuildTexProjMatrix)
    int            pos[3];              // +0x160 the render target camera's position (raw dwords)
    int            pad16C;
    int            field170;            // +0x170 render target field +0x84
};

// The render target description 0x40660 reads (also a CLightRig: GetShaderLighting runs on it).
struct SRtDesc
{
    char  pad0[0x50];
    float cam[4][4];                    // +0x50 camera matrix: right, up, at, position
};

// FUNCTION: 0x0003fe10 ??4SViewBlock@@QAEAAU0@ABU0@@Z
// The block's assignment operator: an out-of-line inline (COMDAT) copy in the game.
inline SViewBlock &SViewBlock::operator=(const SViewBlock &s)
{
    m0 = s.m0;
    m1 = s.m1;
    m2 = s.m2;
    m3 = s.m3;
    rec = s.rec;
    v0 = s.v0;
    v1 = s.v1;
    v2 = s.v2;
    v3 = s.v3;
    v4 = s.v4;
    last = s.last;
    return *this;
}

static __forceinline void CopyViewBlock(const void *src, void *dst)
{
    *(SViewBlock *)dst = *(const SViewBlock *)src;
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

// FUNCTION: 0x00040310 ?BuildTexProjMatrix@@YGXPBUCMatrix@@PAVCGraphicsManager@@PAU1@@Z
// esc666: the second column's half look axis is computed INTO c and then moved out of it as an __m128 (`h.v =
// c.v`): the game's `movaps xmm3,xmm5; mulps xmm3,xmm1; .. movaps xmm4,xmm3; movaps xmm3,[row1]` register copy,
// where c's register is reused for row1 * sy and h is added to it. A fresh `h = row2 * 0.5f` (any order, any
// Vec4Add operand order, +=) puts h straight into its own register with no copy (23-35). esc255: both divides
// first, `c = row0 * sx; c = Vec4Add(c, row2 * 0.5f)`, the translation stored straight into m.row[3].
// Builds the 3x4 texture-projection matrix of the water view from a camera matrix: the x and y
// columns are the camera's right/up axes scaled by -0.5/size plus half the look axis, the z
// column the look axis, and the translation row is dotted against them (centred on 0.5). The
// source is a matrix laid out as four rows; the output is assembled in a local and block-copied.
void __stdcall BuildTexProjMatrix(const CMatrix *cam, CGraphicsManager *gm, CMatrix *out)
{
    CONV_STACK(gm);
    const float *size = (const float *)((const char *)gm + 0x9A0);
    float sx = -0.5f / size[0];
    float sy = -0.5f / size[1];
    CVec4 c = cam->row[0] * sx;
    c = Vec4Add(c, cam->row[2] * 0.5f);
    CMatrix m;
    m.row[0].x = c.x;
    m.row[1].x = c.y;
    m.row[2].x = c.z;
    m.row[3].x = 0.5f - (cam->row[3].Dot(c) + 0.5f);
    c = cam->row[2] * 0.5f;
    CVec4 h;
    h.v = c.v;
    c = cam->row[1] * sy;
    c = Vec4Add(c, h);
    m.row[0].y = c.x;
    m.row[1].y = c.y;
    m.row[2].y = c.z;
    m.row[3].y = 0.5f - (cam->row[3].Dot(c) + 0.5f);
    m.row[0].z = cam->row[2].x;
    m.row[1].z = cam->row[2].y;
    m.row[2].z = cam->row[2].z;
    m.row[3].z = 0.0f - cam->row[3].Dot(cam->row[2]);
    *out = m;
}

// FUNCTION: 0x000405f0
// (0x3FE10 is SViewBlock's inline operator=, an out-of-line COMDAT copy: callers treat it as
// clobbering every scratch register, so the view pointer lives in EBP across the call.)
// Copies the saved camera block over the live one and pushes its view and projection transforms
// and shader constants to the device.
void __stdcall SetViewTransforms(SWaterView *view)
{
    CONV_STACK(view);
    D3DMATRIX *m = (D3DMATRIX *)view->view;
    CopyViewBlock(view->saved, m);
    D3DDevice_SetTransform(D3DTS_VIEW, m);
    D3DDevice_SetTransform(D3DTS_PROJECTION, &m[1]);
    D3DDevice_SetVertexShaderConstant4(0x70, view->vsConst);
    view->dirty = 0x900;
}

// FUNCTION: 0x00040500 ?ReflectView@CGraphicsManager@@QAEXM@Z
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
    XGMatrixMultiply((XGMATRIX *)((char *)view + 0x580), (XGMATRIX *)m, (XGMATRIX *)view->proj);
    XGMatrixTranspose((XGMATRIX *)view->vsConst, (XGMATRIX *)((char *)view + 0x580));       // xgraphicsltcg.lib, inlined by LTCG
    D3DDevice_SetVertexShaderConstant4(0x70, view->vsConst);
    view->dirty = 0x901;
}

// FUNCTION: 0x00040660 ?UpdateViewBlock@@YGXPAVCGraphicsManager@@PAX@Z
// (formerly not matching: esc272 matched it by storing field170 through an `int &` reference local. Older notes: only push esi is scheduled before the field170 store, game after; tried: cached vs reloaded desc pointer, pointer to cam rows, param order of 0x40310, p0..p2 temporaries, field170 first/after GetTransform, dev local, pos copy as loop (14 -> 6) int/unsigned/float/do-while, struct copy, desc local for cam loop, field170 as float copy / int local / between or after the GetTransforms / after Multiply, pos copy after the device reads, view/proj pointer locals (all same or worse); suspect: scheduler tie; esc156: a second driver site with the constant manager (the game's 0x135C7/0x1AE7AB `push 0x4D6170; mov edx, 0x4D6670`): unchanged; best score 6)
// Refreshes the view block of the manager from the active render target: its clip values, the
// device's view/projection matrices and viewport, their product (and its transpose, the shader
// constants), the texture-projection matrix of the camera, and the shader lighting of the rig.
void __stdcall UpdateViewBlock(CGraphicsManager *gm, void *blockArg)
{
    CONV_STACK(gm);
    SViewConstBlock *b = (SViewConstBlock *)blockArg;
    char *target = *(char **)((char *)gm + 0x3B0);
    char *rt = *(char **)(target + 0x58);
    const int *camPos = (const int *)(*(SRtDesc **)(rt + 4))->cam[3];
    for (int k = 0; k < 3; k++)
        b->pos[k] = camPos[k];
    // stored through a reference: the direct `b->field170 = ...` store schedules the `push esi` above
    // it, the game pushes after it (esc272)
    int &field170 = b->field170;
    field170 = *(int *)(rt + 0x84);
    D3DDevice_GetTransform(D3DTS_VIEW, (D3DMATRIX *)b->view);
    D3DDevice_GetTransform(D3DTS_PROJECTION, (D3DMATRIX *)b->proj);
    D3DDevice_GetViewport(&b->viewport);
    XGMatrixMultiply((XGMATRIX *)b->viewProj, (XGMATRIX *)b->view, (XGMATRIX *)b->proj);
    XGMatrixTranspose((XGMATRIX *)b->viewProjT, (XGMATRIX *)b->viewProj);   // xgraphicsltcg.lib, inlined by LTCG
    CMatrix cam;
    const float (*src)[4] = (*(SRtDesc **)(rt + 4))->cam;
    for (int i = 0; i < 4; i++) {
        cam.row[i].x = src[i][0];
        cam.row[i].y = src[i][1];
        cam.row[i].z = src[i][2];
    }
    BuildTexProjMatrix(&cam, gm, &b->texMatrix);
    ((CLightRig *)rt)->GetShaderLighting((CShaderLighting *)((char *)gm + 0x680));
}

// Points the cube-map probe at one of its six faces: renders into that face's surface, then builds
// the face's camera matrix (right/up/look rows for +X,-X,+Y,-Y,+Z,-Z, translation = `pos`),
// stores it at +0x80 and its inverse (NormaliseLook) at +0x40.
// FUNCTION: 0x00040cf0 (NONMATCHING f4c: `.v =` (__m128) stores instead of CVec4::operator= for p / m.row[3] / the world rows, on the literal order and on this one: 14 (all `.v`, literal order), 19 or 9, none lower; esc658: the join block after the switch (the `ja` default lands on `mov edx,[pos]` in the game, on our hoisted `movaps xmm1,[m.row0]` in ours) holds the same instructions in another order, game `pos, p, m0, w0, m1, w1, m2, lea, w2, push, m3, w3`; the literal source order w0 w1 w2 m3 w3 gives `m0, pos, p, w0 .. lea, w2, m3, push, w3` (19): the m.row[0] load always goes to the top of the block and the m3 store never passes the push. Tried on the literal order and on the best one: w0-w2 (and w3) as `_mm_store_ps` (19; not a barrier here, esc445 does not apply; m3 first + four intrinsic stores 9), `p = *pos` after the three row copies (19+), `m.row[3] = *pos; world->row[3] = m.row[3]` (21), `world->row[3] = *pos; m.row[3] = world->row[3]` (26), two *pos reads (43), chained `w3 = m3 = *pos` (21) / `m3 = w3 = *pos` (53), `CVec4 p = *pos` copy-init (67), an `__m128 pv` (19), w3 before m3 (17), a `CMatrix *look = &m` used for the copies and the call (19), a `default: break;` / no break on case 5 (no change: 19 / 9). esc589 25 -> 9: 17 -> 9 from the permuter (--gen mix): the w stores through a `char *base = (char *)probe` copy taken after the memcpy (pop edi right after rep movsd, as in the game); 25 -> 17: m.row[3] = p stored BEFORE the world copy reads m.row[0..2]: a store into the local matrix orders the later loads of m below it, so *pos is loaded first as in the game (one aggregate = one memory object for the scheduler); left: our m.row[3] store stays right after the pos load (game: after push eax, just before world->row[3]) and pop edi after the w stores; orders m3 w3 w0 w1 w2 (26), w0 m3 .. (23), m3 w2 w1 w0 w3 (20), a whole `*world = m` copy (24); esc552 159 -> 25: rows stored straight into m in each case (the game's per-case movaps [m.row2]/[m.row1] + tail-merged case suffixes; with today's context r0/r1/r2 locals score 159, the direct form 54), the four w stores and the memcpy written through probe instead of a `view` pointer local (54 -> 27: gives probe=EBX, face=ESI, edi pushed late for rep movsd as in the game), world->row[3] stored before m.row[3] (27 -> 25); left: ours loads m.row[0] for the world copy before the pos load (the game loads *pos first) and pops edi after the w stores; older note: structure/ret 8 right, probe stays in ESI and face in EDI where the game has probe=EBX, face=ESI (+EDI for rep movsd), and our constants 0/1 are hoisted into xmm3/xmm4 where the game reloads xorps/movss per case path; tried: face/probe/pos param order, CONV_STACK on probe+pos, memcpy for the +0x40 copy, pos copied first via a CVec4 local, Axis3 by-value helper (worse: integer moves); esc425 218 -> 216: rows built into r0/r1/r2 and stored to m after the switch (the game keeps the first two rows in XMM2/XMM1 while v is rebuilt, as here); dropping the p local: no better (75 vs 71 diff lines); left: ours hoists 0/1 into XMM3/XMM4 for the whole function (game: xorps/movss per case and again after NormaliseLook, xmmclobber shows no clobber-set difference) and the game stores rows 2/1 inside each case before the jump to the shared tail)
void __stdcall SetCubeFaceView(SCubeProbe *probe, const CVec4 *pos, int face)
{
    CONV_STACK_ASM(probe);              // t3: not CONV_STACK (address-taken in the link: 0x40CF0 matches there with ASM)
    CONV_STACK_ASM(pos);
    D3DDevice_SetRenderTarget(probe->faces[face], probe->depth);
    CMatrix m;
    CVec4 v;
    switch (face) {
    case 0:
        v.x = 1.0f; v.y = 0.0f; v.z = 0.0f; m.row[2] = v;
        v.x = 0.0f; v.y = 1.0f; v.z = 0.0f; m.row[1] = v;
        v.x = 0.0f; v.y = 0.0f; v.z = -1.0f; m.row[0] = v;
        break;
    case 1:
        v.x = -1.0f; v.y = 0.0f; v.z = 0.0f; m.row[2] = v;
        v.x = 0.0f; v.y = 1.0f; v.z = 0.0f; m.row[1] = v;
        v.x = 0.0f; v.y = 0.0f; v.z = 1.0f; m.row[0] = v;
        break;
    case 2:
        v.x = 0.0f; v.y = 1.0f; v.z = 0.0f; m.row[2] = v;
        v.x = 0.0f; v.y = 0.0f; v.z = -1.0f; m.row[1] = v;
        v.x = 1.0f; v.y = 0.0f; v.z = 0.0f; m.row[0] = v;
        break;
    case 3:
        v.x = 0.0f; v.y = -1.0f; v.z = 0.0f; m.row[2] = v;
        v.x = 0.0f; v.y = 0.0f; v.z = 1.0f; m.row[1] = v;
        v.x = 1.0f; v.y = 0.0f; v.z = 0.0f; m.row[0] = v;
        break;
    case 4:
        v.x = 0.0f; v.y = 0.0f; v.z = 1.0f; m.row[2] = v;
        v.x = 0.0f; v.y = 1.0f; v.z = 0.0f; m.row[1] = v;
        v.x = 1.0f; v.y = 0.0f; v.z = 0.0f; m.row[0] = v;
        break;
    case 5:
        v.x = 0.0f; v.y = 0.0f; v.z = -1.0f; m.row[2] = v;
        v.x = 0.0f; v.y = 1.0f; v.z = 0.0f; m.row[1] = v;
        v.x = -1.0f; v.y = 0.0f; v.z = 0.0f; m.row[0] = v;
        break;
    }
    CVec4 p;
    p = *pos;
    m.row[3] = p;                       // matching: before the world copy (esc589, 25 -> 17)
    CMatrix *world = (CMatrix *)((char *)probe + 0x80);
    world->row[0] = m.row[0];
    world->row[1] = m.row[1];
    world->row[2] = m.row[2];
    world->row[3] = p;
    NormaliseLook(&m);
    // the w stores go through probe, not a `view` pointer local (that one costs a register: eax + edi);
    // matching: a byte-pointer copy of probe taken after the memcpy pops edi right after rep movsd (esc589)
    memcpy((char *)probe + 0x40, &m, sizeof(CMatrix));
    char *base = (char *)probe;
    ((CMatrix *)(base + 0x40))->row[0].w = 0.0f;
    ((CMatrix *)(base + 0x40))->row[1].w = 0.0f;
    ((CMatrix *)(base + 0x40))->row[2].w = 0.0f;
    ((CMatrix *)(base + 0x40))->row[3].w = 1.0f;
}

// FUNCTION: 0x00040820 ?LoadWaterTextures@@ (NONMATCHING the per-level swizzle copy (XGBytesPerPixelFromFormat, malloc, memcpy, XGSwizzleRect, free) is under #if 0 because the harness link crashes with it; not checkable in this TU's harness: it inlines d3d8ltcg.lib's CreateTexture2, GetLevelDesc and LockRect (D3D::PixelJar::EncodeFormat/FindSurfaceWithinTexture, XMemAlloc) like InitCubeProbe 0x40B90, which need the real lib that conflicts with this TU's d3d.standins.cpp set; written from the disassembly and Ghidra pseudo-C, untested against the bytes)
// Loads the water's textures: the "WaterFresnel" texture from the HUD dictionary, then the 17 bump
// maps Graphics/<n>.bum (128x128 V8U8, three mip levels). Each level is read from the file into the
// locked texture memory, then swizzled through a temporary linear copy. `out` receives the 18 textures.
bool __stdcall LoadWaterTextures(CTexture **out)
{
    *out = g_hudTextures->Find("WaterFresnel");
    for (int n = 0; n < 17; n++) {
        out++;
        char path[64];
        _snprintf(path, 64, "Graphics/%d.bum", n);
        CFile *file = g_fileDevice->OpenFile(path, 1);
        D3DTexture *tex = D3DDevice_CreateTexture2(128, 128, 1, 3, 0, D3DFMT_V8U8, D3DRTYPE_TEXTURE);
        *out = (CTexture *)tex;
        int width = 128, height = 128;
        for (int level = 0; level < 3; level++) {
            if (level != 0) {
                width >>= 1;
                height >>= 1;
            }
            D3DSURFACE_DESC desc;
            D3DTexture_GetLevelDesc(tex, level, &desc);
            D3DLOCKED_RECT locked;
            D3DTexture_LockRect(tex, level, &locked, NULL, 0);
            file->Read(locked.pBits, width * height * 2);
#if defined(B3_MVP) || defined(B3_FINAL_DRAFTS)   // g8: NOT enabled for tools/ltcgfull.py (B3_WHOLE_PROGRAM): with these XG calls (XGSwizzleRect) the whole-program link ends in LNK1000 "Internal error during BuildImage" (Link.Exe, ExceptionAddress 0047BDCE), so 0x40820 stays without its swizzle there. esc469: final link too (was B3_MVP only, so the final link lost the swizzle); not the harness: referencing the XG calls pulls xgraphicsltcg.lib's CIL objects into the harness link (unresolved _finite/_CIacos/SEH helpers, D3DDevice_SetScissors) (mvploop61; calls checked against 0x40963-0x409B8). HARNESS: with these calls the harness link crashes (LNK1000 on the CIL xgraphicsltcg objects); real code below
            DWORD bpp = XGBytesPerPixelFromFormat(desc.Format);
            DWORD bytes = desc.Width * desc.Height * bpp;
            void *linear = malloc(bytes);
            memcpy(linear, locked.pBits, bytes);
            XGSwizzleRect(linear, 0, NULL, locked.pBits, width, height, NULL, bpp);
            free(linear);
#endif
        }
        file->Close();
    }
    return true;
}

// FUNCTION: 0x00040ae0
// Inverts a rigid camera matrix in place: the rotation is transposed (inline asm: integer moves of
// the six off-diagonal elements) and the translation becomes the negated, transposed-rotated one.
// HAND-ASM: 0x40AFE reloads `lea edi,[esp+0x20]` right after the rep movsd that left EDI past the
// copy, and moves floats through EAX/ECX pairs; the compiler would reuse the copy's registers.
// esc519: `extern inline` (esc514): its callers spill XMM values across it (spillscan 3 of 40, 0 kept): a COMDAT.
extern inline void __stdcall NormaliseLook(CMatrix *m)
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

// FUNCTION: 0x00040F90
// Sets the render states and the four stages' first two texture-stage states of a screen-blur
// style pass (through the RenderWare Xbox driver's queues) and selects its vertex and pixel shader.
void SetWaterBlurPassStates()
{
    RwXbSetRenderState(0x3B, 0);
    RwXbSetRenderState(0x3C, 0);
    RwXbSetRenderState(0x40, 0);
    RwXbSetRenderState(0x8F, 0);
    RwXbSetRenderState(0x93, 0);
    RwXbSetRenderState(0x4A, 0x8006);
    RwXbSetRenderState(0x3E, 1);
    RwXbSetRenderState(0x3F, 0);
    RwXbSetRenderState(0x41, 1);
    RwXbSetStageState(0, 0, 3);
    RwXbSetStageState(0, 1, 3);
    RwXbSetStageState(1, 0, 3);
    RwXbSetStageState(1, 1, 3);
    RwXbSetStageState(2, 0, 3);
    RwXbSetStageState(2, 1, 3);
    RwXbSetStageState(3, 0, 3);
    RwXbSetStageState(3, 1, 3);
    RwXbSetVertexShader(0x444);
    RwXbSetPixelShader(g_graphicsManager.m_screenBlurPS);
}

// FUNCTION: 0x00041270
// Sets the render states of a plain textured pass, unbinds the four stage textures and makes the
// first two texture-stage states of every stage 1 (through the RenderWare Xbox driver's queues).
void SetPlainTexturedPassStates()
{
    RwXbSetRenderState(0x8F, 1);
    RwXbSetRenderState(0x93, 0x900);
    RwXbSetRenderState(0x40, 1);
    RwXbSetRenderState(0x41, 0);
    g_rwXbStageTexture[0] = NULL;
    g_rwXbStageTexture[1] = NULL;
    g_rwXbStageTexture[2] = NULL;
    g_rwXbStageTexture[3] = NULL;
    RwXbSetStageState(0, 0, 1);
    RwXbSetStageState(0, 1, 1);
    RwXbSetStageState(1, 0, 1);
    RwXbSetStageState(1, 1, 1);
    RwXbSetStageState(2, 0, 1);
    RwXbSetStageState(2, 1, 1);
    RwXbSetStageState(3, 0, 1);
    RwXbSetStageState(3, 1, 1);
}

// ---- 0x41480: the per-frame speed blur, pass A (promoted from the MVP draft in render_023.cpp, mvp_loop41) ----
// FeViewDrawPasses 0x42AD0 runs it on frames where BlurSetup gives no zoom blur (the race, every frame). The
// record is g_currentView2 (0x4D6340 in the race): +0x00/+0x04 mask centre (0.5), +0x08/+0x0C mask size (~0.45),
// +0x10/+0x14 tap scale (0.985), +0x1C strength (1.0 in the race), +0x30 a byte that selects a one-quad variant
// (set in the race under cover, e.g. tunnels: mvp95 bug 18, where the missing variant left the target's lower half
// stale and FeViewPassB's one full quad shaded the lower half of the screen), +0x40 the mask texture.
// Two quads (top and bottom halves of the screen, split at the middle line), four taps shifted inward
// horizontally (and vertically at the outer edge): the picture is smeared towards the centre more the nearer a
// pixel is to the screen edge. The current target is sampled and drawn into gm+0x8A8 (320x240) with
// SetWaterBlurPassStates, PS gm+0x474 (average of the taps; c0..c2 as 0x461C0), diffuse = strength<<24 | 0xFFFFFF.
// Built everywhere since esc485 (was B3_MVP only: the draft took the record in ECX/ESI/EDI, not the game's EBX, and
// cost FeViewDrawPasses 0x42AD0 its MATCH).
extern "C" void RwXbDrawWithState(int mode, int count, int verts, int stride);   // 0x001D7D50 (cdecl)

struct SScreenBlurVertex               // 0x34 bytes: D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX4
{
    float x, y, z, rhw;
    DWORD diffuse;
    float t[4][2];
};

// The speed-blur record (g_currentView2) as FeViewPassA/B read it (CFeViewRecord is opaque in this TU).
struct SFeViewBlurRec
{
    float centreX, centreY;             // +0x00 mask centre (0.5)
    float sizeW, sizeH;                 // +0x08 mask size (~0.45)
    float tapX, tapY;                   // +0x10 tap scale (0.985)
    float pad18;                        // +0x18
    float strength;                     // +0x1C (1.0 in the race)
    char  pad20[0x10];                  // +0x20
    unsigned char oneQuad;              // +0x30 selects the one-quad variant
    char  pad31[0x0F];                  // +0x31
    void *mask;                         // +0x40 mask texture
};
typedef char CheckSize_SFeViewBlurRec_oneQuad[offsetof(SFeViewBlurRec, oneQuad) == 0x30 ? 1 : -1];
typedef char CheckSize_SFeViewBlurRec_mask[offsetof(SFeViewBlurRec, mask) == 0x40 ? 1 : -1];

static __forceinline void BlurVertex(SScreenBlurVertex *v, float x, float y, DWORD diffuse)
{
    v->x = x;
    v->y = y;
    v->z = 0.0f;
    v->rhw = 1.0f;
    v->diffuse = diffuse;
}

static __forceinline void BlurTaps(SScreenBlurVertex *v, int k, float u, float vv)
{
    v->t[k][0] = u;
    v->t[k][1] = vv;
}

// One tap coordinate stored to the two vertices that share it (component c of tap k).
static __forceinline void BlurTapPair(SScreenBlurVertex *a, SScreenBlurVertex *b, int k, int c, float val)
{
    a->t[k][c] = val;
    b->t[k][c] = val;
}

// The vertex positions of FeViewPassA's quads over the w x h target (esc485: the game converts the int half sizes
// again in each arm, 0x416F7 / 0x41800 / 0x419AF / 0x41AAA).
static __forceinline void BlurOneQuadPos(SScreenBlurVertex *v, int w, int h, DWORD d)
{
    BlurVertex(&v[0], 0.0f, 0.0f, d);
    BlurVertex(&v[1], (float)w, 0.0f, d);
    BlurVertex(&v[2], (float)w, (float)h, d);
    BlurVertex(&v[3], 0.0f, (float)h, d);
}

static __forceinline void BlurTopQuadPos(SScreenBlurVertex *q, int w, int h, DWORD d)
{
    BlurVertex(&q[0], 0.0f, 0.0f, d);
    BlurVertex(&q[1], (float)w, 0.0f, d);
    BlurVertex(&q[2], (float)w, (float)h * 0.5f, d);
    BlurVertex(&q[3], 0.0f, (float)h * 0.5f, d);
}

static __forceinline void BlurBottomQuadPos(SScreenBlurVertex *q, int w, int h, DWORD d)
{
    BlurVertex(&q[0], 0.0f, (float)h * 0.5f, d);
    BlurVertex(&q[1], (float)w, (float)h * 0.5f, d);
    BlurVertex(&q[2], (float)w, (float)h, d);
    BlurVertex(&q[3], 0.0f, (float)h, d);
}

// TODO(merge): the viewport/screen fields at gm+0x4F8/0x4FC/0x604/0x60C are not named in graphicsmgr.h (padding).
static __forceinline int BlurGmInt(int off) { return *(int *)((char *)&g_graphicsManager + off); }

// esc76: promotion tried and reverted (FeViewDrawPasses 0x42AD0 MATCH -> differs): compiled, this body takes the
// record in EDI (it was ECX in p-era tests), the game in EBX; entry registers follow the body's allocation (R3c),
// and this loop-form body is far from the game's (frame 0x21C vs 0x2D8, unrolled stores, w2/h2 in ESI/EDI, the
// record in EBX until the variant test after the draws). Needs the body written first. build/agent_esc76/showwater.txt.
// esc481 (body enabled alone, plain build: 940, FeViewDrawPasses 22): rec arrives in ESI (game EBX). The game keeps
// w2/h2 (ints) in ESI/EDI across _ftol2 (0x415CA, called AFTER the float set-up, not first) and converts them again
// in each branch (cvtsi2ss from EDI/ESI at 0x416F7, 0x41800, 0x419AF, 0x41AAA): the one-quad and two-quad builds are
// if/else arms (je 0x41856 at 0x415DD, the one-quad arm jumps to the shared tail 0x41D2D), not an `if` followed by
// an unconditional two-quad build as here. Tried: alpha after the float set-up + hw/hh converted per use + if/else
// (917/920, rec still ESI: our build CSEs the first (float)w2 into a stack slot).
// esc485 (fixed, body built everywhere): written unrolled from the disassembly as two if/else arms. The half sizes
// are re-read as `BlurGmInt(0x4F8) / 2` in each arm (int-taking forceinline position helpers, each conversion
// written at its use): VC's float CSE then sees different int expressions and converts again per arm, and the
// later int CSE keeps the loads in ESI/EDI across _ftol2, as the game does; rec arrives in EBX. With named int
// locals w2/h2 the first (float)w2 is CSE'd into a stack slot (rec in ESI/EDI). CONV_ALIGN_NEED keeps
// FeViewDrawPasses 0x42AD0's alignment pad (push ecx) that the old stand-in's ALIGN_NEED gave.
extern int g_screenWidth;               // 0x004D652C
extern int g_safeAreaLeft;              // 0x004D6B20 (esc62: the names were swapped)
extern int g_safeAreaRight;             // 0x004D6B24
extern int g_safeAreaTop;               // 0x004D6B28

// FUNCTION: 0x00041480 (NONMATCHING w52h 577 -> 574: p2 computed right after p1 (the game stores p1, o1, p2, o3 / p3, o2 in that order); the rest is the game's constant pre-loads (3.0 in XMM2 and 2.0 in XMM4 at entry, ours loads them at first use) and the SSE schedule; w49a 689 -> 577 (insns 437 of 444): (1) the source surface is the BACK BUFFER, `D3DDevice_GetBackBuffer2(0)` (device +0x1A14, no null test, AddRef count kept in EDI), not GetRenderTarget2 (+0x1A04 with a test; 689 -> 600 was the next item, this one 600 -> 577); (2) the tail `D3DResource_Release(src)` is EXPANDED in the game (0x41E6D-0x41EB1: head of the 0x34C8A0 body, its recursive call 0x41E90 and the destroy call 0x34C750 stay calls) while RestoreBackBuffer 0x402C0 calls 0x34C8A0: the harness stand-in (harness/render/water.d3d.cpp) is now a plain `inline` body with PIN_FUNC (an `inline`/`__forceinline` body nobody calls in its own TU is never emitted -> the caller's call stayed unresolved) whose recursion and destroy go through separately pinned opaque callees (a recursive body is not inlined); the 23 missing instructions came back, 0 lost in the TU. Earlier: g12: the whole-program link had rec on the stack (harness: EBX) because of an address-take edge, not this body: CB3SatNavComponent::Func_DDCF0 0xDDCF0 took FeEndView 0xFAC70's address in its own aligned body; with the take in a forceinline helper (C_vt_003AB4D0.cpp FeSetEndViewDraw) rec is EBX and FeViewDrawPasses 0x42AD0 matches there; w18c 785 -> 689: the game stores each distinct tap value to the two vertices that share it back to back (rx0 to v1+v2, lx0+o1 to v0+v3, y0+p1 to v0+v1, ...), in a fixed value order and with the vertex positions between the groups (one-quad arm: positions after the x-groups; two-quad arm: top-quad positions after its taps, bottom quad's after its taps), so the taps are BlurTapPair calls in the game's order (decoded from the store addresses: build/agent_w18c/decode.py); esc485 785: conv SAME (rec=EBX); left: SSE schedule/slots of the tap set-up, the prologue loads (the game loads 0.5 and the tap scale first))
// The per-frame speed blur, pass A: one quad (the +0x30 byte) or two (top/bottom halves), taps shifted inward. The
// game inlines GetBackBuffer2 / the render-target switch (AddRef 0x34C860, SetRenderTarget 0x34CBF0) and the head
// of Release 0x34C8A0.
void FeViewPassA(CFeViewRecord *recp)
{
    CONV_ALIGN16_OBJ();                 // the game's frame is `and esp,-16` (deleted aligned object)
    CONV_ALIGN_NEED();                  // FeViewDrawPasses 0x42AD0 pads for this callee (push ecx, R7b)
    const SFeViewBlurRec *rec = (const SFeViewBlurRec *)recp;
    char *gm = (char *)&g_graphicsManager;
    float o1 = rec->tapX * 3.0f;
    float p1 = (float)(BlurGmInt(0x4FC) / 2) / (float)(BlurGmInt(0x4F8) / 2) * rec->tapY * 3.0f;
    float p2 = p1 * 2.0f;
    float o3 = o1 * 3.0f;
    float p3 = o1 * 3.0f;                           // the game's y taps use tapX * 9 too (own slot, 0x4150C)
    float o2 = o1 * 2.0f;
    float x1 = (float)g_screenWidth - (float)g_safeAreaRight;
    float x0 = (float)g_safeAreaLeft;
    float top = (float)g_safeAreaTop;
    float y0 = (float)(DWORD)BlurGmInt(0x604) + top;
    float y1 = (float)(DWORD)BlurGmInt(0x60C) - top;
    float ymid = (y1 - y0) * 0.5f + top;
    float sw = (float)g_screenWidth;
    float dx = 0.0f - (sw * 0.5f - sw * rec->centreX) * 0.05f;
    DWORD a = (DWORD)(int)(rec->strength * 255.0f) << 24;   // _ftol2 after the float set-up (0x415CA)
    SScreenBlurVertex one[4], q[2][4];  // the game keeps the one-quad block apart from the two-quad blocks
    if (rec->oneQuad) {
        // One-quad variant (0x415E3..0x41851): one quad over the whole target, top taps / bottom taps,
        // diffuse alpha only (the game stores alpha << 24 without the 0xFFFFFF here).
        float lx0 = dx + x0, rx0 = dx + x1;
        // The game stores each distinct value to both vertices that share it, in this order (0x41608..0x417B6).
        BlurTapPair(&one[1], &one[2], 0, 0, rx0);
        BlurTapPair(&one[1], &one[2], 1, 0, x1 - o1 + dx);
        BlurTapPair(&one[2], &one[3], 1, 1, y1 - p1);
        BlurTapPair(&one[0], &one[3], 1, 0, lx0 + o1);
        BlurTapPair(&one[1], &one[2], 2, 0, x1 - o2 + dx);
        BlurTapPair(&one[2], &one[3], 2, 1, y1 - p2);
        BlurTapPair(&one[0], &one[3], 0, 0, lx0);
        BlurTapPair(&one[0], &one[1], 1, 1, y0 + p1);
        BlurTapPair(&one[0], &one[3], 2, 0, lx0 + o2);
        BlurTapPair(&one[0], &one[1], 0, 1, y0);
        BlurTapPair(&one[2], &one[3], 0, 1, y1);
        BlurTapPair(&one[0], &one[3], 3, 0, lx0 + o3);
        BlurTapPair(&one[1], &one[2], 3, 0, x1 - o3 + dx);
        BlurOneQuadPos(one, BlurGmInt(0x4F8) / 2, BlurGmInt(0x4FC) / 2, a);
        BlurTapPair(&one[0], &one[1], 2, 1, y0 + p2);
        BlurTapPair(&one[0], &one[1], 3, 1, y0 + p3);
        BlurTapPair(&one[2], &one[3], 3, 1, y1 - p3);
    } else {
        // Two quads (0x41856..0x41D26): top and bottom halves, split at the middle line.
        DWORD d = a | 0xFFFFFF;
        float lx0 = dx + x0, rx0 = dx + x1;
        // Each distinct value goes to both vertices that share it, in the game's order (0x4187D..0x41C81).
        BlurTapPair(&q[0][0], &q[0][1], 1, 1, y0 + p1);
        BlurTapPair(&q[0][0], &q[0][3], 0, 0, lx0);
        BlurTapPair(&q[0][0], &q[0][3], 2, 0, lx0 + o2);
        BlurTapPair(&q[0][0], &q[0][1], 0, 1, y0);
        BlurTapPair(&q[0][0], &q[0][1], 2, 1, y0 + p2);
        BlurTapPair(&q[0][0], &q[0][3], 3, 0, lx0 + o3);
        BlurTapPair(&q[0][0], &q[0][1], 3, 1, y0 + p3);
        BlurTapPair(&q[0][1], &q[0][2], 3, 0, x1 - o3 + dx);
        BlurTapPair(&q[0][1], &q[0][2], 0, 0, rx0);
        BlurTapPair(&q[0][2], &q[0][3], 0, 1, ymid);
        BlurTapPair(&q[0][0], &q[0][3], 1, 0, lx0 + o1);
        BlurTapPair(&q[0][1], &q[0][2], 1, 0, x1 - o1 + dx);
        BlurTapPair(&q[0][2], &q[0][3], 1, 1, ymid);
        BlurTapPair(&q[0][1], &q[0][2], 2, 0, x1 - o2 + dx);
        BlurTapPair(&q[0][2], &q[0][3], 2, 1, ymid);
        BlurTapPair(&q[0][2], &q[0][3], 3, 1, ymid);
        BlurTopQuadPos(q[0], BlurGmInt(0x4F8) / 2, BlurGmInt(0x4FC) / 2, d);
        BlurTapPair(&q[1][1], &q[1][2], 1, 0, x1 - o1 + dx);
        BlurTapPair(&q[1][1], &q[1][2], 0, 0, rx0);
        BlurTapPair(&q[1][2], &q[1][3], 1, 1, y1 - p1);
        BlurTapPair(&q[1][0], &q[1][3], 0, 0, lx0);
        BlurTapPair(&q[1][2], &q[1][3], 0, 1, y1);
        BlurTapPair(&q[1][0], &q[1][1], 0, 1, ymid);
        BlurTapPair(&q[1][0], &q[1][1], 1, 1, ymid);
        BlurTapPair(&q[1][0], &q[1][1], 2, 1, ymid);
        BlurTapPair(&q[1][2], &q[1][3], 2, 1, y1 - p2);
        BlurTapPair(&q[1][0], &q[1][1], 3, 1, ymid);
        BlurTapPair(&q[1][0], &q[1][3], 1, 0, lx0 + o1);
        BlurTapPair(&q[1][1], &q[1][2], 2, 0, x1 - o2 + dx);
        BlurTapPair(&q[1][0], &q[1][3], 2, 0, lx0 + o2);
        BlurTapPair(&q[1][0], &q[1][3], 3, 0, lx0 + o3);
        BlurTapPair(&q[1][1], &q[1][2], 3, 0, x1 - o3 + dx);
        BlurTapPair(&q[1][2], &q[1][3], 3, 1, y1 - p3);
        BlurBottomQuadPos(q[1], BlurGmInt(0x4F8) / 2, BlurGmInt(0x4FC) / 2, d);
    }
    SetWaterBlurPassStates();
    float c[3][4] = { { 0.0f, 0.25f, 0.5f, 0.5f }, { 0.0f, 0.25f, 0.5f, 0.66f },
                      { 0.0f, 0.25f, 0.5f, 0.75f } };
    D3DDevice_SetPixelShaderConstant(0, c[0], 1);
    D3DDevice_SetPixelShaderConstant(1, c[1], 1);
    D3DDevice_SetPixelShaderConstant(2, c[2], 1);
    D3DSurface *src = D3DDevice_GetBackBuffer2(0);
    D3DDevice_SetRenderTarget((D3DSurface *)(gm + 0x8A8), NULL);
    for (int s = 0; s < 4; s++)
        g_rwXbStageTexture[s] = src;
    if (rec->oneQuad) {                 // the game tests the variant byte again here (record kept in EBX)
        RwXbDrawWithState(8, 4, (int)one, sizeof(SScreenBlurVertex));
    } else {
        RwXbDrawWithState(8, 4, (int)q[0], sizeof(SScreenBlurVertex));
        RwXbDrawWithState(8, 4, (int)q[1], sizeof(SScreenBlurVertex));
    }
    D3DResource_Release(src);
}

static __forceinline float BlurShiftX(int w2, float cx, float tapX)
{
    return 0.0f - ((float)w2 * 0.5f - (float)w2 * cx) * tapX * 0.05f;
}

static __forceinline float BlurAspectTap(int h2, int w2, float tapX)
{
    return (float)h2 / (float)w2 * tapX * 6.0f;
}

// FUNCTION: 0x00041ec0 (NONMATCHING; w48c 815 re-measured, no source change: conv lines agree (record ESI; RwXbDrawWithState stand-in is `no ret (noreturn?)` against the game's 0x1f-byte caller-pop body: SAME verdict); register-blind skeleton diff 309 (game 503 insns, ours 494: the game's one-quad path and two-quad path each recompute the safe-area cvtsi2ss loads and 1/mu, 1/mv; the diff is the SSE schedule of the tap set-up, ~190 moved rows); not tried before: none of the helper forms (BlurShiftX / BlurAspectTap are forceinline statics, nothing x87 left to swap for Abs-like helpers); w12d 858 -> 825 (494 of the game's 503 instructions): dx and q1 convert the half sizes per use from re-reads of the graphics manager ints, not from named ints / named floats (845, then 825 with the re-read; the int value is CSE'd across _ftol2 but the float conversion is not in the game, ours still reloads hw from its spill slot where the game does `cvtsi2ss xmm4,edi` from EDI = w2 kept across the call); tried without gain: named w2/h2 ints, hh per use (879/883), hw+hh+hm per use (914), hw/hh/hm in a local struct (837), x1/y1 moved after the lx/rx set (829-837), vertex positions after the taps (827-838); w4a: 877 -> 858 and 440 -> 500 of the game's 503 instructions: the game computes the vertex geometry (x0/y0/x1/y1, u0/u1/vB, lx*/rx*) separately inside each of the one-quad and two-quad branches (the two-quad path redoes the safe-area loads, 1/mu, 1/mv, K), only dx, q*, h* and hw/hh/hm are common before the test; the rest is the SSE schedule/spill order; esc466: g_screenWidth/g_safeArea* were undefined in the harness (unresaudit), now defined in harness/render/water.safearea.cpp: no score change, 877; the game computes dx (`0 - (w*0.5 - w*cx) * tapX * 0.05`) and q1..q3/h1..h3 before the oneQuad test and stores (float)w2 at [esp+0x5c] it never seems to read back in the one-quad path)
// Structure agrees (frame 0x2d8 vs the game's 0x2ec, three separate vertex blocks, locals c0/c1 for the pixel-shader
// constants, hw converted from the int at each use), but the SSE schedule of the tap set-up differs throughout
// (score 914, ~490 diff lines): the game computes the tap coordinates in a different order and spills 0x14 more.
// tried: hw as a local vs (float)w2 per use, bool oneQuad vs reading the byte per test, static const c[2][4] vs
// local c0/c1, one vs separate vertex blocks. FeViewDrawPasses 0x42AD0 keeps matching with this body.
// Second pass of the speed blur (record in ESI): the 320x240 target gm+0x8A8 drawn back over the screen with
// SRCALPHA / INVSRCALPHA, PS gm+0x478 (rgb = taps, alpha = t3.a * v0.a): stages 0-2 = gm+0x8A8 with taps
// 6/12/18 x tapX texels plus the D3D half-texel constant 0.53125, stage 3 = the mask in normalised coordinates.
// One quad when the +0x30 byte is set, otherwise two (top and bottom halves split at the middle line).
void FeViewPassB(CFeViewRecord *recp)
{
    CONV_ALIGN16_OBJ();                 // the game's frame is `and esp,-16` (deleted aligned object)
    const SFeViewBlurRec *rec = (const SFeViewBlurRec *)recp;
    // w12d: the half sizes are re-read from the graphics manager at each use (not named ints): the int value is
    // CSE'd across _ftol2 into EDI, the float conversions are not (the game converts (float)w2 again after the call)
    float hw = (float)(BlurGmInt(0x4F8) / 2);
    float hh = (float)(BlurGmInt(0x4FC) / 2);
    float vpH = (float)(DWORD)BlurGmInt(0x60C), vpY = (float)(DWORD)BlurGmInt(0x604);
    float hm = hh * 0.5f;
    float ymid = vpH * 0.5f + vpY;
    float mu = rec->sizeW * 2.5f, mv = rec->sizeH * 2.5f;
    DWORD diffuse = (DWORD)(int)(rec->strength * 255.0f) << 24;
    float dx = BlurShiftX(BlurGmInt(0x4F8) / 2, rec->centreX, rec->tapX);
    float q1 = BlurAspectTap(BlurGmInt(0x4FC) / 2, BlurGmInt(0x4F8) / 2, rec->tapX), q2 = q1 * 2.0f, q3 = q1 * 3.0f;
    float h1 = rec->tapX * 6.0f, h2f = h1 * 2.0f, h3 = h1 * 3.0f;
    SScreenBlurVertex one[4], q[2][4];      // the game keeps the one-quad block apart from the two-quad blocks
    if (rec->oneQuad) {
        float x0 = (float)g_safeAreaLeft;
        float y0 = (float)g_safeAreaTop + vpY;
        float x1 = (float)g_screenWidth - (float)g_safeAreaRight;
        float y1 = vpH - (float)g_safeAreaTop;
        float iu = 1.0f / mu, u0 = 0.5f - iu * rec->centreX, u1 = u0 + iu;
        float iv = 1.0f / mv, vB = 0.5f - rec->centreY * iv + iv;
        const float K = 0.53125f;                       // D3D constant 0x35BEE0
        float lx0 = h1 + dx + K, lx1 = h2f + dx + K, lx2 = h3 + dx + K;
        float rx0 = hw - h1 + dx + K, rx1 = hw - h2f + dx + K, rx2 = hw - h3 + dx + K;
        BlurVertex(&one[0], x0, y0, diffuse);
        BlurVertex(&one[1], x1, y0, diffuse);
        BlurVertex(&one[2], x1, y1, diffuse);
        BlurVertex(&one[3], x0, y1, diffuse);
        BlurTaps(&one[0], 0, lx0, q1);  BlurTaps(&one[0], 1, lx1, q2);  BlurTaps(&one[0], 2, lx2, q3);
        BlurTaps(&one[1], 0, rx0, q1);  BlurTaps(&one[1], 1, rx1, q2);  BlurTaps(&one[1], 2, rx2, q3);
        BlurTaps(&one[2], 0, rx0, hh - q1);  BlurTaps(&one[2], 1, rx1, hh - q2);  BlurTaps(&one[2], 2, rx2, hh - q3);
        BlurTaps(&one[3], 0, lx0, hh - q1);  BlurTaps(&one[3], 1, lx1, hh - q2);  BlurTaps(&one[3], 2, lx2, hh - q3);
        BlurTaps(&one[0], 3, u0, 0.5f);
        BlurTaps(&one[1], 3, u1, 0.5f);
        BlurTaps(&one[2], 3, u1, vB);
        BlurTaps(&one[3], 3, u0, vB);
    } else {
        float x0 = (float)g_safeAreaLeft;
        float y0 = (float)g_safeAreaTop + vpY;
        float x1 = (float)g_screenWidth - (float)g_safeAreaRight;
        float y1 = vpH - (float)g_safeAreaTop;
        float iu = 1.0f / mu, u0 = 0.5f - iu * rec->centreX, u1 = u0 + iu;
        float iv = 1.0f / mv, vB = 0.5f - rec->centreY * iv + iv;
        const float K = 0.53125f;                       // D3D constant 0x35BEE0
        float lx0 = h1 + dx + K, lx1 = h2f + dx + K, lx2 = h3 + dx + K;
        float rx0 = hw - h1 + dx + K, rx1 = hw - h2f + dx + K, rx2 = hw - h3 + dx + K;
        BlurVertex(&q[0][0], x0, y0, diffuse);
        BlurVertex(&q[0][1], x1, y0, diffuse);
        BlurVertex(&q[0][2], x1, ymid, diffuse);
        BlurVertex(&q[0][3], x0, ymid, diffuse);
        BlurVertex(&q[1][0], x0, ymid, diffuse);
        BlurVertex(&q[1][1], x1, ymid, diffuse);
        BlurVertex(&q[1][2], x1, y1, diffuse);
        BlurVertex(&q[1][3], x0, y1, diffuse);
        BlurTaps(&q[0][0], 0, lx0, q1);  BlurTaps(&q[0][0], 1, lx1, q2);  BlurTaps(&q[0][0], 2, lx2, q3);
        BlurTaps(&q[0][1], 0, rx0, q1);  BlurTaps(&q[0][1], 1, rx1, q2);  BlurTaps(&q[0][1], 2, rx2, q3);
        BlurTaps(&q[0][2], 0, rx0, hm);  BlurTaps(&q[0][2], 1, rx1, hm);  BlurTaps(&q[0][2], 2, rx2, hm);
        BlurTaps(&q[0][3], 0, lx0, hm);  BlurTaps(&q[0][3], 1, lx1, hm);  BlurTaps(&q[0][3], 2, lx2, hm);
        BlurTaps(&q[1][0], 0, lx0, hm);  BlurTaps(&q[1][0], 1, lx1, hm);  BlurTaps(&q[1][0], 2, lx2, hm);
        BlurTaps(&q[1][1], 0, rx0, hm);  BlurTaps(&q[1][1], 1, rx1, hm);  BlurTaps(&q[1][1], 2, rx2, hm);
        BlurTaps(&q[1][2], 0, rx0, hh - q1);  BlurTaps(&q[1][2], 1, rx1, hh - q2);  BlurTaps(&q[1][2], 2, rx2, hh - q3);
        BlurTaps(&q[1][3], 0, lx0, hh - q1);  BlurTaps(&q[1][3], 1, lx1, hh - q2);  BlurTaps(&q[1][3], 2, lx2, hh - q3);
        BlurTaps(&q[0][0], 3, u0, 0.5f);
        BlurTaps(&q[0][1], 3, u1, 0.5f);
        BlurTaps(&q[0][2], 3, u1, 0.5f);
        BlurTaps(&q[0][3], 3, u0, 0.5f);
        BlurTaps(&q[1][0], 3, u0, 0.5f);
        BlurTaps(&q[1][1], 3, u1, 0.5f);
        BlurTaps(&q[1][2], 3, u1, vB);
        BlurTaps(&q[1][3], 3, u0, vB);
    }
    RwXbSetRenderState(0x3B, 1);                    // ALPHABLENDENABLE
    RwXbSetRenderState(0x3E, 0x302);                // SRCALPHA
    RwXbSetRenderState(0x3F, 0x303);                // INVSRCALPHA
    RwXbSetPixelShader(g_graphicsManager.m_screenBlurPS2);
    float c0[4] = { 0.0f, 0.25f, 0.5f, 0.5f };
    float c1[4] = { 0.0f, 0.25f, 0.5f, 0.75f };
    D3DDevice_SetPixelShaderConstant(0, c0, 1);
    D3DDevice_SetPixelShaderConstant(1, c1, 1);
    RestoreBackBuffer(&g_graphicsManager);
    g_rwXbStageTexture[0] = (char *)&g_graphicsManager + 0x8A8;
    g_rwXbStageTexture[1] = (char *)&g_graphicsManager + 0x8A8;
    g_rwXbStageTexture[2] = (char *)&g_graphicsManager + 0x8A8;
    g_rwXbStageTexture[3] = rec->mask;
    if (rec->oneQuad) {
        RwXbDrawWithState(8, 4, (int)one, sizeof(SScreenBlurVertex));
    } else {
        RwXbDrawWithState(8, 4, (int)q[0], sizeof(SScreenBlurVertex));
        RwXbDrawWithState(8, 4, (int)q[1], sizeof(SScreenBlurVertex));
    }
    SetPlainTexturedPassStates();
}

// FUNCTION: 0x00042ad0 FeViewDrawPasses
// (esc5: the dead push ecx/pop ecx is the R7b alignment pad: both passes need an 8-aligned stack and the caller
// 0x1AE340 provides one; harness: ALIGN_NEED() in the pass stand-ins, ALIGN_PROVIDER() in the calling helper)
// Runs the front-end view's two 3D passes, unless the extra passes are off or this is the
// two-player crash set-up.
void FeViewDrawPasses(CFeViewRecord *rec)
{
    if (g_feViewPasses && (void *)g_session != (void *)&g_game.crashSetup2P) {
        FeViewPassA(rec);
        FeViewPassB(rec);
    }
}

// Copies the render target's +0x78/+0x7C pair to the manager and refreshes its view block. esc82: an
// inlined helper (every game caller, 0x135C7 / 0x3DA87 / 0x1AE7AB, stores +0x99C between `push gm` and
// the call, the +0x7C value in the target's register).
static __forceinline void RefreshViewBlock(CGraphicsManager *gm, char *target)
{
    *(int *)((char *)gm + 0x998) = *(int *)(target + 0x78);
    *(int *)((char *)gm + 0x99C) = *(int *)(target + 0x7C);
    UpdateViewBlock(gm, (char *)gm + 0x500);
}

// FUNCTION: 0x0003d9e0
// esc82: the RefreshViewBlock helper gives the +0x998/+0x99C stores; esc86: EDX = gm+0x500 before
// `push gm` is R9 (UpdateViewBlock declared (gm, block), not __fastcall(unused, block, gm)).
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
    RefreshViewBlock(this, target);
}

extern bool g_752D80;                                            // 0x00752D80 (gamemodes/modec.h)
int g_compositeParity;                                           // 0x007547A0 (frame counter: which half the 2P crash split draws)

// The stage-state cache as this function's expansion has it: the list slot is written, then the count is
// re-read and bumped (the header's `list[n[stage]++][stage]` keeps the count in a register).
static __forceinline void CvStageState(RwUInt32 stage, RwUInt32 type, RwUInt32 value)
{
    if (!g_rwXbStageStateDirty[type][stage]) {
        g_rwXbStageStateList[g_rwXbStageStateNumDirty[stage]][stage] = type;
        g_rwXbStageStateDirty[type][stage] = 1;
        g_rwXbStageStateNumDirty[stage]++;
    }
    g_rwXbStageState[type][stage] = value;
}

// FUNCTION: 0x0003da90 ?CompositeView@CGraphicsManager@@QAEXPBM@Z
// Notes: written from the disassembly incl. the 2P crash split (top half on even g_compositeParity, bottom half on odd).
// w12d 990 -> 0 (harness MATCH), in the order found: (1) the game's `if (split)` arm comes FIRST (the `!split` form put
// the full quad first and moved 429 rows: 990 -> 141); (2) the pixel constant is `cw` computed first, then c.x/y/z = 0 and
// c.w = cw (the zero stores sink to the call: 141 -> 109); (3) the first group of stage states uses CvStageState (list
// slot, then re-read count) but the second group, after End, the header's RwXbSetStageState (dirty flag, `list[n++]`)
// (109 -> 69), and the very first call (0, 0, 3) the header form too (69 -> 6); (4) `ih` before `texQ` in each arm moves the
// texQ store after the merge (6 -> 0). esc488: End 0x350320 is called out of line (harness D3D_END_OUTOFLINE); esc492: the
// SetVertexData2f mix (20 expanded: the whole non-split quad and every all-constant call of the split halves; 15 calls) is
// the LTCG inliner's per-site decision (plain `inline` stand-in plus -inlT55 in the water harness).
// Composites the view's off-screen scene (+0x890, stage 0) and its quarter-size copy (+0x8D8, stage 1)
// into the back buffer through the manager's shaders (+0x494 / +0x4A4), pixel constant 0 =
// (0, 0, 0, min(view[1] / 2, 1)). The two-player crash split draws one half of the screen per call
// (top half on even g_compositeParity, bottom half on odd); every other case draws one full quad.
// The stage/render states go through RenderWare's caches (RwXbSet*State) like the original.
void CGraphicsManager::CompositeView(const float *view)
{
    char *self = (char *)this;
    RestoreBackBuffer(this);
    bool split = (void *)g_session == (void *)&g_game.crashSetup2P && !g_752D80;
    g_rwXbStageTexture[0] = self + 0x890;
    RwXbSetStageState(0, 0, 3);
    CvStageState(0, 1, 3);
    CvStageState(1, 0, 3);
    CvStageState(1, 1, 3);
    RwXbSetRenderState(0x8F, 0);
    RwXbSetRenderState(0x93, 0);
    RwXbSetRenderState(0x3B, 0);
    RwXbSetRenderState(0x3C, 0);
    RwXbSetVertexShader(*(RwUInt32 *)(self + 0x494));
    RwXbSetPixelShader(*(RwUInt32 *)(self + 0x4A4));
    CVec4 c;                                // the aligned local behind the game's `and esp,-16` frame
    float cw = view[1] > 2.0f ? 1.0f : view[1] * 0.5f;
    c.x = 0.0f;
    c.y = 0.0f;
    c.z = 0.0f;
    c.w = cw;
    D3DDevice_SetPixelShaderConstant(0, &c, 1);
    g_rwXbStageTexture[0] = self + 0x890;
    g_rwXbStageTexture[1] = self + 0x8D8;
    int ih;
    float texH, texQ;
    if (split) {
        texH = 240.0f;
        ih = *(int *)(self + 0x3C0) / 2;
        texQ = 60.0f;
    } else {
        texH = 480.0f;
        ih = *(int *)(self + 0x3C0) - *(int *)(self + 0x9B8);
        texQ = 120.0f;
    }
    RwXbFlushRenderStates();
    D3DDevice_Begin(D3DPT_QUADLIST);
    if (split) {
        if (g_compositeParity % 2 == 0) {
            D3DDevice_SetVertexData2f(9, 0.0f, 0.0f);
            D3DDevice_SetVertexData2f(10, 0.0f, 0.0f);
            D3DDevice_SetVertexData2f(0, (float)*(int *)(self + 0x9B0), (float)*(int *)(self + 0x9B8));
            D3DDevice_SetVertexData2f(9, 640.0f, 0.0f);
            D3DDevice_SetVertexData2f(10, 160.0f, 0.0f);
            D3DDevice_SetVertexData2f(0, (float)(*(int *)(self + 0x3BC) - *(int *)(self + 0x9B4)), (float)*(int *)(self + 0x9B8));
            D3DDevice_SetVertexData2f(9, 640.0f, texH);
            D3DDevice_SetVertexData2f(10, 160.0f, texQ);
            D3DDevice_SetVertexData2f(0, (float)(*(int *)(self + 0x3BC) - *(int *)(self + 0x9B4)), (float)ih);
            D3DDevice_SetVertexData2f(9, 0.0f, texH);
            D3DDevice_SetVertexData2f(10, 0.0f, texQ);
            D3DDevice_SetVertexData2f(0, (float)*(int *)(self + 0x9B0), (float)ih);
        } else {
            D3DDevice_SetVertexData2f(9, 0.0f, texH);
            D3DDevice_SetVertexData2f(10, 0.0f, texQ);
            D3DDevice_SetVertexData2f(0, (float)*(int *)(self + 0x9B0), (float)ih);
            D3DDevice_SetVertexData2f(9, 640.0f, texH);
            D3DDevice_SetVertexData2f(10, 160.0f, texQ);
            D3DDevice_SetVertexData2f(0, (float)(*(int *)(self + 0x3BC) - *(int *)(self + 0x9B4)), (float)ih);
            D3DDevice_SetVertexData2f(9, 640.0f, 480.0f);
            D3DDevice_SetVertexData2f(10, 160.0f, 120.0f);
            D3DDevice_SetVertexData2f(0, (float)(*(int *)(self + 0x3BC) - *(int *)(self + 0x9B4)),
                                      (float)(*(int *)(self + 0x3C0) - *(int *)(self + 0x9B8)));
            D3DDevice_SetVertexData2f(9, 0.0f, 480.0f);
            D3DDevice_SetVertexData2f(10, 0.0f, 120.0f);
            D3DDevice_SetVertexData2f(0, (float)*(int *)(self + 0x9B0), (float)(*(int *)(self + 0x3C0) - *(int *)(self + 0x9B8)));
        }
        g_compositeParity++;
    } else {
        D3DDevice_SetVertexData2f(9, 0.0f, 0.0f);
        D3DDevice_SetVertexData2f(10, 0.0f, 0.0f);
        D3DDevice_SetVertexData2f(0, (float)*(int *)(self + 0x9B0), (float)*(int *)(self + 0x9B8));
        D3DDevice_SetVertexData2f(9, 640.0f, 0.0f);
        D3DDevice_SetVertexData2f(10, 160.0f, 0.0f);
        D3DDevice_SetVertexData2f(0, (float)(*(int *)(self + 0x3BC) - *(int *)(self + 0x9B4)), (float)*(int *)(self + 0x9B8));
        D3DDevice_SetVertexData2f(9, 640.0f, texH);
        D3DDevice_SetVertexData2f(10, 160.0f, texQ);
        D3DDevice_SetVertexData2f(0, (float)(*(int *)(self + 0x3BC) - *(int *)(self + 0x9B4)), (float)ih);
        D3DDevice_SetVertexData2f(9, 0.0f, texH);
        D3DDevice_SetVertexData2f(10, 0.0f, texQ);
        D3DDevice_SetVertexData2f(0, (float)*(int *)(self + 0x9B0), (float)ih);
    }
    D3DDevice_End();
    RwXbSetStageState(0, 0, 1);
    RwXbSetStageState(0, 1, 1);
    RwXbSetStageState(1, 0, 1);
    RwXbSetStageState(1, 1, 1);
    g_rwXbStageTexture[1] = 0;
    RwXbSetRenderState(0x8F, 1);
    RwXbSetRenderState(0x93, 0x900);
}

// One vertex of the bloom passes' screen-covering triangles: four (or three) texture-coordinate sets
// (attributes 9..12) then the position (attribute 0), written by the original as inline
// D3DDevice_SetVertexData2f calls, all unrolled.
static __forceinline void BloomVert4(float u0, float v0, float u1, float v1, float u2, float v2, float u3, float v3,
                                     float x, float y)
{
    D3DDevice_SetVertexData2f(9, u0, v0);
    D3DDevice_SetVertexData2f(10, u1, v1);
    D3DDevice_SetVertexData2f(11, u2, v2);
    D3DDevice_SetVertexData2f(12, u3, v3);
    D3DDevice_SetVertexData2f(0, x, y);
}

static __forceinline void BloomVert3(float u0, float v0, float u1, float v1, float u2, float v2, float x, float y)
{
    D3DDevice_SetVertexData2f(9, u0, v0);
    D3DDevice_SetVertexData2f(10, u1, v1);
    D3DDevice_SetVertexData2f(11, u2, v2);
    D3DDevice_SetVertexData2f(0, x, y);
}

// The view rectangle scaled by `s` as the scissor of the pass.
// esc466: the game's `fstp [slot]; cvttss2si eax,[slot]` is an inline-asm truncation on a memory float
// (core/ftoi.h FloatToInt, esc83), not a cast (a cast calls _ftol2 on the x87 value).

// The game's frame is 16-aligned (`and esp,-16`) although RenderBloom's own locals are plain floats: a deleted 16-byte
// object in an inlined, call-free helper gives the frame without making it a 16-class caller of D3DDevice_SetRenderTargetFast
// (z in EBX).
static __forceinline void BloomAlignFrame() { CONV_ALIGN16_OBJ(); }

// x, y and z of a pixel-shader constant (w is left as it was: the game never writes it).
static __forceinline void BloomFill3(float *v, float s)
{
    v[0] = s;
    v[1] = s;
    v[2] = s;
}

static __forceinline void BloomRect(const CGraphicsManager *gm, float s, D3DRECT *r)
{
    int x1 = FloatToInt((float)gm->m_viewport[0] * s);
    r->x1 = x1;
    r->x2 = FloatToInt((float)gm->m_viewport[2] * s + x1);
    int y1 = FloatToInt((float)gm->m_viewport[1] * s);
    r->y1 = y1;
    r->y2 = FloatToInt((float)gm->m_viewport[3] * s + y1);
}

// FUNCTION: 0x0003e520 RenderBloom
// w4a: 623 -> 0. What decided it: (1) the harness stand-in for D3DDevice_SetRenderTargetFast 0x34CEF0 had the wrong
// convention (3 stack args; the game passes the surface on the stack and the depth surface, NULL, in EBX, ret 4);
// (2) RenderBloom's own locals are plain floats, not CVec4 (a 16-class local in the body moves that EBX parameter
// to the stack, R11), the aligned frame (`and esp,-16`) comes from BloomAlignFrame (a deleted 16-byte object in a
// call-free helper); (3) the three locals sit in ONE struct so the frame order is threshold 0x20, rect 0x30,
// constants 0x40 (declaration order of separate locals did not move them); (4) the constants are written as
// x, y, z only (w stays unwritten, as in the game) in ascending order; (5) BloomRect keeps x1/y1 in int locals
// (the game's fiadd reads the temp slot, not the rect); (6) the harness D3DDevice_Begin stores the push pointer
// before the state flags. Earlier (esc466/esc488): D3DDevice_End 0x350320 is called out of line (D3D_END_OUTOFLINE),
// and the four scissor float->int conversions are `fstp [slot]; cvttss2si eax,[slot]` (FloatToInt, inline asm).
// The view's bloom texture, in three screen passes of one big triangle each:
//   1. scene m_blurSurfaces[0] (+0x890) -> +0x8A8 (320x240): pixel shader +0x498 sums four taps each minus the
//      threshold c1 = 0.75 (a bright pass), vertex shader +0x48C, half-size scissor;
//   2. +0x8A8 -> +0x8C0: pixel shader +0x49C, vertical taps -2.83/-0.93/+0.93/+2.83 weighted c2..c5 =
//      0.18/0.42/0.42/0.18, quarter-size scissor;
//   3. +0x8C0 -> +0x8D8: vertex shader +0x490, pixel shader +0x4A0, horizontal taps -1.33/0/+1.33 weighted 0.4.
//      Unless `noTrail` it blends over the previous frame's bloom: ONE + CONSTANTALPHA, alpha = view[2] * 244.
// Composite 0x3DA90 adds +0x8D8 to the scene. Restores the scene render target.
void __stdcall RenderBloom(CGraphicsManager *gm, const float *view, unsigned char noTrail)
{
    struct {
        float threshold[4];
        D3DRECT r;
        float c[16];
    } k;
    BloomAlignFrame();
    BloomFill3(k.threshold, 0.75f);        // w is never set (the game passes it uninitialised)

    // pass 1: bright pass into +0x8A8
    BloomRect(&g_graphicsManager, 0.5f, &k.r);
    D3DDevice_SetRenderTarget((D3DSurface *)gm->m_blurSurfaces[1], NULL);
    D3DDevice_SetScissors(1, FALSE, &k.r);
    RwXbSetRenderState(0x3B, 0);
    RwXbSetRenderState(0x3C, 0);
    RwXbSetRenderState(0x93, 0);
    for (int s = 0; s < 4; s++)
        RwXbSetStageState(s, 4, 1);
    for (int s = 0; s < 4; s++) {
        RwXbSetStageState(s, 0, 4);
        RwXbSetStageState(s, 1, 4);
    }
    for (int s = 0; s < 4; s++)
        RwXbSetStageState(s, 29, 0);
    for (int s = 0; s < 4; s++)
        g_rwXbStageTexture[s] = gm->m_blurSurfaces[0];
    RwXbSetVertexShader(gm->m_bloomVS_A);
    RwXbSetPixelShader(gm->m_bloomBrightPS);
    RwXbFlushRenderStates();
    D3DDevice_SetPixelShaderConstant(1, k.threshold, 1);
    D3DDevice_Begin(D3DPT_TRIANGLELIST);
    BloomVert4(-0.5f, -0.5f, 0.5f, -0.5f, -0.5f, 0.5f, 0.5f, 0.5f, 0.0f, 0.0f);
    BloomVert4(2559.5f, -0.5f, 2560.5f, -0.5f, 2559.5f, 0.5f, 2560.5f, 0.5f, 1280.0f, 0.0f);
    BloomVert4(-0.5f, 1919.5f, 0.5f, 1919.5f, -0.5f, 1920.5f, 0.5f, 1920.5f, 0.0f, 960.0f);
    D3DDevice_End();

    // pass 2: vertical blur into +0x8C0
    D3DDevice_SetRenderTarget((D3DSurface *)gm->m_blurSurfaces[2], NULL);
    for (int s = 0; s < 4; s++)
        RwXbSetStageState(s, 4, 2);
    for (int s = 0; s < 4; s++)
        g_rwXbStageTexture[s] = gm->m_blurSurfaces[1];
    RwXbSetPixelShader(gm->m_bloomBlurVPS);
    RwXbFlushRenderStates();
    BloomFill3(&k.c[0], 0.18f);
    BloomFill3(&k.c[4], 0.42000002f);
    BloomFill3(&k.c[8], 0.42000002f);
    BloomFill3(&k.c[12], 0.18f);
    BloomRect(&g_graphicsManager, 0.25f, &k.r);
    D3DDevice_SetScissors(1, FALSE, &k.r);
    D3DDevice_SetPixelShaderConstant(2, k.c, 4);
    D3DDevice_Begin(D3DPT_TRIANGLELIST);
    BloomVert4(0.0f, -2.8333333f, 0.0f, -0.9285714f, 0.0f, 0.9285714f, 0.0f, 2.8333333f, 0.0f, 0.0f);
    BloomVert4(1280.0f, -2.8333333f, 1280.0f, -0.9285714f, 1280.0f, 0.9285714f, 1280.0f, 2.8333333f, 640.0f, 0.0f);
    BloomVert4(0.0f, 957.16669f, 0.0f, 959.07141f, 0.0f, 960.92859f, 0.0f, 962.83331f, 0.0f, 480.0f);
    D3DDevice_End();

    // pass 3: horizontal blur into +0x8D8, blended over the previous frame's bloom
    RwXbSetVertexShader(gm->m_bloomVS_B);
    RwXbSetPixelShader(gm->m_bloomBlurHPS);
    D3DDevice_SetRenderTargetFast((D3DSurface *)gm->m_blurSurfaces[3], NULL, 0);
    D3DDevice_SetTexture(0, (D3DBaseTexture *)gm->m_blurSurfaces[2]);
    D3DDevice_SetTexture(1, (D3DBaseTexture *)gm->m_blurSurfaces[2]);
    D3DDevice_SetTexture(2, (D3DBaseTexture *)gm->m_blurSurfaces[2]);
    D3DDevice_SetTexture(3, NULL);
    if (noTrail) {
        RwXbSetRenderState(0x3B, 0);
    } else {
        RwXbSetRenderState(0x3B, 1);
        RwXbSetRenderState(0x3E, 1);                    // SRCBLEND ONE
        RwXbSetRenderState(0x3F, 0x8003);               // DESTBLEND CONSTANTALPHA
        RwXbSetRenderState(0x4B, (RwUInt32)(int)(view[2] * 244.0f) << 24);
    }
    RwXbFlushRenderStates();
    BloomFill3(&k.c[0], 0.399996f);
    BloomFill3(&k.c[4], 0.399996f);
    BloomFill3(&k.c[8], 0.399996f);
    D3DDevice_SetPixelShaderConstant(2, k.c, 4);
    D3DDevice_Begin(D3DPT_TRIANGLELIST);
    BloomVert3(-1.3333334f, 0.0f, 0.0f, 0.0f, 1.3333334f, 0.0f, 0.0f, 0.0f);
    BloomVert3(638.66669f, 0.0f, 640.0f, 0.0f, 641.33331f, 0.0f, 640.0f, 0.0f);
    BloomVert3(-1.3333334f, 480.0f, 0.0f, 480.0f, 1.3333334f, 480.0f, 0.0f, 480.0f);
    D3DDevice_End();

    g_rwXbStageTexture[1] = 0;
    g_rwXbStageTexture[2] = 0;
    g_rwXbStageTexture[3] = 0;
    if (!noTrail) {
        RwXbSetRenderState(0x3E, 0x302);                // SRCALPHA
        RwXbSetRenderState(0x3F, 0x303);                // INVSRCALPHA
    }
    for (int s = 0; s < 4; s++) {
        RwXbSetStageState(s, 0, 1);
        RwXbSetStageState(s, 1, 1);
    }
    D3DDevice_SetRenderTarget((D3DSurface *)gm->m_blurSurfaces[0], gm->m_bootDepthStencil);
}

// FUNCTION: 0x00040b90 (NONMATCHING w58b: the real-lib scratch harness works now (build/agent_w58b/probe.drv.cpp, (a HARNESS-LINK line of d3d8ltcg.lib xgraphicsltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED and a /d2 -inlT40 option), no stand-ins, `&InitCubeProbe` and `&D3DDevice_CreateSurface2` in an escape array; run `python tools/harness.py <drv> <probe.cpp> --show`): at the default threshold the lib's CreateSurfaceOfTexture is inlined (140 insns), -inlT30 inlines nothing (99), -inlT40 gives the game's call structure (FindSurfaceWithinTexture inlined, CreateSurfaceOfTexture 0x34FA80 out of line, 116 insns vs 114); the do-while below (`int i = 0; do {..; i++;} while (i < 6)`) scores 181 -> 62 there (the for loop: 99 insns at T40); left in that probe: the game homes probe in EBP (loaded before the pushes of ESI/EDI), slot pointer EBX, face counter ESI, temp/face EDI; ours probe EDI reloaded from [esp+0x3c] in the loop, slot EBP, counter EBX; frame 0x28 vs 0x24; the game's `mov [esp+0x38],edi` (locked.pBits stored back before the memset) is dropped by ours (function-scope `locked` and a walking `slot++` pointer did not help); this TU's own harness cannot show any of it (270 both ways). w26a: a scratch harness with the real lib (HARNESS-LINK d3d8ltcg.lib, probe copy of this function, the stdcall caller pinned by an escape array) scores 0/1 at 114 game / 140 ours insns: the game calls D3D::CreateSurfaceOfTexture (0x34FA80, `data=eax ret 8`) out of line after the inlined FindSurfaceWithinTexture, ours inlines it (a stand-in of the same name collides with surface.obj: LNK2005; pinning its address does not stop the inlining), so the register homes cannot be compared; not checkable in this TU's harness: the real d3d8ltcg.lib is needed for the inlined CreateTexture2/GetCubeMapSurface2/LockRect, and the TU's d3d.standins.cpp set conflicts with it; in a scratch harness with the real lib (+ pin on D3DDevice_CreateSurface2) the call structure matches and only register homes differ (probe in EDI/face counter EBX/slot pointer EBP vs the game's EBP/ESI/EBX) and one extra 4-byte frame slot with the locked.pBits store dropped; tried: or-0xF0000000 on pBits)
// Creates the 128x128 cube-map probe: its projection, the cube texture, a depth surface and the
// six face surfaces, each locked once and cleared (d3d8ltcg.lib's inlined CreateTexture2,
// GetCubeMapSurface2 and LockRect).
void __stdcall InitCubeProbe(SCubeProbe *probe)
{
    XGMatrixPerspectiveFovLH((XGMATRIX *)probe->proj, XG_PI / 2, 1.0f, 0.2f, 10000.0f);
    probe->cube = (D3DCubeTexture *)D3DDevice_CreateTexture2(128, 128, 1, 1, 0, D3DFMT_A8R8G8B8,
                                                             D3DRTYPE_CUBETEXTURE);
    probe->depth = D3DDevice_CreateSurface2(128, 128, D3DUSAGE_DEPTHSTENCIL, D3DFMT_LIN_D24S8);
    int i = 0;
    do {
        D3DSurface *face = D3DCubeTexture_GetCubeMapSurface2(probe->cube, (D3DCUBEMAP_FACES)i, 0);
        probe->faces[i] = face;
        D3DLOCKED_RECT locked;
        D3DSurface_LockRect(face, &locked, NULL, 0);
        locked.pBits = (void *)((DWORD)locked.pBits | 0xF0000000);     // the uncached alias
        memset(locked.pBits, 0, 0x8000);
        i++;
    } while (i < 6);
}

#include "cg1/frustum.h"
#include "world/environment.h"
void BeginEffectPass();                                                 // 0x323D0 (render_004.cpp)
void EndEffectPass();                                                   // 0x324A0
void DrawEffectStrip(int mode);                                         // 0x32580
// esc65: the cube renderers below are aligned (and esp); called directly from them DrawEffectStrip lost its
// mode=EBX in the final link (esc57). A wrapper that holds no aligned object.
static __forceinline void CubeDrawEffectStrip(int mode) { DrawEffectStrip(mode); }
struct CMeshRenderer;
extern CMeshRenderer g_meshRenderer;                                    // 0x007397B0 (debug/entitymgr.cpp)
void __stdcall EntityMgr_DrawMeshLists(CMeshRenderer *renderer, int mode);   // 0x1AD350

// FUNCTION: 0x0003fee0 ?RenderLobbyCube@@YGXPAVCGraphicsManager@@PBUCVec4@@@Z (NONMATCHING f43k 122 -> 91: CONV_EXPOSE(face), the cube-face counter lives in the game's [esp+0x18] (mov eax,[esp+0x18]; inc; cmp 6; mov [esp+0x18],eax at 0x401F1))
// esc401: 139 -> 122 with a second gm+0x580 local `transIn` for the inlined XGMatrixTranspose input (the
// game stores the one lea into two slots, [esp+0x34] Multiply out and [esp+0x3c] transpose in); the frame
// is 0x64 like the game's now. Left: slot order (game view 0x14, face 0x18, eye, probe, faceView, planes,
// cam, proj 0x30, viewProj, viewProjT, transIn, texProj, saved 0x44; ours puts face first and proj third)
// and the inlined GetTransform/SetTransform device loads (game `mov eax,[dev]; lea esi,[eax+0xca0]` hoisted
// above the previous rep movsd, ours `mov esi,[dev]; add esi`). Tried (neutral, 122): proj declared with
// the loop locals, `*(D3DMATRIX *)view = *faceView` for the memcpy, a struct-copy SetTransform stand-in.
// NONMATCHING: ops and callee conventions agree (the inlined Get/SetScreenSpaceOffset with
// D3D::CommonSetPassthroughProgram esi=dev and CommonSetViewport eax,esi now match their call sets),
// but the game's frame is 0x64 vs our 0x34: it spills the gm+K addresses (gm+0x500, 0x6E0, 0x660,
// 0x9D0, 0x540, 0x680, 0xA10, 0xA50, 0x580, 0x5C0, 0x620) to stack slots and loads gm into EBX after
// the screen-offset block where we load it at entry. Tried: for vs do/while, one char* local per
// address, window/offset order (EDX = zero vector, stack = one vector), CONV_STACK on the
// BuildFrustumPlanes stand-in's out. MVP note: the draft passed window=(1,1)/offset=(0,0), which is
// swapped against the game's call (EDX=0, stack=1); fixed here and in the 0x3FA20 draft.
// The lobby scene's environment cube map (called by 0x1AE6F0, the car-select/lobby 3D pass): renders
// the six faces of the cube probe at gm+0x9D0 from `pos` (a 16-byte aligned CVec4: the lobby car's
// position, or zero) raised by 0.5. The screen-space offset is zeroed for the faces; the view block
// gm+0x500..0x674 is saved to gm+0x6E0, each face gets SetCubeFaceView, the device view (gm+0x500 =
// probe+0x40), the probe projection (gm+0x540 read back from the device), the frustum planes
// (gm+0x680), view*proj (gm+0x580, transposed to gm+0x5C0) and the texture-projection matrix
// (gm+0x620); Clear(0x83, black), the three mesh lists of g_meshRenderer, the sky strips 4/5 when
// g_environment.m_14C, and the flare. Then the view block, the device view/projection, the
// screen-space offset and the back-buffer target (gm+0x890/+0x868) are restored.
void __stdcall RenderLobbyCube(CGraphicsManager *gmObj, const CVec4 *pos)
{
    char *gm = (char *)gmObj;
    float offX, offY;
    D3DDevice_GetScreenSpaceOffset(&offX, &offY);
    D3DDevice_SetScreenSpaceOffset(0.0f, 0.0f);
    char *view = gm + 0x500;
    char *saved = gm + 0x6E0;
    CopyViewBlock(view, saved);
    CVec4 *eye = (CVec4 *)(gm + 0x660);
    *eye = *pos;
    *(float *)(gm + 0x664) += 0.5f;
    SCubeProbe *probe = (SCubeProbe *)(gm + 0x9D0);
    D3DDevice_SetTransform(D3DTS_PROJECTION, (const D3DMATRIX *)probe);
    char *proj = gm + 0x540;
    D3DDevice_GetTransform(D3DTS_PROJECTION, (D3DMATRIX *)proj);
    *(int *)(gm + 0x998) = 0x80;
    *(int *)(gm + 0x99C) = 0x80;
    *(int *)(gm + 0x990) = 0;
    *(int *)(gm + 0x994) = 0;
    *(float *)(gm + 0x9A0) = 1.0f;
    *(float *)(gm + 0x9A4) = 1.0f;
    // BuildFrustumPlanes takes the stack vector (one here) as `window` and the register one (EDX, zero
    // here) as `offset`: the 90 degree cube-face frustum is the unit square at unit distance (esc677:
    // the names follow geometry.cpp's roles now; the values each register carries are unchanged).
    CVec2 window, offset;
    window.x = 1.0f;
    window.y = 1.0f;
    offset.x = 0.0f;
    offset.y = 0.0f;
    *(int *)(gm + 0x9C4) = 0x901;
    char *faceView = gm + 0xA10;
    char *planes = gm + 0x680;
    char *viewProj = gm + 0x580;
    char *viewProjT = gm + 0x5C0;
    char *transIn = gm + 0x580;
    char *cam = gm + 0xA50;
    char *texProj = gm + 0x620;
    int face = 0;
    CONV_EXPOSE(face);                  // f43k: the game counts faces in [esp+0x18] (0x401F1 inc / 0x401F9 store)
    do {
        SetCubeFaceView(probe, eye, face);
        memcpy(view, faceView, 0x40);
        D3DDevice_SetTransform(D3DTS_VIEW, (const D3DMATRIX *)view);
        BuildFrustumPlanes((CFrustumPlanes *)planes, *(const CMatrix *)cam, window, offset, 0.1f, 200.0f);
        XGMatrixMultiply((XGMATRIX *)viewProj, (XGMATRIX *)view, (XGMATRIX *)proj);
        XGMatrixTranspose((XGMATRIX *)viewProjT, (XGMATRIX *)transIn);
        BuildTexProjMatrix((const CMatrix *)cam, gmObj, (CMatrix *)texProj);
        D3DDevice_Clear(0, NULL, 0x83, 0, 1.0f, 0);
        EntityMgr_DrawMeshLists(&g_meshRenderer, 0);
        EntityMgr_DrawMeshLists(&g_meshRenderer, 1);
        EntityMgr_DrawMeshLists(&g_meshRenderer, 2);
        if (g_environment.m_14C) {
            float c[4];
            c[0] = 0.5f;
            c[1] = 1.0f;
            c[2] = 1.0f;
            c[3] = *(float *)((char *)&g_environment + 0x134) * 2.0f;
            D3DDevice_SetVertexShaderConstant1(0x60, c);
            BeginEffectPass();
            CubeDrawEffectStrip(4);
            CubeDrawEffectStrip(5);
            EndEffectPass();
        }
        g_environment.SpawnFlareB();
        face++;
    } while (face < 6);
    *(int *)(gm + 0x9C4) = 0x900;
    CopyViewBlock(saved, view);
    D3DDevice_SetTransform(D3DTS_VIEW, (const D3DMATRIX *)view);
    D3DDevice_SetTransform(D3DTS_PROJECTION, (const D3DMATRIX *)proj);
    D3DDevice_SetScreenSpaceOffset(offX, offY);
    D3DDevice_SetRenderTarget((D3DSurface *)(gm + 0x890), *(D3DSurface **)(gm + 0x868));
}

#include "game/racers.h"
#include "vehicle/vehiclesim.h"
extern "C" void __stdcall Mvp_RenderStreamCube_1ADA40(void *stream);   // 0x1ADA40 (debug/entitymgr.cpp, MVP draft; the harness stands it in)
void __stdcall SetScreenSpaceOffsetCall(float x, float y);              // 0x34E4E0 (D3DDevice_SetScreenSpaceOffset, called out of line here)

// FUNCTION: 0x0003fa20 ?RenderEnvCube@@YGXPAVCGraphicsManager@@PBUCVec4@@H@Z (NONMATCHING, score 103)
// esc386: the game keeps gm+0x580 in two slots ([esp+0x30] the XGMatrixMultiply out, [esp+0x38] the inlined
// XGMatrixTranspose in); tried: a second viewProj local for the transpose input (138), both as inline
// `gm + 0x580` expressions (139), the second local plus `face` declared before the loop set-up (148): the
// esc384 two-locals lead is wrong, look for the cause in the inlined xgraphicsltcg.lib transpose instead.
// The race version of RenderLobbyCube (0x3FEE0), called per view by EntityMgr_Prepare 0x1AE340 with
// pos = racer + 0x12B810. When g_raceState+0x0C/+0x10 (0x73A190/94) are both zero only the back-buffer
// target is restored. Otherwise it renders the six faces of the probe at gm+0x9D0 from `pos` raised by
// 0.5 (see RenderLobbyCube for the block layout); each face draws the view's world stream with the
// stream cube pass 0x1ADA40 (g_worldStreams[view], stride 0x1CC) instead of the three mesh lists.
// Here the screen-space offset is zeroed by an out-of-line call to 0x34E4E0 (the lobby inlines it).
// Shares the face loop with RenderLobbyCube, so it inherits its open frame difference (spilled gm+K
// addresses); see the note there. NONMATCHING: frame 0x64 (game) vs 0x44, gm+K addresses kept in
// registers/slots differently, and the game pushes ebx/esi/edi before the cube-flags test and keeps its
// own early-out epilogue where ours jumps to the shared SetRenderTarget tail (tried once: early return
// vs else-arm; the lobby copy's variants, see above, apply here too).
void __stdcall RenderEnvCube(CGraphicsManager *gmObj, const CVec4 *pos, int view)
{
    char *gm = (char *)gmObj;
    const int *cubeFlags = (const int *)((char *)&g_raceState + 0x0C);   // 0x73A190 / 0x73A194
    if (!(cubeFlags[0] | cubeFlags[1])) {
        D3DDevice_SetRenderTarget((D3DSurface *)(gm + 0x890), *(D3DSurface **)(gm + 0x868));
        return;
    }
    float offX, offY;
    D3DDevice_GetScreenSpaceOffset(&offX, &offY);
    SetScreenSpaceOffsetCall(0.0f, 0.0f);
    char *view0 = gm + 0x500;
    char *saved = gm + 0x6E0;
    CopyViewBlock(view0, saved);
    CVec4 *eye = (CVec4 *)(gm + 0x660);
    *eye = *pos;
    *(float *)(gm + 0x664) += 0.5f;
    SCubeProbe *probe = (SCubeProbe *)(gm + 0x9D0);
    D3DDevice_SetTransform(D3DTS_PROJECTION, (const D3DMATRIX *)probe);
    char *proj = gm + 0x540;
    D3DDevice_GetTransform(D3DTS_PROJECTION, (D3DMATRIX *)proj);
    *(int *)(gm + 0x998) = 0x80;
    *(int *)(gm + 0x99C) = 0x80;
    *(int *)(gm + 0x990) = 0;
    *(int *)(gm + 0x994) = 0;
    *(float *)(gm + 0x9A0) = 1.0f;
    *(float *)(gm + 0x9A4) = 1.0f;
    CVec2 window, offset;        // as RenderLobbyCube: window (stack) = 1, offset (EDX) = 0
    window.x = 1.0f;
    window.y = 1.0f;
    offset.x = 0.0f;
    offset.y = 0.0f;
    *(int *)(gm + 0x9C4) = 0x901;
    char *faceView = gm + 0xA10;
    char *planes = gm + 0x680;
    char *viewProj = gm + 0x580;
    char *viewProjT = gm + 0x5C0;
    char *cam = gm + 0xA50;
    char *texProj = gm + 0x620;
    void *stream = (char *)g_worldStreams + view * 0x1CC;
    int face = 0;
    do {
        SetCubeFaceView(probe, eye, face);
        memcpy(view0, faceView, 0x40);
        D3DDevice_SetTransform(D3DTS_VIEW, (const D3DMATRIX *)view0);
        BuildFrustumPlanes((CFrustumPlanes *)planes, *(const CMatrix *)cam, window, offset, 0.1f, 200.0f);
        XGMatrixMultiply((XGMATRIX *)viewProj, (XGMATRIX *)view0, (XGMATRIX *)proj);
        XGMatrixTranspose((XGMATRIX *)viewProjT, (XGMATRIX *)viewProj);
        BuildTexProjMatrix((const CMatrix *)cam, gmObj, (CMatrix *)texProj);
        D3DDevice_Clear(0, NULL, 0x83, 0, 1.0f, 0);
        Mvp_RenderStreamCube_1ADA40(stream);
        if (g_environment.m_14C) {
            float c[4];
            c[0] = 0.5f;
            c[1] = 1.0f;
            c[2] = 1.0f;
            c[3] = *(float *)((char *)&g_environment + 0x134) * 2.0f;
            D3DDevice_SetVertexShaderConstant1(0x60, c);
            BeginEffectPass();
            CubeDrawEffectStrip(4);
            CubeDrawEffectStrip(5);
            EndEffectPass();
        }
        g_environment.SpawnFlareB();
        face++;
    } while (face < 6);
    *(int *)(gm + 0x9C4) = 0x900;
    CopyViewBlock(saved, view0);
    D3DDevice_SetTransform(D3DTS_VIEW, (const D3DMATRIX *)view0);
    D3DDevice_SetTransform(D3DTS_PROJECTION, (const D3DMATRIX *)proj);
    D3DDevice_SetScreenSpaceOffset(offX, offY);
    D3DDevice_SetRenderTarget((D3DSurface *)(gm + 0x890), *(D3DSurface **)(gm + 0x868));
}

#if 0  // superseded by RenderEnvCube above (kept for the record of the MVP draft's notes)
// ---- 0x3FA20 the environment cube map (MVP draft from the disassembly, mvp_loop26; NONMATCHING, not a harness target) ----
// When g_raceState+0x0C/+0x10 (0x73A190/94) are non-zero (every race frame in the original), renders the six
// faces of the cube probe at gm+0x9D0 from `pos` (racer+0x12B810) raised by 0.5: the view block gm+0x500..0x674
// is saved to gm+0x6E0, each face gets SetCubeFaceView, the device view (gm+0x500 = probe+0x40), the probe
// projection (gm+0x540 copied from the device), the frustum planes (gm+0x680), view*proj (gm+0x580, transposed
// to gm+0x5C0) and the texture-projection matrix (gm+0x620); Clear(0x83, black), the stream's cube pass
// (0x1ADA40), the sky strips 4/5 when g_environment+0x14C, and the flare. Then the view block, the device
// view/projection and the back-buffer target (gm+0x890/+0x868) are restored. The car body shader reflects this
// cube; with only the restore (rounds 17-25) the cube stayed black and the player car read near-black.
// Not drafted: the screen-space offset save/zero/restore around the faces (dev+0xEF8/0xEFC).
extern "C" void __stdcall Mvp_RenderStreamCube_1ADA40(void *stream);   // 0x1ADA40 (debug/entitymgr.cpp, B3_MVP)
struct CRaceState;
extern CRaceState g_raceState;                                          // 0x0073A184 (game/racers.h)
class CB3World;
extern CB3World g_world;                                          // 0x0060EA00 (app/racetask.h)

// The six cube faces of 0x3FA20 (race: `stream` is the world stream, drawn by 0x1ADA40). The lobby
// version 0x3FEE0 is RenderLobbyCube above.
static void Mvp_CubeFaces(CGraphicsManager *gmObj, void *pos, void *stream)
{
    char *gm = (char *)gmObj;
    {
        CopyViewBlock(gm + 0x500, gm + 0x6E0);
        *(CVec4 *)(gm + 0x660) = *(const CVec4 *)pos;
        *(float *)(gm + 0x664) += 0.5f;
        D3DDevice_SetTransform(D3DTS_PROJECTION, (const D3DMATRIX *)(gm + 0x9D0));
        memcpy(gm + 0x540, gm + 0x9D0, 0x40);                           // the device's projection, now the probe's
        *(int *)(gm + 0x998) = 0x80;
        *(int *)(gm + 0x99C) = 0x80;
        *(int *)(gm + 0x990) = 0;
        *(int *)(gm + 0x994) = 0;
        *(float *)(gm + 0x9A0) = 1.0f;
        *(float *)(gm + 0x9A4) = 1.0f;
        *(int *)(gm + 0x9C4) = 0x901;
        CVec2 window, offset;        // as RenderLobbyCube: window (stack) = 1, offset (EDX) = 0
        window.x = 1.0f;
        window.y = 1.0f;
        offset.x = 0.0f;
        offset.y = 0.0f;
        for (int face = 0; face < 6; face++) {
            SetCubeFaceView((SCubeProbe *)(gm + 0x9D0), (const CVec4 *)(gm + 0x660), face);
            memcpy(gm + 0x500, gm + 0xA10, 0x40);
            D3DDevice_SetTransform(D3DTS_VIEW, (const D3DMATRIX *)(gm + 0x500));
            BuildFrustumPlanes((CFrustumPlanes *)(gm + 0x680), *(const CMatrix *)(gm + 0xA50), window, offset, 0.1f, 200.0f);
            XGMatrixMultiply((XGMATRIX *)(gm + 0x580), (XGMATRIX *)(gm + 0x500), (XGMATRIX *)(gm + 0x540));
            XGMatrixTranspose((XGMATRIX *)(gm + 0x5C0), (XGMATRIX *)(gm + 0x580));
            BuildTexProjMatrix((const CMatrix *)(gm + 0xA50), gmObj, (CMatrix *)(gm + 0x620));
            D3DDevice_Clear(0, NULL, 0x83, 0, 1.0f, 0);
            Mvp_RenderStreamCube_1ADA40(stream);
            if (g_environment.m_14C) {
                float c[4];
                c[0] = 0.5f;
                c[1] = 1.0f;
                c[2] = 1.0f;
                c[3] = *(float *)((char *)&g_environment + 0x134) * 2.0f;
                D3DDevice_SetVertexShaderConstant1(0x60, c);
                BeginEffectPass();
                CubeDrawEffectStrip(4);
                CubeDrawEffectStrip(5);
                EndEffectPass();
            }
            g_environment.SpawnFlareB();
        }
        *(int *)(gm + 0x9C4) = 0x900;
        CopyViewBlock(gm + 0x6E0, gm + 0x500);
        D3DDevice_SetTransform(D3DTS_VIEW, (const D3DMATRIX *)(gm + 0x500));
        D3DDevice_SetTransform(D3DTS_PROJECTION, (const D3DMATRIX *)(gm + 0x540));
    }
}

void __stdcall Mvp_SetupViewCamera_3FA20(CGraphicsManager *gmObj, void *pos, int view)
{
    char *gm = (char *)gmObj;
    const int *cubeFlags = (const int *)((char *)&g_raceState + 0x0C);   // 0x73A190 / 0x73A194
    if (cubeFlags[0] | cubeFlags[1])
        Mvp_CubeFaces(gmObj, pos, (char *)&g_world + 0x12ADC8 + view * 0x1CC);
    D3DDevice_SetRenderTarget((D3DSurface *)(gm + 0x890), *(D3DSurface **)(gm + 0x868));
}

#endif   // old 0x3FA20 draft
