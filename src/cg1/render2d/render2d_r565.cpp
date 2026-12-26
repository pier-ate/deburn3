// render2d_r565: the game's source file of row 565 of config/xcu/header_profiles.csv. Part of render2d_006.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "core/consts/smallranges.h"
#include "cg1/twod.h"
#include "frontend/feheap.h"
#include "core/conv.h"
#include <string.h>
#include "core/ftoi.h"
#include "core/maths.h"          // MinF
#include "core/byval.h"          // Get
#include "core/vec4.h"
#include "vehicle/collisionhull.h"      // Vec4Min
#include "render/eatrax.h"              // CSpriteView
#include "render/radialblur.h"          // g_blurSlot* (the render-state change queue)
#include "frontend/feicons.h"           // CFeSpriteDef
#include "cg1/fenode.h"                 // CFeNodeOwner
#include "cg1/spheretree.h"            // CPool
#include "app/racetask.h"               // HudBeginBatch / HudEndBatch
#include "frontend/fecommon.h"          // CFeCamera
#include "frontend/feview.h"            // Present2D
#include <xtl.h>
#include "rw/rwcore.h"                // RwXbSetVertexShader / RwXbSetPixelShader

// The file's own constants, in the game's order (row 565 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krColourScale = 255.0f;                                     // no reader found

void DrawFeTwoToneRect(CFeSpriteDef *spr, void *ctx);       // 0x1C6020
void DrawFeTwoToneRectB(CFeSpriteDef *spr, void *ctx);      // 0x1C61A0
// two-tone rectangle callbacks by style (SetupScaledRect)
extern PFN_FeSpriteDraw const g_2dRectDraw[] = {            // 0x003A7BCC
    DrawFeTwoToneRect,
    DrawFeTwoToneRectB,
};

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants565(float r) { return r * krColourScale; }
void Present2D();
void HudEndBatch();
void Draw2DRects(const C2DColour *colour, const CVec2 *origin, const CVec2 *corners, int count, const CVec2 *uvs);
void Draw2DFlatRects(const CVec4 *colour, const CVec2 *origin, const CVec2 *rects, int count);

// FUNCTION: 0x001c57c0
// esc205/esc209: the divide is two CVec2 temporaries `CVec2(w,h) / CVec2(w,h)` (the second cvtsi2ss pair is
// CSE'd into the divisor copy, `movaps xmm2,xmm0; divss xmm0,xmm2`); the declaration (out, anchor, colour,
// pivot, size) gives the pos multiply's load order (commutative mulss operands follow declaration order, as at
// 0x1C7710).
// Sets up the camera's backdrop sprite: pos = anchor - pivot * size, white-balanced inverse size from
// the active viewport, draw callback 0x1C59A0.
// esc263: a free function with the camera last, not CFeCamera::Setup: the game's callers set ESI (camera) up
// before ECX/EDI (R9); CFeCamera::Setup is an inline forwarder in fecommon.h.
void __stdcall FeCameraSetup(CFeSpriteDef *out, const CVec2 *anchor, const CVec4 *colour, const CVec2 *pivot,
                             const CVec2 *size, const CFeCamera *camera)
{
    CONV_STACK(anchor);
    CONV_STACK(colour);
    const SFeViewport *vp = camera->m_fixed ? 0 : &camera->m_views[camera->m_cur];
    out->invSize = CVec2((float)vp->width, (float)vp->height) / CVec2((float)vp->width, (float)vp->height);
    *(const CFeCamera **)&out->m_30 = camera;      // +0x30 owner (the union's first bytes)
    *((unsigned char *)out + 0x34) = 0;
    out->pos = *anchor - *size * *pivot;
    out->size = *size;
    out->colour = *colour;
    out->draw = DrawFeCameraSprite;
}

