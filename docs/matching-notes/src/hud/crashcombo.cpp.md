# Matching notes: src/hud/crashcombo.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`static const unsigned short kSpaceText[] = { ' ', 0 };`
at 0x00388678 (q24x: constants of the file, not literals, which are one object for the program)

## 0x0004E3B0 CHudSprite::SetPopupBar

`const CVec2 *uvs);`
0x001C7710 (the game's order, esc99/esc100)

esc44 wrapper (esc72): HudDrawPopupBar realigns; its direct call into FormatScoreLine -> WStrFormat took EBX
(WStrFormat's arg4) away in the whole program.

## 0x0004E450 HudDrawPopupBar

FUNCTION: 0x0004e450 HudDrawPopupBar
m6c 35 -> MATCH: FormatScoreLine's `add esp,8` stands before the measuring because a block ends there: the font read (volatile,
16 without it) and BLOCK_BORDER, core/conv.h (27 without it; 30 C++ forms leave a compare or change the registers). size.x is loaded
before pos.x with a volatile read (6 without it), and both 0.5f are the object s_half is set from (0x3B1684, 25-30 with one).
History: (m3c 35 unchanged, 25 forms: the late `add esp,8` moves in none of them (blocks, one-pass loops, wrappers, a switch), nor in the link (33). m2c 35 unchanged: a volatile read of size.x in at.x 33, plus equal arms on
MeasureFontAdvance's font 29, then only the early `add esp,8` after FormatScoreLine is left; an alignment need in the callees
does nothing. i6p 42 -> 35: the corner loop is a for loop with a one-pass inner loop, which stops the unrolling. Left: the pop after FormatScoreLine, size.x before pos.x in at.x (30 more forms: no change). i2d 42 unchanged, 18 loop forms (for / while are unrolled by four: 471-974). h17d 42 unchanged, 41 forms: the corner loop with its own count test (inlined helper 44, a `short` index 77, a pointer end 62, int for loops unroll: 525), the stack pop, at.x. h7d: 42 with FormatScoreLine 0x4ED40 as (buf, size, index, msg) (merge item),
57 without. The harness was at fault: with the real render2d/batch2d bodies (.r2d6.cpp) and without the
call-free SetPalette stand-in the slots agree. Then: the line width in its own variable before `slide`, the midpoint in two
floats, idx-- after the colour. Left: `add esp, 8` right after FormatScoreLine (ours defers it), the corner loop's own
`test n / jle` in front of the do-while (for loops unroll 4x: 529+; guards on n / j / a bool / in a helper are removed),
size.x loaded before pos.x in at.x (12 forms: no change), two loop pads. h5h: FormatScoreLine 0x4ED40's order (buf, size, index, msg) gives 178 (its header is
shared: merge item). No gain: `at` / `scale` built whole (191-209), the corner scale about c as CVec2 products (230+) or as a
helper with its own count test (195). Older: w51r 187 re-read, no source change: the game's float temps sit at [esp+0x18..0x2c] (clamp lo/hi/result 0x24/0x28/0x18, lead 0x28, grow 0x2c) where ours sit at 0x10..0x24, nothing in the game touches [esp+0x10..0x17]; the scale product temp and the corner-loop `c` share [esp+0x30] in the game (ours 0x20 / 0x30), the loop's `*p*f+c` result temp is [esp+0x50] (ours 0x90, next to col); so the game's low area holds two more 8-byte objects than ours and its CVec2 products are shared expression temporaries; w49af 187 re-read, no change: frame 0x114 agrees; the game's slots sit 8 (clamp temp 0x18 vs 0x10), 16 (scale temp 0x30 vs 0x20) and 32 (zero 0x58 vs 0x38) bytes above ours, so it holds extra low locals; the Lerp temp and col share [esp+0x80] in the game (ours separate 0x90/0x80); moving `zero` beside offs[] 212; esc453: CVec2/CVec4 operator form (scale = size * kPopScale
as a .data CVec2, offs[1]/offs[3] = CVec2(0,0) - .., col = Lerp(..) * colour, corners scaled by `*p = *p * f + c`
in a do-while over a walking pointer: the for form unrolls 4x), s_half initialised from g_k3B1684 (the game's
guard-bit dynamic init), ClampF for the two clamps, f = LerpF(1.5, 1, grow) (the game's grow * -0.5 + 1.5),
ctx->owner re-read at every use, and an opaque Flush2D stand-in (Set2DTexture's texture in ESI); left: stack
slots (the Lerp result gets its own slot instead of col's, every scalar/CVec2 local 8-0x20 lower), the
corner loop's `test n` before the loop (ours none), FormatScoreLine's `add esp,8` deferred; tried: declaration
order of buf, `col *= colour`, `if (j > 0)` around the do-while (removed by the compiler), operand order of
at.x and the 25*slide product (the compiler picks it); esc669: scope forms, all 187 with identical code: the
Lerp result as a block local `{ CVec4 l = Lerp(..); col = l * colour; }`, `CVec4 col = Lerp(..); col = col *
colour;` (also as two assignments), buf declared at the top, offs[0] through a block local; worse: the block
local assigned instead of initialised 202, zero declared beside at 214)
Draws the score lines of the pop-up's message ring (CFxSlot ctx->owner, NextEntry 0x17AE50 from the slot's
newest entry) right to left from the sprite's right edge: each "[+ ]<msg> " (FormatScoreLine) is laid out
slanted (LayoutSlantedText), drawn four times as a black outline offset by +-(1.2 sx, 1.2 sy) and once in
the colour (white over the bar colour, faded in by the timer). The timer (ctx +0) first scales the newest line
in from 1.5x about its centre (t <= 0.5 s), then slides it in from the right (0.5..0.6 s).

esc453: written in CVec2/CVec4 operator form like the game (operator* result copied out through
integer registers, offsets as differences from the zero vector, the colour as an inlined Lerp)

## 0x0004E960 LayoutSlantedText

FUNCTION: 0x0004e960 (MATCH, m10r 8 -> 0: the reference to c[3].x is taken before c[0] = c[1], as in the twin 0x1C1CB0 (m10v). Older:
h9d 140 -> 8 once g_2dCorners / g_2dUVs are one object (cg1/twod.h, build/agent_h9d/
verts_apply.py; with two arrays this body scores 173, VC then moves the UV copies over the corner stores): the write
pointers right after the first Find, the skew helper with x by reference and y by value, c[0] = c[1] after the second skew,
uv[0] = uv[1] after the fourth. Left: one tie, the game spills and advances c[3]'s pointer before c[1]'s, ours after (the
twin 0x1C1CB0 has the same two rows); about 3,000 forms: none below 8. h8d 331 -> 140: the skews through an inlined helper on `CVec2 &` (-> 279), slant in three
statements, `off +` first (-> 210: 0.0 is now hoisted into a register, as in the game), the mixed corners through SetXY,
which loads x and y before either store (-> 140; 198 with c[0] copied after the second skew). Left: the game reads the
skews' y through the base pointer and copies c[0] after two of them; the first Find's registers. 1060 more forms: none lower. w51r 331 unchanged (re-read: conv SAME; `unsigned short ch = *text; font->Find(ch)` identical build; the diff is the first Find's homes, game char=ECX font=EDI spr=EBX vs ours char=EDI font=ECX spr=ESI, then XMM numbering: the game keeps its constants in XMM2/4/5/6/7 with XMM3 as the only temporary, ours uses XMM0); w49i 331 unchanged: read first, conv SAME; `0.0f <= g->uv.x` is the same code (the game keeps 0.0 in XMM7 hoisted out of the loop and compares `comiss xmm3,xmm7`, ours `comiss xmm0,[pool 0.0]`); the c[1]/uv[1]/c[4]/uv[4] y copies are movss through XMM3 in the game (value reloaded from the c[2].y / uv[2].y memory, not forwarded), dword copies in ours; w27c 441 -> 331, block by block against the game: (1) the size is ONE stack
CVec2 updated in place, `size = font->texSize; size = size * *scale; size = size * 25.0f` (the game copies texSize
to [ebp-0x30] as two dwords, multiplies with scale->x loaded first, and assigns each product back to that slot);
(2) bottom and slant come before it (with (1) the convention stays scale=EAX/offset=ECX, unlike esc444's form);
(3) uv[2] = g->uv + g->uvSize, re-read from the glyph, not uv[3] + ..; (4) c[1]/uv[1]/c[4]/uv[4] component-wise
(the 0x68 frame, no c[4]/uv[4] induction pointers); (5) the loop's Find re-reads g_graphicsManager.m_font; (6) n unsigned (ja).
Left: the game keeps 0.0 in XMM7 for the uv.x test and uses XMM3 as its one temporary (ours compares with the
pool 0.0 and has a register spare); in the component-wise copies the game moves x as a dword through the
induction pointer and y as a float through XMM3 from [base+ofs], and re-reads c[n].y for each slant line, where
ours forwards c[2].y into c[1]'s and c[2]'s slant (one shared product); the first Find's registers (game: char
ECX, font EDI, spr EBX). Tried: `c[1] = c[3]; c[1].y = c[2].y` (struct copy then y: 418, the sums are forwarded
from their stack temporaries). Earlier notes: semantics and frame style reproduced (ebp frame, memory round-trips of the CVec2 temporaries) but the pointer homes differ: the game keeps induction pointers for c[-1],c[0..3] and uv[-1..3] (c[4]/uv[4] via c[0]/uv[0]+0x20), ours keeps ~12 and a 0x94 frame vs 0x68; the game compares n unsigned (ja); tried: texSize local, unsigned n, += vs a=b+a stores, off declared late; esc224: game scale/offset=EAX/ECX, ours ECX/EDX under every declaration order (register params last, swapped: 435-439), so EAX is taken by the body, not the declaration; esc444: `size` computed BEFORE bottom/slant gives the game's convention (scale=EAX, offset=ECX; convverdict SAME, 441 vs 439: a param read early is registerised, spr read first took EAX); the driver's register text/spr were not the cause (stack buffer + global spr: identical). Writing c[1]/uv[1]/c[4]/uv[4] component-wise gives the game's 0x68 frame and drops the c[4]/uv[4] IVs (276 insns vs 279) but flips offset back to EDX (467-473); c[4]/uv[4] alone 453)

`float &x3 = c[3].x;`
named before the copy: orders the walk pointers of c[1] / c[3] (m10r)

## 0x0004EF50 CB3HUDCrashCombo::UpdateTransition

FUNCTION: 0x0004ef50
j1p (16 -> MATCH): the position is one whole vector sum, CVec2(t * 0, h * t) + base. base.x is 0 and VC folds the `+ 0`, but it
counts as a use of the zero first, which then takes XMM1 before t. Older notes: (w21a: twin 0x4E1B0 (hudcomponent.cpp, the same UpdateTransition slot of CB3HUDComponent) is not the same shape: it compares t against a memory constant (`ucomiss xmm2,[0x3b16e0]`), has no shared zero register and no t*0 product, so only its t-in-XMM2 start agrees; its source offers nothing to port, score stays 16 (13 regalloc: t XMM1/zero XMM3 vs the game's XMM2/XMM1); only the XMM allocation: the original keeps t in XMM2 and the shared zero in XMM1 with the constants loaded k5b4-32, t*0, k58c; mine swaps t/zero (XMM1/XMM2) and loads in another order; tried: local rest/slide, u copy (t then XMM2 but the branch layout changes), temp CVec2, mul order, p.y first, literal-first compares (30), named zero local (26); esc154: a `CVec2 base(0, bottom - 32)` local declared after the fadeIn flip gives the game's order (base.y sub first, then t*0, then height*t): 26 -> 16, left: t/zero/base in XMM1/XMM3/XMM2 vs the game's XMM2/XMM1/XMM3 (pure regalloc; base declared at the top or before the flip 31-35, x as base.x*t, a dir vector, ctor form all 16); esc580: `float u` copies of t (if 22, ternary 20), `colour.w -= t` (16), zero-compare first (61), permuter 600 s (16); esc667: `p = base + offs * t` with a CVec2 offs(0, height) (also direct into pos, and offs * t + base) 60, a named `one`, p.Set(..), a CVec2 temporary into pos, `w = 1 - t` before p, `t * 0.0f + base.x` (the + 0 folds): all 16; __forceinline helpers for the done test 16, the flip 22, the slide tail (template over the two sprite types) 50; best score 16; f38j: the zero takes the LAST XMM home in every form (ours one/t/temp/zero = XMM0/1/2/3, the game one/zero/t/temp), also with a separate post-flip variable (if/else 20: t XMM2 as the game, u XMM1, zero XMM3; `u = t` copies 22-24); named zero / one locals in both orders, `0.0f * t`, p declared before base, height-first sums, a CVec2 offs(0, height) also as the compare's zero: all 16; literal-first compares 21, a (0, 1) direction times the distance 29, p.y first 36, the whole body as a static inline 62)
Slides the bar sprite in from below and fades the root sprite's alpha.
