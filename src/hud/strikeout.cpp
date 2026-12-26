// In-race award widget (V079, vtable 0x3AB38C; config/tu_split.csv tu 105, 0x54610-0x57040).
// Only the small members are decompiled so far; the 0x54700 refresh and the rest of the TU are not.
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
#include "core/consts/oldnames.h"
#include <xmmintrin.h>
#include "hud/strikeout.h"
#include "game/raceobj.h"
#include "game/racers.h"
#include "core/conv.h"
#include "frontend/feicons.h"
#include "frontend/fesprite.h"
#include "cg1/twod.h"
#include "cg1/twodtext.h"   // esc176: DrawRectsRef / Vec2 (StrikeScoreDraw's ring draws)
#include "core/maths.h"
#include "hud/barwidget.h"
#include "cg1/fenode.h"
#include "hud/hudwidget.h"
#include "track/texdict.h"
#include "audio/sfxplayer.h"
#include "core/textbank.h"
#include "hud/timerwidget.h"
#include "hud/awardswidget.h"
#include "core/rdataconst.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order (row 112 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krTitleTextHeight    = 44.0f;
const float krScoreTextHeight    = 32.0f;
const float krPipSize            = 72.0f;
const float krScoreTextGap       = 12.0f;
const float krPlateGrowTime      = 1.5f;
const float krSpinFadeTime       = 0.2f;
const float krSpinRiseTime       = 0.25f;
const float krSpiralTime         = 0.7f;
const float krSpiralTurnsX       = 8.5f;                                // 17 pi / 2 pi: see kSpinAngleX
const float krSpiralTurnsY       = 9.5f;                                // 19 pi / 2 pi: see kSpinAngleY
const float krSpiralRadius       = 10.0f;                               // 10 / 0.7: see kSpinSpiralRate
const float krSpinScoreStart     = 0.5f;
const float krSpinScoreFadeTime  = 0.25f;
const float krSpinShortHoldTime  = 0.125f;
const float krSpinLongHoldTime   = 2.0f;
const float krScoreShrinkStart   = 0.25f;
const float krScoreShrinkTime    = 0.25f;
const float krSquashFlashTime    = 0.06f;
const float krSquashStretchTime  = 0.2f;
const float krSquashWidthStart   = 2.4f;                                // the width factor falls from 2.4 to 0.4: (d - start) * (2.4 - 1) / 0.06, then rem * 2 / time + 0.4
const float krSquashWidthEnd     = 0.4f;
const float krSquashHeightEnd    = 0.1f;
const float krSquashTime         = 0.25f;
const float krPopOvershoot       = 1.25f;
const float krSlideFrontFadeTime = 0.05f;                               // 1 / 20
const float krSlideFrontGrowTime = 0.75f;
const float krSlideBackFadeTime  = 0.33f;
const float krSlideBackScale     = 1.5f;
const float krSlideShortHoldTime = 1.0f;
const float krSlideLongHoldTime  = 2.25f;
const float krFadeOutBackStart   = 0.25f;
const float krFadeOutBackTime    = 0.4f;                                // 0.65 - 0.25
const float krFadeOutTime        = 1.0f;
const float krFadeOutEnd         = 0.0f;

struct StrikeAwardDef
{
    int          a;                     // +0x00 passed to the title text
    int          stages;                // +0x04 0 = no stages, 1 = spin in, 2 = slide in
    int          type;                  // +0x08 0x11 = no pip; 2 = bursts out
    unsigned char flags;                // +0x0C (+0x0D..0x0F pad) bit0 top-left anchored, bit1/2 offset style, bit3 long
};
extern const StrikeAwardDef g_strikeAwardDefs[17] = {      // 0x003895E8
    { 1, 1, 0, 0 }, { 4, 2, 1, 2 }, { 1, 1, 2, 6 }, { 1, 1, 4, 0 }, { 2, 1, 5, 0 }, { 3, 1, 6, 0 }, { 1, 1, 3, 13 },
    { 4, 2, 1, 13 }, { 1, 1, 0, 0 }, { 1, 1, 8, 0 }, { 1, 1, 9, 0 }, { 1, 1, 10, 0 }, { 1, 1, 11, 0 }, { 1, 1, 12, 0 },
    { 1, 1, 13, 0 }, { 4, 1, 14, 0 }, { 5, 1, 15, 0 },
};

const float krDigitRingShare = 2.0f / krScoreTextHeight;                // 0x0054FB64 0.0625
const float krSpinAngle = krTwoPi * 0.6f;                               // 0x0054FB74 3.76991 1.2 pi
const float krIconPipPeriod = krSpiralTime * 0.75f;                     // 0x0054FB8C 0.525
const float krIconSpiralTime = krPlateGrowTime;                         // 0x0054FB90 1.5
const float krScoreOutEnd = krScoreShrinkStart;                         // 0x0054FB4C 0.25
const float krSquashFrom = krScoreShrinkStart + krScoreShrinkTime;      // 0x0054FB80 0.5
const float krBurstTotal = krSquashFrom + krSquashTime;                 // 0x0054FB84 0.75
const float krPopInEnd = krSlideBackFadeTime * 0.7f;                    // 0x0054FB48 0.231
const float krPlateEnd = krSlideFrontGrowTime;                          // 0x0054FB50 0.75

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants112(float r) { return r * krSpiralTurnsX + r * krSpiralTurnsY + r * krSpiralRadius + r * krSpinScoreFadeTime + r * krScoreShrinkStart + r * krScoreShrinkTime + r * krSquashWidthStart + r * krPopOvershoot + r * krSlideFrontFadeTime + r * krSlideFrontGrowTime + r * krSlideBackScale + r * krFadeOutBackTime + r * krFadeOutTime + r * krFadeOutEnd + r * krTwoPi; }

// TU-local constants (the 9 TU-local .CRT$XCU initialisers 0x267540+, after the H1-H5 blocks); the names carry the
// last digits of the .bss address 0x54fbXX.

// The game's function-local `static float` initialised from a compile-time constant still gets a one-time
// guard; an identity inline reproduces that (as gamemodes_007.cpp does).
static inline float StaticInit(float v) { return v; }
void StrikePipDrawNear(CHudSprite *spr, void *vctx);
void StrikePipDrawFar(CHudSprite *spr, void *vctx);

