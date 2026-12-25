// 2D/UI rendering library: texture binding, sprite-pool free and render state setters,
// config/tu_split.csv tu 548 (0x1C57C0-0x1C8690). Only the small functions are decompiled so far.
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
extern int           g_2dPrimTable[][3];        // 0x003A7C28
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

// Component-wise MinF (both vectors arrive by value: the game copies them to locals first).
static __forceinline CVec2 Vec2MinS(const CVec2 &v, const CVec2 &w)
{
    CONV_ALIGN16_OBJ();
    CVec2 a;
    a = CVec2(v.x, v.y);
    CVec2 m;
    m = CVec2(w.x, w.y);
    float x = MinF(a.x, m.x);
    float y = MinF(a.y, m.y);
    return CVec2(x, y);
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

// FUNCTION: 0x001c68c0
// The original declares it `Free(int layer, void *mem)` (like Alloc(parent, layer)); with (mem, layer) the lea was
// [edx+ecx+4] instead of the game's [ecx+edx+4] (esc46_sib, research/esc46_sib/freeorder.cpp; applied in esc47_freeorder).
// FeFree: returns a sprite block to its layer's heap. The game compiles this `inline` (LTCG
// inlines it into several widgets); written out of line here so the file stands alone.
void CFeTexDict::Free(int layer, void *mem)
{
    CONV_STACK_THIS();
    CFeBlock *block = (CFeBlock *)mem - 1;
    CFeBlockList *list = &m_layers[layer].blocks;
    if (block->next)
        block->next->prev = block->prev;
    if (block->prev) {
        block->prev->next = block->next;
        block->prev = 0;
    } else {
        list->used = block->next;
    }
    block->next = list->heap->freeList;
    if (block->next)
        block->next->prev = block;
    list->heap->freeList = block;
}

// FUNCTION: 0x001c6af0
// The out-of-line copy of the header's Set2DTexture (texture in ESI).
void Set2DTextureOutOfLine(C2DTexture *tex)
{
    Set2DTexture(tex);
}

// esc593: the aligned frame of 0x1C8650 from a call-free forceinline helper, not a dead CVec4 in the body
// (an __m128 holder in the whole program, esc591's 0x828F0 rule).
static __forceinline void TexelBiasAlign16()
{
    CVec4 aligned;
    (void)aligned;
}

// FUNCTION: 0x001c8650
// Sets the half-texel bias applied to the 2D rectangles' UVs.
void Set2DTexelBias(float x, float y)
{
    TexelBiasAlign16();
    if (g_2dBatchCount > 0)
        Flush2D();
    g_2dTexelBias.x = x;
    g_2dTexelBias.y = y;
}

// ---- 2D library internals (names are placeholders) ----------------------------------------
extern unsigned      g_2dVSConst[8];            // 0x004A1AE0
extern int           g_2dPrimTable[][3];        // 0x003A7C28, 12 bytes per primitive kind
extern int           g_2dPrim;                  // 0x004A1AD0
extern struct C2DVertex g_2dVerts[];            // 0x00752F78
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size);   // 0x001D7D50 (cdecl)

// The 2D library's render-state change queue is radialblur.cpp's BlurSlotSet (slot 0), inlined here;
// ids 0, 1, 3, 4 are at g_blurSlotQueued/Value[id * 4].
extern int g_2dStateA;                  // 0x004A1B20
extern int g_2dStateATab0[];            // 0x004A1B24
extern int g_2dStateATab1[];            // 0x004A1B68
extern int g_2dStateB;                  // 0x004A1B64
extern int g_2dStateBTab[];             // 0x004A1B54

void Set2DMode(int mode);                       // 0x001C82E0 (mode=ESI)

int  Step2DPool(int acc, CFeHeapLayer *rec);    // 0x001C63A0 (acc=EAX, rec=ESI)
void Set2DScissor(const CVec2 *lo, const CVec2 *hi);   // 0x001C8510 (hi=EAX, lo=ECX)
void Draw2DPool(CFeHeapLayer *rec);             // 0x001C6500 (rec=EAX)

int InitPoolView2D(int size, int layers, CSpriteView *view, int bytesLeft);   // 0x001C17F0 (size=EAX, layers=ECX, view=EDX; bytesLeft unread: g20)

extern PFN_FeSpriteDraw g_2dRectDraw[];         // 0x003A7BCC

// FUNCTION: 0x001c69c0
// Submits the queued 2D vertices and resets the batch.
void Flush2D()
{
    D3DDevice_SetVertexShaderConstant(94, g_2dVSConst, 2);      // (b4x) d3d8ltcg's body expands here: shadow copy, then 0x34F9A0
    RwXbDrawWithState(g_2dPrimTable[g_2dPrim][0], g_2dBatchCount, (int)g_2dVerts, 0x18);
    g_2dBatchCount = 0;
}

// Moves the first block of the list's heap free list to the front of its used list; 0 if the heap is empty.
// esc69: an inline helper with an early `return 0` gives the game's empty-heap-first layout and its three
// tail copies; the `!used` arm first (each arm storing b->next) gives its two link tails.
static inline CFeBlock *FeMoveBlock(CFeBlockList *list)
{
    CFeHeap *heap = list->heap;
    CFeBlock *b = heap->freeList;
    if (!b)
        return 0;
    heap->freeList = b->next;
    if (b->next)
        b->next->prev = 0;
    CFeBlock *used = list->used;
    if (!used) {
        b->next = used;
    } else {
        b->next = used;
        used->prev = b;
    }
    list->used = b;
    return b;
}

// FUNCTION: 0x001c6850 ?Alloc@CFeTexDict@@QAEPAUCFeSpriteDef@@HH@Z (MATCH m4v 2 -> 0: equal arms on the index (below); the
// parameter order is right as declared, whatever the notes from here on suspect. History: h15d 2 unchanged, 12 more forms of the index. esc69: 2 lines, only the SIB order of the two entry loads ([edx+eax+4], game [eax+edx+4]); tried for it: int address arithmetic, a layers local, (m_layers+layer), the helper taking (layer, layers) or (heap, list), CONV_STACK last or absent: all 2. Before esc69: the original puts the empty-free-list return first and keeps the heap in ECX, the list in EDX; tried: null early return, if(block) wrapper with/without else on used, spr computed early/late, heap/list declaration order; esc33: `if (!block) {} else`, swapped inner arms, `block->next = list->used; if (list->used) ..` link form, list/heap order: all 32 lines (canonicalised); an early `if (!block) return ..` gets the null path first but folds the store to [0x40]: the game tail-duplicated the spr tail into 3 copies after address folding; esc68: `CFeBlock *used = list->used; block->next = used; if (used) used->prev = block;` gets the game's entry loads and link stores (31 lines, SIB order [edx+eax] vs [eax+edx] left), but not the null-path-first layout; goto, if(!block){}else, local-class Pop/Push helpers (not inlined), (m_layers+layer), no CONV_STACK (same convention) all 31-33; sv39_03: `&m_layers->blocks + layer*16` char arithmetic, a `CFeHeapLayer *l` local, `(unsigned)layer` index: all still 2; the helper written out in the body with an if(b) wrapper: 69; sv63_04: `layer*16 + 4 + (char *)m_layers`, `(char *)(layer*16) + (int)m_layers`, `layer[m_layers]`, a `CFeHeapLayer &` local, an `off` local, int (*)[4] cast: all 2 (canonicalised). Suspect: the declaration order, as for Free 0x1C68C0 (esc46_sib: (mem, layer) gave the swapped lea, (layer, mem) the game's): the call sites push parent before setting EAX=layer, which by R9 fits `Alloc(int layer, int parent)`; untested, needs the declaration and ~384 call sites changed; esc156: two driver sites like the game's (constant this + layer 0, pointer this + `*lay + 1`): unchanged; 2026-10-18 attempt log (build/attempts/0x1c6850 attempts 15/16): `Alloc(int layer, int parent)` with a `list` local scored MATCH in this harness (a definition-only swap: the same mangled name, the driver unchanged, so not behaviour-faithful as it stands), so the declaration order is the cause: tree-wide merge item; esc237: CONV_STACK_ASM(parent) 2; esc561 (all 2): offsets/stride/shift/index zero/the m_layers field offset through int locals (the 0xED960 lever), esc560's always-true `&list` / `&l` tests (return, both arms, `layer >= 0 &&`), 600 s permuter --gen mix; esc621: esc270's AllocNode(layer, parent) + forceinline wrapper again MATCH here but 0xEE710/0xE3F20 stay lost with every wrapper/direct mix (reverted); an inline impl taking (layer, parent) inside this (parent, layer) body, layer/parent locals, CONV_STACK inner/absent: all 2 (ltcg-matching.md "esc621"); f2d (all 2): in-place `l = m_layers; l += layer`, `(&m_layers->blocks)[layer * 2]`, a list pointer advanced by `layer * 16` bytes, an `index` copy declared first, `layer <<= 4` / `layer *= 16; layer += (int)m_layers` in place; best score 2)
// Takes a free node from the layer's heap, puts it on the layer's used list and tags it with
// `parent` (+0x38 of the payload).
CFeSpriteDef *CFeTexDict::Alloc(int parent, int layer)
{
    CONV_STACK(parent);
    // Equal arms: no instruction, no effect on the value; they give the game's base / index order in the two entry loads.
    CFeBlock *block = FeMoveBlock(&m_layers[layer ? layer : layer].blocks);
    CFeSpriteDef *spr = (CFeSpriteDef *)(block + 1);
    *(int *)spr->m_38 = parent;
    return spr;
}

// FUNCTION: 0x001c8470
// Selects state set A (esi = index): queues render states 0 and 1.
void Set2DStateA(int index)
{
    if (index != g_2dStateA) {
        if (g_2dBatchCount > 0)
            Flush2D();
        int v0 = g_2dStateATab0[index];
        if (!g_blurSlotQueued[0]) {
            g_blurSlotQueued[0] = 1;
            g_blurSlotList[g_blurSlotCount[0] * 4] = 0;
            g_blurSlotCount[0]++;
        }
        g_blurSlotValue[0] = v0;
        int v1 = g_2dStateATab1[index];
        if (!g_blurSlotQueued[4]) {
            g_blurSlotQueued[4] = 1;
            g_blurSlotList[g_blurSlotCount[0] * 4] = 1;
            g_blurSlotCount[0]++;
        }
        g_blurSlotValue[4] = v1;
        g_2dStateA = index;
    }
}

