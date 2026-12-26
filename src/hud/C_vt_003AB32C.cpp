// In-game HUD widget of vtable 0x3AB32C (provisional; config/tu_split.csv tu 92, 0x4E3B0-0x4F020).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"

const float krPopupTime = 0.6f;

#include "core/consts/screen.h"
#include "hud/hud3ab32cwidget.h"
#include "score/scoremessage.h"
#include "core/conv.h"
#include "net/fesprites.h"
#include "cg1/twod.h"
#include "render/graphicsmgr.h"

// ---- Round 70: the pop-up bar's draw (the "Into The Wall + ..." reason line of the CRASHED! screen). ----
#include "fx/fxtypes.h"
#include "core/rdataconst.h"                    // g_k3B1684

// The file's own constants, in the game's order (row 99 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krPopupPanelHeight = 32.0f;
const float krPopupTextHeight  = 25.0f;
const float krPopupSlantShare  = 0.6f;
const float krPopupSlideTime   = 0.1f;
const float krPopupStartScale  = 1.5f;
static const unsigned short kSpaceText[] = { ' ', 0 };                  // at 0x00388678 (q24x: constants of the file, not literals, which are one object for the program)
static const unsigned short kPlusText[]  = { '+', ' ', 0 };             // 0x0038867C

const float krReasonLineWidth = krScreenWidth;                          // 0x0054F5B0 640
const CVec2 kPopupTexelScale(1.0f / krReasonLineWidth, 1.0f / krPopupTextHeight); // 0x003FCD30 0.0015625
const float krComboSlantShare = krPopupSlantShare;                      // 0x0054F5AC 0.6

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants99(float r) { return r * krPopupSlideTime; }

// FUNCTION: 0x0004e3b0
// extent=ECX, scale=EDX, origin=ESI, ctx=EDI, `this` on the stack (ret 4). Declared (origin, extent, scale, ctx):
// the caller 0x4EDC0 sets them up scale, extent, origin (R9 right to left).
void CHudSprite::SetPopupBar(const CVec2 *origin, const CVec2 *extent, const CVec2 *scale, void *ctx)
{
    CONV_STACK_THIS();
    CPopupBarCtx *c = (CPopupBarCtx *)&u;
    c->timer = 0.0f;
    c->owner = (char *)ctx;
    c->last = -1;
    CVec2 offset = *extent * *scale;
    CVec2 p = *origin - offset;
    pos = p;
    size = *extent;
    colour = g_hudManager.barColour;
    draw = HudDrawPopupBar;
}
float MeasureFontAdvance(const CFont *font, const unsigned short *text);   // 0x001C0FE0 (font=EDI, text=EDX)
void Draw2DTexturedStrip(const CVec4 *colour, const CVec2 *origin, const CVec2 *corners, int count,
                const CVec2 *uvs);   // 0x001C7710 (the game's order, esc99/esc100)
// .data 0x3FCD30 is 0 in the image; its .CRT$XCU initialiser sets 0.0015625 (1/640; xcu_snapshot.bin).

// esc44 wrapper (esc72): HudDrawPopupBar realigns; its direct call into FormatScoreLine -> WStrFormat took EBX
// (WStrFormat's arg4) away in the whole program.
static __forceinline void FormatScoreLineW(int index, UTF16 *buf, int size, const CScoreMessage *msg)
{
    FormatScoreLine(buf, size, index, msg);
}
int LayoutSlantedText(const CVec2 *scale, const CVec2 *offset, const UTF16 *text, const CHudSprite *spr);

