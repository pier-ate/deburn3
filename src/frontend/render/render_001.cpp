// Front-end button-glyph sprites (config/tu_split.csv tu 333, 0xF2010-0xF29B0, .CRT$XCU segment
// 314: headers H1 H2 H3 H5 H4). All five functions match.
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
#include "frontend/feicons.h"
#include "frontend/fefade.h"

// The file's own constants, in the game's order (row 328 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krButton2dObjectL2ImageSizeX = 128.0f;                      // the glyph texture (the PS2 map's names)
const float krButton2dObjectL2ImageSizeY = 64.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants328(float r) { return r * krButton2dObjectL2ImageSizeX + r * krButton2dObjectL2ImageSizeY; }

// matching (o3x): a call that VC drops (every caller passes false). LTCG gives the UV set-up 0xF2010 the frame of a function whose caller
// keeps the stack 8-aligned, but its only call left in the game (0x63050) does not align. So I take it that the original program had
// a second reference to it in a function with an aligned frame, and that this one left no code; where it stood is not known. By rule
// R7b any function with an aligned frame can hold it; SetupButton (CB3Button2dObject::Prepare in the PS2 map) is the one tested.
static __forceinline void RebuildGlyphUvs(bool rebuild) { if (rebuild) InitFeGlyphUvs(); }

// o3x: written after the PS2 map's CB3MenuImageUVs::_CalculateUV(float x 6, unsigned int); the map does not say what the parameters are
// or that 0xF2010 calls it. The flag tests fold away only after VC has decided about unrolling, so the plain `for` loop of 0xF2010
// stays rolled (without them: 449 instructions). The two constants have the PS2 map's names, the values are the game's.
struct CMenuImageUVs : CFeUvRect
{
    __forceinline void CalculateUV(float x, float y, float w, float h, float imageW, float imageH, unsigned int mirror)
    {
        u0 = x / imageW;
        v0 = y / imageH;
        u1 = (x + w) / imageW;
        v1 = (y + h) / imageH;
        // mirroring is our reading of the unsigned parameter; every call here passes 0
        if (mirror & 1) { float t = u0; u0 = u1; u1 = t; }
        if (mirror & 2) { float t = v0; v0 = v1; v1 = t; }
    }
};

// FUNCTION: 0x000f2010 InitFeGlyphUvs (MATCH o3x, 6 -> 0, harness and whole-program link. PS2 map: CB3Button2dObject::Construct())
// matching (o3x): the game saves ESI at the entry (`xor eax,eax; push esi; xor ecx,ecx`) because LTCG made this function an aligned entry:
// it keeps its saves at the entry and trusts the caller's stack. That takes two things (rule R7b): an 8-aligned object of its own, here
// `imageSize`, which leaves no code, and a caller with an aligned frame, here RebuildGlyphUvs at the top of this file. KEEP BOTH: the only
// call left in the game, 0x63050, has a plain frame, and an 8-aligned local without the second caller scores 0 in this harness (aligned
// driver) but 49 in the whole-program link (`and esp,-8`; measured with a dead CVec2, m8r). Without the local the push stands one row late
// (6) in all the spellings tried, about 57,000 (docs/research/batches/n10x.md). The loop: a plain `for` over 11 is unrolled (449
// instructions) unless the body has a branch when VC decides about it; the flag tests of CalculateUV are such branches.
// Converts the glyph pixel rectangles (position + size, 128x64 texture) to UVs. One caller (0x63050).
void InitFeGlyphUvs()
{
    // Literals (q24x): folding the load of a named constant already gives its value the constant's address in the whole program; the game
    // reads 128 at another file's constant (0x395BE0) and 64 in D3D's part (0x35BF1C).
    CVec2 imageSize(128.0f, 64.0f);
    for (int i = 0; i < 11; i++) {
        CMenuImageUVs a, b;
        a.CalculateUV(g_feGlyphPosA[i].x, g_feGlyphPosA[i].y, g_feGlyphSizeA[i].x, g_feGlyphSizeA[i].y, imageSize.x, imageSize.y, 0);
        g_feGlyphUvA[i] = a;
        b.CalculateUV(g_feGlyphPosB[i].x, g_feGlyphPosB[i].y, g_feGlyphSizeB[i].x, g_feGlyphSizeB[i].y, imageSize.x, imageSize.y, 0);
        g_feGlyphUvB[i] = b;
    }
}

