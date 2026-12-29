// A movie as a 2D sprite: its picture is drawn as a textured rectangle. Also the set-up of two-coloured rectangles.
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
#include "render/carmeshdraw.h"         // g_blurSlot* (the render-state change queue)
#include "frontend/feicons.h"           // CFeSpriteDef
#include "cg1/fenode.h"                 // CGt2dScene
#include "cg1/spheretree.h"            // CPool
#include "app/racetask.h"               // Begin2D / End2D
#include "frontend/fecommon.h"          // CXmvMovie
#include "frontend/feview.h"            // Set2DRenderStates
#include <xtl.h>
#include "rw/rwcore.h"                // RwXbSetVertexShader / RwXbSetPixelShader

// The file's own constants, in the game's order.
const float krColourScale = 255.0f;                                     // no reader found

void DrawFeTwoToneRect(CFeSpriteDef *spr, void *ctx);       // 0x1C6020
void DrawFeTwoToneRectB(CFeSpriteDef *spr, void *ctx);      // 0x1C61A0
// two-tone rectangle callbacks by style (SetupTwoToneRect)
extern PFN_FeSpriteDraw const g_2dRectDraw[] = {            // 0x003A7BCC
    DrawFeTwoToneRect,
    DrawFeTwoToneRectB,
};

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants565(float r) { return r * krColourScale; }
void Set2DRenderStates();
void End2D();
void Draw2DRects(const C2DColour *colour, const CVec2 *origin, const CVec2 *corners, int count, const CVec2 *uvs);
void Draw2DFlatRects(const CVec4 *colour, const CVec2 *origin, const CVec2 *rects, int count);

// FUNCTION: 0x001c57c0
// Sets up a sprite that shows the movie: pos = anchor - pivot * size, the part of the picture to show (all of it: its size
// divided by itself), draw callback 0x1C59A0. The movie must not have ended: its picture is read without a test.
// Must stay a free function with this order of parameters (movie last).
void __stdcall SetupMovieSprite(CFeSpriteDef *out, const CVec2 *anchor, const CVec4 *colour, const CVec2 *pivot,
                             const CVec2 *size, const CXmvMovie *movie)
{
    CONV_STACK(anchor);
    CONV_STACK(colour);
    const CMovieFrame *frame = movie->Picture();
    out->invSize = CVec2((float)frame->m_width, (float)frame->m_height) / CVec2((float)frame->m_width, (float)frame->m_height);
    out->source = movie;
    out->scaled = 0;
    out->pos = *anchor - *size * *pivot;
    out->size = *size;
    out->colour = *colour;
    out->draw = DrawMovieSprite;
}

// FUNCTION: 0x001c58a0
// The movie with a border behind it: like SetupMovieSprite, but the sprite also keeps the border's width as
// a part of the sprite's size (+0x28) and a flag that it is wanted.
// Must stay a free function with the movie last, as SetupMovieSprite; `out` needs CONV_STACK_ASM, not CONV_STACK.
void __stdcall SetupMovieSpriteWithBorder(CFeSpriteDef *out, const CVec2 *anchor, const CVec4 *colour, const CVec2 *pivot,
                                   const CVec2 *size, const CVec2 *border, const CXmvMovie *movie)
{
    CONV_STACK_ASM(out);
    CONV_STACK(colour);
    const CMovieFrame *frame = movie->Picture();
    out->invSize = CVec2((float)frame->m_width, (float)frame->m_height) / CVec2((float)frame->m_width, (float)frame->m_height);
    out->source = movie;
    out->scaled = 1;
    CVec2 borderPart(border->x / size->x, border->y / size->y);
    *(CVec2 *)&out->drawData = borderPart;
    CVec2 pivotOffset = *pivot * *size;
    out->pos = *anchor - pivotOffset;
    out->size = *size;
    out->colour = *colour;
    out->draw = DrawMovieSprite;
}