// FUNCTION: 0x0004e450 HudDrawPopupBar
// m6c 35 -> MATCH: FormatScoreLine's `add esp,8` stands before the measuring because a block ends there: the font read (volatile,
// 16 without it) and BLOCK_BORDER, core/conv.h (27 without it; 30 C++ forms leave a compare or change the registers). size.x is loaded
// before pos.x with a volatile read (6 without it), and both 0.5f are the object s_half is set from (0x3B1684, 25-30 with one).
// History: (m3c 35 unchanged, 25 forms: the late `add esp,8` moves in none of them (blocks, one-pass loops, wrappers, a switch), nor in the link (33). m2c 35 unchanged: a volatile read of size.x in at.x 33, plus equal arms on
// MeasureFontAdvance's font 29, then only the early `add esp,8` after FormatScoreLine is left; an alignment need in the callees
// does nothing. i6p 42 -> 35: the corner loop is a for loop with a one-pass inner loop, which stops the unrolling. Left: the pop after FormatScoreLine, size.x before pos.x in at.x (30 more forms: no change). i2d 42 unchanged, 18 loop forms (for / while are unrolled by four: 471-974). h17d 42 unchanged, 41 forms: the corner loop with its own count test (inlined helper 44, a `short` index 77, a pointer end 62, int for loops unroll: 525), the stack pop, at.x. h7d: 42 with FormatScoreLine 0x4ED40 as (buf, size, index, msg) (merge item),
// 57 without. The harness was at fault: with the real render2d_006 bodies (.r2d6.cpp) and without the
// call-free SetPalette stand-in the slots agree. Then: the line width in its own variable before `slide`, the midpoint in two
// floats, idx-- after the colour. Left: `add esp, 8` right after FormatScoreLine (ours defers it), the corner loop's own
// `test n / jle` in front of the do-while (for loops unroll 4x: 529+; guards on n / j / a bool / in a helper are removed),
// size.x loaded before pos.x in at.x (12 forms: no change), two loop pads. h5h: FormatScoreLine 0x4ED40's order (buf, size, index, msg) gives 178 (its header is
// shared: merge item). No gain: `at` / `scale` built whole (191-209), the corner scale about c as CVec2 products (230+) or as a
// helper with its own count test (195). Older: w51r 187 re-read, no source change: the game's float temps sit at [esp+0x18..0x2c] (clamp lo/hi/result 0x24/0x28/0x18, lead 0x28, grow 0x2c) where ours sit at 0x10..0x24, nothing in the game touches [esp+0x10..0x17]; the scale product temp and the corner-loop `c` share [esp+0x30] in the game (ours 0x20 / 0x30), the loop's `*p*f+c` result temp is [esp+0x50] (ours 0x90, next to col); so the game's low area holds two more 8-byte objects than ours and its CVec2 products are shared expression temporaries; w49af 187 re-read, no change: frame 0x114 agrees; the game's slots sit 8 (clamp temp 0x18 vs 0x10), 16 (scale temp 0x30 vs 0x20) and 32 (zero 0x58 vs 0x38) bytes above ours, so it holds extra low locals; the Lerp temp and col share [esp+0x80] in the game (ours separate 0x90/0x80); moving `zero` beside offs[] 212; esc453: CVec2/CVec4 operator form (scale = size * kPopScale
// as a .data CVec2, offs[1]/offs[3] = CVec2(0,0) - .., col = Lerp(..) * colour, corners scaled by `*p = *p * f + c`
// in a do-while over a walking pointer: the for form unrolls 4x), s_half initialised from g_k3B1684 (the game's
// guard-bit dynamic init), ClampF for the two clamps, f = LerpF(1.5, 1, grow) (the game's grow * -0.5 + 1.5),
// ctx->owner re-read at every use, and an opaque Flush2D stand-in (Set2DTexture's texture in ESI); left: stack
// slots (the Lerp result gets its own slot instead of col's, every scalar/CVec2 local 8-0x20 lower), the
// corner loop's `test n` before the loop (ours none), FormatScoreLine's `add esp,8` deferred; tried: declaration
// order of buf, `col *= colour`, `if (j > 0)` around the do-while (removed by the compiler), operand order of
// at.x and the 25*slide product (the compiler picks it); esc669: scope forms, all 187 with identical code: the
// Lerp result as a block local `{ CVec4 l = Lerp(..); col = l * colour; }`, `CVec4 col = Lerp(..); col = col *
// colour;` (also as two assignments), buf declared at the top, offs[0] through a block local; worse: the block
// local assigned instead of initialised 202, zero declared beside at 214)
// Draws the score lines of the pop-up's message ring (CFxSlot ctx->owner, NextEntry 0x17AE50 from the slot's
// newest entry) right to left from the sprite's right edge: each "[+ ]<msg> " (FormatScoreLine) is laid out
// slanted (LayoutSlantedText), drawn four times as a black outline offset by +-(1.2 sx, 1.2 sy) and once in
// the colour (white over the bar colour, faded in by the timer). The timer (ctx +0) first scales the newest line
// in from 1.5x about its centre (t <= 0.5 s), then slides it in from the right (0.5..0.6 s).
void HudDrawPopupBar(CHudSprite *spr, void *ctxp)
{
    CPopupBarCtx *ctx = (CPopupBarCtx *)ctxp;
    // esc453: written in CVec2/CVec4 operator form like the game (operator* result copied out through
    // integer registers, offsets as differences from the zero vector, the colour as an inlined Lerp)
    CVec2 scale;
    scale = spr->size * kPopupTexelScale;
    CVec2 zero(0.0f, 0.0f);
    float grow = 1.0f;
    float slide = 1.0f;
    if (ctx->timer > 0.0f) {
        static float s_half = g_k3B1684;    // 0x00754BF8 (guard bit 0x754BFC, initialised at first use)
        if (ctx->timer > s_half) {
            slide = 1.0f - ClampF((ctx->timer - s_half) * 10.0f, 0.0f, 1.0f);
            grow = 0.0f;
        } else {
            float t = 1.0f - ClampF(ctx->timer * 1.9999999f, 0.0f, 1.0f);
            grow = t * t;
        }
    }
    CVec2 at;
    at.x = *(MATCH_VOLATILE float *)&spr->size.x + spr->pos.x;      // matching: size.x is loaded first
    at.y = spr->pos.y;
    float lead = scale.x * 46.0f;
    CVec4 col = Lerp(g_hudManager.barColour, g_hudManager.white, grow) * spr->colour;
    CVec4 shadow;
    shadow.v = _mm_setzero_ps();
    shadow.w = spr->colour.w;
    CVec2 offs[4];
    offs[0] = scale * 1.2f;
    offs[1] = CVec2(0.0f, 0.0f) - offs[0];
    offs[2].x = offs[0].x;
    offs[2].y = offs[1].y;
    offs[3] = CVec2(0.0f, 0.0f) - offs[2];
    Set2DTexture(*(C2DTexture **)((char *)g_graphicsManager.m_font + 4));
    // ctx->owner re-read at every use (the game reloads [ctx+4] after each call)
    void *msg;
    if (((char *)ctx->owner)[0x11B]) {
        msg = 0;
    } else {
        CFxSlot *owner = (CFxSlot *)ctx->owner;
        owner->m_22c = (short)((owner->m_108 + 15) % 16);
        owner->m_22e = true;
        msg = owner->NextEntry();
    }
    int idx = ((CFxSlot *)ctx->owner)->m_100 - 1;
    UTF16 buf[0x40];
    while (msg) {
        FormatScoreLineW(idx, buf, 0x40, (const CScoreMessage *)msg);
        // matching: the font is loaded in the block of the call above, whose arguments are popped before the measuring
        const CFont *font = *(const CFont *MATCH_VOLATILE *)&g_graphicsManager.m_font;
        BLOCK_BORDER(measure)
        float w = MeasureFontAdvance(font, (const unsigned short *)buf);
        w = w * scale.x * krPopupTextHeight;
        at.x -= w * slide + lead;
        slide = 1.0f;
        lead = 0.0f;
        int n = LayoutSlantedText(&scale, &at, buf, spr);
        if (n > 0) {
            if (1.0f > grow) {
                float f = LerpF(krPopupStartScale, 1.0f, grow);
                float k = 1.0f - f;
                float midX = (g_2dCorners[n - 1].x + g_2dCorners[0].x) * g_k3B1684;
                float midY = spr->size.y * g_k3B1684 + spr->pos.y;
                CVec2 c(midX * k, midY * k);
                // The inner loop runs once: it keeps VC from unrolling the outer one by four, and the game's own
                // `test n / jle` in front of the loop stays (a plain `for` 524-552, a do-while loses the test).
                for (int j = 0; j < n; j++) {
                    for (int pass = 0; pass < 1; pass++)
                        g_2dCorners[j] = g_2dCorners[j] * f + c;
                }
                grow = 1.0f;
            }
            for (int k = 0; k < 4; k++)
                Draw2DTexturedStrip(&shadow, &offs[k], g_2dCorners, n, g_2dUVs);
            Draw2DTexturedStrip(&col, &zero, g_2dCorners, n, g_2dUVs);
        }
        if (0.0f > at.x)
            return;
        col = g_hudManager.white * spr->colour;
        idx--;
        msg = ((CFxSlot *)ctx->owner)->NextEntry();
    }
}