// FUNCTION: 0x00054cb0 ?Setup@CStrikePip@@QAEXPBUCVec2@@HH_N@Z
void CStrikePip::Setup(const CVec2 *origin, int n, int a, bool b)
{
    CVec2 box(krPipSize, krPipSize);
    m_20 = a;
    m_24 = 0.0f;
    count = n;
    flag = b;
    HudDrawFn fn = n > 0 ? StrikePipDrawNear : StrikePipDrawFar;
    CVec4 white;
    white.x = 1.0f;
    white.y = 1.0f;
    white.z = 1.0f;
    white.w = 1.0f;
    CVec2 half(36.0f, 36.0f);
    CVec2 h2 = half;
    pos = *origin - h2;
    size = box;
    colour = white;
    draw = fn;
}

// m20r: named constants, not literals: they move the symbols of the pool constants and with them the order of the reloads
// behind the trail's second draw. m31w: every literal of the function has a name (13). Whole-program link: 12 to 18 names 0,
// 10 or 11 names 3, fewer 8; the harness agrees since its literal pool is filled as in the link (common/litpool.h).
static const float kPipFull = 1.0f;
static const float kPipZero = 0.0f;
static const float kPipLife = 1.5f;
static const float kPipTrailEnd = 0.8f;             // also the fade from one copy to the next
static const float kPipHalf = 0.5f;
static const float kPipTrailAlpha = 0.6f;
static const float kPipCopies = 7.0f;
static const float kPipBothSides = 2.0f;
static const float kPipSideA = 3.125f;
static const float kPipSideB = 6.25f;
static const float kPipPopRate = 1.6f;              // m31w: how fast the shrink-back's factor falls
static const float kPipPopScale = 3.0f;             // m31w: size factor the shrink-back starts from
static const float kPipIconTime = 0.95f;            // m31w: from here on the finishing icon is drawn

// FUNCTION: 0x00054d90 (m31w: 0 in the whole-program link too, all 13 constants named. m20r 8 -> 0, constants named. m18r 8 unchanged, 24 forms: reload order after the calls (game u, alpha, t, 0; ours 0, t, u, alpha) the same with
// real earlier definitions, references, structs, inline arguments and the other link order; m9h 8 unchanged, 15 forms 8-110 (equal-arm float stores). m8h 8 unchanged, 12 forms: values through `* one` / `+ zero` locals 8-122, the reload order never moves. m3c 8 unchanged, 17 forms: equal arms on u / alpha 8, the two steps inside the arms 47-80, 0.8f as g_k3A5600 35. h2k 29 -> 8: the trail's fading alpha and the shrink-back's factor are ONE local (`alpha`: the game's
// `movss xmm4,[col.w]; mulss xmm4,alpha`) and the two size factors are written in the products (permuter's merge_locals;
// the merge with q/p named: 37). Left: only the reload order after the trail's second draw (game u, alpha, t, zero;
// ours zero, t, u, alpha); no gain: declaration orders of t/u/alpha, both conditions swapped or nested (35), do-while,
// the increments in the for header or as +=/*=, xa reused for xb, t exposed (95). f10b 85 -> 29: t computed after the uv/corner set-up (85 -> 67 with p declared
// after corners[0]), the shrunk corners as `spr->size * q` / `spr->size * p` through CVec2::operator* (45), and the
// trail block in the order u, col, w, origin.y (29). Left: `col.w * k` (the game loads col.w into XMM4, then
// `mulss xmm4,k`; ours `mulss k,[col.w]`; `*=`, `k * col.w` and the store before m change nothing / 80) and the
// reload order after the trail's second draw (game u, w, t, zero; ours zero, t, u, w). f16b (29, no change): an
// `alpha = col.w` local read at the top of the `t < 1` block (same code); read after q with `alpha *= k`: 56.
// esc384 103 -> 85: one expression `sideA * 2.0f * u * size.x` is reassociated by
// our compiler (size.x * sideA * u * 2); three statements keep the game's left-to-right chain; tried for the rest:
// m = k*k*2 in 2/3 statements or via kk (85/112), col.w after the corners (86), k in two statements (85);
// 2 statements for x 126/130, 4 statements 112, `2.0f * sideA` 103, `(u * size.x)` 111. Older: all instructions and constants match in order; remaining diff is scheduling: the game evaluates `lea eax,corners` before `lea ecx,colour` (ours the reverse, as in 0x55150), loads sideA before the *2.0 chain (ours size.x first: reassociated), and stores t after the uv zeros; tried: float loop counter, component uv/corner stores, (1.5/k)*time, ka/kb locals, u/w/col declaration orders)
// Draw callback of a marker with count == 0 (ctx = the sprite's +0x20 block): a ghost trail of seven fading
// copies, the marker itself, a shrink-back and, once finished, the "HUD_Strikeout" icon.
void StrikePipDrawFar(CHudSprite *spr, void *vctx)
{
    static float sideA = StaticInit(-kPipSideA);
    static float sideB = StaticInit(kPipSideB);
    CStrikePipCtx *ctx = (CStrikePipCtx *)vctx;
    Set2DTexture(ctx->tex);
    CVec2 uv[2];
    uv[1].x = kPipFull;
    uv[1].y = kPipFull;
    CVec2 corners[2];
    corners[0].x = kPipZero;
    corners[0].y = kPipZero;
    corners[1] = spr->size;
    uv[0].x = kPipZero;
    uv[0].y = kPipZero;
    float t = (kPipLife / krIconPipPeriod) * ctx->time;
    CVec4 col;
    float alpha;
    if (t < kPipTrailEnd) {
        float u = kPipHalf - t;
        col = spr->colour;
        alpha = spr->colour.w * kPipTrailAlpha;
        CVec2 origin;
        origin.y = spr->pos.y;
        for (int i = 0; i < kPipCopies; i++) {
            if (u <= kPipHalf && u > kPipZero) {
                col.w = alpha;
                float xa = sideA * kPipBothSides;
                xa = xa * u;
                origin.x = xa * spr->size.x + spr->pos.x;
                Draw2DRects((const C2DColour *)&col, &origin, corners, 1, uv);
                float xb = sideB * kPipBothSides;
                xb = xb * u;
                origin.x = xb * spr->size.x + spr->pos.x;
                Draw2DRects((const C2DColour *)&col, &origin, corners, 1, uv);
            }
            u = u + g_k3A69BC;
            alpha = alpha * kPipTrailEnd;
        }
    }
    if (t >= kPipHalf) {
        col = spr->colour;
        Draw2DRects((const C2DColour *)&col, &spr->pos, corners, 1, uv);
        if (t < kPipFull) {
            alpha = kPipTrailEnd - (t - kPipHalf) * kPipPopRate;
            float m = kPipPopScale - alpha * alpha * kPipBothSides;
            col.w = col.w * alpha;
            corners[0] = spr->size * ((kPipFull - m) * kPipHalf);
            corners[1] = spr->size * ((m + kPipFull) * kPipHalf);
            Draw2DRects((const C2DColour *)&col, &spr->pos, corners, 1, uv);
        }
    }
    if (ctx->flag && t >= kPipIconTime) {
        Set2DTexture(g_hudTextures->Find("HUD_Strikeout"));
        col = spr->colour;
        Draw2DRects((const C2DColour *)&col, &spr->pos, corners, 1, uv);
    }
}