// What the two functions above stored in the sprite at +0x20 (the draw callback's context): the part of the picture to show, the
// width of the border as a part of the sprite's size, the movie, and whether the border is wanted.
struct SMovieSpriteData
{
    CVec2      shownPart;               // +0x00 (sprite +0x20) the part of the picture to show, always (1, 1)
    CVec2      border;                  // +0x08 (sprite +0x28) the width of the border as a part of the sprite's size
    CXmvMovie *movie;                   // +0x10 (sprite +0x30)
    bool       backdrop;                // +0x14 (sprite +0x34)
};

// The 2D library's state (batch2d.cpp) and its helpers as DrawMovieSprite expands them.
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
    D3DDevice_SetVertexShaderConstant(94, g_2dVSConst, 2);      // expands to a copy of the values and a call of 0x34F9A0
    RwXbDrawWithState(g_2dPrimTable[g_2dPrim][0], g_2dBatchCount, (int)g_2dVerts, 0x18);
    g_2dBatchCount = 0;
}

// Set2DDepth (0x1C8650) and Set2DZTest (0x1C8690, state2d.cpp) expanded in place. In spite of its name the first has nothing
// to do with texels: x and y are the z and w of the vertices drawn next.
static __forceinline void SetTexelBiasInline(float x, float y)
{
    if (g_2dBatchCount > 0)
        Flush2D();
    g_2dDepth.x = x;
    g_2dDepth.y = y;
}

static __forceinline void Set2DZTestInline(bool enable)
{
    if (g_2dZTest != enable) {
        if (g_2dBatchCount > 0)
            Flush2D();
        if (!g_rsQueuedTab[D3DRS_ZENABLE]) {
            g_rsList[g_rsCount] = D3DRS_ZENABLE;
            g_rsQueuedTab[D3DRS_ZENABLE] = 1;
            g_rsCount++;
        }
        g_rsValueTab[D3DRS_ZENABLE] = enable;
        g_2dZTest = enable;
    }
}

// A rectangle's two corners (a struct: in the whole-program link a local `CVec2 rect[2]` is constructed through the
// vector constructor iterator 0x11000, which DrawMovieSprite does not call in the game).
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

// A vector limited to (hx, hy); it also forms prod.y = a.y * b.y first, because the game computes that product between
// the limits and the copy of src. The order of the parameters must stay.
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

// ---- 2D library internals -----------------------------------------------------------------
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

// RenderWare's queue of changed render states, as in batch2d.cpp.
extern int g_rsCount;                   // 0x0075DB60
extern int g_rsList[];                  // 0x0075DE20
extern const int g_2dPrimTable[][3];          // 0x003A7C28

extern int g_rsQueuedTab[];             // 0x0075DB80 + id * 4
extern int g_rsValueTab[];              // 0x0075D4A0 + id * 4
extern int g_rsQueuedTab[];             // 0x0075DB80 + id * 4
extern int g_rsValueTab[];              // 0x0075D4A0 + id * 4

