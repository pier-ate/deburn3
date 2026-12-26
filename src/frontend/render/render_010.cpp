// Front-end text sprite (config/tu_split.csv tu 343, 0xF9C00-0xFA4E0, .CRT$XCU segment 324:
// headers H1 H2 H3 H5 H4). 0xF9CE0 is the draw callback.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/oldnames.h"
#include "frontend/feicons.h"
#include "frontend/fefade.h"

// The file's own constants, in the game's order (row 338 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krBoxBevelPixels = 2.0f;
const float krBoxBevelBlend  = 0.2f;

const float krBoxBevelThickness = krBoxBevelPixels * 0.5f;              // 0x005726C8 1

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
// (q8x) Those with a comment or a place in the code above stand there as numbers: the name would change the order of its instructions.
inline float UnplacedConstants338(float r) { return r * krBoxBevelBlend; }

// FUNCTION: 0x000f9c00
// 11 callers (0xBC480, 0xBD27B, 0xCB7FB, ...), all with lea'd CVec2 locals in ECX/EDX/ESI.
void CFeSpriteDef::SetupText(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, int a,
                             float b)
{
    invSize = CVec2(1.0f / size->x, 1.0f / size->y);
    m_28 = a;
    m_2C = b + 1.0f;
    pos = *anchor - *pivot * *size;
    this->size = *size;
    colour = g_feFade.m_white;
    draw = DrawFeTextSprite;
}

// p566: DrawFeTextSprite is harness-visible (callees unresolved: /FORCE:UNRESOLVED in the drivers).
#include "cg1/twod.h"
#include "cg1/fenode.h"                 // Draw2DFlatRects

void DrawFeColouredQuad(const CVec2 *origin, const CVec2 *corners, int count, const CVec4 *colours);   // 0x1C7EC0

#include "core/vec4init.h"
extern SVec4Init g_feBoxShadesData[];  // 0x004094A0 (per-corner alpha of the fill: .5 .96 .57 1)
#define g_feBoxShades ((CVec4 *)g_feBoxShadesData)
extern SVec4Init g_feBoxShadowData;  // 0x004094E0 (0 0 0 .35)
#define g_feBoxShadow ((CVec4 &)g_feBoxShadowData)

// The 2D library's scratch arrays, as this callback lays them out.
extern struct S2dScratch g_2dScratch;  // 0x0049FAD0
#define g_feBoxColours IN_OBJECT(g_2dScratch, 0, CVec4 (*)[8])  // 0x0049FAD0 (= g_2dCorners)
#define g_feBoxPts IN_OBJECT(g_2dScratch, 0x80, CVec2 (*)[8])  // 0x0049FB50
#define g_feBoxRect IN_OBJECT(g_2dScratch, 0xc0, CVec2 (*)[4])  // 0x0049FB90 (strip order: x0y0 x0y1 x1y0 x1y1)

// n3x: a corner from its components. The parameters are values of their own, y first: the game keeps a copy of y (0xF9EC7, 0xFA084).
static __forceinline void SetXY(CVec2 &q, float x, float y)
{
    q.x = x;
    q.y = y;
}

// The text-sprite fields from +0x20 as this callback reads them through ctx.
struct SFeBoxTail
{
    CVec2    invSize;                   // +0x20
    unsigned flags;                     // +0x28
    float    shadow;                    // +0x2C drop-shadow offset, in units of the size
};