// FUNCTION: 0x001c83d0
// Selects state set B (esi = index): queues render states 3 and 4 with the same value.
void Set2DStateB(int index)
{
    if (index != g_2dStateB) {
        if (g_2dBatchCount > 0)
            Flush2D();
        int v = g_2dStateBTab[index];
        if (!g_blurSlotQueued[12]) {
            g_blurSlotQueued[12] = 1;
            g_blurSlotList[g_blurSlotCount[0] * 4] = 3;
            g_blurSlotCount[0]++;
        }
        g_blurSlotValue[12] = v;
        if (!g_blurSlotQueued[16]) {
            g_blurSlotQueued[16] = 1;
            g_blurSlotList[g_blurSlotCount[0] * 4] = 4;
            g_blurSlotCount[0]++;
        }
        g_blurSlotValue[16] = v;
        g_2dStateB = index;
    }
}

// FUNCTION: 0x001c6320
// Applies the changed bits of a pool record's flags to the 2D state; returns the new flags.
unsigned Apply2DPoolFlags(CFeHeapLayer *rec, unsigned prev)
{
    unsigned diff = rec->mode ^ prev;
    if (diff & 0x66) {
        int mode;
        switch (rec->mode & 0x26) {
        case 2:    mode = 1; break;
        case 4:    mode = 2; break;
        case 0x20: mode = 3; break;
        default:   mode = 0; break;
        }
        Set2DMode(mode);
    }
    if (diff & 0x48) {
        if (rec->mode & 8)
            Set2DStateB(1);
        else
            Set2DStateB(0);
    }
    if (diff & 0x50) {
        if (rec->mode & 0x10)
            Set2DStateA(1);
        else
            Set2DStateA(0);
    }
    return rec->mode;
}

// pos (0,0), size (1,1), colour white: the layout at +0x00 and again at +0x20 of a node.
static __forceinline void ResetNodeRect(CGt2dFrame *n)
{
    n->pos.x = 0.0f;
    n->pos.y = 0.0f;
    n->size.x = 1.0f;
    n->size.y = 1.0f;
    n->colour.x = 1.0f;
    n->colour.y = 1.0f;
    n->colour.z = 1.0f;
    n->colour.w = 1.0f;
}

// FUNCTION: 0x001c66f0
// Releases everything the view drew: each pool record's used blocks go back to the free list, the
// root node's children are freed and its rectangle reset, and both node pools are re-chained.
void CSpriteView::Reset()
{
    for (int i = 0; i < numPools; i++) {
        CFeHeapLayer *rec = (CFeHeapLayer *)pools + i;
        rec->mode = 0;
        rec->m_0C = 0;
        CFeBlockList *list = &rec->blocks;
        if (list->used) {
            CFeBlock *used = list->used;
            CFeBlock *tail = used;
            while (tail->next)
                tail = tail->next;
            CFeBlock *free = list->heap->freeList;
            tail->next = free;
            if (free)
                free->prev = tail;
            list->heap->freeList = used;
            list->used = 0;
        }
    }
    ((CGt2dFrame *)root)->FreeChildren();
    ResetNodeRect((CGt2dFrame *)root);
    ResetNodeRect((CGt2dFrame *)((char *)root + 0x20));    // the saved copy of the rectangle
    ((CPool *)this)->RebuildFreeList();
    ((CPool *)((char *)this + 0x18))->RebuildFreeList();
}

// FUNCTION: 0x001c67d0
// esc205: matched once Step2DPool 0x1C63A0's own body put acc in EAX (the last diff was that callee's convention).
// Draws `count` pool records of the view, starting at `firstPool`.
void CSpriteView::Render(int firstPool, int count)
{
    ((CGt2dScene *)this)->SaveRect();
    unsigned flags = 0x40;
    int acc = 0;
    HudBeginBatch();
    CFeHeapLayer *rec = (CFeHeapLayer *)pools + firstPool;
    for (; count != 0; count--, rec++) {
        if (!(rec->mode & 1) && rec->blocks.used) {
            flags = Apply2DPoolFlags(rec, flags);
            acc = Step2DPool(acc, rec);
            Draw2DPool(rec);
        }
    }
    if (g_2dBatchCount > 0)
        Flush2D();
    HudEndBatch();
}

struct SFeRect { CVec2 pos; CVec2 size; CVec4 colour; };      // the resolved rectangle handed to a draw callback
typedef void (*PFN_FeRectDraw)(SFeRect *rect, void *ctx);
// 0x1C7EC0 (not decompiled; defined as a stand-in in the harness): four corners (EAX), an origin, the
// count and one colour per corner on the stack.
void DrawFeColouredQuad(const CVec2 *origin, const CVec2 *corners, int count, const CVec4 *colours);

// A per-TU .bss copy with a dynamic initialiser (0x752F74), read as a variable, not folded.
static float kByteScale = 1.0f / 255.0f;

static __forceinline CVec4 FeBytesToVec4(const unsigned char *b)
{
    CVec4 v;
    v.x = (float)b[0];
    v.y = (float)b[1];
    v.z = (float)b[2];
    v.w = (float)b[3];
    return v;
}

// FUNCTION: 0x001c6020
// Draw callback of a two-tone rectangle: ctx holds two RGBA byte colours; the left corner pair gets the
// first, the right pair the second, both multiplied by the sprite's colour.
void DrawFeTwoToneRect(CFeSpriteDef *spr, void *ctx)
{
    const unsigned char *bytes = (const unsigned char *)ctx;
    CVec4 left = FeBytesToVec4(bytes);
    CVec4 right = FeBytesToVec4(bytes + 4);
    CVec4 cols[4];
    cols[0] = left * spr->colour * kByteScale;
    cols[1] = cols[0];
    cols[2] = right * spr->colour * kByteScale;
    cols[3] = cols[2];
    CVec2 q[4];
    q[0] = spr->pos;
    q[3] = spr->size + spr->pos;
    q[1].x = q[0].x;
    q[1].y = q[3].y;
    q[2].x = q[3].x;
    q[2].y = q[0].y;
    CVec2 origin(0.0f, 0.0f);
    DrawFeColouredQuad(&origin, q, 4, cols);
}

// FUNCTION: 0x001c61a0
// The same two-tone rectangle with the colours interleaved (left, right, left, right per corner order).
// esc205: cols[2]/[3] are copies of cols[0]/[1] (sv34_03's form) and the corners are 0x1C6020's
// (q[1] = (q0.x, q3.y), q[2] = (q3.x, q0.y)); the old corner order cost 19 of the 98.
void DrawFeTwoToneRectB(CFeSpriteDef *spr, void *ctx)
{
    const unsigned char *bytes = (const unsigned char *)ctx;
    CVec4 left = FeBytesToVec4(bytes);
    CVec4 right = FeBytesToVec4(bytes + 4);
    CVec4 cols[4];
    cols[0] = left * spr->colour * kByteScale;
    cols[1] = right * spr->colour * kByteScale;
    cols[2] = cols[0];
    cols[3] = cols[1];
    CVec2 q[4];
    q[0] = spr->pos;
    q[3] = spr->size + spr->pos;
    q[1].x = q[0].x;
    q[1].y = q[3].y;
    q[2].x = q[3].x;
    q[2].y = q[0].y;
    CVec2 origin(0.0f, 0.0f);
    DrawFeColouredQuad(&origin, q, 4, cols);
}

// FUNCTION: 0x001c6500
// f2d 2 -> MATCH: `parent` read through its own `(CFeSpriteDef *)(node + 1)` cast, declared before `s` (reading it as
// `s->m_38` made scaled.x load savedSize.x first); node typed CFeBlock * (neutral).
// (formerly NONMATCHING frame, slots and flow match; only load order of operands differs: game pos.y loads parent first, pos.x add loads scaled first, size.x loads node first, colour movaps parent then node; ours the reverse at each; tried: tint named/inline, colour operand order (node-first is worse: extra movaps hoist), size operand order, CFeSpriteDef vs 0x20-byte SFeRect local; suspect: per-component explicit float statements instead of CVec2 operators; esc205: the node as a CFeSpriteDef at block+8 (pos/size/colour/invSize = draw data/m_38 parent/draw) instead of byte offsets: 22 -> 20 (the size.y/pos.y loads now agree); swapping the tint, size or pos operands, or `pos * size + savedPos` in one expression: 20-27, the commutative load order does not follow the source; esc237: size before pos 54, a `CVec2 psize = parent->savedSize` copy 84, `s->colour * parent->savedColour` 20; esc597 20 -> 2 (permuter, cleaned by hand): an `if (node) do { .. } while (node)` loop with `CVec4 tint` declared above the do and assigned `s->colour * parent->savedColour`, `spr` declared before `parent`. Left: only scaled.x's operand order (game pos.x then size.x, but size.y then pos.y); not moved by: operand order / declared-then-assigned scaled (32-variant grid), a const-ref alias, a pos copy, a repeated statement, ctor-form / reversed / member-form multiply helpers (probe), tint inside the loop, a named Vec4Min result; 2 permuter runs (556 + 300 variants) from 2; esc659: scaled as a copy of pos (or of savedSize) multiplied in place 89, per-component statements in the game's operand order / through a `const CVec2 &psize` / through float locals 84 (a declared-then-filled CVec2 costs a slot), `const CVec2 *p = &s->pos` 12, spr.size computed before scaled 45; best score 2)
// Draws every sprite node of a pool record: the node's rectangle and colour are resolved against its
// parent's saved rectangle (pos * size + origin, colour * colour clamped to white) into a local
// sprite and handed to the node's draw callback together with the node's own draw data (+0x28).
// Node layout: block link (8 bytes), pos +0x08, size +0x10, colour +0x18, draw data +0x28,
// parent +0x40, callback +0x44.
void Draw2DPool(CFeHeapLayer *rec)
{
    CVec4 white;
    white.x = 1.0f;
    white.y = 1.0f;
    white.z = 1.0f;
    white.w = 1.0f;
    CFeBlock *node = rec->blocks.used;
    if (node) {
        CVec4 tint;
        do {
            // The parent is read through its own cast of the block, before `s` exists (f2d: with `s->m_38`
            // the first multiply loads parent->savedSize.x before s->pos.x).
            const CGt2dFrame *parent = *(CGt2dFrame **)((CFeSpriteDef *)(node + 1))->m_38;
            CFeSpriteDef *s = (CFeSpriteDef *)(node + 1);       // behind the 8-byte block link
            SFeRect spr;
            CVec2 scaled = s->pos * parent->savedSize;
            spr.pos = scaled + parent->savedPos;
            spr.size = s->size * parent->savedSize;
            tint = s->colour * parent->savedColour;
            spr.colour = Vec4Min(tint, white);
            ((PFN_FeRectDraw)s->draw)(&spr, &s->invSize);
            node = node->next;
        } while (node);
    }
}

