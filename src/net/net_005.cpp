// A front-end bar sprite (config/tu_split.csv tu 348, 0xFB810-0xFBCE0). Front-end 2D code
// filed under net/ (see include/net/fesprites.h). 0xFB900 (the draw callback) is not decompiled.
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/oldnames.h"
#include "core/inobject.h"
#include "net/fesprites.h"
#include "cg1/twod.h"
#include "frontend/C_vt_003AB5D8.h"

// The file's own constants, in the game's order (row 343 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
#include "render/texrect.h"
float g_barTipWidth = 12.5f;            // 0x00409880, the size of the bar's arrow in pixels; only the start-up code reads the width here
float g_barHeight   = 14.0f;            // 0x00409884
const float krBarTextureWidth = 32.0f;
const float krBarTextureHeight = 32.0f;

const CTexRect kBarUV(13.5f / krBarTextureWidth, 1.0f / krBarTextureHeight, 14.5f / krBarTextureWidth, (g_barHeight + 1.0f) / krBarTextureHeight); // 0x00572848 ? ? ? ? the last column of the arrow, for the body
const CTexRect kTipUV(1.0f / krBarTextureWidth, 1.0f / krBarTextureHeight, (g_barTipWidth + 1.0f) / krBarTextureWidth, (g_barHeight + 1.0f) / krBarTextureHeight); // 0x00572868 ? ? ? ?

// FUNCTION: 0x000fb810 ?SetupBar@CFeSpriteSetup@@
void CFeSpriteSetup::SetupBar(const CVec2 *anchor, const CVec2 *pivot, float width, float a, float b, const CVec4 *colour)
{
    CVec2 size(width, g_barHeight);
    invSize = CVec2(1.0f / size.x, 1.0f / size.y);
    *(float *)&m_28 = a;
    m_2C = b;
    pos = *anchor - *pivot * size;
    this->size = size;
    this->colour = *colour;
    draw = DrawFeBar;
}


// 0x001C7960 (pts=EAX, origin/count/uvs/colours on the stack, caller-pop; render2d_006, not
// decompiled; placeholder name): draws `count` vertices with per-vertex colours.
void Draw2DColouredVerts(const CVec2 *origin, const CVec2 *points, int count, const CVec2 *uvs,
                         const CVec4 *colours);

// Eight frontend harnesses include this file next to their own DrawFeBar stand-in and define
// B3_NET005_DRAWFEBAR_STANDIN before the include (p554: harness-visible in net/net_005 only).
#ifndef B3_NET005_DRAWFEBAR_STANDIN
// The arrow tip's size: the scaled bar size times (12.5, g_barHeight).
static __forceinline CVec2 ArrowSize(const CVec2 &s)
{
    CVec2 r;
    // 0xFB94A reads the object 0x409880 (never written). b4x, 9 builds: a float, a const extern, a static or a pair defined here,
    // unescaped, either operand order: 14 (the load goes first); s.x in a local or `x *=` 144. So a literal, and an open point of
    // the final image.
    r.x = s.x * 12.5f;
    r.y = s.y * g_barHeight;
    return r;
}

// FUNCTION: 0x000fb900 ?DrawFeBar@@YAXPAUCFeSpriteDef@@PAX@Z (i5s 167 -> MATCH: `tail` is a CVec2 (distance, 0) added with += (an 8-byte object goes to the game's slot 0x28), pts[5] set before pts[2]. Older notes: w55d 495 -> 167, 187 insns both: levers that paid: scaled = `spr->size * *(const CVec2 *)ctx` (operator*, the result copied through two integer registers into a memory local: the game's `mulss [eax]` + `mov [esp+8],ecx`), arrow through a file-local forceinline helper with a named `r` (495 -> 406), uv rows per field and the three adjacent UV pairs (7/8, 9/10, 1/2) as `const CVec2 &` copies through GPRs (322 -> 224), pts[1] = pos + head and pts[2] = pts[1] - arrow as operator results, the other corners per field / Set() (direct movss stores), pts[3] = pts[0] + arrow, pts[5] = size + pos (operand order) with pts[4].x = pts[5].x, pts[4].y = pts[0].y; left: frame order. The game's slots are scaled/arrow 8, operator temps + head 0x10, +/- temps 0x18, origin 0x20, tail 0x28; ours puts tail lowest (0xC, the highest reference count: w6a) and shifts every set up by 8; tail as an expression twice (no local) = 260, origin/tail declaration order = 215, a `const CVec2 &` wrapper for scaled = 468, `scaled * g_barTip` with a CVec2 global at 0x409880 (12.5, g_barHeight at +4: the game's pair is adjacent .data) = 418, the UV row order and the Set() stores are the remaining scheduling rows; earlier p554: frame 0x28 and the g_2dCorners scratch layout are the game's; tried: the MVP draft's local arrays (frame 0xF4))
// Draw callback of the bar sprite: a fading strip of the arrow texture along the bar, drawn twice
// (the second time with the strip moved to the right edge).
void DrawFeBar(CFeSpriteDef *spr, void *ctx)
{
    const float *c = (const float *)ctx;
    CVec2 scaled = spr->size * *(const CVec2 *)c;
    CVec2 arrow = ArrowSize(scaled);
    CVec2 head(c[2] * scaled.x, spr->size.y);
    CVec2 tail(c[3] * scaled.x, 0.0f);
    CVec2 origin(0.0f, 0.0f);
    Set2DTexture(g_feArrowTexture[0]);
    CVec4 *colours = (CVec4 *)g_2dCorners;
    colours[0] = spr->colour;
    colours[1] = spr->colour;
    colours[2] = spr->colour;
    colours[3] = spr->colour;
    colours[4] = spr->colour;
    colours[4].w = 0.0f;
    colours[5] = colours[4];
    CVec2 *uvs = &g_2dCorners[18];
    uvs[0] = kTipUV.uv0;
    uvs[1].x = kTipUV.uv0.x;
    uvs[1].y = kTipUV.uv1.y;
    uvs[2].x = kTipUV.uv1.x;
    uvs[2].y = kTipUV.uv0.y;
    uvs[3] = kTipUV.uv1;
    uvs[4].x = kBarUV.uv1.x;
    uvs[4].y = kBarUV.uv0.y;
    uvs[5] = kBarUV.uv1;
    CVec2 *pts = &g_2dCorners[12];
    pts[4] = spr->pos;
    pts[1] = spr->pos + head;
    pts[0].x = pts[1].x;
    pts[0].y = pts[4].y;
    pts[5].Set(pts[4].x, pts[1].y);
    pts[2] = pts[1] - arrow;
    pts[3].x = pts[2].x;
    pts[3].y = pts[1].y;
    Draw2DColouredVerts(&origin, pts, 6, uvs, colours);
    pts[0] += tail;
    pts[1] += tail;
    pts[3] = arrow + pts[0];
    pts[2].Set(pts[3].x, pts[0].y);
    pts[5] = spr->size + spr->pos;
    pts[4].Set(pts[5].x, pts[0].y);
    Draw2DColouredVerts(&origin, pts, 6, uvs, colours);
}
#endif