// FUNCTION: 0x000f9ce0 DrawFeTextSprite (MATCH n3x 167 -> 31 -> 0, 8 builds, plain C++: r[1], r[2] and three shadow corners through SetXY, the second group of edge colours written out, the flat arm's colours through references with hi first, the shadow constant as the first operand. The sums' operand order needs the rectangle's r1.y r0.y r3.x numbered in a later chunk of 32 than r3.y r0.x r1.x. The rest of this note is history. m15r unchanged, 30 forms: g_fePanelColourA through _mm_load_ps in half of the 0x20 arm's products keeps all four apart but loads its address into EDX (296-390), two tests of the 0x20 flag 183-217, r[2].x stored first 188; m14r 198 -> 167, 36 forms: a block scope from `zero` to the end (27 of 30 slots are the game's now; the block may open at b or nb too). Unchanged: r[2].x / r[3].x through g_feBoxRect, volatile or * one; the shadow's sums in another order 346-443. Left: the register rotation from r[0].x (game XMM3, ours XMM1), the 0x20 arm's four products (an equal arm on the last one: 196). m12r unchanged, 8 forms: block borders between the 0x20 arm's products keep them apart (417 of 419 instructions) but 291-338, elsewhere 357-478;m8r unchanged, ~50 forms: equal arms on &g_fePanelColourA keep the 0x20 arm's four products apart, as in the game, but 288-294 (one XMM value less is live here), a zero variable or other r[] orders 198-366, without `br` 253; m4b 262 -> 198, 34 forms: `b` in nb's product (204) and the size in ext's product through const references; the shadow's or the 0x20 arm's operands through references 198-288, r[1] / r[2] in another order 319-473;m3b no move, 24 forms: b and nb as one CVec2[2] 289 (15 mnemonic rows fewer, but the frame is 16 bytes too small), ext scaled in place in the shadow arm 304-507, ext and b as an array 324, the other plain / assigned splits of ext, b, nb, zero 262-268. m1b unchanged, ~36 forms: other store orders of r[] 263-357, r[1] / r[2] as CVec2 temporaries 478, the 0x20 arm's products through loads 370-442, zero assigned later 473. Left: zero's slot, which the game shares with the operator temporaries, and four products the game does not merge. l1b:262 holds; `zero` declared later 315 / 373, r[3] from r[0] 363, the four flat products through a named colour 274, as two pairs 276, one chained 419. j1b 410 -> 262: the shadow's second corner stored as a whole CVec2 (268), the bevel copy-initialised (262). Left: zero / b slots, r[0].x loaded before r[3].y is stored (register rotation), the 0x20 arm's four products. i2b 417 -> 410: colour first in the shadow's and the flat edges' first two products (301 climber builds). h9p 475 -> 417: nb = b * CVec2(1, -1), the sums with s / nb first, the
// box and shadow corners in another store order, the flat fill written out; about 1,500 climbed forms. Left: as below, the
// slots of the head's temporaries and the 0x20 arm's four products, which ours still merges into one. Older notes: w52j 478 unchanged (insns 411 ours / 419 game): the 0x20 arm's four products are NOT CSE'd in the game (stores to [esp+0x60] lo, 0x70 mid1, 0x50 hi, 0x80 mid in source order; loads of g_feFade.m_panelA: one shared by products 1 and 3 through an xmm copy, one each for 2 and 4); ours computes one product and stores it four times. Tried w52j: the 24 orders of the four assignments (478-480), commuted operands (475-479), `CVec4 c = spr->colour` first (468 and 419 insns, but the colour copy goes through four dword moves: not kept); 40 random dependency-valid orders of the first eight local initialisations (best 498); the frame difference is the early slot layout: the game keeps the Lerp's 0.2 scalar at [esp+0x28], zero at 0x20, ext at 0x28/0x2c and the Lerp result at 0x40, ours 0x38 / 0x48 / 0x38 / 0x10 (w6a reference-count ranks); w49u 530 -> 478: the shaded fill's four products written out (g_feBoxColours[0..3] = k * g_feBoxShades[0..3]) instead of a 4-trip loop: the game unrolls it and tail-merges the last store with the flat arm's (`movaps [0x49FB00], xmm0` after the join); tried no change: `lo = A; lo *= colour` for the 0x20 arm's four products (VC still CSEs them; the game keeps four mulps with three loads of g_feFade.m_panelA). esc455 1186 -> 538: CVec4/CVec2 operator form (the game's mulps
// colour products, inline Lerp asm, `(hi + lo) * 0.5f` through operator*(float), CVec2 operator copy-outs, nb = the
// bevel with y * -1, r[3] = size + pos then the other corners from it, the 0x20 arm's four separate products); left:
// mostly stack-slot layout (the game shares one temp slot for zero/the operator results) and scheduling; tried:
// `CVec2 nb(b.x, b.y * -1.0f)` copy-init 563, zero declared first 559, `mid = Vec4Add(); mid *= 0.5f` 538,
// nb = b * CVec2(1, -1) 538; was an MVP draft from the disassembly (mvploop10))
// w59d (478 unchanged): the 0x20 arm's four products through a `static __forceinline CVec4 FlatEdge(spr)` helper (478: CSE'd
// as before) and hi/lo/mid1/mid as one `CVec4 e[4]` array (490, worse). The game's 0x20 arm: xmm6 = colour loaded once, A = g_feFade.m_panelA
// loaded three times (products 1+3 share one load through `movaps xmm2,xmm7`), i.e. register-pressure rematerialisation, not four
// source-level separate expressions: xmm0..xmm5 hold b/ext/nb values there, ours has xmm4 free and CSEs.
// The front-end box sprite (ctx = spr+0x20: the inverse size, flags m_28, shadow scale m_2C). Flags: 1 = fill
// (3 = flat g_feFade.m_black, else g_feFade.m_fade1 shaded per corner), 0x10 = drop shadow (right and bottom),
// 4 = bevelled edges (0x20 = flat edges in g_feFade.m_panelA).
void DrawFeTextSprite(CFeSpriteDef *spr, void *ctx)
{
    const SFeBoxTail *t = (const SFeBoxTail *)ctx;
    const CVec4 &panelA = g_feFade.m_panelA;    // matching (p8x): a name for this one only; the colours are parts of one object now
    CVec4 hi = g_feFade.m_panelB * spr->colour;
    CVec4 lo = panelA * spr->colour;
    CVec4 mid1 = Lerp(hi, lo, 0.2f);
    CVec4 mid;
    mid = Vec4Add(hi, lo) * 0.5f;
    CVec2 ext;
    const CVec2 &size = spr->size;      // matching (m4b): this and `br` are operands through references
    ext = size * t->invSize;
    CVec2 b = ext * krBoxBevelThickness;
    const CVec2 &br = b;
    CVec2 nb = br * CVec2(1.0f, -1.0f);
    {   // matching (m14r): the drawing part in its own scope gives the operator temporaries the game's stack slots
    CVec2 zero(0.0f, 0.0f);
    CVec2 *r = g_feBoxRect;
    r[0] = spr->pos;
    r[3] = spr->size + spr->pos;
    SetXY(r[1], r[0].x, r[3].y);
    SetXY(r[2], r[3].x, r[0].y);
    if (t->flags & 1) {
        if ((t->flags & 3) == 3) {
            CVec4 k = g_feFade.m_black * spr->colour;
            g_feBoxColours[0] = k;
            g_feBoxColours[1] = k;
            g_feBoxColours[2] = k;
            g_feBoxColours[3] = k;
        } else {
            CVec4 k = g_feFade.m_fade1 * spr->colour;
            g_feBoxColours[0] = k * g_feBoxShades[0];
            g_feBoxColours[1] = k * g_feBoxShades[1];
            g_feBoxColours[2] = k * g_feBoxShades[2];
            g_feBoxColours[3] = k * g_feBoxShades[3];
        }
        DrawFeColouredQuad(&zero, g_feBoxRect, 4, g_feBoxColours);
    }
    if (t->flags & 0x10) {
        CVec4 shadow = g_feBoxShadow * spr->colour;     // n3x: the constant first (0xF9FCE)
        CVec2 s = ext * t->shadow;
        CVec2 a = s + r[0];
        CVec2 c = s + r[3];
        SetXY(g_feBoxPts[0], r[2].x, a.y);
        g_feBoxPts[1] = c;              // the whole corner (j1b: gives c its own slot, as in the game)
        SetXY(g_feBoxPts[2], a.x, r[3].y);
        SetXY(g_feBoxPts[3], r[2].x, c.y);
        Draw2DFlatRects(&shadow, &zero, g_feBoxPts, 2);
    }
    if (t->flags & 0x20) {
        // n3x: through references (with the global itself VC merges the four products), hi first: its register is taken over
        // the other three products, so the colour has none and is loaded again for each (0xFA11A, 0xFA12C, 0xFA13B)
        const CVec4 &flat = g_feFade.m_panelA;
        const CVec4 &col = spr->colour;
        hi = flat * col;
        lo = flat * col;
        mid1 = flat * col;
        mid = flat * col;
    }
    if ((t->flags & 4) || (t->flags & 0x20)) {
        CVec2 *p = g_feBoxPts;
        // The left edge: a bar of 2*bevel width from the top-left to the bottom-left corner.
        p[0] = r[0] - b;
        p[1] = nb + r[0];
        p[2] = r[0] - nb;
        p[3] = r[0] + b;
        p[4] = r[1] - b;
        p[5] = nb + r[1];
        p[6] = r[1] - nb;
        p[7] = r[1] + b;
        for (int i = 0; i < 4; i++) {
            g_feBoxColours[i] = hi;
            g_feBoxColours[i + 4] = mid1;
        }
        DrawFeColouredQuad(&zero, g_feBoxPts, 8, g_feBoxColours);
        // The right edge: the same bar, moved by the width.
        g_feBoxColours[0] = mid;                    // n3x: written out (the numbers of the rectangle's components hang on it)
        g_feBoxColours[4] = lo;
        g_feBoxColours[1] = mid;
        g_feBoxColours[5] = lo;
        g_feBoxColours[2] = mid;
        g_feBoxColours[6] = lo;
        g_feBoxColours[3] = mid;
        g_feBoxColours[7] = lo;
        CVec2 right(spr->size.x, 0.0f);
        DrawFeColouredQuad(&right, g_feBoxPts, 8, g_feBoxColours);
        // The top edge, between the bars.
        p[0] = p[1];
        p[1] = p[3];
        p[2] = r[2] - b;
        p[3] = r[2] - nb;
        g_feBoxColours[0] = hi;
        g_feBoxColours[1] = hi;
        g_feBoxColours[2] = mid;
        g_feBoxColours[3] = mid;
        DrawFeColouredQuad(&zero, g_feBoxPts, 4, g_feBoxColours);
        // The bottom edge: the top one moved down by the height.
        g_feBoxColours[0] = mid1;
        g_feBoxColours[1] = mid1;
        g_feBoxColours[2] = lo;
        g_feBoxColours[3] = lo;
        CVec2 down(0.0f, spr->size.y);
        DrawFeColouredQuad(&down, g_feBoxPts, 4, g_feBoxColours);
    }
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/vec4init.h"
SVec4Init g_feBoxShadesData[4] = {                       // 0x004094A0
    { 1.0f, 1.0f, 1.0f, 0.49803922f }, { 1.0f, 1.0f, 1.0f, 0.9607843f }, { 1.0f, 1.0f, 1.0f, 0.5686275f },
    { 1.0f, 1.0f, 1.0f, 1.0f },
};
SVec4Init g_feBoxShadowData = { 0.0f, 0.0f, 0.0f, 0.35f }; // 0x004094E0
// ==== end of data ====