// The bitmap font as this TU sees it (the full CFont/CFontGlyph are in render/eatrax.h, which clashes with the
// placeholder CFont of hud/hudwidget.h).
struct SPopGlyph
{
    CVec2          uv;                  // 0x00 (uv.x < 0: nothing to draw)
    CVec2          uvSize;              // 0x08
    CVec2          offset;              // 0x10
    float          advance;             // 0x18
    unsigned short code;                // 0x1C
};
struct SPopFont
{
    int            m_00;
    void          *texture;             // 0x04
    CVec2          texSize;             // 0x08
    char           pad10[0x1C - 0x10];
    SPopGlyph     *last;                // 0x1C
    SPopGlyph     *buckets[128];        // 0x20
    const SPopGlyph *Find(unsigned short c) const
    {
        const SPopGlyph *g = buckets[c & 0x7F];
        while (g->code != c && g != last)
            g++;
        return g;
    }
};

// TU-local constant (the .CRT$XCU initialiser 0x2655C0 copies 0.6f from .rdata).

static __forceinline void SetXY(CVec2 &p, float x, float y)
{
    p.x = x;
    p.y = y;
}

// Slants one text corner: the further above `bottom`, the further right.
static __forceinline void SkewX(float &x, float y, float bottom, float slant)
{
    x += (bottom - y) * slant;
}