// FUNCTION: 0x001c58a0
// esc237: `out` is pinned to the stack with CONV_STACK_ASM, not CONV_STACK: CONV_STACK takes &out, so the
// pointer-typed owner store `*(CFeCamera **)&out->m_30 = this` may alias `out` itself and the scheduler kept it
// after the invSize.y copy (16); the dead-asm pin leaves `out` unaliased and the stores interleave as in the game.
// Camera text backdrop: like Setup, but the sprite also keeps scale / size at +0x28 and a flag byte 1.
// camera=ESI, size=ECX, scale=EDI, pivot=EBX, out/anchor/colour on the stack (ret 0xC); `and esp,-16` frame.
// esc263: camera last (the callers set ESI first), as FeCameraSetup.
void __stdcall FeCameraSetupScaled(CFeSpriteDef *out, const CVec2 *anchor, const CVec4 *colour, const CVec2 *pivot,
                                   const CVec2 *size, const CVec2 *scale, const CFeCamera *camera)
{
    CONV_STACK_ASM(out);
    CONV_STACK(colour);
    const SFeViewport *vp = camera->m_fixed ? 0 : &camera->m_views[camera->m_cur];
    out->invSize = CVec2((float)vp->width, (float)vp->height) / CVec2((float)vp->width, (float)vp->height);
    *(const CFeCamera **)&out->m_30 = camera;      // +0x30 owner (the union's first bytes)
    *((unsigned char *)out + 0x34) = 1;
    CVec2 ratio(scale->x / size->x, scale->y / size->y);
    *(CVec2 *)&out->m_28 = ratio;
    CVec2 scaled = *pivot * *size;
    out->pos = *anchor - scaled;
    out->size = *size;
    out->colour = *colour;
    out->draw = DrawFeCameraSprite;
}

// What SetupScaled / Setup stored in the sprite at +0x20 (the draw callback's context): the inverse size, the
// pivot ratio of a flat backdrop, the camera whose viewport is drawn, and whether the backdrop is wanted.
struct CFeCameraCtx
{
    CVec2      invSize;                 // +0x00 (sprite +0x20)
    CVec2      pivot;                   // +0x08 (sprite +0x28)
    CFeCamera *camera;                  // +0x10 (sprite +0x30)
    bool       backdrop;                // +0x14 (sprite +0x34)
};

// The 2D library's helpers as the camera sprite draw expands them (forward copies of the declarations below).
extern unsigned      g_2dVSConst[8];            // 0x004A1AE0
extern const int     g_2dPrimTable[][3];        // 0x003A7C28
extern int           g_2dPrim;                  // 0x004A1AD0
extern struct C2DVertex g_2dVerts[];            // 0x00752F78
extern int           g_rsCount;                 // 0x0075DB60
extern int           g_rsList[];                // 0x0075DE20
extern int           g_rsQueuedTab[];           // 0x0075DB80 + id * 4
extern int           g_rsValueTab[];            // 0x0075D4A0 + id * 4
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size);   // 0x001D7D50 (cdecl)

static __forceinline void Flush2DInline()
{
    D3DDevice_SetVertexShaderConstant(94, g_2dVSConst, 2);      // (b4x) d3d8ltcg's body expands here: shadow copy, then 0x34F9A0
    RwXbDrawWithState(g_2dPrimTable[g_2dPrim][0], g_2dBatchCount, (int)g_2dVerts, 0x18);
    g_2dBatchCount = 0;
}

// Set2DTexelBias (0x1C8650) and Set2DState8F (0x1C8690, render2d_007.cpp) expanded in place.
static __forceinline void SetTexelBiasInline(float x, float y)
{
    if (g_2dBatchCount > 0)
        Flush2D();
    g_2dTexelBias.x = x;
    g_2dTexelBias.y = y;
}

