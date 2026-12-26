// In-race award widget (V079, vtable 0x3AB38C; config/tu_split.csv tu 105, 0x54610-0x57040).
// Only the small members are decompiled so far; the 0x54700 refresh and the rest of the TU are not.
#include <xmmintrin.h>
#include "core/hconst.h"                // H1 H2 H3 H5 H4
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

// TU-local constants (the 9 TU-local .CRT$XCU initialisers 0x267540+, after the H1-H5 blocks); the names carry the
// last digits of the .bss address 0x54fbXX.
static float kStrike_64 = 0.0625f;
static float kStrike_74 = 3.769911527633667f;
static float kStrike_8c = 0.525f;
static float kStrike_90 = 1.5f;
static float kStrike_4c = 0.25f;
static float kStrike_80 = 0.5f;
static float kStrike_84 = kStrike_80 + 0.25f;
static float kStrike_48 = 0.231f;       // end of the pop-in
static float kStrike_50 = 0.75f;        // end of the slide-in

// FUNCTION: 0x00054610
int CB3HUDPrimaryMessageHandler::IsDone()
{
    if (duration <= time)
        return 1;
    return 0;
}

// The game's function-local `static float` initialised from a compile-time constant still gets a one-time
// guard; an identity inline reproduces that (as gamemodes_007.cpp does).
static inline float StaticInit(float v) { return v; }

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
    float t = (kPipLife / kStrike_8c) * ctx->time;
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

// FUNCTION: 0x00056550
bool StrikeIconRunning(CB3HUDPrimaryMessageHandler *icon)
{
    if (icon->duration <= icon->time)
        return false;
    return true;
}

// The progress record's first two fields as the widget reads them (the CRaceProgress is not fully typed).
static inline float ProgressTimer(CStrikeProgress *p) { return *(float *)((char *)p + 0xC); }
static inline int   ProgressBusy(CStrikeProgress *p)  { return *(int *)((char *)p + 0x8); }
static inline int   ProgressExtra(CStrikeProgress *p) { return *(int *)((char *)p + 0x260); }

// esc683: the award cue through an inline candidate. Refresh is an aligned frame; its direct call took FindSound
// 0x1C9E50's id out of EBX for the whole program (hubscan depth 3). esc568's rule.
static __forceinline void AwardCue(int kind, int award, int extra)
{
    g_sfx.PlayAward(kind, award, extra);
}