// FUNCTION: 0x00055150 (m13r 24 -> 0: h written out as CVec2(size.x * 0.5f, size.y * 0.5f) puts the reload of hx behind the literals; n read volatile behind the first zeros. Before: m12r unchanged, 24 forms: n read later 24-158, a block border anywhere 18-85;m9r unchanged, 22 forms on m10h's volatile n (14 where n is declared, 8 at its best place): equal arms, `* one`, a second variable or a volatile read for hx never move its reload behind 0.5 and 0; m10h 67 -> 24, 60 forms: `(h.x * one) * Cos(a)` loads h.x first, which also puts scale in XMM1.
// With n read volatile right before `corners[0].x = 0` (not kept) it is 8, all 157 instructions right: only the reloads after the
// draw call stand in another order (game 0.5, 0, hx; ours hx, 0.5, 0). hx through `* one` 8-117, borders 8-12, hx behind the vectors
// 72, fewer or more vectors 8. History: m8h 67 unchanged, 36 forms on m1c's 41: `* one` on every operand of scale, h and f, scale formed before or
// around the alpha, borders: 41 or worse. m5c 67 unchanged, 23 forms: on m1c's 41, equal arms or volatile reads on scale, h.x and the cosine all
// stay 41; what is left is one choice, `scale` formed in XMM1 (ours XMM0) before f * 6. m3c 67 unchanged, 38 more forms on m1c's 41 (the volatile read must be the one into n; in the product 101):
// scale's constant loaded first through a local, helpers, volatile, equal arms, one-pass loops all 41 or worse. m1c 67 unchanged, ~50 forms: a volatile store of `h.x * Cos(a)` into h.x gives 49, with a volatile read of ctx->count 41; not kept (volatile without a match), pointer / helper / CVec2 temporary forms of the same store 67. i2d 67 unchanged, 20 forms of h, the colour and the corners (83 at best). h15d 67 unchanged, 29 hand forms + 313 climbed (h.x / scale / cosine forms, the count read elsewhere). h13d 79 -> 67: both corner / uv pairs are set before the half size (~750 more forms of the
// set-up order, the running values, scale, cosine and negation climbed: 67 at best). h2k 147 -> 79: `origin` is ONE vector declared before the loop (pos + half) whose x is the running x (128: the game's x slot is the origin the draw call takes), and the scalar hx is computed before the vectors (79); every stack slot now agrees. Left: the game converts ctx->count from memory (ours from EBX), stores hx/origin.y after the zeros, forms scale in XMM1 (ours XMM0) and does `mulss h.x, cos` then falls through to a re-read of h.x (ours loads the cosine first and jumps over the reload). No gain (about 190 variants): scale/cosine/phase named or merged, h.x * cos orders, one half vector for both, count named or read again, for loop 193, `h = h * scale` 171; permuter 600 s: 55 only by dropping the cosine product (wrong code, not applied). w26a 173 -> 147:`corners[1] = spr->size` and `int n = ctx->count` are the first statements (the game loads size.x/size.y and the count into EAX/ECX/EBX before the xorps; 173 -> 163 -> 147); left: the loop keeps x in XMM6 (movaps) and spills it after the comiss, the game stores x at once and uses no XMM6; the temporaries' slots (game 0x38/0x3c, ours 0x28/0x2c); esc428 269 -> 168: the pip loop is a do-while (the game has no zero-trip test: `jmp` into the body, `dec ebx; jne` at the bottom), uv/corners are hoisted and written element by element like StrikePipDrawFar's (uv[1] = 1 first, corners[1] = spr->size, zeros after; the loop overwrites corners), half.x is a scalar `spr->size.x * 0.5f` (the game keeps it in XMM1, separate from the CVec2 half), x from `(float)ctx->count` before n. Left: the CVec2 temporaries' copy chain for half/centre (ours 11 more insns) and the slot layout. Older: ~159 diff lines: the guard/static, texture bind and call set-up shapes are right, but the game keeps the loop count in EBX and 0.5/0.0 in XMM3/XMM4 across the draw call while ours allocates differently, and it stores corners[0]/uv zero late; tried: corners hoisted vs in-loop, CVec4 copy-init vs assign, uv store order)
// Draw callback of a marker with count > 0 (ctx = the sprite's +0x20 block): `count` pips in a row, each
// one a textured square that pops in (grows and wobbles) in turn as the timer passes its own phase.
void StrikePipDrawNear(CHudSprite *spr, void *vctx)
{
    static float step = StaticInit(0.1875f);
    CStrikePipCtx *ctx = (CStrikePipCtx *)vctx;
    Set2DTexture(ctx->tex);
    CVec2 corners[2];
    CVec2 uv[2];
    corners[1] = spr->size;
    uv[1].x = 1.0f;
    uv[1].y = 1.0f;
    corners[0].x = 0.0f;
    corners[0].y = 0.0f;
    int n = *(MATCH_VOLATILE int *)&ctx->count;     // the game reads the count from memory again below (m1c, m13r)
    uv[0].x = 0.0f;
    uv[0].y = 0.0f;
    float one = 1.0f;
    float hx = spr->size.x * 0.5f;
    CVec2 half = spr->size * 0.5f;
    CVec2 origin = spr->pos + half;
    origin.x = (float)ctx->count * hx + origin.x;
    float f = ctx->time - (float)n * step;
    do {
        origin.x -= hx;
        f = step + f;
        if (f > 0.0f) {
            CVec4 col;
            col = spr->colour;
            // written out, not `spr->size * 0.5f`: h.x and hx are then one expression to the compiler, which
            // reloads hx after the literals behind the draw call, as the game does (m13r)
            CVec2 h;
            h = CVec2(spr->size.x * 0.5f, spr->size.y * 0.5f);
            if (f < 0.25f) {
                col.w = f * 4.0f;
                float scale = g_k3A2D50 - f * 6.0f;
                h.x = h.x * scale;
                h.y = h.y * scale;
                float a = 0.25f - f;
                a = a * a * 100.530968f;    // 32pi (0x42C90FDB at 0x3B1FD4; esc208: was 100.53096f)
                h.x = (h.x * one) * Cos(a);     // h.x as the left factor (m10h)
            }
            corners[0] = CVec2(0.0f - h.x, 0.0f - h.y);
            corners[1] = h;
            Draw2DRects((const C2DColour *)&col, &origin, corners, 1, uv);
        }
    } while (--n);
}