// FUNCTION: 0x0004e960 (MATCH, m10r 8 -> 0: the reference to c[3].x is taken before c[0] = c[1], as in the twin 0x1C1CB0 (m10v). Older:
// h9d 140 -> 8 once g_2dCorners / g_2dUVs are one object (cg1/twod.h, build/agent_h9d/
// verts_apply.py; with two arrays this body scores 173, VC then moves the UV copies over the corner stores): the write
// pointers right after the first Find, the skew helper with x by reference and y by value, c[0] = c[1] after the second skew,
// uv[0] = uv[1] after the fourth. Left: one tie, the game spills and advances c[3]'s pointer before c[1]'s, ours after (the
// twin 0x1C1CB0 has the same two rows); about 3,000 forms: none below 8. h8d 331 -> 140: the skews through an inlined helper on `CVec2 &` (-> 279), slant in three
// statements, `off +` first (-> 210: 0.0 is now hoisted into a register, as in the game), the mixed corners through SetXY,
// which loads x and y before either store (-> 140; 198 with c[0] copied after the second skew). Left: the game reads the
// skews' y through the base pointer and copies c[0] after two of them; the first Find's registers. 1060 more forms: none lower. w51r 331 unchanged (re-read: conv SAME; `unsigned short ch = *text; font->Find(ch)` identical build; the diff is the first Find's homes, game char=ECX font=EDI spr=EBX vs ours char=EDI font=ECX spr=ESI, then XMM numbering: the game keeps its constants in XMM2/4/5/6/7 with XMM3 as the only temporary, ours uses XMM0); w49i 331 unchanged: read first, conv SAME; `0.0f <= g->uv.x` is the same code (the game keeps 0.0 in XMM7 hoisted out of the loop and compares `comiss xmm3,xmm7`, ours `comiss xmm0,[pool 0.0]`); the c[1]/uv[1]/c[4]/uv[4] y copies are movss through XMM3 in the game (value reloaded from the c[2].y / uv[2].y memory, not forwarded), dword copies in ours; w27c 441 -> 331, block by block against the game: (1) the size is ONE stack
// CVec2 updated in place, `size = font->texSize; size = size * *scale; size = size * 25.0f` (the game copies texSize
// to [ebp-0x30] as two dwords, multiplies with scale->x loaded first, and assigns each product back to that slot);
// (2) bottom and slant come before it (with (1) the convention stays scale=EAX/offset=ECX, unlike esc444's form);
// (3) uv[2] = g->uv + g->uvSize, re-read from the glyph, not uv[3] + ..; (4) c[1]/uv[1]/c[4]/uv[4] component-wise
// (the 0x68 frame, no c[4]/uv[4] induction pointers); (5) the loop's Find re-reads g_graphicsManager.m_font; (6) n unsigned (ja).
// Left: the game keeps 0.0 in XMM7 for the uv.x test and uses XMM3 as its one temporary (ours compares with the
// pool 0.0 and has a register spare); in the component-wise copies the game moves x as a dword through the
// induction pointer and y as a float through XMM3 from [base+ofs], and re-reads c[n].y for each slant line, where
// ours forwards c[2].y into c[1]'s and c[2]'s slant (one shared product); the first Find's registers (game: char
// ECX, font EDI, spr EBX). Tried: `c[1] = c[3]; c[1].y = c[2].y` (struct copy then y: 418, the sums are forwarded
// from their stack temporaries). Earlier notes: semantics and frame style reproduced (ebp frame, memory round-trips of the CVec2 temporaries) but the pointer homes differ: the game keeps induction pointers for c[-1],c[0..3] and uv[-1..3] (c[4]/uv[4] via c[0]/uv[0]+0x20), ours keeps ~12 and a 0x94 frame vs 0x68; the game compares n unsigned (ja); tried: texSize local, unsigned n, += vs a=b+a stores, off declared late; esc224: game scale/offset=EAX/ECX, ours ECX/EDX under every declaration order (register params last, swapped: 435-439), so EAX is taken by the body, not the declaration; esc444: `size` computed BEFORE bottom/slant gives the game's convention (scale=EAX, offset=ECX; convverdict SAME, 441 vs 439: a param read early is registerised, spr read first took EAX); the driver's register text/spr were not the cause (stack buffer + global spr: identical). Writing c[1]/uv[1]/c[4]/uv[4] component-wise gives the game's 0x68 frame and drops the c[4]/uv[4] IVs (276 insns vs 279) but flips offset back to EDX (467-473); c[4]/uv[4] alone 453)
int LayoutSlantedText(const CVec2 *scale, const CVec2 *offset, const UTF16 *text, const CHudSprite *spr)
{
    CVec2 off = *offset;
    const SPopFont *font = (const SPopFont *)g_graphicsManager.m_font;
    const SPopGlyph *g = font->Find(*text);
    CVec2 *c = g_2dCorners;
    CVec2 *uv = g_2dUVs;
    float bottom = spr->size.y + spr->pos.y;
    float slant = scale->x;
    slant *= krComboSlantShare;
    slant *= 0.6f;
    CVec2 size = font->texSize;
    size = size * *scale;
    size = size * krPopupTextHeight;
    unsigned int n = 0;
    for (;;) {
        if (g->uv.x >= 0.0f) {
            if (n > 0x1f7)
                return n;
            c[3] = off + g->offset * size;
            uv[3] = g->uv;
            c[2] = g->uvSize * size + c[3];
            uv[2] = g->uv + g->uvSize;
            SetXY(c[1], c[3].x, c[2].y);
            SetXY(uv[1], uv[3].x, uv[2].y);
            SetXY(c[4], c[2].x, c[3].y);
            SetXY(uv[4], uv[2].x, uv[3].y);
            SkewX(c[1].x, c[1].y, bottom, slant);
            SkewX(c[2].x, c[2].y, bottom, slant);
            float &x3 = c[3].x;             // named before the copy: orders the walk pointers of c[1] / c[3] (m10r)
            c[0] = c[1];
            SkewX(x3, c[3].y, bottom, slant);
            SkewX(c[4].x, c[4].y, bottom, slant);
            uv[0] = uv[1];
            c += 5;
            uv += 5;
            n += 5;
        }
        text++;
        if (!*text)
            return n;
        c[0] = c[-1];
        uv[0] = uv[-1];
        c++;
        uv++;
        n++;
        off.x += g->advance * size.x;
        g = ((const SPopFont *)g_graphicsManager.m_font)->Find(*text);
    }
}