// FUNCTION: 0x001c6660
// g21: MATCH without the volatile. CPool::Init 0x1BEF30 has a 6th parameter its body never reads (the bytes
// available at `memory`: an assert-only argument, dropped by LTCG); passing `rest` there keeps the game's
// never-read store of totalSize - poolBytes (0x1C66A7) and totalSize in ECX, and `rest - nodeBytes` to
// InitPoolView2D (unread too) keeps nodeBytes above the Init call. CONV_STACK_ASM(mem) is still needed (28
// without). Whole program (relink g21_b): score 0, with CPool::Init's EBX restored (loadscreen 0x63050's
// MulColour helper + hud_008's InitHudSpriteView wrapper). The g20 notes below describe the superseded
// MATCH_VOLATILE form (`MATCH_VOLATILE int restHome = rest;` + the 5-argument Init).
// g20 (90 -> MATCH): four things together, each needed (variants in build/agent_g20/v18.txt: without the 4th
// argument 95, without the volatile 50, without the stack `mem` 28, sizes not computed first 25-49, loop
// without the `list` pointer +12):
// 1. `rest - nodeBytes` is passed to InitPoolView2D as a 4th argument its body never reads. LTCG drops the
//    argument, but only after the expression gave nodeBytes a second use, which keeps its computation above the
//    CPool::Init call (EDI) and nodeCount in a scratch register (EDX).
// 2. MATCH_VOLATILE restHome: the game stores totalSize - poolBytes into a stack slot (the dead `view` home,
//    0x1C66A7) before the CPool::Init call and never reads it. No plain form keeps that store (tried g20: by
//    reference / by pointer cursor helpers, a cursor struct, a dead loop counter, address-taken or asm-named
//    locals, an unread `int *` argument, an argument with dead arithmetic in the callee or forwarded to a
//    callee that drops it, a call to an empty function, an unused return value; all delete the store and with
//    it the totalSize parameter). The volatile local packs into the `view` home by itself and keeps totalSize
//    in ECX.
// 3. CONV_STACK_ASM(mem): the game takes mem on the stack and spills poolEnd into its home (0x1C6692);
//    without it mem arrives in EAX.
// 4. Both sizes computed before the first store, and the block list written through a pointer local.
// Whole program (relink g20_a on build/ltcgfull_g20): the entry is the game's (ECX, EDX, ret 0x10) and the
// callers load both (0x63050 46 -> 8, 0x15A60 23 -> 7), but this body scores 86 there: CPool::Init 0x1BEF30
// takes its size on the stack (`push 0x40`, game EBX) and InitPoolView2D 0x1C17F0's draft takes layers=EDI,
// view=ECX. ebxhunt sublinks with this body: online_010 + render2d_005/006 keep EBX, + gameobj keeps it,
// + loadscreen or + hud_008 (each alone) loses it; a forceinline wrapper around the Init call here and one
// around hud_008's call (relinks g20_e1, g20_e2) change nothing. Open.
// History (esc293: declared __stdcall (nodeCount, totalSize, ...), unpinned, score 94 -> 90: all three game callers set ECX (totalSize) before EDX (nodeCount), so nodeCount is declared first and the convention is LTCG's (0x63050, 0x15A60 MATCH with it). Our body still loses totalSize under LTCG (the game keeps it for the dead `sub ecx,eax` spill); the old explicit __fastcall form lost it too in the MVP link (build/mvp_1101: mem=EAX, no ECX/EDX params): only its harness PIN kept ECX/EDX; esc205: scored for the first time (the bare `NONMATCHING` hint was read as the symbol name): 94. The game spills totalSize - poolBytes (`sub ecx,eax`) into the dead `view` argument slot ([esp+0x20] at 0x1C66A7) and never reads it, so that value is live across the CPool::Init call in the original source (a use LTCG later dropped?); ours deletes it; tried: `mem`/`totalSize` reassigned as running cursors, a char *p cursor, nodeBytes computed first (94-97); esc374: a 4th `int bytesLeft` param of InitPoolView2D carrying `rest`, unused by the callee (the dead-argument residue hypothesis): 107, LTCG drops the param AND totalSize again and re-conventions the whole function (mem moved to ECX); reverted; see the notes below)
// The game passes InitPoolView2D the pointer poolEnd + nodeBytes: it stores poolEnd (EBX) into the `mem` arg slot
// and reloads EAX from there (0x1C6692/0x1C66B0); totalSize - poolBytes only goes to the dead `view` slot
// (0x1C66A7). p479 passed `rest + nodeBytes` (an integer) instead and the MVP build faulted writing the root node
// (InitPoolView2D cr2=0x2620, 2026-10-13 smoke). It computes the node-pool byte count early in EDI, mine keeps
// nodeCount live and recomputes after Init; tried: expression order x4, early/late locals, pinned vs free
// __fastcall, per-iteration pools reload
// g11 (read only, no build): the game's entry is exactly a DECLARED __fastcall (ECX = 1st, EDX = 2nd, four on the
// stack, ret 0x10). g11 measured in corona.cpp that a customised function's scratch register parameters start
// at EAX whatever their declaration position, so ECX/EDX with EAX free reads as R1 (declared convention kept: the
// original took the function's address somewhere the linker removed), i.e. `__fastcall (totalSize, nodeCount, ..)`
// plus a link-only pin (corona.cpp LinkOnly_FxMemberPins) rather than a body that "keeps totalSize alive". Against
// it: the callers load ECX before EDX (esc287), which the (nodeCount, totalSize) order explains. Not tested:
// it needs include/cg1/twod.h and the three callers.
// g16: tested in a whole-program relink (scratch copies of this TU and the three callers, `__fastcall
// (totalSize, nodeCount, ..)` + a link-only address-taking pin) and REFUTED: the pin keeps ECX / EDX and the
// callers load both (0x63050 46 -> 10, 0x15A60 23 -> 13), but a declared __fastcall call loads EDX before ECX
// (`mov edx,0x64; mov ecx,0x3000`) and the game loads ECX first at all three sites. So the convention is LTCG's
// own, as the (nodeCount, totalSize) __stdcall declaration gives once totalSize is live in the body; the root
// is still the body (the `sub ecx,eax` value stored into the dead `view` slot).
// Sets up a sprite view: `numPools` 16-byte pool records at `mem`, then the node pool behind
// them (nodeCount 0x50-byte nodes, 16-byte aligned), then the root node.
void __stdcall InitSpriteView(int nodeCount, int totalSize, CSpriteView *view, int numPools, int layers,
                              void *mem)
{
    CONV_STACK_ASM(mem);
    int poolBytes = (numPools * 16 + 15) & ~15;
    int nodeBytes = (nodeCount * 0x50 + 0x1F) & ~15;
    view->numPools = numPools;
    char *poolEnd = (char *)mem + poolBytes;
    int rest = totalSize - poolBytes;
    view->pools = mem;
    CPool *pool = (CPool *)((char *)view + 0x18);   // the view's node pool
    pool->Init(0x40, 16, nodeCount, 0, poolEnd, rest);
    InitPoolView2D((int)(poolEnd + nodeBytes), layers, view, rest - nodeBytes);
    for (int i = 0; i < numPools; i++) {
        CFeHeapLayer *rec = (CFeHeapLayer *)view->pools + i;
        rec->mode = 0;
        rec->m_0C = 0;
        CFeBlockList *list = &rec->blocks;
        list->heap = (CFeHeap *)pool;
        list->used = 0;
    }
}