// One award icon's definition (0x3895E8, 17 entries of 0x10 bytes, indexed by the animation mode).
// (StrikeAwardDef and its table stand with the file's constants above.)
extern int            g_strikePipLayers[];     // 0x004608F0 (indexed by type)

// The score text's draw context (the sprite's +0x20 block; +0x2C/+0x30 are CStrikeText's timer and scale).
struct CStrikeFontView { int m_00; C2DTexture *texture; };   // the front of a CFont (render/eatrax.h)
struct CStrikeTextCtx
{
    CStrikeFontView *font;              // +0x00
    const unsigned short *text;         // +0x04
    float  invWidth;                    // +0x08
    float  timer;                       // +0x0C
    float  scale;                       // +0x10
};

// FUNCTION: 0x00055400 ?StrikeScoreDraw@@YAXPAUCHudSprite@@PAX@Z
// esc676 (14 -> MATCH). Harness: the real render2d_006.cpp Draw2DRects / Flush2D / Set2DMode (strikeout.r2d6.cpp)
// 14 -> 7. `tex` declared after col.w (29 against the old stand-ins) 7 -> 1. Third ring `off.x = 0.0f - off.x`
// instead of `off.x = nx` 1 -> 0: a copy from a named local is copy-propagated (the later `0.0f - off.x` read nx's
// home [esp+0x18]); the repeated expression is CSE'd for the store only and the later read stays on off.x
// ([esp+0x68], 0x55542). Without effect at 1: neg.x/neg.y + CVec2(neg) for the fourth ring, off.x through a
// `const CVec2 *`, `0.0f - off.y` for ny; `off.x = neg.x` 111.
// History (when NONMATCHING, esc579: 14 kept: 8 operand orders/locals for the k products (k, inv, kx locals, field stores, y first) 14; tex declared after col / Set2DTexture(ctx->font->texture) 29; permuter 392 variants 14; esc251: 1021 -> 14 with decompdecomp's body: the corner loop scales TWO corners per rect (the game's 4x-unrolled 8-corner loop; ours scaled only n), the tex local, size.x * (k * inv), the (-x,-y) offset written field by field into a CVec2 passed as a copy; left: k/product XMM pair swapped (game k = XMM1) and one store scheduled earlier. Older: esc176: the two ring offsets as Vec2(...) reference temporaries through cg1/twodtext.h's DrawRectsRef (the game copies them through a temp into one slot, [esp+0x58]): 1030 -> 1021, the ring-draw blocks 0x554BE-0x55586 now nearly equal; the bulk of the score is the scale-about-centre corner loop (game 258 insns at 0x55650, ours a 128-insn loop) and the frame (0x74 vs 0x54); earlier notes: semantics follow the Ghidra pseudo-C (5 draws, scale about centre, additive pass) and the frame/prologue/ctx-spr homes are close, but the game frame is 0x74 (ours 0x54-0x44): its CVec2 operator temporaries for the offset/negation chain and the corner loop occupy more slots, ESI/EDI are swapped (game ESI=ctx, EDI=spr) and the first offset is (inv*K)*size.x where ours reassociates to (inv*size.x)*K; tried: CVec4 col zero via _mm_setzero_ps vs scalars, operator- negation vs float locals, index vs pointer loop, stepwise d=*p-c, ctx-first declaration)
// Draw callback of the score text (cdecl): the digits are drawn four times offset to the corners (black, the
// outline), once in the sprite colour, then scaled about their centre and drawn again in additive mode.
void StrikeScoreDraw(CHudSprite *vspr, void *vctx)
{
    CFeSpriteDef *spr = (CFeSpriteDef *)vspr;
    CStrikeTextCtx *ctx = (CStrikeTextCtx *)vctx;
    int n = FeTextRectsB(spr, (CFeTextCtx *)ctx);
    if (!n)
        return;
    CVec4 col(_mm_setzero_ps());
    col.w = spr->colour.w;
    C2DTexture *tex = ctx->font->texture;
    Set2DTexture(tex);
    CVec2 off(spr->size.x * (krDigitRingShare * ctx->invWidth), spr->size.y * krDigitRingShare);
    Draw2DRects((const C2DColour *)&col, &off, g_2dCorners, n, g_2dUVs);
    CVec2 neg;
    float nx = 0.0f - off.x;
    neg.x = nx;
    float ny = 0.0f - off.y;
    neg.y = ny;
    DrawRectsRef(&col, CVec2(neg), n);
    off.x = 0.0f - off.x;
    Draw2DRects((const C2DColour *)&col, &off, g_2dCorners, n, g_2dUVs);
    DrawRectsRef(&col, Vec2(0.0f - off.x, 0.0f - off.y), n);
    off.x = 0.0f;
    off.y = 0.0f;
    Draw2DRects((const C2DColour *)&spr->colour, &off, g_2dCorners, n, g_2dUVs);
    CVec2 *p = g_2dCorners;
    CVec2 centre = spr->pos + spr->size * 0.5f;
    for (int i = 0; i < n; i++) {       // two corners per rect (the game unrolls it 4x: 8 corners per pass)
        *p = (*p - centre) * ctx->scale + centre;
        p++;
        *p = (*p - centre) * ctx->scale + centre;
        p++;
    }
    col.x = 1.0f;
    col.y = 1.0f;
    col.z = 1.0f;
    col.w = ctx->timer * col.w;
    Set2DMode(1);
    Draw2DRects((const C2DColour *)&col, &off, g_2dCorners, n, g_2dUVs);
    Set2DMode(0);
}
bool StrikeIconRunning(CB3HUDPrimaryMessageHandler *icon);
bool StrikeIconFadeOut(CB3HUDPrimaryMessageHandler *icon);