// FUNCTION: 0x001c59a0
// Draws the movie's picture as a textured rectangle over the sprite's area (optionally on a flat, larger rectangle
// first) with the z test on and at the far end of the depth (0.1 / 0.1, Set2DDepth), so that everything drawn before stays in front
// of it; then the z test goes off again. Draws nothing once the movie has ended.
// The order of the locals and the blocks around the products must stay.
void DrawMovieSprite(CFeSpriteDef *spr, void *vctx)
{
    SMovieSpriteData *ctx = (SMovieSpriteData *)vctx;
    CXmvMovie *movie = ctx->movie;
    const CMovieFrame *frame = movie->Picture();
    if (frame) {
    CVec2 vsize;
    vsize.x = (float)frame->m_width;
    CVec2 uvs[2];
    uvs[0].x = 0.0f;
    uvs[0].y = 0.0f;
    vsize.y = (float)frame->m_height;   // must be stored after the first uv
    SetTexelBiasInline(0.1f, 0.1f);
    Set2DZTestInline(true);
    if (ctx->backdrop) {
        // Equal arms: they turn the operands of both products to the game's order.
        CVec2 off = MulXY(ctx ? ctx->border : ctx->border, spr->size);
        SRectCorners rect;
        rect.lo = spr->pos - off;
        rect.hi = spr->size + spr->pos + off;
        CVec2 origin(0.0f, 0.0f);
        Draw2DFlatRects(&spr->colour, &origin, &rect.lo, 1);
    }
    CVec2 origin(0.0f, 0.0f);
    const C2DColour *col = (const C2DColour *)&spr->colour;
    CVec2 ratio;
    ratio = spr->size / ctx->shownPart;
    CVec2 corners[2];
    CVec2 uvOff, mn;                    // uvOff = ratio * uvs[0]
    mn = MinXYWithProductY(ctx->shownPart, 1.0f, 1.0f, uvOff, ratio, uvs[0]);
    uvOff.x = ratio.x * uvs[0].x;
    {
        CVec2 q = uvOff;
        corners[0] = spr->pos + q;
    }
    corners[1] = corners[0] + mn * ratio;
    uvs[1] = mn * vsize;
    const CVec2 *uvsP = uvs;            // this copy must stay
    if (g_2dBatchCount > 0)
        Flush2DInline();
    End2D();
    g_2dBoundTexture = (C2DTexture *)frame;
    Set2DRenderStates();
    Draw2DRects(col, &origin, corners, 1, uvsP);
    SetTexelBiasInline(0.1f, 0.1f);
    Set2DZTestInline(false);
    } else
        g_2dBoundTexture = 0;
}

// FUNCTION: 0x001c5e70
// A rectangle of two packed colours at anchor - pivot * size, with the draw callback g_2dRectDraw[style]. The colours lie in
// invSize, which the callbacks read as their context; the sprite's own colour is white.
void CFeSpriteDef::SetupTwoToneRect(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size,
                                   int firstColour, int secondColour, int style)
{
    CONV_STACK_THIS();
    CONV_STACK(anchor);
    CONV_STACK(firstColour);
    CONV_STACK(secondColour);
    CONV_STACK(style);
    *(int *)&invSize.x = firstColour;
    *(int *)&invSize.y = secondColour;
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
// The same from two colours of floats (c0 and c1, 0 to 1).
void __fastcall SetupGradientRect(const CVec4 *c0, CFeSpriteDef *spr, const CVec2 *anchor, const CVec2 *pivot,
                                  const CVec2 *size, const CVec4 *c1, int style)
{
    CONV_STACK(spr);
    CONV_STACK(anchor);
    CONV_STACK(pivot);
    CONV_STACK(size);
    CONV_STACK(c1);
    CONV_STACK(style);
    CVec4 scaled0 = *c0 * 255.0f;
    CVec4 scaled1 = *c1 * 255.0f;
    unsigned char bytes1[4], bytes0[4];
    bytes0[0] = (unsigned char)(unsigned)scaled0.x;
    bytes0[1] = (unsigned char)(unsigned)scaled0.y;
    bytes0[2] = (unsigned char)(unsigned)scaled0.z;
    bytes0[3] = (unsigned char)(unsigned)scaled0.w;
    bytes1[0] = (unsigned char)(unsigned)scaled1.x;
    bytes1[1] = (unsigned char)(unsigned)scaled1.y;
    bytes1[2] = (unsigned char)(unsigned)scaled1.z;
    bytes1[3] = (unsigned char)(unsigned)scaled1.w;
    spr->SetupTwoToneRect(anchor, pivot, size, *(int *)bytes0, *(int *)bytes1, style);
}
void Flush2D();
void Flush2D();
extern int g_2dPrim;
extern unsigned g_2dVSConst[8];