// FUNCTION: 0x000f2140 ?SetupButton@CFeSpriteDef@@QAEXPBUCVec2@@0H@Z
// History (f38c MATCH: the inverse size and the glyph index are the two members of the callback context at +0x20,
// written through one `CFeButtonCtx *`, scale first; a context local copied whole 67, glyph first 44). Earlier notes: w21c (twins 0xFB810 SetupBar / 0xC7F10: SetupBar stores `*(float *)&m_28 = a` after invSize exactly like ours, so the twin does not show the early store; 8 unchanged); esc601: an EXTRA early `m_28` store through an `int *` slot right after the glyph
// copy (or `int *idSlot = &m_28` before it), with the late plain store kept, puts that early store exactly where the
// game's single store is (4, one extra instruction: not a form to keep); with only the early store in any spelling
// (slot pointer, char* offset, `spr` copy, const-ref glyph) the glyph/temp slots move (44); permuter 540 s mix: 7 only
// via a dead duplicate draw store (rejected); esc573 16 -> 8: invSize stored through a `CVec2 *inv` local; left: the m_28 store,
// game right after the glyph loads, ours after the invSize stores; tried esc573: an int pointer for m_28 (16, 8 with
// inv too), m_28 before the inv store / at the top / between glyph and inv (44-51: slots), after pos (14), a named
// r copied through inv (8); before: esc528 46 -> 16: `m_28 = id` written after the invSize store gives the game's glyph slots ([esp+8]) and temp slots; left: the game schedules the m_28 store right after the two glyph loads, ours between the invSize.x/.y stores; tried esc528: m_28 between glyph and invSize (51), at the end (worse), after pos/colour, invSize per component, inv temp, CVec2(1,1)/glyph (same), glyph decl+assign; esc334 tried glyph copy before the m_28 store (51), copy-construct, a pointer to the table entry, named inv/pos temporaries (46); stack-slot layout only. The game puts the glyph copy at esp+8 and the 1/size temporary at esp+0x10 (the harness swaps them) and computes 1/size.x before loading size.y; convention and stores match; esc46 tried: glyph declared before the m_28 store, glyph = assignment, invSize per component, named inv temp)
// 7 callers (0xD406E ... 0xD45CD).
void CFeSpriteDef::SetupButton(const CVec2 *anchor, const CVec2 *pivot, int id)
{
    CVec2 glyph = g_feButtonSizes[id];
    // The bytes at +0x20 are the draw callback's context (DrawFeButtonSprite reads them as a CFeButtonCtx).
    // matching (f38c): both members written through one context pointer, scale first; the game then schedules
    // the glyph store right after the glyph loads and keeps the copy at [esp+8] (8 -> MATCH)
    CFeButtonCtx *c = (CFeButtonCtx *)&invSize;
    c->scale = CVec2(1.0f / glyph.x, 1.0f / glyph.y);
    c->glyph = id;
    pos = *anchor - *pivot * glyph;
    size = glyph;
    colour = g_feFade.m_white;
    draw = DrawFeButtonSprite;
    RebuildGlyphUvs(false);         // matching (o3x): see the helper
}