// FUNCTION: 0x00055c90 ?StrikeIconStart@@YGXHPAUCB3HUDPrimaryMessageHandler@@PBUCVec2@@PAUCHudSprite@@PBGHH_N44@Z
// esc667 (35 -> MATCH): the title pivot and maxWidth live in an inner block that ends after SetPromptText, and the
// pip's origin is its own local declared in the pip block: an address-taken local only gives its stack slot to
// later temporaries when its SCOPE has ended (the game reuses the pivot's slot [esp+0x38] for every later CVec2
// operator result). One function-scope `p` for both: 35 (30 stack-slot rows); the org local without the block: 46;
// `CVec2 org; org = ..` (declaration split from the assignment): 9.
void __stdcall StrikeIconStart(int mode, CB3HUDPrimaryMessageHandler *icon, const CVec2 *pos, CHudSprite *root,
                               const unsigned short *text, int slot, int extra, bool flagB, bool zero, bool flagA)
{
    CVec4 colour;
    colour.x = 1.0f;
    colour.y = 1.0f;
    colour.z = 1.0f;
    colour.w = 1.0f;
    icon->Free();
    wchar_t *title = (wchar_t *)&icon->pad03C;
    FormatTitleText(title, (const wchar_t *)text, 0x80, true);
    const StrikeAwardDef *def = &g_strikeAwardDefs[mode];
    int pipLayer = (def->type == 0x11) ? 0 : g_strikePipLayers[def->type];
    CVec2 scale;
    float off;
    {   // the title's block: its pivot's slot is reused by the operator results below (esc667)
    float maxWidth;
    CVec2 p;
    if (flagA) {
        p.x = 0.0f;
        p.y = 0.0f;
        maxWidth = 272.0f;
    } else if ((def->flags & 1) && !flagB) {
        p.x = 0.0f;
        p.y = 0.0f;
        maxWidth = 272.0f;
    } else {
        p.x = 0.5f;
        p.y = 0.0f;
        maxWidth = (g_hudManager.layoutMode == 2 && g_graphicsManager.m_hudWideBar) ? 256.0f : 512.0f;
    }
    switch (def->flags & 6) {
    case 0:
        scale.x = -0.5f;
        scale.y = 0.0f;
        off = -18.0f;
        break;
    case 2:
        scale.x = 0.5f;
        scale.y = 0.0f;
        off = 18.0f;
        break;
    case 4:
        scale.x = -0.6f;
        scale.y = 0.25f;
        off = 0.0f;
        break;
    case 6:
        scale.x = -0.5f;
        scale.y = 0.0f;
        off = 18.0f;
        break;
    }
    CHudSprite *spr = (CHudSprite *)icon->dict->Alloc((int)root, icon->layerA);
    icon->tex0 = spr;
    spr->SetPromptText(g_graphicsManager.m_font, pos, &p, &colour, def->a, 2, def->stages, krTitleTextHeight, title, 0, maxWidth);
    }
    CHudSprite *t0 = (CHudSprite *)icon->tex0;
    icon->width = t0->size.x;
    icon->height = t0->size.y;
    icon->base = t0->pos + *(CVec2 *)&icon->width * 0.5f;
    if (pipLayer) {
        CVec2 o = *(CVec2 *)&icon->width * scale;
        CVec2 org = o + icon->base;
        org.x = org.x + off;
        CStrikePip *pip = (CStrikePip *)icon->dict->Alloc((int)root, icon->layerB);
        icon->tex2 = pip;
        pip->Setup(&org, extra, pipLayer, zero);
        CHudSprite *t2 = (CHudSprite *)icon->tex2;
        icon->extent = t2->size;
        CVec2 h2 = icon->extent * 0.5f;
        icon->center = t2->pos + h2;
    }
    switch (def->stages) {
    case 0:
        icon->stage[0] = 0;
        icon->stage[1] = 0;
        icon->stage[2] = 0;
        icon->state = 3;
        break;
    case 1:
        icon->stage[0] = StrikeIconSpinIn;
        icon->stage[1] = StrikeIconRunning;
        if (def->type == 2)
            icon->stage[2] = StrikeIconBurstOut;
        else
            icon->stage[2] = StrikeIconHold;
        if (def->flags & 8)
            icon->duration = krIconSpiralTime + krSpinLongHoldTime;
        else
            icon->duration = krIconSpiralTime + krSpinShortHoldTime;
        icon->state = 0;
        break;
    case 2:
        icon->stage[0] = StrikeIconSlideIn;
        icon->stage[1] = StrikeIconRunning;
        icon->stage[2] = StrikeIconFadeOut;
        if (def->flags & 8)
            icon->duration = krPlateEnd + krSlideLongHoldTime;
        else
            icon->duration = krPlateEnd + krSlideShortHoldTime;
        icon->state = 0;
        break;
    }
    icon->time = 0.0f;
    icon->score = slot;
}

// FUNCTION: 0x00056120 ?Advance@CB3HUDPrimaryMessageHandler@@QAEXM@Z
void CB3HUDPrimaryMessageHandler::Advance(float dt)
{
    if (state == 3)
        return;
    time = dt + time;
    switch (state) {
    case 0:
        if (stage[0](this))
            return;
        state = 1;
    case 1:
        if (stage[1](this))
            return;
        state = 2;
    case 2:
        if (stage[2](this))
            return;
        state = 3;
        Free();
    }
}

// FUNCTION: 0x000561a0 ?Free@CB3HUDPrimaryMessageHandler@@QAEXXZ
void CB3HUDPrimaryMessageHandler::Free()
{
    if (tex0) {
        dict->Free(layerA, tex0);
        tex0 = 0;
    }
    if (tex1) {
        dict->Free(layerA, tex1);
        tex1 = 0;
    }
    if (tex2) {
        dict->Free(layerB, tex2);
        tex2 = 0;
    }
    state = 3;
}

