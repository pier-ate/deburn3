# Matching notes: src/hud/awardmessage.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`#include "cg1/twodtext.h"`
esc176: DrawRectsRef / Vec2 (StrikeScoreDraw's ring draws)

## 0x00054CB0 CStrikePip::Setup

m20r: named constants, not literals: they move the symbols of the pool constants and with them the order of the reloads
behind the trail's second draw. m31w: every literal of the function has a name (13). Whole-program link: 12 to 18 names 0,
10 or 11 names 3, fewer 8; the harness agrees since its literal pool is filled as in the link (common/litpool.h).
(q37x) They are names of the function: the game's file has none of them among its constants, and a function's name leaves none.

## 0x00054D90 StrikePipDrawFar

FUNCTION: 0x00054d90 (m31w: 0 in the whole-program link too, all 13 constants named. m20r 8 -> 0, constants named. m18r 8 unchanged, 24 forms: reload order after the calls (game u, alpha, t, 0; ours 0, t, u, alpha) the same with
real earlier definitions, references, structs, inline arguments and the other link order; m9h 8 unchanged, 15 forms 8-110 (equal-arm float stores). m8h 8 unchanged, 12 forms: values through `* one` / `+ zero` locals 8-122, the reload order never moves. m3c 8 unchanged, 17 forms: equal arms on u / alpha 8, the two steps inside the arms 47-80, 0.8f as g_k3A5600 35. h2k 29 -> 8: the trail's fading alpha and the shrink-back's factor are ONE local (`alpha`: the game's
`movss xmm4,[col.w]; mulss xmm4,alpha`) and the two size factors are written in the products (permuter's merge_locals;
the merge with q/p named: 37). Left: only the reload order after the trail's second draw (game u, alpha, t, zero;
ours zero, t, u, alpha); no gain: declaration orders of t/u/alpha, both conditions swapped or nested (35), do-while,
the increments in the for header or as +=/*=, xa reused for xb, t exposed (95). f10b 85 -> 29: t computed after the uv/corner set-up (85 -> 67 with p declared
after corners[0]), the shrunk corners as `spr->size * q` / `spr->size * p` through CVec2::operator* (45), and the
trail block in the order u, col, w, origin.y (29). Left: `col.w * k` (the game loads col.w into XMM4, then
`mulss xmm4,k`; ours `mulss k,[col.w]`; `*=`, `k * col.w` and the store before m change nothing / 80) and the
reload order after the trail's second draw (game u, w, t, zero; ours zero, t, u, w). f16b (29, no change): an
`alpha = col.w` local read at the top of the `t < 1` block (same code); read after q with `alpha *= k`: 56.
esc384 103 -> 85: one expression `sideA * 2.0f * u * size.x` is reassociated by
our compiler (size.x * sideA * u * 2); three statements keep the game's left-to-right chain; tried for the rest:
m = k*k*2 in 2/3 statements or via kk (85/112), col.w after the corners (86), k in two statements (85);
2 statements for x 126/130, 4 statements 112, `2.0f * sideA` 103, `(u * size.x)` 111. Older: all instructions and constants match in order; remaining diff is scheduling: the game evaluates `lea eax,corners` before `lea ecx,colour` (ours the reverse, as in 0x55150), loads sideA before the *2.0 chain (ours size.x first: reassociated), and stores t after the uv zeros; tried: float loop counter, component uv/corner stores, (1.5/k)*time, ka/kb locals, u/w/col declaration orders)
Draw callback of a marker with count == 0 (ctx = the sprite's +0x20 block): a ghost trail of seven fading
copies, the marker itself, a shrink-back and, once finished, the "HUD_Strikeout" icon.

`static const float kPipPopRate = 1.6f;`
m31w: how fast the shrink-back's factor falls

`static const float kPipPopScale = 3.0f;`
m31w: size factor the shrink-back starts from

`static const float kPipIconTime = 0.95f;`
m31w: from here on the finishing icon is drawn

## 0x00055150 StrikePipDrawNear

FUNCTION: 0x00055150 (m13r 24 -> 0: h written out as CVec2(size.x * 0.5f, size.y * 0.5f) puts the reload of hx behind the literals; n read volatile behind the first zeros. Before: m12r unchanged, 24 forms: n read later 24-158, a block border anywhere 18-85;m9r unchanged, 22 forms on m10h's volatile n (14 where n is declared, 8 at its best place): equal arms, `* one`, a second variable or a volatile read for hx never move its reload behind 0.5 and 0; m10h 67 -> 24, 60 forms: `(h.x * one) * Cos(a)` loads h.x first, which also puts scale in XMM1.
With n read volatile right before `corners[0].x = 0` (not kept) it is 8, all 157 instructions right: only the reloads after the
draw call stand in another order (game 0.5, 0, hx; ours hx, 0.5, 0). hx through `* one` 8-117, borders 8-12, hx behind the vectors
72, fewer or more vectors 8. History: m8h 67 unchanged, 36 forms on m1c's 41: `* one` on every operand of scale, h and f, scale formed before or
around the alpha, borders: 41 or worse. m5c 67 unchanged, 23 forms: on m1c's 41, equal arms or volatile reads on scale, h.x and the cosine all
stay 41; what is left is one choice, `scale` formed in XMM1 (ours XMM0) before f * 6. m3c 67 unchanged, 38 more forms on m1c's 41 (the volatile read must be the one into n; in the product 101):
scale's constant loaded first through a local, helpers, volatile, equal arms, one-pass loops all 41 or worse. m1c 67 unchanged, ~50 forms: a volatile store of `h.x * Cos(a)` into h.x gives 49, with a volatile read of ctx->count 41; not kept (volatile without a match), pointer / helper / CVec2 temporary forms of the same store 67. i2d 67 unchanged, 20 forms of h, the colour and the corners (83 at best). h15d 67 unchanged, 29 hand forms + 313 climbed (h.x / scale / cosine forms, the count read elsewhere). h13d 79 -> 67: both corner / uv pairs are set before the half size (~750 more forms of the
set-up order, the running values, scale, cosine and negation climbed: 67 at best). h2k 147 -> 79: `origin` is ONE vector declared before the loop (pos + half) whose x is the running x (128: the game's x slot is the origin the draw call takes), and the scalar hx is computed before the vectors (79); every stack slot now agrees. Left: the game converts ctx->count from memory (ours from EBX), stores hx/origin.y after the zeros, forms scale in XMM1 (ours XMM0) and does `mulss h.x, cos` then falls through to a re-read of h.x (ours loads the cosine first and jumps over the reload). No gain (about 190 variants): scale/cosine/phase named or merged, h.x * cos orders, one half vector for both, count named or read again, for loop 193, `h = h * scale` 171; permuter 600 s: 55 only by dropping the cosine product (wrong code, not applied). w26a 173 -> 147:`corners[1] = spr->size` and `int n = ctx->count` are the first statements (the game loads size.x/size.y and the count into EAX/ECX/EBX before the xorps; 173 -> 163 -> 147); left: the loop keeps x in XMM6 (movaps) and spills it after the comiss, the game stores x at once and uses no XMM6; the temporaries' slots (game 0x38/0x3c, ours 0x28/0x2c); esc428 269 -> 168: the pip loop is a do-while (the game has no zero-trip test: `jmp` into the body, `dec ebx; jne` at the bottom), uv/corners are hoisted and written element by element like StrikePipDrawFar's (uv[1] = 1 first, corners[1] = spr->size, zeros after; the loop overwrites corners), half.x is a scalar `spr->size.x * 0.5f` (the game keeps it in XMM1, separate from the CVec2 half), x from `(float)ctx->count` before n. Left: the CVec2 temporaries' copy chain for half/centre (ours 11 more insns) and the slot layout. Older: ~159 diff lines: the guard/static, texture bind and call set-up shapes are right, but the game keeps the loop count in EBX and 0.5/0.0 in XMM3/XMM4 across the draw call while ours allocates differently, and it stores corners[0]/uv zero late; tried: corners hoisted vs in-loop, CVec4 copy-init vs assign, uv store order)
Draw callback of a marker with count > 0 (ctx = the sprite's +0x20 block): `count` pips in a row, each
one a textured square that pops in (grows and wobbles) in turn as the timer passes its own phase.

`int n = *(MATCH_VOLATILE int *)&ctx->count;`
the game reads the count from memory again below (m1c, m13r)

written out, not `spr->size * 0.5f`: h.x and hx are then one expression to the compiler, which
reloads hx after the literals behind the draw call, as the game does (m13r)

`a = a * a * 100.530968f;`
32pi (0x42C90FDB at 0x3B1FD4; esc208: was 100.53096f)

`h.x = (h.x * one) * Cos(a);`
h.x as the left factor (m10h)

## 0x00055400 StrikeScoreDraw

FUNCTION: 0x00055400 ?StrikeScoreDraw@@YAXPAUCHudSprite@@PAX@Z
esc676 (14 -> MATCH). Harness: the real batch2d.cpp Draw2DRects / Flush2D / Set2DMode (awardmessage.r2d6.cpp)
14 -> 7. `tex` declared after col.w (29 against the old stand-ins) 7 -> 1. Third ring `off.x = 0.0f - off.x`
instead of `off.x = nx` 1 -> 0: a copy from a named local is copy-propagated (the later `0.0f - off.x` read nx's
home [esp+0x18]); the repeated expression is CSE'd for the store only and the later read stays on off.x
([esp+0x68], 0x55542). Without effect at 1: neg.x/neg.y + CVec2(neg) for the fourth ring, off.x through a
`const CVec2 *`, `0.0f - off.y` for ny; `off.x = neg.x` 111.
History (when NONMATCHING, esc579: 14 kept: 8 operand orders/locals for the k products (k, inv, kx locals, field stores, y first) 14; tex declared after col / Set2DTexture(ctx->font->texture) 29; permuter 392 variants 14; esc251: 1021 -> 14 with decompdecomp's body: the corner loop scales TWO corners per rect (the game's 4x-unrolled 8-corner loop; ours scaled only n), the tex local, size.x * (k * inv), the (-x,-y) offset written field by field into a CVec2 passed as a copy; left: k/product XMM pair swapped (game k = XMM1) and one store scheduled earlier. Older: esc176: the two ring offsets as Vec2(...) reference temporaries through cg1/twodtext.h's DrawRectsRef (the game copies them through a temp into one slot, [esp+0x58]): 1030 -> 1021, the ring-draw blocks 0x554BE-0x55586 now nearly equal; the bulk of the score is the scale-about-centre corner loop (game 258 insns at 0x55650, ours a 128-insn loop) and the frame (0x74 vs 0x54); earlier notes: semantics follow the Ghidra pseudo-C (5 draws, scale about centre, additive pass) and the frame/prologue/ctx-spr homes are close, but the game frame is 0x74 (ours 0x54-0x44): its CVec2 operator temporaries for the offset/negation chain and the corner loop occupy more slots, ESI/EDI are swapped (game ESI=ctx, EDI=spr) and the first offset is (inv*K)*size.x where ours reassociates to (inv*size.x)*K; tried: CVec4 col zero via _mm_setzero_ps vs scalars, operator- negation vs float locals, index vs pointer loop, stepwise d=*p-c, ctx-first declaration)
Draw callback of the score text (cdecl): the digits are drawn four times offset to the corners (black, the
outline), once in the sprite colour, then scaled about their centre and drawn again in additive mode.

## 0x00055C90 StrikeIconStart

FUNCTION: 0x00055c90 ?StrikeIconStart@@YGXHPAUCB3HUDPrimaryMessageHandler@@PBUCVec2@@PAUCHudSprite@@PBGHH_N44@Z
esc667 (35 -> MATCH): the title pivot and maxWidth live in an inner block that ends after SetPromptText, and the
pip's origin is its own local declared in the pip block: an address-taken local only gives its stack slot to
later temporaries when its SCOPE has ended (the game reuses the pivot's slot [esp+0x38] for every later CVec2
operator result). One function-scope `p` for both: 35 (30 stack-slot rows); the org local without the block: 46;
`CVec2 org; org = ..` (declaration split from the assignment): 9.

`{`
the title's block: its pivot's slot is reused by the operator results below (esc667)

## 0x00056200 CB3HUDPrimaryMessageHandler::CreateScoreObject

FUNCTION: 0x00056200 ?CreateScoreObject@CB3HUDPrimaryMessageHandler@@QAEXH@Z (esc674 MATCH 18 -> 0, harness only: the real SetupFontText 0x1C1B20 + HudFontTextWidth + Alloc 0x1C6850 bodies in harness/hud/awardmessage.font.cpp instead of the driver's models (the real Alloc alone: still 18); history: esc257: &g_font in a driver escape array (ddc's context; the font is loaded elsewhere) moved the g_font load to the game's place, 32 -> 18 (= ddc); left: tex0/base.y load order and the anchor.y store. Before: scheduling only: game loads tex0 before base.y and stores anchor.y after the addss, and loads g_font after the tex1 store; parent local declared after the anchor copy took 34 -> 32; tried: parent inline in the Alloc call 45, front local before anchor 32, split anchor.x/.y copy 69, parent before anchor 34; suspect: SetupFontText stand-in/arg scheduling; esc291 (18 unchanged): `CVec2 anchor(base)`, `anchor = base` after the declaration, a tex0 pointer local, `anchor.x +=` twice, and the real CFeTexDict::Alloc body (free-list writes) in the driver instead of the pure leaf stand-in: all 18; esc667: the anchor copy split into member statements around the parent load / the += (x, parent, +=, y 60; x, parent, y, += 69; x, +=, parent, y 54; x, +=, y, parent 60; parent, x, +=, y 49; x, y, parent, += 70; `CVec2 anchor(base.x, base.y)` 70): the struct copy is right, only its y half is scheduled late; permuter 420 s 18 -> 17 (a flagged form, not applied); best score 18)

## 0x00056300 StrikeIconSpinIn

FUNCTION: 0x00056300 ?StrikeIconSpinIn@@YA_NPAUCB3HUDPrimaryMessageHandler@@@Z (m20r 6 -> 0: the constants are named `static const float`s, see below. Before that: m18r unchanged, 31 forms: reload order game 0.5, t, 1.0, ours t, 0.5, 1.0 in all of them; m15r unchanged, 13 forms: t read again through volatile at the arm's end, after k or in a local, with and without equal arms 16-81; m9r unchanged, 21 forms: with 0.5f in a real local (volatile read of a pool object, 22) the reloads come in the game's order half, t, 1.0f, but the local then has a slot of its own; read from an opaque const object 0.5f is reloaded last (t, 1.0f, 0.5f: 7). A local that VC knows to be 0.5f (equal arms, if / else, steps, static const array) is folded: 6; m10h 6 unchanged, 9 forms: the ramp, the test or the half through inline helpers, a second t, 0.5f named 6; the whole score block as a helper 56. m9h 6 unchanged, 14 forms: equal-arm compound floats 6-87, the reload order never moves. m8h 6 unchanged, 10 forms: t through `* one` / `+ zero` 40-66. Only the order of the 0.5f / t reloads after SinCosVec2 is swapped (game xmm6=0.5 first, then xmm5=t); fixed: tex0 local after the rise if, rise as two statements; tried: 0.5f<t, k before the call, split f, half local, reload t in score block 67; esc223: icon->time at every use 93, named half / k folded / nested score if 6; SinCosVec2 stand-in without XmmBusy8 69, g_fp 45, asm subset clobber 108; suspect: rematerialisation order after the call; esc322 class: reload order of three values live across SinCosVec2 (the real 0x486E0 body is a leaf using XMM0 only, yet the game reloads XMM5-7: the game's caller treats it as clobbering all XMM, as XmmBusy8 does); esc563 (6 each): k before the call with `0.5f < t`, k folded into `sc * (..)`, extra parentheses on the t - 0.5 and icon->time reads; `d = t - 0.5f` shared by the test and f 51; 500 s permuter --gen mix 6; esc658: no new source form tried (read only): the three reloads are compensation code at the end of the call block for values the other path keeps (t XMM5 from entry, 1.0 XMM7 from the fade test, 0.5 XMM6 from the pos sum), wanted only at the join's `comiss xmm5,xmm6`; the game's order 0.5, t, 1.0 is neither register order, first-definition order (t, 1.0, 0.5) nor next-use order, and `0.5f < t` compiles to the same comiss, so no statement order is left to try; best score 6)
f3a (10 forms, none kept): the three reloads are ordinary instructions scheduled into the middle of the call
block (after the k product), so the order is the one they were inserted in. Tested whether a later-created
variable for t would follow 0.5: a `float u = t` copy for the spiral and score blocks 6, the spiral block in a
__forceinline (pos, t) helper 6, the score block in one 13, `0.5f < t` / nested score ifs / `0.7f > t` 6,
`t > 0.5f && icon->score` 22, `!(t >= 0.7f)` 26, f set in an else arm 24.
f38c (16 forms, none kept): the reload order does not follow use counts (icon->time re-read in the scale test or
the fade test, an extra 0.5f use, one 1.0f use fewer: still t, 0.5, 1.0 in ours, scores 20-32); the CVec4 forms
around the call change dead tuples but not the order: `CVec4 sc = SinCosVec2(..)` 15, `sc.v = SinCosVec2(..).v`
45, `sc.v = (sc * k).v` / one expression / a second `off` local / `pos += CVec2(sc.x, sc.z)` 6; k before the call 6.
First stage of the icon: the back plate drops in while the icon spirals in (sin/cos of two
angles), and the score text fades in from half a second on. Runs until 1.5 s.
m20r: named constants, not literals: each one takes a symbol in VC's constants chunk, which moves the pool constants'
symbols and with them the order of the reloads behind SinCosVec2 (9 to 13 names 0, 1 name or literals 6).

(q37x: names of the function, not of the file: the game's file has none of them among its constants)

`static const float kSpinAngleX = 53.4070778f;`
17 pi (0x3B20E0; esc208)

## 0x00056570 StrikeIconHold

f38o, StrikeIconHold 0x56570 (23 holds; docs/research/batches/f38o.md): slot map, game: size (+ the ftol temp)
at [esp+8], {ctor temp 1, operator* result 1, operator- result 1, half2} at 0x18, {sx, half, ctor temp 2, the
second block's results, c} at 0x20; ours: {ftol temp, ctor temp 1, results 1} at 8, {sx, size, half2} at 0x18.
tools/namesearch.py: INSENSITIVE (names and declaration order of size / half / pos / half2 / pos2 / c). All 23: a
named `scaled` local copied into size, no half and / or no pos locals in either block, half / pos declared apart
from their first assignment, pos shared at function level; half shared at function level 31.
FUNCTION: 0x00056570 StrikeIconHold
(h14d 23 -> MATCH: the two scale factors are the x and y of one CVec2, which moves `size` below the temporaries. Before: w21a: twin StrikeIconBurstOut 0x568A0 (same TU) has size at [esp+8] with the operator* temp above it, as the game's Hold does; its `size = *(CVec2 *)&icon->width * scale` is one product by one float, Hold's is two scales, and field-wise `size.x = ..; size.y = ..` (no ctor temp) is 112; our slots: sx shares the slot of size (0x18), ctor temp at 8; game: sx shares the slot of the third CVec2 group (0x20), size at 8, temp at 0x18; stack slots only: sx spill game esp+0x20 ours 0x18, CVec2 ctor temp / operator* copy slots [8,c] and [18,1c] swapped; XMM fixed by `rem * (inv * 2.0f)` with no span/k locals; tried: block-scoped size, one-expression pos, sx at top, shared half/pos, size scoped in the if; esc223: CVec2(sx, sy) scale vector 59, size declared before c 23; suspect: CVec2 temporaries structure, maybe a Place-like helper (esc51); esc667: the game has `size` at [esp+8] (lowest) and the ctor temp + operator results at 0x18, ours the reverse; a __forceinline (w, h, sx, sy) or (const CVec2 &, sx, sy) scale helper with a named r, size at function level or in the block: 23 each; a helper returning `CVec2(..)`, `CVec2 size = CVec2(..)` or `CVec2 size(..)` in the block 112; a second size2 for the tex2 block (value or const reference) 34; StrikeIconStart's inner-block lever (esc667) does not carry over; best score 23)
Hold stage: from half a second after the icon's duration the plate squashes (width and height scale
by different curves) while its alpha byte ramps; the score text spins out and is freed at half a second.

`scale.x = (d - krSquashFrom) * 23.3333359f + 1.0f;`
0x41BAAAAC at 0x3B1AB8 (esc208: 23.333334f is 0x41BAAAAB)