// FUNCTION: 0x00054700 ?Refresh@CB3HUDPrimaryMessage@@QAEXXZ (MATCH s1x 13 -> 0: Free written in both arms, tools/slotorder.py. Older: m10h 13 unchanged, 20 forms: pivot / share as own locals 13-37, flagA set in each arm or later 21-61, `row` through a reference 13. m9h 13 unchanged, 26 forms: equal arms on arg / extra / pos / kind with `row` in the condition 17-183, `row` stays at slot 0x20. m8h 13 unchanged, 56 forms: one more reference to `row` puts every slot right, but every form without its extra load goes back to 13. m4c 13 unchanged, 51 forms: a volatile store of `row` puts every stack slot right (score 54, one extra reload), so `row` needs one more reference; i3p 171 -> 13: flagB is set by the first if and tested by a second one that
// places the icon; VC threads the jumps, which puts the kind 4 / 3 arm after the layout arm's kind 3 case, as in the game. Left: only
// row's stack slot (game [esp+0x10], ours the hole at [esp+0x20]; extra and replay 4 bytes higher); no gain from ~150 forms and 499 climbed.
// h18d 171: the icon in a local, the owner read again in the layout arm (~600 forms). h8d 270 -> 171: the harness's prompt-text and icon
// stand-ins kept &pos (-> 246 with the real game_010 bodies); one vector for pivot, result and final position, the owner in a
// local, flag and state read together before the test. Left: the kind 4/3 arm stands after the layout arm in the game,
// own / m_progress in ESI / EBX (ours swapped). w51l 270 unchanged; found: the game has ONE PivotPos call site (both pivot arms jump to a shared `lea edx,[pivot]; movss [pivot.y],xmm0; call 0x53C90`, the 0.5 x store in each arm, A1 the layout-2 kind-3 GetAlignPos arm bypasses it) where ours has two; one `CVec2 at;` declared before the layoutMode test with `at = PivotPos(CVec2(0.5f, y))` in both arms (and the GetAlignPos arms into the same `at`) gives the shared call and the game's 262 insns but scores 295 (frame 0x30: the named 8-byte local takes the low slot [esp+0x18] shared with `arg` and the return temporaries go to +0x30, the game has the temporaries at +0x18 (sharing with arg) and the named local at +0x28); with pivot AND at shared 323, pivot/at in `pivot = CVec2(..)` form 323; the old two-local form kept; the game's frame also has the kind 4/3 arm A1 after the outer else (still ours directly after B); w49i 320 -> 270 + BEHAVIOUR FIX: the game's layoutMode test is `== 2 ? (kind == 3 ? GetAlignPos +64 : PivotPos(0.5, 0.15)) : PivotPos(0.5, 0.23)` (`cmp [eax+0x170],2; jne` to the 0.23 arm, the kind-3 test falls through), the draft had the arms swapped (`== 2` -> 0.23, else kind-3 / 0.15): wrong pivot constants in one of the two layouts; nested `if (kind == 3)` inside `layoutMode == 2` also gives the game's block order for that half; left: the kind 4/3 GetAlignPos arm (A) sits right after the kind-else arm (B) in ours but after the outer else arm in the game (order B, outer else, A; a switch with the default first gave the same order plus a range test `cmp 3; jb; cmp 4; ja`: 322 with the old C arms, 278 with the fixed ones; the if/else is 270), frame 0x30 vs 0x28, px/py XMM1/XMM2 swapped (game px=XMM2, py=XMM1 at the join: `divss xmm2,[eax+8]; divss xmm1,[eax+0xc]`), the StrikeIconStart pos stored after the pushes in the game; w26a 354 -> 320: the position is two scalars px/py (the game keeps x, y in XMM2/XMM1 from each arm to the join, no `pos` stores in the arms) and `CVec2 pos(px / size.x, py / size.y)` is built at the join; `pos` as the CVec2 written by `pos = GetAlignPos(1); pos.x += 64` instead: 361; left: x/y in XMM1/XMM2 (game XMM2/XMM1: unaffected by declaration order), frame 0x30 vs 0x28, the game copies each GetAlignPos/PivotPos result via ints into pos's own slot [esp+0x28] and the kind-3 test is hoisted above the PivotPos arm's lea; older: frame and register homes differ: the game has `and esp,-8` (aligned, GetAlignPos 0x53BE0 is 8-aligned) and the award row in EBX/[esp+0x10] while ours has no `and esp`; return reads now copy through `a = GetAlignPos(1)` into a scoped CVec2 (armscoped, 420 -> 415: the copy-from-temp form moved the read off the slot); tried: hp named local (this=EBX), m_owner->players expressions, const-ref bind to the temp (420, no change), outer-scope CVec2 a (415), ALIGN_NEED in the GetAlignPos/PivotPos stand-ins (no change, reverted); suspect: the CVec2 pivot/pos alignment frame, needs an aligned provider; best score 415)
// Called every update: when a new award is posted (the score combo's row), picks the icon animation for its kind
// and places it (above the player's anchor, or at the pivot in split screen), then clears the posted award.
// esc513 415 (note) / 413 -> 354: the `and esp,-8` frame is back once the driver stops calling Refresh and Update
// directly from HarnessEntry (the game reaches Update only through the vtable): a virtual call through a volatile
// pointer. Left: frame 0x30 vs the game's 0x28, slot offsets, the kind 4/3 arm layout (inverting the test: no change).
void CB3HUDPrimaryMessage::Refresh()
{
    int extra = 0;
    bool replay = g_game.IsShowingReplay();
    bool flagA = false;
    CStrikeProgress *pr = m_progress;
    if (0.01f > ProgressTimer(pr))
        return;
    if (ProgressBusy(pr) != 0)
        return;
    CB3HUDManager *own = m_owner;
    if (!(own->players[m_player].fade == -1.0f))
        return;
    const SAwardRow *row = FindAward();
    if (!row)
        return;
    CVec2 pos;                          // the pivot, then the screen position, then its share of the root sprite
    bool flagB;
    bool special = *((char *)own + 0xE0) != 0;
    int state = own->players[m_player].state;
    if (special && !replay && (state == 2 || state == 3)) {
        unsigned char kind = row->kind;
        if (kind != 4 && kind != 3 && kind != 10 && kind != 11 && kind != 12)
            return;
        flagB = false;
    } else {
        if (m_icon.tex0) {
            CB3HUDPrimaryMessageHandler *icon = &m_icon;
            // s1x: matching: Free is written in both arms; the compiler merges them, but the row counts one use more,
            // which gives the game's stack slots
            if (replay)
                icon->Free();
            else if ((char)icon->IsDone())          // the game tests AL
                icon->Free();
            else
                return;
        }
        flagB = true;
    }
    if (!flagB) {                       // i3p: tested again; VC threads the jumps and puts the 4 / 3 arm where the game has it
        if (row->kind == 4 || row->kind == 3) {
            pos = own->players[m_player].GetAlignPos(1);
            pos.x += 64.0f;
            pos.y -= 4.0f;
        } else {
            pos = own->players[m_player].GetAlignPos(1);
            pos.x += 48.0f;
            pos.y -= 4.0f;
            flagA = true;
        }
    } else {
        if (m_owner->layoutMode == 2) {
            if (row->kind == 3) {
                pos = m_owner->players[m_player].GetAlignPos(1);
                pos.x += 64.0f;
                pos.y -= 4.0f;
                flagB = false;
            } else {
                pos.x = 0.5f;
                pos.y = 0.15f;
                pos = m_owner->players[m_player].PivotPos(pos);
            }
        } else {
            pos.x = 0.5f;
            pos.y = 0.23f;
            pos = m_owner->players[m_player].PivotPos(pos);
        }
    }
    int arg = *(unsigned short *)&row->m_02;
    int mode;
    switch (row->kind) {
    case 4:  mode = 6; break;
    case 3:  mode = 7; break;
    case 9:  mode = 1; break;
    case 12: mode = 3; break;
    case 11: mode = 4; break;
    case 10: mode = 5; break;
    case 15: mode = 9; break;
    case 16: mode = 10; break;
    case 17: mode = 11; break;
    case 18: mode = 12; break;
    case 19: mode = 13; break;
    case 20: mode = 8; break;
    case 21: mode = 14; break;
    case 22: mode = 15; break;
    case 23: mode = 16; break;
    case 13:
        extra = ProgressExtra(m_progress);
        mode = 2;
        if (row->award == 0x75) {
            arg += extra;
            extra++;
        }
        break;
    default:
        mode = 0;
        break;
    }
    int slot = m_progress->Combo()->m_awardValue;
    if (m_arg && slot) {
        SetBarSlot(1, slot, (CB3HUDScore *)m_arg);
        SetBarSlot(1, 0, (CB3HUDScore *)m_arg);
    } else
        slot = 0;
    CHudSprite *root = m_root;
    pos.x = pos.x / root->size.x;
    pos.y = pos.y / root->size.y;
    StrikeIconStart(mode, &m_icon, &pos, root, g_textBank->strings[arg], slot, extra, flagB, 0, flagA);
    AwardCue(row->kind, row->award, extra);
    CScoreCombo *cb = m_progress->Combo();
    cb->m_award = 0;
    cb->m_awardValue = 0;
    cb->m_awardTime = 0.0f;
    cb->m_showAward = false;
}