// FUNCTION: 0x00056200 ?CreateScoreObject@CB3HUDPrimaryMessageHandler@@QAEXH@Z (esc674 MATCH 18 -> 0, harness only: the real SetupFontText 0x1C1B20 + HudFontTextWidth + Alloc 0x1C6850 bodies in harness/hud/strikeout.font.cpp instead of the driver's models (the real Alloc alone: still 18); history: esc257: &g_font in a driver escape array (ddc's context; the font is loaded elsewhere) moved the g_font load to the game's place, 32 -> 18 (= ddc); left: tex0/base.y load order and the anchor.y store. Before: scheduling only: game loads tex0 before base.y and stores anchor.y after the addss, and loads g_font after the tex1 store; parent local declared after the anchor copy took 34 -> 32; tried: parent inline in the Alloc call 45, front local before anchor 32, split anchor.x/.y copy 69, parent before anchor 34; suspect: SetupFontText stand-in/arg scheduling; esc291 (18 unchanged): `CVec2 anchor(base)`, `anchor = base` after the declaration, a tex0 pointer local, `anchor.x +=` twice, and the real CFeTexDict::Alloc body (free-list writes) in the driver instead of the pure leaf stand-in: all 18; esc667: the anchor copy split into member statements around the parent load / the += (x, parent, +=, y 60; x, parent, y, += 69; x, +=, parent, y 54; x, +=, y, parent 60; parent, x, +=, y 49; x, y, parent, += 70; `CVec2 anchor(base.x, base.y)` 70): the struct copy is right, only its y half is scheduled late; permuter 420 s 18 -> 17 (a flagged form, not applied); best score 18)
void CB3HUDPrimaryMessageHandler::CreateScoreObject(int score)
{
    CONV_STACK_THIS();
    wchar_t *out = text;
    int      div = 10;
    if (score >= div) {
        do
            div = div * 10;
        while (div <= score);
    }
    do {
        div = div / 10;
        int digit = score / div;
        *out++ = (wchar_t)(L'0' + digit);
        score -= digit * div;
    } while (div > 1);
    *out = 0;
    CVec2 anchor = base;
    int parent = (int)((CHudSprite *)tex0)->parent;
    anchor.x = width * 0.5f + anchor.x + krScoreTextGap;
    CHudSprite *spr = (CHudSprite *)dict->Alloc(parent, layerA);
    tex1 = spr;
    CVec2 pivot(0.0f, 0.5f);
    // 0x1C1B20: the 2D library's SetupFontText (the same sprite type as CHudSprite).
    ((CFeSpriteDef *)spr)->SetupFontText(krScoreTextHeight, g_graphicsManager.m_font, &anchor, &pivot, &g_hudManager.textColour, (const unsigned short *)text, (PFN_FeSpriteDraw)StrikeScoreDraw);
    CStrikeText *t = (CStrikeText *)spr;
    t->timer = 0.0f;
    t->scale = 1.0f;
}

CVec4 SinCosVec2(float a, float b);     // 0x000486E0 (src/render/C_vt_003AB368.cpp)

static const float kSpinRiseRate = 4.0f;            // 1 / 0.25
static const float kSpinFull = 1.0f;
static const float kSpinFadeRate = 5.0f;            // 1 / 0.2
static const float kSpinPlateRate = 0.6666667f;     // 1 / 1.5
static const float kSpinSpiralRate = 14.285714f;    // 10 / 0.7
static const float kSpinAngleX = 53.4070778f;       // 17 pi (0x3B20E0; esc208)
static const float kSpinAngleY = 59.6902618f;       // 19 pi (0x3B20E4)
static const float kSpinScoreEnd = 0.75f;

// FUNCTION: 0x00056300 ?StrikeIconSpinIn@@YA_NPAUCB3HUDPrimaryMessageHandler@@@Z (m20r 6 -> 0: the constants are named `static const float`s, see below. Before that: m18r unchanged, 31 forms: reload order game 0.5, t, 1.0, ours t, 0.5, 1.0 in all of them; m15r unchanged, 13 forms: t read again through volatile at the arm's end, after k or in a local, with and without equal arms 16-81; m9r unchanged, 21 forms: with 0.5f in a real local (volatile read of a pool object, 22) the reloads come in the game's order half, t, 1.0f, but the local then has a slot of its own; read from an opaque const object 0.5f is reloaded last (t, 1.0f, 0.5f: 7). A local that VC knows to be 0.5f (equal arms, if / else, steps, static const array) is folded: 6; m10h 6 unchanged, 9 forms: the ramp, the test or the half through inline helpers, a second t, 0.5f named 6; the whole score block as a helper 56. m9h 6 unchanged, 14 forms: equal-arm compound floats 6-87, the reload order never moves. m8h 6 unchanged, 10 forms: t through `* one` / `+ zero` 40-66. Only the order of the 0.5f / t reloads after SinCosVec2 is swapped (game xmm6=0.5 first, then xmm5=t); fixed: tex0 local after the rise if, rise as two statements; tried: 0.5f<t, k before the call, split f, half local, reload t in score block 67; esc223: icon->time at every use 93, named half / k folded / nested score if 6; SinCosVec2 stand-in without XmmBusy8 69, g_fp 45, asm subset clobber 108; suspect: rematerialisation order after the call; esc322 class: reload order of three values live across SinCosVec2 (the real 0x486E0 body is a leaf using XMM0 only, yet the game reloads XMM5-7: the game's caller treats it as clobbering all XMM, as XmmBusy8 does); esc563 (6 each): k before the call with `0.5f < t`, k folded into `sc * (..)`, extra parentheses on the t - 0.5 and icon->time reads; `d = t - 0.5f` shared by the test and f 51; 500 s permuter --gen mix 6; esc658: no new source form tried (read only): the three reloads are compensation code at the end of the call block for values the other path keeps (t XMM5 from entry, 1.0 XMM7 from the fade test, 0.5 XMM6 from the pos sum), wanted only at the join's `comiss xmm5,xmm6`; the game's order 0.5, t, 1.0 is neither register order, first-definition order (t, 1.0, 0.5) nor next-use order, and `0.5f < t` compiles to the same comiss, so no statement order is left to try; best score 6)
// f3a (10 forms, none kept): the three reloads are ordinary instructions scheduled into the middle of the call
// block (after the k product), so the order is the one they were inserted in. Tested whether a later-created
// variable for t would follow 0.5: a `float u = t` copy for the spiral and score blocks 6, the spiral block in a
// __forceinline (pos, t) helper 6, the score block in one 13, `0.5f < t` / nested score ifs / `0.7f > t` 6,
// `t > 0.5f && icon->score` 22, `!(t >= 0.7f)` 26, f set in an else arm 24.
// f38c (16 forms, none kept): the reload order does not follow use counts (icon->time re-read in the scale test or
// the fade test, an extra 0.5f use, one 1.0f use fewer: still t, 0.5, 1.0 in ours, scores 20-32); the CVec4 forms
// around the call change dead tuples but not the order: `CVec4 sc = SinCosVec2(..)` 15, `sc.v = SinCosVec2(..).v`
// 45, `sc.v = (sc * k).v` / one expression / a second `off` local / `pos += CVec2(sc.x, sc.z)` 6; k before the call 6.
// First stage of the icon: the back plate drops in while the icon spirals in (sin/cos of two
// angles), and the score text fades in from half a second on. Runs until 1.5 s.
// m20r: named constants, not literals: each one takes a symbol in VC's constants chunk, which moves the pool constants'
// symbols and with them the order of the reloads behind SinCosVec2 (9 to 13 names 0, 1 name or literals 6).
bool StrikeIconSpinIn(CB3HUDPrimaryMessageHandler *icon)
{
    float t = icon->time;
    float rise = 0.0f;
    if (t < krSpinRiseTime) {
        rise = krSpinAngle * kSpinRiseRate;
        rise *= krSpinRiseTime - t;
    }
    CStrikeSprite *front = (CStrikeSprite *)icon->tex0;
    front->alpha = rise;
    float fade = kSpinFull;
    if (t < krSpinFadeTime)
        fade = t * kSpinFadeRate;
    CVec4 c;
    front = (CStrikeSprite *)icon->tex0;
    c = front->colour;
    c.w = fade;
    front->colour = c;
    CStrikeSprite *back = (CStrikeSprite *)icon->tex2;
    if (back) {
        float scale = kSpinFull;
        if (t < krPlateGrowTime)
            scale = t * kSpinPlateRate;
        back->m_24 = scale;
    }
    CVec2 pos = icon->base - *(CVec2 *)&icon->width * krSpinScoreStart;       // width, height
    if (t < krSpiralTime) {
        CVec4 sc;
        sc = SinCosVec2(t * kSpinAngleX, t * kSpinAngleY);
        float k = (krSpiralTime - t) * kSpinSpiralRate;
        sc = sc * k;
        pos.x += sc.x;
        pos.y += sc.z;
    }
    ((CStrikeSprite *)icon->tex0)->pos = pos;
    if (icon->score && t > krSpinScoreStart) {
        if (!icon->tex1)
            icon->CreateScoreObject(icon->score);
        float f = kSpinFull;
        if (t < kSpinScoreEnd)
            f = (t - krSpinScoreStart) * kSpinRiseRate;
        CStrikeSprite *text = (CStrikeSprite *)icon->tex1;
        c = text->colour;
        c.w = f;
        text->colour = c;
    }
    if (icon->time >= krIconSpiralTime)
        return false;
    return true;
}