// FUNCTION: 0x001c6920
// Packs a 0..1 colour into 0xAARRGGBB.
unsigned Pack2DColour(const CVec4 *c)
{
    CVec4 s = *c * 255.0f;
    return ((((FloatToInt(s.w) << 8) | FloatToInt(s.x)) << 8 | FloatToInt(s.y)) << 8) | FloatToInt(s.z);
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

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
int g_2dStateB;                                          // 0x004a1b64
int g_2dStateA;                                          // 0x004a1b20
CVec2 g_2dTexelBias;                                     // 0x004a1af8
// ==== end datadefs ====

// The 2D vertex (24 bytes) as the rectangle batches write it.
struct C2DVertex
{
    CVec2    pos;
    CVec2    uv;
    unsigned colour;
    unsigned pad14;
};
void Set2DPrimitive(int prim);          // 0x001C6A20 (prim=ESI)

// The render-state queue the primitive switch feeds (placeholder names; 0x42 is the queued state id).
extern int g_rsQueued;                  // 0x0075DC88
extern int g_rsCount;                   // 0x0075DB60
extern int g_rsList[];                  // 0x0075DE20
extern int g_rsValue;                   // 0x0075D5A8
extern int g_2dPrimTable[][3];          // 0x003A7C28

// FUNCTION: 0x001c6a20
// Selects the primitive kind (esi = prim): flushes the batch and queues the render states.
void Set2DPrimitive(int prim)
{
    if (prim != g_2dPrim) {
        if (g_2dBatchCount > 0)
            Flush2D();
        int a = g_2dPrimTable[prim][1];
        if (!g_rsQueued) {
            g_rsList[g_rsCount] = 0x42;
            g_rsQueued = 1;
            g_rsCount++;
        }
        int b = g_2dPrimTable[prim][2];
        g_rsValue = a;
        if (!g_blurSlotQueued[48]) {
            g_blurSlotQueued[48] = 1;
            g_blurSlotList[g_blurSlotCount[0] * 4] = 0xc;
            g_blurSlotCount[0]++;
        }
        g_blurSlotValue[48] = b;
        if (!g_blurSlotQueued[64]) {
            g_blurSlotQueued[64] = 1;
            g_blurSlotList[g_blurSlotCount[0] * 4] = 0x10;
            g_blurSlotCount[0]++;
        }
        g_blurSlotValue[64] = b;
        g_2dPrim = prim;
    }
}

extern int g_rsQueuedTab[];             // 0x0075DB80 + id * 4
extern int g_rsValueTab[];              // 0x0075D4A0 + id * 4

// The 2D library's mode / state tables (placeholder names; defined further down).
extern int g_2dMode;                    // 0x004A1B5C
extern int g_2dModeTab0[];              // 0x004A1A90
extern int g_2dModeTab1[];              // 0x004A1AB0
extern int g_2dModeTab2[];              // 0x004A1B00
extern int g_2dModeTab3[];              // 0x004A1B34
extern unsigned long g_2dVSHandle;      // 0x004A1B94
// 0x0034C750 `?DestroyResource@D3D@@YGXPAUD3DResource@@@Z` in d3d8ltcg.lib (resource=EDI under LTCG). Declared by
// its library name (f41b): a plain `D3D_DestroyResource` is unresolved in the whole-program link, an opaque cdecl
// call (`push eax; call; add esp,4`, Present2D link 46 -> 0).
namespace D3D { void __stdcall DestroyResource(D3DResource *res); }

// FUNCTION: 0x001c6b30
// Puts the device into the 2D library's state: the 2D vertex shader and no pixel shader, the index
// buffer released, the shader constants uploaded, and the queued render states (blur slots 0xE, 0xF,
// 0x12, 0x13, the mode's table values, ids 0x3B, 0x3C, the state-A/B tables, 0x40, 0x90, 0x93, 0x8F).
void Present2D()
{
    g_2dTexture = NULL;
    RwXbSetVertexShader(g_2dVSHandle);
    RwXbSetPixelShader(0);
    char *dev = (char *)D3D__pDevice;
    D3DResource *res = *(D3DResource **)(dev + 0xF98);
    if (res) {
        ((DWORD *)res)[2] = *(DWORD *)(dev + 0x2C);
        res = *(D3DResource **)(dev + 0xF98);
        if (!((res->Common -= 0x80000) & 0x78FFFF))
            D3D::DestroyResource(res);
    }
    *(D3DResource **)(dev + 0xF98) = NULL;
    D3DDevice_SetVertexShaderConstant(94, g_2dVSConst, 2);      // (b4x) as in Flush2D; the MATCH_VOLATILE of the hand-written copy is gone
    if (!g_blurSlotQueued[0xE * 4]) {
        g_blurSlotQueued[0xE * 4] = 1;
        g_blurSlotList[g_blurSlotCount[0] * 4] = 0xE;
        g_blurSlotCount[0]++;
    }
    g_blurSlotValue[0xE * 4] = 0;
    if (!g_blurSlotQueued[0xF * 4]) {
        g_blurSlotQueued[0xF * 4] = 1;
        g_blurSlotList[g_blurSlotCount[0] * 4] = 0xF;
        g_blurSlotCount[0]++;
    }
    g_blurSlotValue[0xF * 4] = 2;
    if (!g_blurSlotQueued[0x12 * 4]) {
        g_blurSlotQueued[0x12 * 4] = 1;
        g_blurSlotList[g_blurSlotCount[0] * 4] = 0x12;
        g_blurSlotCount[0]++;
    }
    g_blurSlotValue[0x12 * 4] = 0;
    if (!g_blurSlotQueued[0x13 * 4]) {
        g_blurSlotQueued[0x13 * 4] = 1;
        g_blurSlotList[g_blurSlotCount[0] * 4] = 0x13;
        g_blurSlotCount[0]++;
    }
    g_blurSlotValue[0x13 * 4] = 2;
    int v0 = g_2dModeTab0[g_2dMode];
    if (!g_rsQueuedTab[0x3E]) {
        g_rsList[g_rsCount] = 0x3E;
        g_rsQueuedTab[0x3E] = 1;
        g_rsCount++;
    }
    g_rsValueTab[0x3E] = v0;
    int v1 = g_2dModeTab1[g_2dMode];
    if (!g_rsQueuedTab[0x3F]) {
        g_rsList[g_rsCount] = 0x3F;
        g_rsQueuedTab[0x3F] = 1;
        g_rsCount++;
    }
    g_rsValueTab[0x3F] = v1;
    int v2 = g_2dModeTab2[g_2dMode];
    if (!g_rsQueuedTab[0x4A]) {
        g_rsList[g_rsCount] = 0x4A;
        g_rsQueuedTab[0x4A] = 1;
        g_rsCount++;
    }
    g_rsValueTab[0x4A] = v2;
    int v3 = g_2dModeTab3[g_2dMode];
    if (!g_rsQueuedTab[0x43]) {
        g_rsList[g_rsCount] = 0x43;
        g_rsQueuedTab[0x43] = 1;
        g_rsCount++;
    }
    g_rsValueTab[0x43] = v3;
    if (!g_rsQueuedTab[0x3B]) {
        g_rsList[g_rsCount] = 0x3B;
        g_rsQueuedTab[0x3B] = 1;
        g_rsCount++;
    }
    g_rsValueTab[0x3B] = 1;
    if (!g_rsQueuedTab[0x3C]) {
        g_rsList[g_rsCount] = 0x3C;
        g_rsQueuedTab[0x3C] = 1;
        g_rsCount++;
    }
    g_rsValueTab[0x3C] = 0;
    int a = g_2dStateATab0[g_2dStateA];
    if (!g_blurSlotQueued[0]) {
        g_blurSlotQueued[0] = 1;
        g_blurSlotList[g_blurSlotCount[0] * 4] = 0;
        g_blurSlotCount[0]++;
    }
    g_blurSlotValue[0] = a;
    int a1 = g_2dStateATab1[g_2dStateA];
    if (!g_blurSlotQueued[4]) {
        g_blurSlotQueued[4] = 1;
        g_blurSlotList[g_blurSlotCount[0] * 4] = 1;
        g_blurSlotCount[0]++;
    }
    g_blurSlotValue[4] = a1;
    int b = g_2dStateBTab[g_2dStateB];
    if (!g_blurSlotQueued[12]) {
        g_blurSlotQueued[12] = 1;
        g_blurSlotList[g_blurSlotCount[0] * 4] = 3;
        g_blurSlotCount[0]++;
    }
    g_blurSlotValue[12] = b;
    if (!g_blurSlotQueued[16]) {
        g_blurSlotQueued[16] = 1;
        g_blurSlotList[g_blurSlotCount[0] * 4] = 4;
        g_blurSlotCount[0]++;
    }
    g_blurSlotValue[16] = b;
    if (!g_blurSlotQueued[20]) {
        g_blurSlotQueued[20] = 1;
        g_blurSlotList[g_blurSlotCount[0] * 4] = 5;
        g_blurSlotCount[0]++;
    }
    g_blurSlotValue[20] = 0;
    if (!g_rsQueuedTab[0x40]) {
        g_rsList[g_rsCount] = 0x40;
        g_rsQueuedTab[0x40] = 1;
        g_rsCount++;
    }
    g_rsValueTab[0x40] = 0;
    if (!g_rsQueuedTab[0x90]) {
        g_rsList[g_rsCount] = 0x90;
        g_rsQueuedTab[0x90] = 1;
        g_rsCount++;
    }
    g_rsValueTab[0x90] = 0;
    if (!g_rsQueuedTab[0x93]) {
        g_rsList[g_rsCount] = 0x93;
        g_rsQueuedTab[0x93] = 1;
        g_rsCount++;
    }
    g_rsValueTab[0x93] = 0;
    if (g_2dState8F) {
        if (!g_rsQueuedTab[0x8F]) {
            g_rsList[g_rsCount] = 0x8F;
            g_rsQueuedTab[0x8F] = 1;
            g_rsCount++;
        }
        g_rsValueTab[0x8F] = 1;
    } else {
        if (!g_rsQueuedTab[0x8F]) {
            g_rsList[g_rsCount] = 0x8F;
            g_rsQueuedTab[0x8F] = 1;
            g_rsCount++;
        }
        g_rsValueTab[0x8F] = 0;
    }
}

// FUNCTION: 0x001c6f30
// Ends a 2D batch: queues the default render states back (ids 0x3E, 0x3F, 0x4A, 0x43, blur slots 0, 1, 3, 4, 5,
// ids 0x93, 0x8F, 0x42) and clears the scissors.
void HudEndBatch()
{
    if (!g_rsQueuedTab[0x3e]) {
        g_rsList[g_rsCount] = 0x3e;
        g_rsQueuedTab[0x3e] = 1;
        g_rsCount++;
    }
    g_rsValueTab[0x3e] = 0x302;
    if (!g_rsQueuedTab[0x3f]) {
        g_rsList[g_rsCount] = 0x3f;
        g_rsQueuedTab[0x3f] = 1;
        g_rsCount++;
    }
    g_rsValueTab[0x3f] = 0x303;
    if (!g_rsQueuedTab[0x4a]) {
        g_rsList[g_rsCount] = 0x4a;
        g_rsQueuedTab[0x4a] = 1;
        g_rsCount++;
    }
    g_rsValueTab[0x4a] = 0x8006;
    if (!g_rsQueuedTab[0x43]) {
        g_rsList[g_rsCount] = 0x43;
        g_rsQueuedTab[0x43] = 1;
        g_rsCount++;
    }
    g_rsValueTab[0x43] = 0x10101;
    if (!g_blurSlotQueued[0]) {
        g_blurSlotQueued[0] = 1;
        g_blurSlotList[g_blurSlotCount[0] * 4] = 0;
        g_blurSlotCount[0]++;
    }
    g_blurSlotValue[0] = 1;
    if (!g_blurSlotQueued[4]) {
        g_blurSlotQueued[4] = 1;
        g_blurSlotList[g_blurSlotCount[0] * 4] = 1;
        g_blurSlotCount[0]++;
    }
    g_blurSlotValue[4] = 1;
    if (!g_blurSlotQueued[12]) {
        g_blurSlotQueued[12] = 1;
        g_blurSlotList[g_blurSlotCount[0] * 4] = 3;
        g_blurSlotCount[0]++;
    }
    g_blurSlotValue[12] = 2;
    if (!g_blurSlotQueued[16]) {
        g_blurSlotQueued[16] = 1;
        g_blurSlotList[g_blurSlotCount[0] * 4] = 4;
        g_blurSlotCount[0]++;
    }
    g_blurSlotValue[16] = 2;
    if (!g_blurSlotQueued[20]) {
        g_blurSlotQueued[20] = 1;
        g_blurSlotList[g_blurSlotCount[0] * 4] = 5;
        g_blurSlotCount[0]++;
    }
    g_blurSlotValue[20] = 2;
    if (!g_rsQueuedTab[0x93]) {
        g_rsList[g_rsCount] = 0x93;
        g_rsQueuedTab[0x93] = 1;
        g_rsCount++;
    }
    g_rsValueTab[0x93] = 0x901;
    if (!g_rsQueuedTab[0x8f]) {
        g_rsList[g_rsCount] = 0x8f;
        g_rsQueuedTab[0x8f] = 1;
        g_rsCount++;
    }
    g_rsValueTab[0x8f] = 0x1;
    if (!g_rsQueuedTab[0x42]) {
        g_rsList[g_rsCount] = 0x42;
        g_rsQueuedTab[0x42] = 1;
        g_rsCount++;
    }
    g_rsValueTab[0x42] = 0x1d01;
    D3DDevice_SetScissors(0, FALSE, NULL);
}

// 0x004A1B5C.. : the 2D library's current-state mirrors, reset by HudBeginBatch (placeholder names).
extern int            g_2dMode;                 // 0x004A1B5C
extern int            g_2dModeB;                // 0x004A1B60
extern D3DVIEWPORT8   g_2dViewport;             // 0x004A1B7C, the device's viewport when the batch began

// FUNCTION: 0x001c72f0
// esc205: the last diff (device pointer in ECX, game EAX) was the harness's GetViewport stand-in reading the device
// global inline; the stand-in now copies the d3d8 body's `pDevice` local (harness/cg1/render2d/render2d_006.d3d.cpp).
// Starts a 2D batch: resets the state mirrors, reads the viewport and derives the vertex shader's
// pixel-to-clip scale (2/w, -2/h) and offset (x, y); Present2D then uploads them.
void HudBeginBatch()
{
    g_2dBatchCount = 0;
    g_2dPrim = 10;
    g_2dMode = 0;
    g_2dStateB = 0;
    g_2dStateA = 1;
    g_2dState8F = false;
    g_2dModeB = 0;
    D3DSurface *target;
    D3DDevice_GetRenderTarget(&target);
    D3DSURFACE_DESC desc;
    target->GetDesc(&desc);
    target->Release();
    D3DDevice_GetViewport(&g_2dViewport);
    float *vs = (float *)g_2dVSConst;
    vs[0] = 2.0f / (float)g_2dViewport.Width;
    vs[1] = -2.0f / (float)g_2dViewport.Height;
    vs[4] = (float)g_2dViewport.X;
    vs[5] = (float)g_2dViewport.Y;
    Present2D();
}

static __forceinline unsigned MinU(unsigned a, unsigned b);     // below, with Draw2DTriangles

// FUNCTION: 0x001c7430 (h6d 83 -> MATCH: g_2dBatchCount read at every use, no `used` local; one pointer per vertex; the two built corners through CVec2::Set. History: the original addresses vertex 0 pos through EDX and the other fields through a second pointer EAX = v+0x54 and keeps the origin in ESI, uvs on the stack; mine uses one base register and keeps argb in EDI; tried: scalar stores, CVec2 temps for all corners, CVec2(x,y) temps for v1/v3 (worse), field copies for v1/v3, aligned provider helper in the driver; esc99: declared (colour, origin, corners, count, uvs) as the callers show, 209 -> 204; esc422: rewritten in Draw2DFlatRects' shape (the game computes room ONCE before a do-while, later passes flush; MinU; `*corners++`/`*uvs++`; second pointer w = v + 2; each v[1]/v[3] corner as `x = ..; y = ..; dst.x = x; dst.y = y;` so the y halves go through XMM0): 204 -> 83; w = v + 3 83, no w 121, count -= n before v 85; left: the batch count in EDX/EAX (game ESI) with the reload after the loop-top test (game: entry `jmp` past the reload, see 0x1C75C0's esc340 note) and the second base at v+0x40 (game v+0x54) shifting every displacement; best score 83)
// Queues `count` axis-aligned textured rectangles, corners[2i]/[2i+1] offset by origin.
// Declaration order (colour, origin, corners, count, uvs) as Draw2DTexturedStrip's (esc99, R9).
void Draw2DRects(const C2DColour *colour, const CVec2 *origin, const CVec2 *corners, int count,
                 const CVec2 *uvs)
{
    if (g_2dModeB != 2) {
        unsigned argb = Pack2DColour((const CVec4 *)colour);
        Set2DPrimitive(0);
        // esc422: the room is computed once, so every later pass flushes first; a do-while, so count <= 0 still
        // queues one rectangle, as in the game.
        int n = MinU(count, (256 - g_2dBatchCount) >> 2);
        do {
            if (n <= 0) {
                Flush2D();
                n = MinU(count, 0x40);
            }
            C2DVertex *v = &g_2dVerts[g_2dBatchCount];
            count -= n;
            g_2dBatchCount += 4 * n;
            do {
                C2DVertex *v1 = v + 1;
                C2DVertex *v2 = v + 2;
                C2DVertex *v3 = v + 3;
                v->pos = *origin + *corners++;
                v->uv = *uvs++;
                v->colour = argb;
                v2->pos = *origin + *corners++;
                v2->uv = *uvs++;
                v2->colour = argb;
                v1->pos.Set(v->pos.x, v2->pos.y);
                v1->uv.Set(v->uv.x, v2->uv.y);
                v1->colour = argb;
                v3->pos.Set(v2->pos.x, v->pos.y);
                v3->uv.Set(v2->uv.x, v->uv.y);
                v3->colour = argb;
                v += 4;
                n--;
            } while (n > 0);
        } while (count > 0);
    }
}

// The 2D mode tables (placeholder names) and the queued render-state arrays Set2DMode and Set2DPrimitive feed
// (one array each in the game, indexed by render-state id).
extern int g_2dMode;                    // 0x004A1B5C
extern int g_2dModeTab0[];              // 0x004A1A90
extern int g_2dModeTab1[];              // 0x004A1AB0
extern int g_2dModeTab2[];              // 0x004A1B00
extern int g_2dModeTab3[];              // 0x004A1B34
extern int g_rsQueuedTab[];             // 0x0075DB80 + id * 4
extern int g_rsValueTab[];              // 0x0075D4A0 + id * 4

// The 2D library's vertex shader (declaration at 0x3A7C14, microcode at 0x3F7B18) and its handle (0x4A1B94).
extern const unsigned long g_2dVSDecl[];        // 0x003A7C14
extern const unsigned long g_2dVSProgram[];     // 0x003F7B18
extern unsigned long       g_2dVSHandle;        // 0x004A1B94

// FUNCTION: 0x001c7150
// Creates the 2D vertex shader and fills the 2D library's render-state tables with their defaults
// (blend factors, texture-filter flags, ...; the value tables are indexed by mode / primitive / state id).
void Init2DState()
{
    D3DDevice_CreateVertexShader(g_2dVSDecl, g_2dVSProgram, &g_2dVSHandle, 0);
    // esc62: the batch resets come first; the zero stores are emitted in source order (the game stores
    // 0x4A1B9C, 0x4A1B78, then g_2dModeTab1[3]/[7]), which the address-masking harness could not see.
    g_2dBatchCount = 0;
    g_2dTexture = 0;
    g_2dPrim = 10;
    g_2dModeTab0[0] = 0x302; g_2dModeTab0[1] = 0x302; g_2dModeTab0[2] = 0x302; g_2dModeTab0[3] = 1;
    g_2dModeTab0[4] = 0x304; g_2dModeTab0[5] = 0x304; g_2dModeTab0[6] = 0x304; g_2dModeTab0[7] = 1;
    g_2dModeTab1[0] = 0x303; g_2dModeTab1[1] = 1;     g_2dModeTab1[2] = 1;     g_2dModeTab1[3] = 0;
    g_2dModeTab1[4] = 0x305; g_2dModeTab1[5] = 1;     g_2dModeTab1[6] = 1;     g_2dModeTab1[7] = 0;
    g_2dModeTab2[0] = 0x8006; g_2dModeTab2[1] = 0x8006; g_2dModeTab2[2] = 0x800B; g_2dModeTab2[3] = 0x8006;
    g_2dModeTab2[4] = 0x8006; g_2dModeTab2[5] = 0x8006; g_2dModeTab2[6] = 0x800B; g_2dModeTab2[7] = 0x8006;
    for (int i = 0; i < 7; i++)
        g_2dModeTab3[i] = 0x10101;
    g_2dModeTab3[7] = 0x1000000;
    g_2dStateBTab[0] = 2;
    g_2dStateBTab[1] = 1;
    g_2dStateATab0[0] = 3; g_2dStateATab0[1] = 1; g_2dStateATab0[2] = 3; g_2dStateATab0[3] = 1;
    g_2dStateATab1[0] = 3; g_2dStateATab1[1] = 1; g_2dStateATab1[2] = 1; g_2dStateATab1[3] = 3;
    float *vs = (float *)g_2dVSConst;
    for (int i = 0; i < 8; i++)
        vs[i] = 0.0f;
}

// FUNCTION: 0x001c82e0
// Selects 2D mode (esi = mode): queues render states 0x3E, 0x3F, 0x4A and 0x43 with the mode's table values.
void Set2DMode(int mode)
{
    if (mode != g_2dMode) {
        if (g_2dBatchCount > 0)
            Flush2D();
        int v0 = g_2dModeTab0[mode];
        if (!g_rsQueuedTab[0x3E]) {
            g_rsList[g_rsCount] = 0x3E;
            g_rsQueuedTab[0x3E] = 1;
            g_rsCount++;
        }
        g_rsValueTab[0x3E] = v0;
        int v1 = g_2dModeTab1[mode];
        if (!g_rsQueuedTab[0x3F]) {
            g_rsList[g_rsCount] = 0x3F;
            g_rsQueuedTab[0x3F] = 1;
            g_rsCount++;
        }
        g_rsValueTab[0x3F] = v1;
        int v2 = g_2dModeTab2[mode];
        if (!g_rsQueuedTab[0x4A]) {
            g_rsList[g_rsCount] = 0x4A;
            g_rsQueuedTab[0x4A] = 1;
            g_rsCount++;
        }
        g_rsValueTab[0x4A] = v2;
        int v3 = g_2dModeTab3[mode];
        if (!g_rsQueuedTab[0x43]) {
            g_rsList[g_rsCount] = 0x43;
            g_rsQueuedTab[0x43] = 1;
            g_rsCount++;
        }
        g_rsValueTab[0x43] = v3;

        g_2dMode = mode;
    }
}

// Unsigned minimum as an inline-asm helper (operands in memory, as the original's spilled locals show).
// HAND-ASM: 0x1C821B `mov ebx,eax; sub eax,[ebp-8]; cmova ebx,[ebp-8]` with the dead difference;
// VC 7.1 never emits cmov (an unsigned ?: is cmp/jb, esc18 t1.cpp f_minu).
static __forceinline unsigned MinU(unsigned a, unsigned b)
{
#if defined(_M_IX86)
    unsigned r;
    __asm {
        mov eax, a
        mov ebx, eax
        sub eax, b
        cmova ebx, b
        mov r, ebx
    }
    return r;
#else
    return a < b ? a : b;
#endif
}

// FUNCTION: 0x001c81c0 (h6d 10 -> MATCH: g_2dBatchCount tested directly and `used` read once after the flush, with the do-while; History: esc205:the inner loop as `for (v = .., *end = v + n; v < end; v++, pts++, uvs++)` gives every register the game's (used ESI, end EDX, temp EBX): 21 -> 12, but adds the entry test `cmp eax,edx; jae` (the game enters a do-while by jmp) and still advances v before uvs; the same body as a do-while (block-scope, function-scope or comma-declared v/end, for(;;)+break) keeps the rotated EDX/EBX/ESI homes (21); index loop 45, `*uvs++` 44, uvs-first increments 38-44; before: ternary/C/asm MinU, for vs do-while; esc237: the game's increment order is uvs, v, pts (`add ecx,8; add eax,0x18; add edi,8`): `for (..; uvs++, v++, pts++)` 38, do-while with that order 44, CONV_STACK_ASM pins 38; esc283: do-while with increments pts, v, uvs (or a comma `while (v++, pts++, uvs++, v < end)`) has no structural difference left (21: only the used/end/temp rotation ESI/EDX/EBX -> EDX/EBX/ESI plus the uvs/v increment order), uvs, v, pts order 44, end = &g_2dVerts[used + n] 56, used += n before the loop 62; the inline-asm MinU likely drives the homes; note the game's do-while writes one vertex when tris is 0, the for loop does not (behaviour edge case); f7c 12 -> 10: increments in the order pts, uvs, v (f2d's rule from 0x1C7EC0: the stack-homed pointer's add is emitted first when it is written second) give the game's `add ecx,8; add eax,0x18; add edi,8`; only the for loop's entry test `cmp eax,edx; jae` is left. The same order as a do-while (the game's structure, no entry test) scores 19 = only the ESI/EDX/EBX rotation; do-while forms that keep it: __assume(v < end) before a for, while(true)+break, end = &v[n] / byte arithmetic, g_2dVerts + used, uv copied by fields, `end > v`, g_2dBatchCount = used + n first; worse: remaining -= n first 26, colour store first 103, end = v + n - 1 with v++ in the test 44, a counted do-while 85, an index do-while 64, end declared before v 47; `__assume(n > 0)` keeps the entry test; best score 10)
// Queues `tris` triangles (3 * tris vertices): position = origin + pts[i], uv = uvs[i], one packed colour;
// the batch is flushed when its 255-vertex buffer fills. eax=tris, ecx=colour, the rest on the stack.
void Draw2DTriangles(const CVec4 *colour, int tris, const CVec2 *origin, const CVec2 *pts, const CVec2 *uvs)
{
    CONV_STACK(pts);                    // (origin is on the stack without a pin; with one BoostFlameEdge 0x48C00's local escapes, i7t)
    CONV_STACK(uvs);
    int remaining = tris * 3;
    if (g_2dModeB == 2)
        return;
    unsigned argb = Pack2DColour(colour);
    Set2DPrimitive(6);
    if (g_2dBatchCount > 0 && g_2dBatchCount > 0xFD)
        Flush2D();
    unsigned used = g_2dBatchCount;
    int n = MinU(remaining, 255 - used);
    do {
        if (used >= 255) {
            Flush2D();
            n = MinU(remaining, 255);
            used = 0;
        }
        // A do-while: a call with no triangles still writes one vertex, as in the game.
        C2DVertex *v = &g_2dVerts[used];
        C2DVertex *end = v + n;
        do {
            v->pos = *origin + *pts;
            v->uv = *uvs;
            v->colour = argb;
            pts++;
            uvs++;
            v++;
        } while (v < end);
        used += n;
        g_2dBatchCount = used;
        remaining -= n;
    } while (remaining > 0);
}

// Sets the scissor rectangle from the (lo, hi) corners, clipped to the viewport; an empty or
// off-screen rectangle disables drawing (mode 2). hi=EAX, lo=ECX.
static __forceinline int MinIR(const int &a, const int &b)
{
    return a > b ? b : a;
}

// m8v (71 unchanged, 9 forms): a MaxIR(const int &, const int &) helper for left / top (against `left` / `top`) 71-74, against 0 107, returning
// a reference 123.
// m14v (71 unchanged, 56 builds; 35 in scratch, 97 of 98 instructions, not kept). START HERE: no CONV_ALIGN_NEED; a memset `zero` declared
// first, CONV_EXPOSE of y1, y0 and zero, then right, bottom, top; `if (x0 < right) { BLOCK_BORDER; if (x1 > 0 && ..) {..} }`; left = x0, then
// `if (x0 < 0) left = zero`; top from ONE volatile read of y0. Then y0, y1 and zero live in the game's slots and left takes its cmovl. Left there:
// x1 in ECX and the width in EDX (game the reverse), and a copy of bottom in front of its clamp (it is the shape of a repeated global read).
// m15v (71 unchanged, 56 builds; 18 in scratch, not kept): on top of that, `r.x1 = left + x` in equal arms on `right > 0` gives x1 EDX and the
// width ECX; the clamp in equal arms on `lim > 0` around it gives the copy (98 of 98 instructions, 19). Left: X in EDX, left + X in EAX (game the reverse).
// m21s (13 forms on m15v's, 18 holds): references to the viewport's X / Height or to bottom, X read at each use, x += right 18-20: a reference to a
// global's member folds like a plain read.
// t7x (71 unchanged, 30 builds; 11 in scratch, 97 of 98 instructions, not kept). COMPUTED with regorder.py: x (viewport X) gets EAX only if `right`
// is coloured first and Y starts behind the last use of `right`. So on m21s's 18: r.x2 = x + right BEFORE `int y = ..Y`, and r.x1 = left + x in equal arms
// on `x > 0`. Only `mov eax,esi` (a copy of bottom that the clamp compares with) is left. A copy that lives past the clamp (used in later equal
// arms) appears, but the compare still reads bottom itself, and bottom's key (24) then rises above x1's (21) and turns the registers (66-92).
// t8x (71 -> 11, t7x's form, now in src; 28 builds on the copy): Height read again at the clamp is not joined with bottom (it is unsigned): `cmp ebp,[..]` 13-23;
// lim by memcpy, as unsigned, in equal arms, at the top beside bottom: all folded (11); const-reference Min helpers 57-153; clamp in equal arms 87-92.
// m47x (25 builds, 11 holds): a copy of bottom that is used once more behind the clamp lives (98 of 98 instructions, in EAX), but the clamp still compares
// bottom itself, whose key then passes x1's (24 to 21): 65. Height read again 28, plain y0 read 74.
// FUNCTION: 0x001c8510 (NONMATCHING 11; older notes start at 71; m9v unchanged, 19 forms, 69-123. m6c unchanged, 47 forms: 46 at 98/98 instructions, frame agrees, not kept (volatile): y0, y1 and
// left's zero volatile fields of one struct, Height read (volatile) between the two stores, y1 re-read into a local in the test, D3DRECT
// declared first, CONV_ALIGN_NEED dropped. Left there: x1 in ECX (game EDX), left's cmovl (a branch), a copy of Height before bottom's cmovle. m3c 71 unchanged, 34 forms: edges as struct / array / constructor 72-132; `left = x0; if (x0 < 0) left = 0` with volatile y0 / y1 66 at 98/98 instructions. m1c 71 unchanged, 20 forms: y0 / y1 written by volatile stores with the clamps in the game's order (left, right, top, bottom) 56, both spilled as in the game; left's zero in memory too gives 62 and 8 more frame bytes; not kept, volatile without a match. h15d 78 -> 71: the clamps against `top` / `left`, the bottom through MinIR, x1 before y is read
// (~300 forms climbed). Left: eight values live, the game spills y0, y1 and left's zero. h13d 88 -> 78: the order of the edges and clamps climbed, ~470 forms (the mode store stays after
// SetScissors as in the game, 0x1C8602). h6d (88 kept): a climb over 500 forms gives 84 at best, by dropping CONV_ALIGN_NEED(), which the
// game's aligned entry contradicts: not kept. h3g (88 unchanged): 9 Min / Max / ternary spellings of the clamps 109-148. esc163: CONV_ALIGN_NEED() gives the game's aligned entry (all four pushes at entry; 120 -> 108): the game caller Step2DPool 0x1C63A0 is ebp8 and aligns for it, but neither callee (Flush2D MIS, D3DDevice_SetScissors MIS) is W. Left: the original spills y0/y1 to [esp+0x10/0x14] and a zero to [esp+0x18] (`cmovl ebx,[esp+0x18]`, x0 in EAX, x1 in EDX, top's zero hoisted as `xor edi,edi`) while mine keeps them in EBX/EDI/ESI/EBP and clamps left with jge/xor; tried: ternary clamps, MaxI/MinI helpers, const-reference max/min helpers (156), if-assign clamps with a zero local, swapped decl (lo,hi) for the EAX/ECX roles, hi-first evaluation order, vpH loaded before vpW (no change); esc237: the game's frame is exactly y0, y1, a zero and the D3DRECT (0x1C bytes) and it sets up `xor edi,edi` (top) and the memory zero before the first test: `zero`/`top` declared before the if 108-113, `left = x0 < zero ? zero : x0` 140; esc385: rect stores in the game's x1, x2, y1, y2 order 115, `volatile int zero` 123; best score 108; f12c 108 -> 88: the four clipped edges declared BEFORE the visibility test as the viewport's own edges (`bottom = Height, right = Width, left = 0, top = 0`) and each replaced by the corner inside its own `if`: right/top/bottom are then cmov'd in place on the viewport / zero registers as in the game (`cmovle ecx,edx`, `cmovge edi,eax`, `cmovle esi,ebp`). Left: the game keeps y0, y1 and left's zero in MEMORY ([esp+0x10/0x14/0x18]) while EBX/EBP are still free, and clamps left as `mov ebx,eax; cmovl ebx,[esp+0x18]`; ours keeps them in registers (two `xor`s). Tried f12c: `left = x0; if (x0 < 0) left = zero` with a zero local (109), `left = x0 < 0 ? left : x0` (88), rect stores x1, x2, y1, y2 (99), X/Y operands swapped (88), vpW/vpH locals beside right/bottom (98), in-place clamps of x0..y1 (138), const-reference MaxRef/MinRef helpers again (152-160, frame 0x34))
void Set2DScissor(const CVec2 *lo, const CVec2 *hi)
{
    if (g_2dBatchCount > 0)
        Flush2D();
    int x0 = (int)(lo->x + 0.5f);
    int x1 = (int)(hi->x - 0.5f);
    int y0 = (int)(lo->y + 0.5f);
    int y1 = (int)(hi->y - 0.5f);
    int zero;                           // (t8x) y0, y1 and left's zero live on the stack in the game
    memset(&zero, 0, sizeof(zero));
    CONV_EXPOSE(y1);
    CONV_EXPOSE(y0);
    CONV_EXPOSE(zero);
    // The clipped edges start as the viewport's (0, 0, width, height) and take the corner where it lies inside.
    int right = g_2dViewport.Width;
    int bottom = g_2dViewport.Height;
    int top = 0;
    if (x0 < right) {
    BLOCK_BORDER(edges)
    if (x1 > 0 && y0 < bottom && y1 > 0) {
        int left = x0;
        if (x0 < 0)
            left = zero;
        if (x1 <= right)
            right = x1;
        int t = *(MATCH_VOLATILE int *)&y0;     // one read of y0 for the test and the clamp, as in the game
        if (t >= 0)
            top = t;
        if (y1 <= bottom)
            bottom = y1;
        if (left != right && top != bottom) {
            D3DRECT r;
            int x = g_2dViewport.X;
            if (x > 0)                  // equal arms (t7x): x gets the game's EAX
                r.x1 = left + x;
            else
                r.x1 = left + x;
            r.x2 = x + right;
            int y = g_2dViewport.Y;
            r.y1 = top + y;
            r.y2 = bottom + y;
            D3DDevice_SetScissors(1, FALSE, &r);
            g_2dModeB = 1;
            return;
        }
        g_2dModeB = 2;
        D3DDevice_SetScissors(0, FALSE, NULL);
        return;
    }
    }
    D3DDevice_SetScissors(0, FALSE, NULL);
    g_2dModeB = 2;
}

// Layer clip node: pos at +0x20, size at +0x28.
struct SClipNode { char pad[0x20]; CVec2 pos; CVec2 size; };
// Component-wise min/max of two points (esc205: both components into float locals first, x before y, then one
// CVec2 temporary that the caller assigns: the game's `x; y; temp; copy` store sequence at 0x1C63F4-0x1C643D).
static inline CVec2 ClipMin(const CVec2 &a, const CVec2 &b)
{
    float x = MinF(a.x, b.x);
    float y = MinF(a.y, b.y);
    return CVec2(x, y);
}
static inline CVec2 ClipMax(const CVec2 &a, const CVec2 &b)
{
    float x = MaxF(a.x, b.x);
    float y = MaxF(a.y, b.y);
    return CVec2(x, y);
}
// FUNCTION: 0x001c63a0
// Applies the layer's clip rectangle (rec->m_0C) as the scissor when it differs from the previous
// layer's (acc); returns the layer's clip. esc205: the source re-reads rec->m_0C at every use (the game's
// `mov eax,ecx` copy for the end sum and the `add eax,0x20` hi reload are those re-reads; a clip local gave
// acc=ECX), compares `rec->m_0C != acc` (cmp ecx,eax) and builds lo/hi with the ClipMin/ClipMax helpers.
int Step2DPool(int acc, CFeHeapLayer *rec)
{
    if (rec->m_0C != acc) {
        if (rec->m_0C) {
            CVec2 end = ((SClipNode *)rec->m_0C)->pos + ((SClipNode *)rec->m_0C)->size;
            CVec2 lo, hi;
            lo = ClipMin(((SClipNode *)rec->m_0C)->pos, end);
            hi = ClipMax(((SClipNode *)rec->m_0C)->pos, end);
            Set2DScissor(&lo, &hi);
        } else if (g_2dModeB) {
            if (g_2dBatchCount > 0)
                Flush2D();
            D3DDevice_SetScissors(0, FALSE, NULL);
            g_2dModeB = 0;
        }
    }
    return rec->m_0C;
}

// Queues `count` untextured axis-aligned rectangles, rects[2i]/[2i+1] offset by origin.
// FUNCTION: 0x001c75c0 Draw2DFlatRects (h6d 44 -> MATCH, as Draw2DRects 0x1C7430: no `used` local, one pointer per vertex, CVec2::Set. History: esc528 52 -> 44: w->colour stored after w->pos (the game's store order); left: the entry jmp / used in EDX (esc340) and v->pos.y copied into w[1].pos.y through XMM0 in the game (ours an int copy; tried: no y0 local, y0 declared at the loop top, y0 read before w[1].pos.x, CVec2 ctor for w[1].pos); prologue to the first MinU matches; the original enters the loop head by jmp with the batch count in EDX, n in ESI and writes vertices through two pointers (v and v+0x34) with ebx = origin; mine hoists the first n test and uses one base; tried: while-count loop, used-local with reload in loop, pointer-walk rects++; esc237: scored 94; v[1]/v[3] corners as `CVec2(x, y)` constructors 124 (the game copies the x halves as ints and the y halves through XMM0), reload at the loop bottom 97, CONV_STACK_ASM pins 94; esc265 (ddc's body): the rects pointer through two chained local copies (without them 65), w = v + 2 as the second base, y halves read into floats before the corner stores, `if (g_2dModeB != 2) {...}` 94 -> 52; left: loop-head jmp/batch count in EDX, the count store and two corner stores scheduled differently; esc340: the game's entry `jmp` skips the loop-top reload of g_2dBatchCount because the entry read is already in EDX (partial redundancy on the entry edge), so the do { used = g_2dBatchCount; ... } form is right and the cause is `used` in EAX (ours) vs EDX; tried: for(;;) with `if (count <= 0) break; used = g_2dBatchCount;` at the bottom (51, no jmp, reload not rotated), count -= n before v (55), no entry `used` local (52), `used += 4 * n; g_2dBatchCount = used;` (52); best score 52)
void Draw2DFlatRects(const CVec4 *colour, const CVec2 *origin, const CVec2 *rects, int count)
{
    // m46x: no CONV_STACK(origin): it made every caller's origin escape (0x18F060); 32 harness users keep all scores without it.
    // `org`, met in front of the two rects copies, keeps the origin the first operand of the sums (13 rows with `origin` itself).
    CONV_STACK(count);
    const CVec2 *org = origin;
    const CVec2 *rects_1 = rects;
    const CVec2 *rects_0 = rects_1;
    if (g_2dModeB != 2) {
        unsigned argb = Pack2DColour(colour);
        Set2DPrimitive(1);
        int n = MinU(count, (256 - g_2dBatchCount) >> 2);
        do {
            if (n <= 0) {
                Flush2D();
                n = MinU(count, 0x40);
            }
            C2DVertex *v = &g_2dVerts[g_2dBatchCount];
            count -= n;
            g_2dBatchCount += 4 * n;
            do {
                C2DVertex *v1 = v + 1;
                C2DVertex *v2 = v + 2;
                C2DVertex *v3 = v + 3;
                v->pos = *org + *rects_0++;
                v->colour = argb;
                v2->pos = *org + *rects_0++;
                v2->colour = argb;
                v1->pos.Set(v->pos.x, v2->pos.y);
                v1->colour = argb;
                v3->pos.Set(v2->pos.x, v->pos.y);
                v3->colour = argb;
                v += 4;
                n--;
            } while (n > 0);
        } while (count > 0);
    }
}

// FUNCTION: 0x001c7710
// The addss operand order follows the parameter DECLARATION order, not the source expression: with origin
// declared before pts (register params may sit anywhere) x adds origin first and y pts first, as in the game
// (17 -> 6). esc237: the join's carry-over copy reads through a named `prev` pointer, as in Draw2DStrip
// 0x1C7C90 (6 -> MATCH; the direct `g_2dVerts[used] = g_2dVerts[used - 1]` hoisted the last [+0x14] load).
// The textured twin of Draw2DStrip (primitive 2): `count` points (pts[i] + origin) with their uvs and one
// packed colour; a strip already in the batch is joined by a degenerate pair, and a full batch is flushed
// with the last two vertices carried over. eax=pts, ecx=colour (to Pack2DColour), the rest on the stack.
void Draw2DTexturedStrip(const CVec4 *colour, const CVec2 *origin, const CVec2 *pts, int count, const CVec2 *uvs)
{
    // h1g: no CONV_STACK pins here: they made every caller's CVec2 temporaries escape (0x1C2210 53 -> MATCH without).
    if (g_2dModeB == 2)
        return;
    unsigned argb = Pack2DColour(colour);
    Set2DPrimitive(2);
    unsigned used = g_2dBatchCount;
    if (used > 0) {
        if (used > 0xFB) {
            Flush2D();
            used = g_2dBatchCount;
        } else {
            const C2DVertex *prev = &g_2dVerts[used - 1];
            g_2dVerts[used] = *prev;
            g_2dVerts[used + 1].pos = *origin + *pts;
            g_2dVerts[used + 1].uv = *uvs;
            g_2dVerts[used + 1].colour = argb;
            used += 2;
            g_2dBatchCount = used;
        }
    }
    int n = MinU(count, 256 - used);
    do {
        if (used >= 256) {
            Flush2D();
            n = MinU(count, 254);
            g_2dVerts[0] = g_2dVerts[254];
            g_2dVerts[1] = g_2dVerts[255];
            used = 2;
        }
        C2DVertex *v = &g_2dVerts[used];
        C2DVertex *end = v + n;
        do {
            v->pos = *origin + *pts;
            v->uv = *uvs;
            v->colour = argb;
            v++;
            pts++;
            uvs++;
        } while (v < end);
        used += n;
        g_2dBatchCount = used;
        count -= n;
    } while (count > 0);
}

// FUNCTION: 0x001c7c90
// esc237: the join's carry-over copy reads the last vertex through a named pointer (`prev`): copying
// `g_2dVerts[used] = g_2dVerts[used - 1]` directly let the scheduler hoist the last [+0x14] load above the
// [+0x10] store (6); through `*prev` it keeps load/store pairs in order as the game does (memcpy, `*d = d[-1]`: 6).
// Appends a triangle strip of `count` points (pts[i] + origin, one packed colour). A strip already in the
// batch is joined by a degenerate pair (the last vertex is repeated, then the first new one is written
// twice); the batch is flushed when its 256-vertex buffer fills and the last two vertices are carried over.
// eax=pts, ecx=colour (to Pack2DColour), origin and count on the stack.
// Declaration order (colour, origin, pts, count): all 4 game call sites set up EAX (pts) before ECX (esc99, R9).
void Draw2DStrip(const CVec4 *colour, const CVec2 *origin, const CVec2 *pts, int count)
{
    // m46x: no CONV_STACK(origin), as in Draw2DFlatRects
    CONV_STACK(count);
    if (g_2dModeB == 2)
        return;
    unsigned argb = Pack2DColour(colour);
    Set2DPrimitive(4);
    unsigned used = g_2dBatchCount;
    if (used > 0) {
        if (used > 0xFB) {
            Flush2D();
            used = g_2dBatchCount;
        } else {
            const C2DVertex *prev = &g_2dVerts[used - 1];   // esc237: a named source pointer (see the note)
            g_2dVerts[used] = *prev;
            g_2dVerts[used + 1].pos = *origin + *pts;
            g_2dVerts[used + 1].colour = argb;
            used += 2;
            g_2dBatchCount = used;
        }
    }
    int n = MinU(count, 256 - used);
    do {
        if (used >= 256) {
            Flush2D();
            n = MinU(count, 254);
            g_2dVerts[0] = g_2dVerts[254];
            g_2dVerts[1] = g_2dVerts[255];
            used = 2;
        }
        C2DVertex *v = &g_2dVerts[used];
        C2DVertex *end = v + n;
        do {
            v->pos = *origin + *pts;
            v->colour = argb;
            v++;
            pts++;
        } while (v < end);
        used += n;
        g_2dBatchCount = used;
        count -= n;
    } while (count > 0);
}

// Pack2DColour as the loop of DrawFeColouredQuad has it inlined.
static __forceinline unsigned Pack2DColourInline(const CVec4 *c)
{
    CVec4 s = *c * 255.0f;
    return ((((FloatToInt(s.w) << 8) | FloatToInt(s.x)) << 8 | FloatToInt(s.y)) << 8) | FloatToInt(s.z);
}

// FUNCTION: 0x001c7960
// ddc port: the parameter order is (origin, points, ...): LTCG passes the second one in EAX and only this order gives the pos adds' origin-first
// operand order. The declaration in cg1/twod.h and all callers use this order.
// (formerly NONMATCHING prologue, n computation, 255 splat and the loop body (inline pack, uv in ESI, colours via [ebp+0x14]) match; the game places the join block between the n computation and the loop head (first iteration `jmp`s past a loop-top batch-count reload) while ours puts the join after the loop and falls into the head, plus the join/pos addss operand order (origin-first x); tried: DrawFeColouredQuad shape (0x1C7EC0 lays out correctly), reload used at loop top (worse, ecx->eax), uv/pos/colour statement order, increment order; esc237: scored 359 (the join placed after the loop moves 65 rows); the join copy through a named `prev` pointer (Draw2DStrip's fix): unchanged; best score 359)
// Appends a triangle strip of `count` points (pts[i] + origin) with a uv and one colour per point
// (colours[i]) to the batch, joined to a strip already in it like DrawFeColouredQuad (0x1C7EC0), but
// primitive 3 and with uvs. eax=pts; origin, count, uvs and colours on the stack.
void Draw2DColouredVerts(const CVec2 *origin, const CVec2 *points, int count, const CVec2 *uvs, const CVec4 *colours)
{
    if (g_2dModeB != 2) {
        Set2DPrimitive(3);
        if (g_2dBatchCount > 0) {
            if (g_2dBatchCount > 0xFB) {
                Flush2D();
            } else {
                // Degenerate join with the previous strip: repeat the last vertex, then start at the first.
                unsigned used = g_2dBatchCount;
                const C2DVertex *prev = &g_2dVerts[used - 1];
                g_2dVerts[used] = *prev;
                g_2dVerts[used + 1].pos = *origin + *points;
                g_2dVerts[used + 1].uv = *uvs;
                g_2dVerts[used + 1].colour = Pack2DColour(colours);
                g_2dBatchCount += 2;
            }
        }
        int chunk = MinU(count, 256 - g_2dBatchCount);
        do {
            if (256 <= g_2dBatchCount) {
                Flush2D();
                chunk = MinU(count, 254);
                // Carry the last two vertices over so the strip continues.
                g_2dVerts[0] = g_2dVerts[254];
                g_2dVerts[1] = g_2dVerts[255];
                g_2dBatchCount = 2;
            }
            C2DVertex *vert = &g_2dVerts[g_2dBatchCount];
            C2DVertex *chunkEnd = vert + chunk;
            do {
                vert->pos = *origin + *points;
                vert->uv = *uvs;
                vert->colour = Pack2DColourInline(colours);
                points++;
                uvs++;
                colours++;
                vert++;
            } while (vert < chunkEnd);
            g_2dBatchCount += chunk;
            count -= chunk;
        } while (count > 0);
    }
}

// FUNCTION: 0x001c7ec0
// f2d 2 -> MATCH: increments in the order corners++, colours++, v++ (as the matched twin 0x1C7960 ends with
// colours++, vert++): the stack-homed colours pointer's add is then emitted first, then v, then corners.
// (formerly NONMATCHING esc334: 45 -> 2: no `used` local after the join: the loop-top test, the vertex pointer and the first n all read g_2dBatchCount (the game's reloads at the loop top and after `= 2` in the flush arm; a `used` kept for the end of the loop or for n gives 114). Left: the scheduler emits `add esi,0x10` (colours) before `add edx,0x18` (v); colours++ before v++, in the call, in the loop condition or as a comma list moves colours to EBX (10-11). Older notes: prologue, join, flush and loop shape match (inline pack in the loop, out-of-line Pack2DColour in the join, 255 splat hoisted); differs only in: addss operand order of pos (game origin-first x/pts-first y in the loop, origin-first in the join), the 6-dword vertex copy scheduling (game load/store pairs), the join stores the colour before reloading the batch count, and the game keeps `mov [g_2dBatchCount],2; mov ecx,[g_2dBatchCount]` where ours forwards the constant; tried: local `used` throughout (spills across Pack2DColour), global-only batch count, mixed local+reload; esc237: scored 72; the join copy through a named `prev` pointer (Draw2DStrip's fix) 72 -> 60; declaring (origin, corners, count, colours) gives the game's origin-first addss and 60 -> 54 with both in-TU callers kept, but every caller in other TUs (render_010, C_vt_003AB490, widgets_001, net_002, net_004, radialblur) must swap with it: merge item, not applied; the game reads g_2dBatchCount at the loop top (back edge reloads, flush path reloads after `= 2`): loop-top `used = g_2dBatchCount` / `if (g_2dBatchCount >= 256)` forms get the reloads but put used in EAX (123-130), `g_2dBatchCount = 2` before the copies 127-128, a `d` pointer for the joined vertex 60 (the colour store still lets the count load pass it); esc265: join `*origin + *corners`, colours++ before corners++, count -= n before the reload: 54 -> 45 (from ddc; ddc's 34 reads `used = g_2dBatchCount` BEFORE `g_2dBatchCount = 2` in the flush arm, i.e. used = the post-flush count instead of 2: a behaviour bug, not ported); best score 45; esc561 (current score 2, add esi/add edx order): `while (++v < end)` 10, corners++ first 11, `*corners++` in the sum 13, count -= n before the batch add 16, colour store first 328; esc659: an `int i` for loop over v[i] 430, an unsigned do-while over v[i] 56, the packed colour through a local with colours++ before its store 56, `for (; v < end; v++, corners++)` 436, `const CVec4 &c = *colours++` first 37, `C2DVertex *w = v++` 285)
// Appends a triangle strip of `count` points (corners[i] + origin) with one colour per point (colours[i]) to
// the batch, joined to a strip already in it like Draw2DStrip (0x1C7C90). eax=corners; origin, count and
// colours on the stack.
// w20b (twin 0x1C7960, score 2 unchanged; twin's own increment order points, uvs, colours, vert is not what the game emits either:
// ebx, edx, edi, esi): the colour pointer is a stack parameter, loaded into ESI only for `add esi,0x10` at the loop tail.
// Tried: colours++ / corners++ / v++ (10, colours moves to EBX), corners++ / v++ / colours++ (11), `const CVec4 *c = colours++`
// before the pack (26). Left: `add edx,0x18` before `add esi,0x10`.
void DrawFeColouredQuad(const CVec2 *origin, const CVec2 *corners, int count, const CVec4 *colours)
{
    if (g_2dModeB == 2)
        return;
    Set2DPrimitive(5);
    unsigned used = g_2dBatchCount;
    if (used > 0) {
        if (used > 0xFB) {
            Flush2D();
            used = g_2dBatchCount;
        } else {
            const C2DVertex *prev = &g_2dVerts[used - 1];
            g_2dVerts[used] = *prev;
            g_2dVerts[used + 1].pos = *origin + *corners;
            g_2dVerts[used + 1].colour = Pack2DColour(colours);
            g_2dBatchCount += 2;
        }
    }
    int n = MinU(count, 256 - g_2dBatchCount);
    do {
        if (g_2dBatchCount >= 256) {
            Flush2D();
            n = MinU(count, 254);
            g_2dVerts[0] = g_2dVerts[254];
            g_2dVerts[1] = g_2dVerts[255];
            g_2dBatchCount = 2;
        }
        C2DVertex *v = &g_2dVerts[g_2dBatchCount];
        C2DVertex *end = v + n;
        do {
            v->pos = *origin + *corners;
            v->colour = Pack2DColourInline(colours);
            corners++;
            colours++;
            v++;
        } while (v < end);
        g_2dBatchCount += n;
        count -= n;
    } while (count > 0);
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
extern const unsigned long g_2dVSDecl[5] = { 0x20000000, 0x40220000, 0x40220001, 0x40400002, 0xffffffff }; // 0x003A7C14
int g_2dModeTab0[8];                                     // 0x004A1A90
int g_2dModeTab1[8];                                     // 0x004A1AB0
int g_2dPrim;                                            // 0x004A1AD0
unsigned g_2dVSConst[8];                                 // 0x004A1AE0
int g_2dModeTab2[8];                                     // 0x004A1B00
int g_2dStateATab0[4];                                   // 0x004A1B24
int g_2dModeTab3[8];                                     // 0x004A1B34
int g_2dStateBTab[2];                                    // 0x004A1B54
int g_2dMode;                                            // 0x004A1B5C
int g_2dModeB;                                           // 0x004A1B60
int g_2dStateATab1[4];                                   // 0x004A1B68
unsigned long g_2dVSHandle;                              // 0x004A1B94
// ==== end of data ====