static __forceinline void SetState8FInline(bool enable)
{
    if (g_2dState8F != enable) {
        if (g_2dBatchCount > 0)
            Flush2D();
        if (!g_rsQueuedTab[0x8F]) {
            g_rsList[g_rsCount] = 0x8F;
            g_rsQueuedTab[0x8F] = 1;
            g_rsCount++;
        }
        g_rsValueTab[0x8F] = enable;
        g_2dState8F = enable;
    }
}

// A rectangle's two corners (a struct: in the whole-program link a local `CVec2 rect[2]` is constructed through the
// vector constructor iterator 0x11000, which DrawFeCameraSprite does not call in the game).
struct SRectCorners
{
    CVec2 lo, hi;
};

// The component product, each factor read by value.
static __forceinline CVec2 MulXY(const CVec2 &a, const CVec2 &b)
{
    CVec2 r;
    r.x = Get(a.x) * Get(b.x);
    r.y = Get(a.y) * Get(b.y);
    return r;
}

// A vector limited to (hx, hy). i5p: the assembler reads the two limits from their own parameter slots, so the same
// 1.0f is stored twice as in the game (MinF copies the limit to one more slot).
// m5c: it also forms prod.y = a.y * b.y first: the game computes that product between the two limits (hx is set first,
// so it is the last parameter) and the copy of src.
static __forceinline CVec2 MinXYWithProductY(const CVec2 &src, float hy, float hx, CVec2 &prod, const CVec2 &a,
                                             const CVec2 &b)
{
    CONV_ALIGN16_OBJ();
    prod.y = a.y * b.y;
    CVec2 v;
    v = CVec2(src.x, src.y);
#if defined(_M_IX86)
    float x, y;
    {
        float t = v.x;
        __asm movss xmm0, t
        __asm minss xmm0, hx
        __asm movss x, xmm0
    }
    {
        float t = v.y;
        __asm movss xmm0, t
        __asm minss xmm0, hy
        __asm movss y, xmm0
    }
    return CVec2(x, y);
#else
    return CVec2(MinF(v.x, hx), MinF(v.y, hy));
#endif
}

// ---- 2D library internals (names are placeholders) ----------------------------------------
extern unsigned      g_2dVSConst[8];            // 0x004A1AE0
extern const int     g_2dPrimTable[][3];        // 0x003A7C28, 12 bytes per primitive kind
extern int           g_2dPrim;                  // 0x004A1AD0
extern struct C2DVertex g_2dVerts[];            // 0x00752F78
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size);   // 0x001D7D50 (cdecl)
// ==== end datadefs ====

// The 2D vertex (24 bytes) as the rectangle batches write it.
struct C2DVertex
{
    CVec2    pos;
    CVec2    uv;
    unsigned colour;
    unsigned pad14;
};

// The render-state queue the primitive switch feeds (placeholder names; 0x42 is the queued state id).
extern int g_rsCount;                   // 0x0075DB60
extern int g_rsList[];                  // 0x0075DE20
extern const int g_2dPrimTable[][3];          // 0x003A7C28

extern int g_rsQueuedTab[];             // 0x0075DB80 + id * 4
extern int g_rsValueTab[];              // 0x0075D4A0 + id * 4
extern int g_rsQueuedTab[];             // 0x0075DB80 + id * 4
extern int g_rsValueTab[];              // 0x0075D4A0 + id * 4