// FUNCTION: 0x00054b20 ?Update@CB3HUDPrimaryMessage@@UAEXM@Z
void CB3HUDPrimaryMessage::Update(float dt)
{
    Tick(dt);
    Refresh();
    m_icon.Advance(dt);
}

// FUNCTION: 0x00054c30 ?UpdateTransition@CB3HUDPrimaryMessage@@UAEXM_NHH@Z
void CB3HUDPrimaryMessage::UpdateTransition(float t, bool fadeIn, int a, int b)
{
    if (t == 1.0f && m_icon.tex0)
        m_icon.Free();
}

// FUNCTION: 0x00054bf0 ?FindAward@CB3HUDPrimaryMessage@@QAEPBUSAwardRow@@XZ
const SAwardRow *CB3HUDPrimaryMessage::FindAward()
{
    CStrikeProgress *p = m_progress;
    if (p->Combo()->m_showAward) {
        unsigned award = p->Combo()->m_award;
        if (award) {
            // `while (i--)` with the +1 inside: the game decrements before the compare (M39).
            int i = NUM_AWARD_ROWS;
            while (i--) {
                if (g_awardRows[i + 1].award == award)
                    return &g_awardRows[i + 1];
            }
        }
    }
    return 0;
}

// FUNCTION: 0x00054c60 ?Slot2@CB3HUDPrimaryMessage@@UAEX_NHH@Z
void CB3HUDPrimaryMessage::Slot2(bool on, int state, int prevState)
{
    if (m_icon.tex0 && m_icon.duration > m_icon.time)
        m_icon.time = m_icon.duration;
    if (state == 2) {
        m_timer = 0.5f;
        m_award = 0;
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

// The game calls the header inline CScoreCombo::Post (0x199350) out of line from here.
#pragma inline_depth(0)
// FUNCTION: 0x00054b50 ?Tick@CB3HUDPrimaryMessage@@QAEXM@Z
void CB3HUDPrimaryMessage::Tick(float dt)
{
    CStrikeProgress *p = m_progress;
    if (p->car->m_18fa && m_owner->players[m_player].state == 2) {
        m_timer = m_timer - dt;
        if (m_timer <= 0.0f) {
            m_timer = 0.0f;
            int msg;
            if (p->m_5bf)
                msg = 0x81;
            else
                msg = (p->m_506 ? 1 : 0) + 0x7F;
            if (msg > m_award && !g_game.IsShowingReplay()) {
                m_award = msg;
                ((CScoreCombo *)m_progress->combo)->Post(msg, 0, -1, false);
            }
        }
    }
}
#pragma inline_depth()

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
    if (back && t > 0.25f) {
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

// FUNCTION: 0x00054630 ?Init@CB3HUDPrimaryMessage@@QAE_NHHHH@Z
// esc605: the icon set-up is the handler's inline Init(dict, layerA, layerB) (strikeout.h): its arguments are
// evaluated first and its body stores the zeros before the three arguments (49 -> MATCH).
bool CB3HUDPrimaryMessage::Init(int player, int anchor, int flags, int arg)
{
    CB3HUDComponent::Init(2, player, 3, 0, anchor, flags);
    if (m_owner->layoutMode == 2)
        m_root->size = CVec2(0.75f, 0.75f);
    AdjustScalingForSplitScreen();
    m_player = player;
    m_arg = arg;
    m_progress = (CStrikeProgress *)&g_raceState.racerPool[player].progress;
    m_2c = 0;
    m_award = 0;
    m_30 = -1;
    m_timer = 0.0f;
    m_icon.Init((CFeTexDict *)&m_owner->players[CB3HUDComponent::m_player].view, m_poolId + 1, m_poolId);
    return true;
}

// FUNCTION: 0x00054cb0 ?Setup@CStrikePip@@QAEXPBUCVec2@@HH_N@Z
void CStrikePip::Setup(const CVec2 *origin, int n, int a, bool b)
{
    CVec2 box(72.0f, 72.0f);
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

// One award icon's definition (0x3895E8, 17 entries of 0x10 bytes, indexed by the animation mode).
struct StrikeAwardDef
{
    int          a;                     // +0x00 passed to the title text
    int          stages;                // +0x04 0 = no stages, 1 = spin in, 2 = slide in
    int          type;                  // +0x08 0x11 = no pip; 2 = bursts out
    unsigned char flags;                // +0x0C (+0x0D..0x0F pad) bit0 top-left anchored, bit1/2 offset style, bit3 long
};
extern StrikeAwardDef g_strikeAwardDefs[17];   // 0x003895E8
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
    CVec2 off(spr->size.x * (kStrike_64 * ctx->invWidth), spr->size.y * kStrike_64);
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
    spr->SetPromptText(g_graphicsManager.m_font, pos, &p, &colour, def->a, 2, def->stages, 44.0f, title, 0, maxWidth);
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
            icon->duration = kStrike_90 + 2.0f;
        else
            icon->duration = kStrike_90 + 0.125f;
        icon->state = 0;
        break;
    case 2:
        icon->stage[0] = StrikeIconSlideIn;
        icon->stage[1] = StrikeIconRunning;
        icon->stage[2] = StrikeIconFadeOut;
        if (def->flags & 8)
            icon->duration = kStrike_50 + 2.25f;
        else
            icon->duration = kStrike_50 + 1.0f;
        icon->state = 0;
        break;
    }
    icon->time = 0.0f;
    icon->score = slot;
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
    anchor.x = width * 0.5f + anchor.x + 12.0f;
    CHudSprite *spr = (CHudSprite *)dict->Alloc(parent, layerA);
    tex1 = spr;
    CVec2 pivot(0.0f, 0.5f);
    // 0x1C1B20: the 2D library's SetupFontText (the same sprite type as CHudSprite).
    ((CFeSpriteDef *)spr)->SetupFontText(32.0f, g_graphicsManager.m_font, &anchor, &pivot, &g_hudManager.textColour, (const unsigned short *)text, (PFN_FeSpriteDraw)StrikeScoreDraw);
    CStrikeText *t = (CStrikeText *)spr;
    t->timer = 0.0f;
    t->scale = 1.0f;
}

CVec4 SinCosVec2(float a, float b);     // 0x000486E0 (src/render/C_vt_003AB368.cpp)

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
static const float kSpinRiseEnd = 0.25f;
static const float kSpinRiseRate = 4.0f;            // 1 / 0.25
static const float kSpinFull = 1.0f;
static const float kSpinFadeEnd = 0.2f;
static const float kSpinFadeRate = 5.0f;            // 1 / 0.2
static const float kSpinPlateEnd = 1.5f;
static const float kSpinPlateRate = 0.6666667f;     // 1 / 1.5
static const float kSpinHalf = 0.5f;                // half the size; also when the score starts
static const float kSpinSpiralEnd = 0.7f;
static const float kSpinSpiralRate = 14.285714f;    // 10 / 0.7
static const float kSpinAngleX = 53.4070778f;       // 17 pi (0x3B20E0; esc208)
static const float kSpinAngleY = 59.6902618f;       // 19 pi (0x3B20E4)
static const float kSpinScoreEnd = 0.75f;

bool StrikeIconSpinIn(CB3HUDPrimaryMessageHandler *icon)
{
    float t = icon->time;
    float rise = 0.0f;
    if (t < kSpinRiseEnd) {
        rise = kStrike_74 * kSpinRiseRate;
        rise *= kSpinRiseEnd - t;
    }
    CStrikeSprite *front = (CStrikeSprite *)icon->tex0;
    front->alpha = rise;
    float fade = kSpinFull;
    if (t < kSpinFadeEnd)
        fade = t * kSpinFadeRate;
    CVec4 c;
    front = (CStrikeSprite *)icon->tex0;
    c = front->colour;
    c.w = fade;
    front->colour = c;
    CStrikeSprite *back = (CStrikeSprite *)icon->tex2;
    if (back) {
        float scale = kSpinFull;
        if (t < kSpinPlateEnd)
            scale = t * kSpinPlateRate;
        back->m_24 = scale;
    }
    CVec2 pos = icon->base - *(CVec2 *)&icon->width * kSpinHalf;       // width, height
    if (t < kSpinSpiralEnd) {
        CVec4 sc;
        sc = SinCosVec2(t * kSpinAngleX, t * kSpinAngleY);
        float k = (kSpinSpiralEnd - t) * kSpinSpiralRate;
        sc = sc * k;
        pos.x += sc.x;
        pos.y += sc.z;
    }
    ((CStrikeSprite *)icon->tex0)->pos = pos;
    if (icon->score && t > kSpinHalf) {
        if (!icon->tex1)
            icon->CreateScoreObject(icon->score);
        float f = kSpinFull;
        if (t < kSpinScoreEnd)
            f = (t - kSpinHalf) * kSpinRiseRate;
        CStrikeSprite *text = (CStrikeSprite *)icon->tex1;
        c = text->colour;
        c.w = f;
        text->colour = c;
    }
    if (icon->time >= kStrike_90)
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
    if (d > kStrike_80) {
        CVec2 scale;
        float ramp;
        float e = kStrike_80 + 0.06f;
        if (e > d) {
            scale.x = (d - kStrike_80) * 23.3333359f + 1.0f;  // 0x41BAAAAC at 0x3B1AB8 (esc208: 23.333334f is 0x41BAAAAB)
            ramp = 0.0f;
        } else {
            float rem = kStrike_84 - d;
            float inv = 1.0f / (kStrike_84 - e);
            scale.x = rem * (inv * 2.0f) + 0.4f;
            ramp = (d - e) * inv;
            if (ramp > 1.0f)
                ramp = 1.0f;
        }
        ((CStrikeSprite *)icon->tex0)->m_32 = (unsigned char)(int)(ramp * 255.99f);
        if (kStrike_80 + 0.2f > d)
            scale.y = (kStrike_84 - d) * 4.5f + 0.1f;
        else
            scale.y = 0.1f;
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
        if (d > kStrike_4c) {
            float end = kStrike_4c + 0.25f;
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
    if (d >= kStrike_84)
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
    if (d > kStrike_80) {
        float u = (d - kStrike_80) * 4.0f;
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
        if (d > kStrike_4c) {
            float end = kStrike_4c + 0.25f;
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
    if (d >= kStrike_84)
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
        if (t < g_k3895C8) {
            alpha = t * 3.0303030f;
            if (t < kStrike_48)
                scale = (1.5f / kStrike_48) * t;
            else {
                float slope = -0.5f / (g_k3895C8 - kStrike_48);
                scale = slope * (t - kStrike_48) + 1.5f;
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
    if (t >= kStrike_50)    // the game reads 0x3A55F8 here; g_k3A55F8 loses the 0x56B30 match
        return false;
    return true;
}

// 0x1C1530 CGt2dFrame::AddChild inlined into the widget (as in hud_009.cpp's SetRoot).
static __forceinline CGt2dFrame *StrikeAddChild(CGt2dFrame *parent)
{
    CFeBlock *block = parent->kids.heap->freeList;
    if (!block)
        block = 0;                              // the game's `xor eax,eax; jmp`
    else {
        parent->kids.heap->freeList = block->next;
        if (block->next)
            block->next->prev = 0;
        CFeBlock *u = parent->kids.used;
        if (!u)
            block->next = u;
        else {
            block->next = u;
            u->prev = block;
        }
        parent->kids.used = block;
    }
    CGt2dFrame *n = (CGt2dFrame *)(block + 1);
    // esc613: parent, pos and size block-relative, then the advance (esc612 form), colour off the new n
    n->parent = parent;
    n->pos.x = 0.0f;
    n->pos.y = 0.0f;
    CVec2 *sz = &n->size;
    sz->x = 1.0f;
    sz->y = 1.0f;
    block++;
    n = (CGt2dFrame *)block;
    n->colour.x = 1.0f;
    n->colour.y = 1.0f;
    n->colour.z = 1.0f;
    n->colour.w = 1.0f;
    return n;
}

// An (id, pool) pair of the score widget (+0xC0 / +0xC4 and +0x138 / +0x13C).
struct CBarSlotRef
{
    int   id;
    short pool;
};

// FUNCTION: 0x00056db0 ?Prepare@CB3HUDScore@@QAE_NHHHH@Z (MATCH m9h 3 -> 0, 70 forms: the cleared pair set up before the root, and an
// equal-arm store of m_130 on `(short)(int)r == pool`. History: m6c 3 unchanged, 50 forms 3-54: `pool ? zero : 0` gives a fresh xor (5), but in EAX with the pool in AX. h17d 3 unchanged, 14 more forms of the cleared pair. h15d 3 unchanged, 24 forms (memset local elsewhere, SetRef / ClearRef helpers, whole-struct copy, store orders): the zero register stays EAX, the game's is EDX. h13d 18 -> 3: the root through a slot, the pool
// id read before the first pair, the second pair copied from a memset pair (the game's fresh `xor edx,edx`: only a
// memset local escapes the EBX zero). Left: that zero is in EAX, the game's in EDX. Tried h13d: ~100 forms (memset
// straight into the members 13-16 with a `lea`, value-initialised structs 13-17, every order of the tail stores >= 3).
// Older: esc626 36 -> 20: the tail int stores m_c0/m_c4/m_138/m_13c through slots (they had sunk below `pop edi`); left: the m_poolId load before the c0 store, the game's fresh `xor edx,edx` for m_138/m_13c; tried: `*p13c = *p138 = 0` with plain c0 (worse), an id local read first (22); f7b: m_c0/m_c4 and m_138/m_13c are two (int, short) pairs with the same shape and the game writes the second pair from one fresh zero (`xor edx,edx; mov [138],edx; mov [13c],dx`); every form folds the zero into EBX: a short / bool / int zero local, `*p13c = (short)(*p138 = 0)`, `*p13c = (short)*p138` (20), `Set(v, pool)` / `Clear(v)` helpers on pointers (36) or on a struct view (22), four AssignRef stores (20, same as the slots), without the slots 36; esc613 162 -> 36: StrikeAddChild in the
// esc612 form (`if (!block) block = 0;`, parent/pos/size block-relative with size through CVec2*, block++, colour)
// 148, `(mask & 1) == 1` (the game's dec/neg/sbb/inc) 132, m_progress = &m_racer->progress read back 71 (the
// player/mask home swap below went with it), m_total/m_slot[0]/m_slot[1] in the game's store order 69, the reset's
// size through CVec2* 48, GetLapCount() called into a local before the pointToPoint test 36. Left: m_root loaded
// early (before the 0x110 store; root local 36), the tail m_138/m_13c from a fresh `xor edx,edx` with the ebx zero
// stores sinking below `pop edi` (chained `m_138 = m_13c = 0` 35, int local 36); older: structure/stores match; ESI/EDI/EBX homes swapped: the game homes player=EBX (loaded first from [ebp+8]) and mask=EDI, ours player=EDI, mask=EBX, so ~137 lines differ by register; the 3rd-declared param always goes to the stack; tried: 4 declaration orders, p/m copy locals, racer local; the ps2 name is CB3HUDScore::Prepare(int player, EHUDAlign anchor, int flags, int mask))
bool CB3HUDScore::Prepare(int anchor, int flags, int player, int mask)
{
    CB3HUDComponent::Init(2, player, 4, 2, anchor, flags);
    if (m_owner->layoutMode == 2)
        m_root->size = CVec2(0.75f, 0.75f);
    AdjustScalingForSplitScreen();
    m_playerIdx = player;
    CRacer *racer = &g_raceState.racerPool[player];
    m_racer = racer;
    m_progress = &m_racer->progress;
    m_on = (mask & 0x10) != 0x10;
    m_13f = (mask & 1) == 1;
    m_140 = (mask & 2) == 2;
    m_141 = (mask & 4) == 4;
    m_142 = (mask & 8) == 8;
    m_bonus = false;
    if (g_game.current && g_game.current->owner == reinterpret_cast<CTask *>(&g_game.series) && g_game.series.event)
        m_bonus = IsBonusEvent(g_game.series.event->id);
    int laps = g_game.current->GetLapCount();   // esc613: the game calls it before the pointToPoint test
    if (g_raceState.pointToPoint || laps <= 1)
        m_140 = false;
    m_pos = -1.0f;
    m_d4 = 0;
    m_d8 = 0;
    m_108 = 0;
    m_10c = 0;
    m_114 = 0.0f;
    m_11c[0] = false;
    m_11c[1] = false;
    m_11c[2] = false;
    m_11c[3] = false;
    m_11c[4] = false;
    m_124 = 5.0f;
    m_20 = 0;
    m_24 = 0;
    m_28 = 0;
    m_total = 0;
    m_slot[0] = 0;
    m_slot[1] = 0;
    m_2c = 0;
    CBarSlotRef none;                   // h13d: the second pair is copied from a cleared one (a zero of its own)
    memset(&none, 0, sizeof(none));
    CHudSprite **root = &m_root;        // h13d: through a slot, so it is loaded after the zero stores (18 -> 10)
    CGt2dFrame *n = StrikeAddChild((CGt2dFrame *)*root);
    m_node = n;
    CGt2dFrame *r = m_node;
    r->pos.x = 0.0f;        // the game's own reset of the new node's rectangle
    r->pos.y = 0.0f;
    CVec2 *rs = &r->size;   // esc613: the esc612 size pointer (pos zeros first, as the game)
    rs->x = 1.0f;
    rs->y = 1.0f;
    r->colour.x = 1.0f;
    r->colour.y = 1.0f;
    r->colour.z = 1.0f;
    r->colour.w = 1.0f;
    m_b4 = 0.0f;
    short *poolId = &m_poolId;
    short pool = *poolId;               // read before the first pair is written
    int *c0 = &m_c0;                    // esc626: slots on c0/c4/138/13c keep them above `pop edi` (36 -> 20)
    *c0 = 0;
    short *c4 = &m_c4;
    *c4 = pool;
    int *p138 = &m_138;
    short *p13c = &m_13c;
    *p138 = none.id;
    *p13c = none.pool;
    // Matching (m9h): both arms are the same and no instruction is left. The compare keeps `r` (EAX) and `pool` (CX) alive
    // up to here, so the zero of the second pair gets EDX.
    if ((short)(int)r == pool)
        m_130 = -5.0f;
    else
        m_130 = -5.0f;
    m_134 = 0;
    m_118 = g_k3A7950;
    return true;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
extern const float g_k3895C8 = 0.33f;                    // 0x003895C8
extern const float g_k3A2D50 = 2.5f;                     // 0x003A2D50
extern const float g_k3A2D54 = 0.65f;                    // 0x003A2D54
extern const float g_k3A55F8 = 0.75f;                    // 0x003A55F8
// ==== end of data ====