// FUNCTION: 0x00056550
bool StrikeIconRunning(CB3HUDPrimaryMessageHandler *icon)
{
    if (icon->duration <= icon->time)
        return false;
    return true;
}

// f38o, StrikeIconHold 0x56570 (23 holds; docs/research/batches/f38o.md): slot map, game: size (+ the ftol temp)
// at [esp+8], {ctor temp 1, operator* result 1, operator- result 1, half2} at 0x18, {sx, half, ctor temp 2, the
// second block's results, c} at 0x20; ours: {ftol temp, ctor temp 1, results 1} at 8, {sx, size, half2} at 0x18.
// tools/namesearch.py: INSENSITIVE (names and declaration order of size / half / pos / half2 / pos2 / c). All 23: a
// named `scaled` local copied into size, no half and / or no pos locals in either block, half / pos declared apart
// from their first assignment, pos shared at function level; half shared at function level 31.
// FUNCTION: 0x00056570 StrikeIconHold
// (h14d 23 -> MATCH: the two scale factors are the x and y of one CVec2, which moves `size` below the temporaries. Before: w21a: twin StrikeIconBurstOut 0x568A0 (same TU) has size at [esp+8] with the operator* temp above it, as the game's Hold does; its `size = *(CVec2 *)&icon->width * scale` is one product by one float, Hold's is two scales, and field-wise `size.x = ..; size.y = ..` (no ctor temp) is 112; our slots: sx shares the slot of size (0x18), ctor temp at 8; game: sx shares the slot of the third CVec2 group (0x20), size at 8, temp at 0x18; stack slots only: sx spill game esp+0x20 ours 0x18, CVec2 ctor temp / operator* copy slots [8,c] and [18,1c] swapped; XMM fixed by `rem * (inv * 2.0f)` with no span/k locals; tried: block-scoped size, one-expression pos, sx at top, shared half/pos, size scoped in the if; esc223: CVec2(sx, sy) scale vector 59, size declared before c 23; suspect: CVec2 temporaries structure, maybe a Place-like helper (esc51); esc667: the game has `size` at [esp+8] (lowest) and the ctor temp + operator results at 0x18, ours the reverse; a __forceinline (w, h, sx, sy) or (const CVec2 &, sx, sy) scale helper with a named r, size at function level or in the block: 23 each; a helper returning `CVec2(..)`, `CVec2 size = CVec2(..)` or `CVec2 size(..)` in the block 112; a second size2 for the tex2 block (value or const reference) 34; StrikeIconStart's inner-block lever (esc667) does not carry over; best score 23)
// Hold stage: from half a second after the icon's duration the plate squashes (width and height scale
// by different curves) while its alpha byte ramps; the score text spins out and is freed at half a second.
bool StrikeIconHold(CB3HUDPrimaryMessageHandler *icon)
{
    CVec4 c;
    CVec2 size;
    float d = icon->time - icon->duration;
    if (d > krSquashFrom) {
        CVec2 scale;
        float ramp;
        float e = krSquashFrom + krSquashFlashTime;
        if (e > d) {
            scale.x = (d - krSquashFrom) * 23.3333359f + 1.0f;  // 0x41BAAAAC at 0x3B1AB8 (esc208: 23.333334f is 0x41BAAAAB)
            ramp = 0.0f;
        } else {
            float rem = krBurstTotal - d;
            float inv = 1.0f / (krBurstTotal - e);
            scale.x = rem * (inv * 2.0f) + krSquashWidthEnd;
            ramp = (d - e) * inv;
            if (ramp > 1.0f)
                ramp = 1.0f;
        }
        ((CStrikeSprite *)icon->tex0)->m_32 = (unsigned char)(int)(ramp * 255.99f);
        if (krSquashFrom + krSquashStretchTime > d)
            scale.y = (krBurstTotal - d) * 4.5f + krSquashHeightEnd;
        else
            scale.y = krSquashHeightEnd;
        size = CVec2(icon->width * scale.x, icon->height * scale.y);
        CVec2 half = size * 0.5f;
        CVec2 pos = icon->base - half;
        ((CStrikeSprite *)icon->tex0)->pos = pos;
        ((CStrikeSprite *)icon->tex0)->size = size;
        if (icon->tex2) {
            size = CVec2(icon->extent.x * scale.x, icon->extent.y * scale.y);
            CVec2 half2 = size * 0.5f;
            CVec2 pos2 = icon->center - half2;
            ((CStrikeSprite *)icon->tex2)->pos = pos2;
            ((CStrikeSprite *)icon->tex2)->size = size;
        }
    }
    if (icon->tex1) {
        float a, b;
        if (d > 0.25f) {
            a = 0.0f;
            b = 1.0f;
        } else {
            float q = d * 4.0f;
            a = 1.0f - q;
            b = q * 2.0f + 1.0f;
        }
        CStrikeText *text = (CStrikeText *)icon->tex1;
        text->scale = b;
        text->timer = a;
        if (d > krScoreOutEnd) {
            float end = krScoreOutEnd + 0.25f;
            if (end > d) {
                CStrikeSprite *spr = (CStrikeSprite *)icon->tex1;
                c = spr->colour;
                c.w = (end - d) * 4.0f;
                spr->colour = c;
            } else {
                icon->dict->Free(icon->layerA, icon->tex1);
                icon->tex1 = 0;
            }
        }
    }
    if (d >= krBurstTotal)
        return false;
    return true;
}