// FUNCTION: 0x001c59a0 (m5c 119 -> MATCH: the product ratio * uvs[0] is a vector of its own, copied to a temporary in a block
// before the sum (25; its y formed before the minimum), `corners` not aligned, col after the origin (18), the product's y
// formed inside the minimum (4), hx last (2), equal arms on the pivot (0). History: l2s 122 -> 119: vsize.y stored after uvs[0]. The game's `corners` is not
// 16-aligned: it lies at 0x38 and shares its slot with the minimum's copy of invSize, and the product ratio * uvs[0] has
// a slot of its own (0x50) because its y is alive across the minimum; 24 forms (product or its y before the minimum, also
// through volatile reads, corners as a struct or in other scopes): 133-254. k3c 126 -> 122: the second origin first and `corners` 16-aligned give the game's frame 0x74 (either alone: 133 / 126). Left: ratio.y times uvs[0].y is computed before the minimum in the game. i5p 147 -> 126 (stack offsets masked 45 -> 17), ~3,000 climbed forms: MinXY, products by value, vsize member by member. Left:
// the frame is 0x10 smaller, and the game sets the second origin before the minimum. i2d 147 unchanged, 45 forms of the minimum + a climb (152): no gain; the game stores 1.0f to two slots from one register. h15d 147, whole-program link 261 -> 149: the backdrop's corners in a struct and the minimum
// through MinOne. Left: frame 0x64, the game 0x74 (its 16 bytes lie below the lowest temporary), so most rows are stack
// slots; no gain from 40 more forms of the minimum (limits as floats, exposed, by reference, swapped). h13d 157 -> 142: the vector of ones is copied to a local in the minimum too, the origin and colour
// pointer before ratio (~400 forms climbed). h6d 193 -> 157, a climb over 1,200 forms: the minimum against a CVec2 of ones with both
// results in floats before the stores (the game has 1.0f in two slots), ratio and mn declared then assigned, `corners[0] + ratio *
// mn`. Left: the frame and the slots of the minimum's temporaries. History: esc555 253 -> 193: a named `col` (&spr->colour) declared after the second origin
// gives the game's EBX = &spr->colour, ctx=EDI, spr=ESI and vp spilled (register homes now agree; declared at the top
// 286, after mn/corners 193 too); left: frame 0x64 vs 0x74 and the ratio/mn interleave (mn after corners[0] 248,
// uvs[1] before corners 243). esc451: 525 -> 253 by writing it in CVec2-operator form like the game (every
// operator result goes through a named temp and an int-register copy: off = pivot * size, rect[0] = pos - off,
// rect[1] = size + pos + off, ratio = size / invSize), `if (vp) {..} else g_2dBoundTexture = 0;` (the game puts
// the null path last), uvs[0] as two scalar stores, no explicit Flush2D after Draw2DRects (SetTexelBias's own
// check is the game's only one), the second origin declared before mn, and Vec2MinS (an assigned
// `a = CVec2(v.x, v.y)` copy, which is the game's movss/int round trip into [esp+0x38]); instruction count now
// 272 vs 273. Left: frame 0x64 vs 0x74 (the game has 16 more bytes BELOW its lowest temp, so every slot is
// +0x10, vp +8) and the register homes (game ctx=EDI, spr=ESI, &spr->colour=EBX, vp spilled to [esp+0x34];
// ours ctx=ESI, spr=EBX, vp=EDI). Tried esc451: CONV_ALIGN16_OBJ at the top / in Vec2MinS /
// `__declspec(align(16)) uvs` (all 253, none adds the 16 bytes); a by-value CVec2 param is C2719. Older: CVec4
// rect (and esp, 525), CVec2[2] scalar rect, named locals)
// Draws the front-end camera's viewport as a textured rectangle over the sprite's area (optionally on a flat
// backdrop first), then restores the 2D library's texel bias and render state 0x8F.
void DrawFeCameraSprite(CFeSpriteDef *spr, void *vctx)
{
    CFeCameraCtx *ctx = (CFeCameraCtx *)vctx;
    CFeCamera *cam = ctx->camera;
    const SFeViewport *vp = cam->m_fixed ? 0 : &cam->m_views[cam->m_cur];
    if (vp) {
    CVec2 vsize;
    vsize.x = (float)vp->width;
    CVec2 uvs[2];
    uvs[0].x = 0.0f;
    uvs[0].y = 0.0f;
    vsize.y = (float)vp->height;        // stored behind the first uv, as in the game (l2s)
    SetTexelBiasInline(0.1f, 0.1f);
    SetState8FInline(true);
    if (ctx->backdrop) {
        // Equal arms: they turn the operands of both products to the game's order.
        CVec2 off = MulXY(ctx ? ctx->pivot : ctx->pivot, spr->size);
        SRectCorners rect;
        rect.lo = spr->pos - off;
        rect.hi = spr->size + spr->pos + off;
        CVec2 origin(0.0f, 0.0f);
        Draw2DFlatRects(&spr->colour, &origin, &rect.lo, 1);
    }
    CVec2 origin(0.0f, 0.0f);
    const C2DColour *col = (const C2DColour *)&spr->colour;
    CVec2 ratio;
    ratio = spr->size / ctx->invSize;
    CVec2 corners[2];
    CVec2 uvOff, mn;                    // uvOff = ratio * uvs[0]
    mn = MinXYWithProductY(ctx->invSize, 1.0f, 1.0f, uvOff, ratio, uvs[0]);
    uvOff.x = ratio.x * uvs[0].x;
    {
        CVec2 q = uvOff;
        corners[0] = spr->pos + q;
    }
    corners[1] = corners[0] + mn * ratio;
    uvs[1] = mn * vsize;
    const CVec2 *uvsP = uvs;            // i5p: 132 -> 126
    if (g_2dBatchCount > 0)
        Flush2DInline();
    HudEndBatch();
    g_2dBoundTexture = (C2DTexture *)vp;
    Present2D();
    Draw2DRects(col, &origin, corners, 1, uvsP);
    SetTexelBiasInline(0.1f, 0.1f);
    SetState8FInline(false);
    } else
        g_2dBoundTexture = 0;
}