// FUNCTION: 0x0004ed40
void FormatScoreLine(UTF16 *buf, int size, int index, const CScoreMessage *msg)
{
    CONV_STACK(size);
    if (index)
        buf = WStrCpy(buf, kPlusText);
    GetScoreMessageText(msg, buf);
    const UTF16 *s = kSpaceText;
    UTF16 *p = buf;
    while (*p)
        p++;
    *p = *s;
    while (*s) {
        s++;
        p++;
        *p = *s;
    }
}

// FUNCTION: 0x0004edc0 ?Init@CB3HUDCrashCombo@@QAE_NHHH@Z
bool CB3HUDCrashCombo::Init(int player, int anchor, int flags)
{
    CONV_STACK_THIS();
    CB3HUDComponent::Init(1, player, 2, 0, anchor, flags);
    CHudView *view = &m_owner->players[m_player].view;
    int pool = m_poolId;
    m_progress = (CRaceProgress *)&g_raceState.racerPool[player].progress;
    m_spriteA = view->AllocSprite(pool, m_root);
    m_spriteB = view->AllocSprite(pool, m_root);
    // Both widths are the full 640-unit screen (the game's xmm4 = this TU's H5 copy at 0x54F5C0, 640 after the
    // .CRT$XCU initialisers). The draft had krOneOverFarDistance (0.001): the reason line was laid out 0.001 units wide,
    // so nothing showed under CRASHED! (mvploop76 r7 vs o4: sprite size.x 0.001 vs 640).
    CVec2 panelSize(krScreenWidth, krPopupPanelHeight);
    CVec2 panelPivot(0.0f, 0.0f);
    CVec2 panelAnchor(0.0f, krLetterboxBottomBarTop - krPopupPanelHeight);
    ((CFeSpriteSetup *)m_spriteB)->SetupPanel(&panelAnchor, &panelPivot, &panelSize);
    m_bar = m_spriteA;
    CVec2 scale(0.0f, 0.5f);
    CVec2 extent(krScreenWidth, krPopupTextHeight);
    CVec2 origin(0.0f, krLetterboxBottomBarTop - 16.0f);
    m_bar->SetPopupBar(&origin, &extent, &scale, *(void **)((char *)m_progress + 0x278));
    return true;
}