// FUNCTION: 0x000568a0
// Burst-out stage: from half a second after the icon's duration the plate and back plate grow a
// quarter while fading out; the score text pops and is freed at half a second.
bool StrikeIconBurstOut(CB3HUDPrimaryMessageHandler *icon)
{
    CVec4 c;
    CVec2 size;
    float d = icon->time - icon->duration;
    if (d > krSquashFrom) {
        float u = (d - krSquashFrom) * 4.0f;
        float u2 = u * u;
        float scale = u2 * 0.25f + 1.0f;
        float fade = 1.0f - u2;
        size = *(CVec2 *)&icon->width * scale;
        CVec2 half = size * 0.5f;
        CVec2 pos = icon->base - half;
        ((CStrikeSprite *)icon->tex0)->pos = pos;
        ((CStrikeSprite *)icon->tex0)->size = size;
        CStrikeSprite *front = (CStrikeSprite *)icon->tex0;
        c = front->colour;
        c.w = fade;
        front->colour = c;
        if (icon->tex2) {
            size = icon->extent * scale;
            CVec2 half2 = size * 0.5f;
            CVec2 pos2 = icon->center - half2;
            ((CStrikeSprite *)icon->tex2)->pos = pos2;
            ((CStrikeSprite *)icon->tex2)->size = size;
            CStrikeSprite *back = (CStrikeSprite *)icon->tex2;
            c = back->colour;
            c.w = fade;
            back->colour = c;
        }
    }
    if (icon->tex1) {
        float a, b;
        if (d > 0.25f) {
            a = 0.0f;
            b = 1.0f;
        } else {
            float q = d * 4.0f;
            a = 1.0f - q;
            b = q * 2.0f + 1.0f;
        }
        CStrikeText *text = (CStrikeText *)icon->tex1;
        text->scale = b;
        text->timer = a;
        if (d > krScoreOutEnd) {
            float end = krScoreOutEnd + 0.25f;
            if (end > d) {
                CStrikeSprite *spr = (CStrikeSprite *)icon->tex1;
                c = spr->colour;
                c.w = (end - d) * 4.0f;
                spr->colour = c;
            } else {
                icon->dict->Free(icon->layerA, icon->tex1);
                icon->tex1 = 0;
            }
        }
    }
    if (d >= krBurstTotal)
        return false;
    return true;
}

// FUNCTION: 0x00056b30
bool StrikeIconSlideIn(CB3HUDPrimaryMessageHandler *icon)
{
    CVec4 c;
    float t = icon->time;
    if (icon->tex2) {
        CStrikeSprite *back = (CStrikeSprite *)icon->tex2;
        back->m_24 = 1.0f;
        float alpha = 1.0f;
        float scale = 1.0f;
        if (t < krSlideBackFadeTime) {
            alpha = t * 3.0303030f;
            if (t < krPopInEnd)
                scale = (1.5f / krPopInEnd) * t;
            else {
                float slope = -0.5f / (krSlideBackFadeTime - krPopInEnd);
                scale = slope * (t - krPopInEnd) + 1.5f;
            }
        }
        back = (CStrikeSprite *)icon->tex2;
        c = back->colour;
        c.w = alpha;
        back->colour = c;
        CVec2 size = icon->extent * scale;
        CVec2 half = size * 0.5f;
        CVec2 pos = icon->center - half;
        ((CStrikeSprite *)icon->tex2)->pos = pos;
        ((CStrikeSprite *)icon->tex2)->size = size;
    }
    float fade = 1.0f;
    if (t < g_k3A69BC)
        fade = t * 20.0f;       // literal, not g_k3A7950: an opaque extern const changes the operand form in the link (p587)
    CStrikeSprite *front = (CStrikeSprite *)icon->tex0;
    c = front->colour;
    c.w = fade;
    front->colour = c;
    float grow = 1.0f;
    if (t < g_k3A55F8)
        grow = t * 1.3333334f;
    ((CStrikeSprite *)icon->tex0)->alpha = grow;
    if (t >= krPlateEnd)    // the game reads 0x3A55F8 here; g_k3A55F8 loses the 0x56B30 match
        return false;
    return true;
}

// FUNCTION: 0x00056cf0
bool StrikeIconFadeOut(CB3HUDPrimaryMessageHandler *icon)
{
    CStrikeSprite *spr = (CStrikeSprite *)icon->tex0;
    float t = icon->time - icon->duration;
    if (spr->mode != 3) {
        spr->mode = 3;
        spr->alpha = 1.0f;
        __m128 keep = _mm_load_ps(&spr->colour.x);      // a self-copy of the colour: only an explicit load/store
        _mm_store_ps(&spr->colour.x, keep);             // keeps its place after the stores above
        spr->draw = StrikeSpriteDraw;
    }
    spr->alpha = 1.0f - t;
    CStrikeSprite *back = (CStrikeSprite *)icon->tex2;
    if (back && t > krFadeOutBackStart) {
        if (t < g_k3A2D54) {
            CVec4 c;
            c = back->colour;
            c.w = (g_k3A2D54 - t) * g_k3A2D50;
            back->colour = c;
        } else {
            icon->dict->Free(icon->layerB, icon->tex2);
            icon->tex2 = 0;
        }
    }
    if (t >= 1.0f)
        return false;
    return true;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
extern const float g_k3895C8 = 0.33f;                    // 0x003895C8   // q6x: until rdataconst.h read krSlideBackFadeTime
extern const float g_k3A2D50 = 2.5f;                     // 0x003A2D50
extern const float g_k3A2D54 = 0.65f;                    // 0x003A2D54
extern const float g_k3A55F8 = 0.75f;                    // 0x003A55F8
// ==== end of data ====