// FUNCTION: 0x001c5e70
// A rectangle at anchor - pivot * size, white, with the draw callback g_2dRectDraw[style].
void CFeSpriteDef::SetupScaledRect(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size,
                                   int invX, int invY, int style)
{
    CONV_STACK_THIS();
    CONV_STACK(anchor);
    CONV_STACK(invX);
    CONV_STACK(invY);
    CONV_STACK(style);
    *(int *)&invSize.x = invX;
    *(int *)&invSize.y = invY;
    CVec4 white;
    white.x = 1.0f;
    white.y = 1.0f;
    white.z = 1.0f;
    white.w = 1.0f;
    CVec2 p = *anchor - *pivot * *size;
    PFN_FeSpriteDraw fn = g_2dRectDraw[style];
    pos = p;
    this->size = *size;
    colour = white;
    draw = fn;
}

// FUNCTION: 0x001c5f40
// A scaled rectangle whose "inverse size" slots carry two packed colours (c0 and c1, scaled by 255).
void __fastcall SetupGradientRect(const CVec4 *c0, CFeSpriteDef *spr, const CVec2 *anchor, const CVec2 *pivot,
                                  const CVec2 *size, const CVec4 *c1, int style)
{
    CONV_STACK(spr);
    CONV_STACK(anchor);
    CONV_STACK(pivot);
    CONV_STACK(size);
    CONV_STACK(c1);
    CONV_STACK(style);
    CVec4 s0 = *c0 * 255.0f;
    CVec4 s1 = *c1 * 255.0f;
    unsigned char b1[4], b0[4];
    b0[0] = (unsigned char)(unsigned)s0.x;
    b0[1] = (unsigned char)(unsigned)s0.y;
    b0[2] = (unsigned char)(unsigned)s0.z;
    b0[3] = (unsigned char)(unsigned)s0.w;
    b1[0] = (unsigned char)(unsigned)s1.x;
    b1[1] = (unsigned char)(unsigned)s1.y;
    b1[2] = (unsigned char)(unsigned)s1.z;
    b1[3] = (unsigned char)(unsigned)s1.w;
    spr->SetupScaledRect(anchor, pivot, size, *(int *)b0, *(int *)b1, style);
}
void Flush2D();
void Flush2D();
extern int g_2dPrim;
extern unsigned g_2dVSConst[8];