// FUNCTION: 0x0004eee0
void CB3HUDCrashCombo::Update(float dt)
{
    if (*(char *)(*(char **)((char *)m_progress + 0xC8) + 0x18FA)) {
        CPopupBarCtx *c = (CPopupBarCtx *)&m_bar->u;
        if (c->last != *(int *)(c->owner + 0x100)) {
            c->timer = krPopupTime;
            c->last = *(int *)(c->owner + 0x100);
            return;
        }
        c->timer -= dt;
        if (c->timer < 0.0f)
            c->timer = 0.0f;
    } else {
        ((CPopupBarCtx *)&m_bar->u)->last = -1;
    }
}

// FUNCTION: 0x0004ef50
// j1p (16 -> MATCH): the position is one whole vector sum, CVec2(t * 0, h * t) + base. base.x is 0 and VC folds the `+ 0`, but it
// counts as a use of the zero first, which then takes XMM1 before t. Older notes: (w21a: twin 0x4E1B0 (hudsigns.cpp, the same UpdateTransition slot of CB3HUDComponent) is not the same shape: it compares t against a memory constant (`ucomiss xmm2,[0x3b16e0]`), has no shared zero register and no t*0 product, so only its t-in-XMM2 start agrees; its source offers nothing to port, score stays 16 (13 regalloc: t XMM1/zero XMM3 vs the game's XMM2/XMM1); only the XMM allocation: the original keeps t in XMM2 and the shared zero in XMM1 with the constants loaded k5b4-32, t*0, k58c; mine swaps t/zero (XMM1/XMM2) and loads in another order; tried: local rest/slide, u copy (t then XMM2 but the branch layout changes), temp CVec2, mul order, p.y first, literal-first compares (30), named zero local (26); esc154: a `CVec2 base(0, bottom - 32)` local declared after the fadeIn flip gives the game's order (base.y sub first, then t*0, then height*t): 26 -> 16, left: t/zero/base in XMM1/XMM3/XMM2 vs the game's XMM2/XMM1/XMM3 (pure regalloc; base declared at the top or before the flip 31-35, x as base.x*t, a dir vector, ctor form all 16); esc580: `float u` copies of t (if 22, ternary 20), `colour.w -= t` (16), zero-compare first (61), permuter 600 s (16); esc667: `p = base + offs * t` with a CVec2 offs(0, height) (also direct into pos, and offs * t + base) 60, a named `one`, p.Set(..), a CVec2 temporary into pos, `w = 1 - t` before p, `t * 0.0f + base.x` (the + 0 folds): all 16; __forceinline helpers for the done test 16, the flip 22, the slide tail (template over the two sprite types) 50; best score 16; f38j: the zero takes the LAST XMM home in every form (ours one/t/temp/zero = XMM0/1/2/3, the game one/zero/t/temp), also with a separate post-flip variable (if/else 20: t XMM2 as the game, u XMM1, zero XMM3; `u = t` copies 22-24); named zero / one locals in both orders, `0.0f * t`, p declared before base, height-first sums, a CVec2 offs(0, height) also as the compare's zero: all 16; literal-first compares 21, a (0, 1) direction times the distance 29, p.y first 36, the whole body as a static inline 62)
// Slides the bar sprite in from below and fades the root sprite's alpha.
void CB3HUDCrashCombo::UpdateTransition(float t, bool fadeIn, int state, int prevState)
{
    if ((t == 1.0f && !fadeIn) || (t == 0.0f && fadeIn))
        SetVisible(fadeIn);
    if (fadeIn)
        t = 1.0f - t;
    CVec2 base(0.0f, krLetterboxBottomBarTop - krPopupPanelHeight);
    CVec2 p = CVec2(t * 0.0f, krLetterboxBottomBarHeight * t) + base;     // a whole vector sum: base.x (0) gives the zero one more use
    m_spriteB->pos = p;
    CVec4 colour;
    colour.x = 1.0f;
    colour.y = 1.0f;
    colour.z = 1.0f;
    colour.w = 1.0f - t;
    m_root->colour = colour;
}