// FUNCTION: 0x000f2220 DrawFeButtonSprite
// Draws a button glyph (full rect with UV set B and the faded colour, then the inset rect with UV set A and the raw sprite colour).
void DrawFeButtonSprite(CFeSpriteDef *spr, void *ctxp)
{
    // matching (permuter_near1103b, stack-slot packing; the plain form scored 17): ctxp is cast at every use (the
    // macro; with a `CFeButtonCtx *ctx` local plus the plain sprite reads below the function differs), the sprite
    // goes through the copies s/sA/sB and the second corner is stored through a chain of pointer copies
#define ctx ((CFeButtonCtx *)ctxp)
    CVec4 colour;
    CFeSpriteDef *s = spr;
    colour.v = _mm_mul_ps(g_feFade.m_fade2.v, spr->colour.v);
    // the inset as one expression (with named scaled/diff locals the second corner pair's operands swap)
    CVec2 inset = ((g_feGlyphSizeB[ctx->glyph] - g_feGlyphSizeA[ctx->glyph]) * (s->size * ctx->scale)) * 0.5f;
    CVec2 origin(0.0f, 0.0f);
    Set2DTexture(g_feButtonTexture);
    {
        CVec2 corners[2];
        corners[0] = s->pos;
        {
            CVec2 *c2 = corners;
            CVec2 *c1 = c2;
            {
                CVec2 *c = c1;
                c[1] = s->pos + s->size;
            }
        }
        CFeSpriteDef *sA = s;
        Draw2DRects((const C2DColour *)&colour, &origin, corners, 1, (const CVec2 *)&g_feGlyphUvB[ctx->glyph]);
        CFeSpriteDef *sB = s;
        corners[0] = inset + sB->pos;
        corners[1] = (sA->pos + s->size) - inset;
        Draw2DRects((const C2DColour *)&s->colour, &origin, corners, 1, (const CVec2 *)&g_feGlyphUvA[ctx->glyph]);
    }
#undef ctx
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
// (q31x: from core/vecdata.cpp; made by constructors, so that they lie in the block of the constant vectors as in the game)
CVec2 g_feButtonSizes[11] = {                            // 0x00408BA0
    CVec2(24.0f, 24.0f), CVec2(24.0f, 24.0f), CVec2(30.0f, 24.0f), CVec2(24.0f, 24.0f), CVec2(24.0f, 24.0f), CVec2(18.0f, 18.0f),
    CVec2(24.0f, 24.0f), CVec2(24.0f, 24.0f), CVec2(24.0f, 24.0f), CVec2(24.0f, 24.0f), CVec2(24.0f, 24.0f),
};
CVec2 g_feGlyphSizeA[11] = {                             // 0x00408BF8
    CVec2(28.0f, 28.0f), CVec2(28.0f, 28.0f), CVec2(43.0f, 31.0f), CVec2(28.0f, 28.0f), CVec2(28.0f, 28.0f), CVec2(28.0f, 28.0f),
    CVec2(28.0f, 28.0f), CVec2(28.0f, 28.0f), CVec2(28.0f, 28.0f), CVec2(28.0f, 28.0f), CVec2(28.0f, 28.0f),
};
CVec2 g_feGlyphPosA[11] = {                              // 0x00408C50
    CVec2(1.0f, 1.0f), CVec2(31.0f, 1.0f), CVec2(83.0f, 31.0f), CVec2(61.0f, 1.0f), CVec2(91.0f, 1.0f), CVec2(1.0f, 33.0f),
    CVec2(61.0f, 1.0f), CVec2(61.0f, 1.0f), CVec2(91.0f, 1.0f), CVec2(91.0f, 1.0f), CVec2(61.0f, 1.0f),
};
CVec2 g_feGlyphSizeB[11] = {                             // 0x00408CA8
    CVec2(28.0f, 28.0f), CVec2(28.0f, 28.0f), CVec2(43.0f, 31.0f), CVec2(28.0f, 28.0f), CVec2(28.0f, 28.0f), CVec2(28.0f, 28.0f),
    CVec2(28.0f, 28.0f), CVec2(28.0f, 28.0f), CVec2(28.0f, 28.0f), CVec2(28.0f, 28.0f), CVec2(28.0f, 28.0f),
};
CVec2 g_feGlyphPosB[11] = {                              // 0x00408D00
    CVec2(1.0f, 1.0f), CVec2(31.0f, 1.0f), CVec2(83.0f, 31.0f), CVec2(61.0f, 1.0f), CVec2(91.0f, 1.0f), CVec2(1.0f, 33.0f),
    CVec2(61.0f, 1.0f), CVec2(61.0f, 1.0f), CVec2(91.0f, 1.0f), CVec2(91.0f, 1.0f), CVec2(61.0f, 1.0f),
};
CFeUvRect g_feGlyphUvB[11];                              // 0x00572218 (q33x: these two from core/zerodata.cpp)
CFeUvRect g_feGlyphUvA[11];                              // 0x005722D8
// ==== end of data ====
