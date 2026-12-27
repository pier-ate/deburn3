# Matching notes: src/cg1/render2d/render2d_005.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`#include "cg1/twodtext.h"`
esc176: by-reference draw helpers of the text callbacks

## 0x001C1060 FeWrapLine

(sv11_09: score 40; storing *next before *cursor in the early exit fixed that exit; left: the newline and flag/limit
returns still pick ECX for `next` (game EAX) and XMM0 vs XMM2 for the flag-return sum; a local `r`/`w` before the
*next store made it worse (43/52))
(esc107: 40 -> 15: the flag/limit return folds its sum into x first (`x = (x - g->advance) + ...; *next = text - 1;
return x * texSize`), which gives the game's XMM2 sum; left: only the scratch register `next` is loaded into at the
four returns (game EAX/EAX/ECX/ECX at +0x157/+0x182/+0x19a/+0x1d1, ours ECX/ECX/EDX/EAX) and the early exit's two
stores (game *cursor then *next; that source order gave 47 here); best score 15)
m12v (15 kept, 64 forms; 9 not kept): `next` read volatile before `*cursor = text` in the early exit (13), plus the flag / limit return's store in
equal arms (`const unsigned short **n = next; if ((int)n > (int)text) *n = text - 1; else *n = text - 1;`): 9. That turns three returns right; left
are the newline return (next in ECX, game EAX, its store before the movaps) and the last return (next in EAX, game ECX).
The same store in equal arms at those two changes nothing, volatile there 9-14, a border 20.
FUNCTION: 0x001c1060 FeWrapLine
t5x 15 -> MATCH, plain C++: the break return (`*next = brk; return best * ..`) stands written out at its three places, not behind a shared
goto label: each copy takes one step of the EAX / ECX / EDX rotation before VC joins them. The early exit stores *cursor first.
Superseded notes: (15; m16v unchanged, 19 forms: the result through one variable 15, the last return written first 71-95; m9v unchanged, 53 forms: 13 again only with m4c's volatile read, `next` in equal arms 15-88. m4c 15 unchanged, 25 forms: 13 with `next` read through volatile before `*cursor = text` in the early exit (that exit then agrees), not kept. h17d 15 unchanged with h15w's parameter order, 31 forms of the six `next` stores (an EndLine helper, references, value before store): 15 at best. Convention, block layout and arithmetic follow the game (score 47,
from 265 as drafted); left: register picks only: the early exit and the newline return load `next` into ECX
(game EAX), and the flag/limit return builds its sum in XMM0 (game XMM2, the x register); tried (M6): text
walked in place (no separate p: gives cursor=ECX/text=EDX), a reference alias (made text a stack param), one
shared atBreak block, `x = ...` before that return; esc234: `*cursor = text` before `*next = text` in the
early exit (15 -> 22: the game stores *cursor first but loads `next` into EAX before it); f38g/f38i
(build/agent_f38g/wrap_a.py, build/agent_f38i/p6.py, p10.py): `*next = *cursor = text` 22, `*cursor = *next = text`
15, `*cursor = text; *next = *cursor` 22, a for(;;) skip loop 22; the newline arm as `if (e < limit ||
!sawSpace) {..return..} goto atBreak;` 19, the tail's `if (brk) goto atBreak;` first 83, the space arm as
`if (!brk) goto tail; goto atBreak;` 15; declaration orders: sawSpace, limit, c 15, limit, c, sawSpace 42, c
first 111, sawSpace, c, limit 90, brk at the top 71-72, best at the top or after brk 15, brk before g 51, x
before `c = *++text` 15, sawSpace declared late 66-77. Left: six `next` loads, game EAX at four and ECX at
atBreak / the final return, ours EAX, ECX, ECX, EDX, EAX, EAX; best score 15. `best` is left uninitialised as in the game: on the
no-break exit with flag set the game returns whatever its home slot (the flag argument's) holds)
Skips leading spaces/newlines (stores the line start in *cursor), then walks the line measuring in font
units: a newline ends it; past the width limit the line breaks at the last space (or, with `flag` and no
space yet, at the current character). *next gets where the next line starts; returns the line width.

`if (e >= limit && sawSpace) {`
t5x: the break return written out at all three places (joined behind the register choice)

A CVec2 without its 8-byte alignment, for DrawFontString only. i9t: as long as DrawFontString holds a CVec2, every
caller that keeps an aligned stack gives up merging its `add esp` (ShowDiscError 0x214B0: 63 in the whole-program
link, 0 with this type). The aligned CVec2 is also what gives the function its EBP frame, so the frame pointer has
to be asked for. A matching aid, not a claim about the original source; other compilers use CVec2.

## 0x001C1250 DrawFontString

FUNCTION: 0x001c1250
esc252 (ddc's form; was 108): the pen is a vector (x, y), corners/uvs declared together and filled
with vector operator expressions in the order corners[0], uvs[0], corners[1], uvs[1] = uv + uvSize.
Draws a zero-terminated wide string at (x, y): one textured rectangle per glyph, the pen advancing by each
glyph's advance. The first glyph's offset is taken off the pen so it lands on x.

## 0x001C1610 FeFreeRootSprite

`list->used = block->next ? block->next : 0;`
i4w: the null test sets the ECX / EDX order of the push

## 0x001C17A0 CGt2dScene::SaveRect

f38i: component loops, not six named stores. VC unrolls them into the same six stores, but the
unrolled loop keeps its base pointer in a register (`add eax,0x20` after the two folded pos stores).

## 0x001C17F0 InitPoolView2D

FUNCTION: 0x001c17f0 ?InitPoolView2D@@YAHHHPAUCSpriteView@@H@Z
f38i 9 -> MATCH: SRect2D::SetUnitSize fills size and colour with component loops (see there); the six named
stores gave `add eax,0x20` before the b.pos stores (9) or all eight stores folded to [eax+0x20..0x3C] (10).
g21 42 -> 9: `bytes` is also CPool::Init's sixth argument (memoryBytes, never read by Init and dropped by
LTCG): its second use keeps the computation above the call in EDI, layers stays in ECX and view arrives in EDX.
Gives the view its root node, initialises the node pool behind it and returns the end of the
pool memory (size is the address of the root; layers the node count).
g20: bytesLeft (the caller's remaining buffer size) is never read; InitSpriteView 0x1C6660 needs the argument
to MATCH (see its note), and LTCG drops it from the convention here. g21: CPool::Init's memoryBytes is the
same kind of parameter (a size only a debug check would read).
g22 (26 variants, build/agent_g22/v6..v10.txt), the b.pos rows: VC folds `base + 0x20` into every store
whenever the m_root load has more than one use (all eight stores at [eax+0x20..0x3C], score 10), and keeps
`add eax,0x20` only for a single-use load (score 9, all eight through the sum). The game has both at once
(two folded pos stores, then the add). Score 10: pos through a root local / root-level helper / (pos, rect)
argument pair / the rect passed twice, `r[1].pos` then `r++`, an int-typed or (int)-cast base + 0x20, a
rects[2] array indexed by a constant-propagated parameter, two loads with no store between. Score 9: pos
through a CVec2 pointer, a ZeroV2(CVec2 * / &) helper, float-array stores, a two-pass loop over rects[]
(VC unrolls it into the same code). `pos = CVec2(0, 0)`: 110. Not a root of any other whole-program loser.

## 0x001C1B20 CFeSpriteDef::SetupFontText

FUNCTION: 0x001c1b20 ?SetupFontText@CFeSpriteDef@@QAEXMPAUCFont@@PBUCVec2@@1PBUCVec4@@PBGP6AXPAU1@PAX@Z@Z (esc573 MATCH 12 -> 0: named `sz` for the size store only, declared before off; history: esc571 27 -> 12: the font, text and 1/w stores through named pointer locals (esc569's punned-store form; any one or two alone: 23-27) give the game's store schedule; left: only stack slots, every CVec2 temporary 8 bytes higher than the game's (esp+0x10.. vs esp+8..); tried with the locals: temporary off, off assigned later, block-scoped off, named sz (40) / sz for the multiply only (12), size through a CVec2 pointer (19), a dead CVec2 at the top (76), permuter 480 s: 12. Before: 17 instrs differ: the 1/w store is scheduled after the font/text stores and the CVec2 temporaries sit 8 bytes higher in the frame; tried: operator forms, local order, sz local, member-order, hoisted inv; esc68: CFeSprite::Place with named/temporary sz (moves height to the stack), SetupRect body as a local helper (not inlined), off reused for size, block-scoped off, temporary off: slots never move; game: operator r temps at esp+8, off 0x10, size temp 0x18 (three slots); ours: r 0x10, off and size temp share 0x18, 8 unused; sv22_02 tried: named sz for both uses (slots = game but height moves to the stack, ret 0x18, score 48), sz named after pos, sz function-scope + block-scoped off, operand swap sw*pivot, sw before the inv store: all 27; suspect: an inline helper taking sz by reference that keeps height in XMM2; esc234 tried: sw after the 1/w store (59), w *= height (59), off declared then assigned (27), off declared first (59), named sz after sw (48), `const CVec2 &sz = CVec2(sw, height)` (48), size.x/size.y stores (59); best score 27)
Lays out a string in a font: invSize/m_28 keep the font, the text and 1/width; the sprite is
`height` high and as wide as the text, placed at anchor - pivot * size.

matching (esc571): the three punned stores go through named pointer locals (the esc569 InitFlame form);
the direct casts schedule the 1/w store after the font/text stores (27 -> 12)

matching (esc573): the size is a named local declared before off, while the multiply builds its own
CVec2(sw, height); it keeps the size temporary in its own slot above off (game esp+0x18) instead of
sharing off's (12 -> MATCH; `sz` in the multiply too: 40)

## 0x001C1CB0 FeTextRectsA

FUNCTION: 0x001c1cb0 (MATCH, m10v 8 -> 0, 49 forms: the reference to c[3].x is taken before c[0] = c[1] and used behind it; in front of the
second skew or earlier it is 6-81. What showed it: with c[0] = c[1] behind the third skew (30) the two pointers already advance in the
game's order. Older notes: m9v unchanged, 16 forms: equal arms on c[1] / c[2] / c[3] at each use 8-335, u stepped before c 15, c[3] skewed first 58. h17d 8 unchanged, 20 forms (c[1] / c[3] through references, corner helpers, the step order). h9d 242 -> 8 once g_2dCorners / g_2dUVs are one object (cg1/twod.h; 169 with two arrays):
c, u and n set right after the first lookup, walking pointers, `bottom = size.y; bottom += pos.y`, the skew helper with x by
reference and y by value, c[0] = c[1] after the second skew. Left: the pointers of c[1] and c[3] are advanced in the other
order, as in 0x4E960. h8d 409 -> 242: the four skews through an inlined helper on `CVec2 &`, after all corners
are set (-> 390 alone), the mixed corners through SetXY, which loads x and y before either store (320 -> 259), the glyph
scale as one vector (-> 248), the first glyph search on an int code. Twin: 0x4E960. Earlier: structure, frame size (0x70) and the 10 strength-reduced corner/uv pointers match; float register allocation differs (original keeps slant/bottom/w/x/scale.y/top/0.0 in XMM0-XMM7, ours spills and compares against memory 0.0) and the first glyph lookup is xor/mov di instead of movzx; tried: CVec2 array writes, scalar component copies, unsigned n (ja), font local for the first lookup; esc445 (score 409): the game computes slant as (invWidth * size.x) * slant / (size.y * 2) in that order and copies font->texSize to a stack pair through ctx->font re-read per component; tried: `CVec2 ts = ctx->font->texSize` (B's form, 422), named off/ext products (409), `float sx = invWidth * size.x` (417), `texSize * size` (409); w27c (409 kept): twin 0x4E960 (hud/C_vt_003AB32C.cpp, 441 -> 331 this round) is the same loop with running `c`/`uv` pointers. Its lever, the scale as ONE stack CVec2 updated in place (`CVec2 scale = ctx->font->texSize; scale = scale * spr->size;`), gives this function the game's slot use too ([ebp-0x38] holds texSize, then the product) but scores 418: ours keeps ctx (ESI) and the font (ECX) in registers across the first Find, where the game drops both (EDI = ctx is overwritten by ctx->font, ESI = font by font->last) and re-reads [ebp+8] and ctx->font for texSize.x, again for texSize.y and again for invWidth. Component-wise `scale.x = ctx->font->texSize.x` (415) loads floats, not the game's dwords. The slant product comes out size.x * g_2dTextSlant * invWidth in every operand order (game: invWidth * size.x * slant); a driver function that stores g_2dTextSlant changed nothing. The game's first lookup is `movzx ecx, word [text]` (0x4E960's is xor/mov cx like ours))
w59b (409 unchanged, no edit kept): the game hoists 0.0 into XMM7 (`xorps xmm7,xmm7; comiss xmm4,xmm7`) because its whole
loop body needs ONE temporary (XMM4: every CVec2 temp is a movss to the stack + a dword copy); ours uses XMM0 and a
second one (`movss xmm4,[ecx+0x14]` loaded early and kept across the u[1]/c[1] copies, then stored at [ecx+0xc] much
later), so no register is left for the zero and it compares against the pool 0.0. The game's c[1].y/u[1].y copies go
`mov ebx,[edi]; movss xmm4,[ecx+0x14]; movss [eax+4],xmm4` (value from c[2].y memory, stored right after its load).
Lays the string out glyph by glyph as a triangle strip: each visible glyph writes four corners and
four UVs (slots n+1..n+4, slot n = copy of the previous strip end), skewed by the slant factor;
returns the vertex count.

`float &x3 = c[3].x;`
named before the copy: orders the walk pointers of c[1] / c[3] (m10v)

## 0x001C2110 Draw2DTextShadowA

FUNCTION: 0x001c2110
Same form as 0x1c5230 (esc176 by-reference helpers; esc178 font local at the top of the block).

## 0x001C2210 Draw2DTextOutlineA

FUNCTION: 0x001c2210 ?Draw2DTextOutlineA@@YAXPAUCFeSpriteDef@@PAUCFeTextCtx@@@Z
h1g MATCH (53 -> 0): 0x1C5330's form (the negations written out, no nx / ny). It never transferred because the
harness's Draw2DTexturedStrip took the addresses of its origin / count / uvs parameters (CONV_STACK), which makes
the callers' CVec2 temporaries escape; Draw2DRects, 0x1C5330's callee, has no such pins. See render2d_005.r2d6.cpp
(53 -> 25 with the old body, 2 with this one). `origin` declared, then assigned: 2 -> 0 (x product loads spr first).

## 0x001C23E0 DrawFeCaptionText

FUNCTION: 0x001c23e0
h8d 68 -> MATCH: the whole black colour (a2 and black.w included) is set before the outline product; a2 before
black's zeros is 39, a2 after the colour copy 68.
h1g: with the parameter pins off Draw2DTexturedStrip (render2d_005.r2d6.cpp) every offset is written out in its
draw, x and y, with no y1 / y2 / nx / ny locals (190 -> 88: every draw is now the game's), `shadow + outline`
operand order for the sums, spr->size * ctx->scale (-> 86), black before the outline product (-> 74), black.w before
the shadow product (-> 68). Left: the prologue products only: the game loads style->outline.x / .y into XMM2 / XMM3
before it stores the size product and multiplies them by size; ours loads style->shadow.x there. Tried, no better:
size reused for the outline (105-112), named outline / shadow references, floats for the pair (165), col assigned
(284), a font local, black declared first, a2 forms.
Caption text with an outline: the rectangles drawn eight times around the text in the style colour,
then four times black at the centre ring, then once in the sprite colour.

## 0x001C2790 CFeSpriteDef::SetupTextBox

FUNCTION: 0x001c2790 ?SetupTextBox@CFeSpriteDef@@
m6c 19 -> MATCH: the whole run +0x20 .. +0x37 written through one pointer, in the order invSize, text, params, scale, flags.
History: (m4c 19 unchanged, 47 forms: 15 with the quotient copied as an int pair and `pivot` / `a` read through volatile, not kept (left: the m_28 store and the pivot load behind the first divss). h14d (19 unchanged): ~250 forms with the four context stores in an inlined fill function, 26 at best. f38i (build/agent_f38i/p8.py, 19 unless noted): fn before org 56, sz built after the three stores, org as `off = *pivot * sz; org = *pos - off`, org declared then assigned, `this->pos = *pos - *pivot * sz` without org 56, off before the m_30 store 61, `invSize = ..` without the inv pointer or through a named quotient 39; all 120 source orders of the five statements m_28 / m_2C / m_34 / inv / m_30 (p13.py): none below 19, 11 orders at 19 (VC restores the same store schedule from them). Reading of the rows: the game has text in EAX, then `pivot` in EAX from right after the m_28 store (so the invSize copy goes through ECX/EDX) and `a` in ECX only after that copy; ours has text and `a` in ECX from the m_28 store on and pivot in EAX after the y copy. esc626: `struct IntPair {int x, y;} *inv` with inv->y copied from the quotient before `const void **p2c` / `float *p34` slots and inv->x after gives the game's exact store order (0x28, 0x24, 0x2C, 0x34, 0x20, 0x30, y/x through integer registers) but `a` and `pos` are then loaded early: 37 (a float `inv->y = q.y` copy goes through XMM: 36; an m_30 int slot 37; permuter 300 s on that form 37); esc585: still 19 (game stores 0x28, 0x24 = 1/boxH,
0x2C, 0x34, 0x20, 0x30, pos loaded right after the 0x28 store); inv before m_2C 24, m_30 at the end 88, org built
before/after the m_28 store 117, org before the m_30 store 67, inv as two scalar divides y first 61, permuter --gen
own 400 s 19; esc302 25 -> 19: m_28/m_2C/m_34 stored first, then invSize through a `CVec2 *inv` pointer local, then m_30 (game store order 0x28, 0x24, 0x2C, 0x34, 0x20, 0x30); left: the game loads `pos` (EAX) right after the m_28 store and `a` late into ECX (ours loads `a` early, pos late); no better: m_30 before the inv store (25 lines), inv pointer at the top, m_30 via an int pointer, a named CVec2 one, sz * pivot, inv before m_2C; esc259 79 -> 25: ddc's body (invSize = CVec2(1, 1) / sz after sz is built, origin and the draw pointer read into locals before the stores); left: the invSize divss pair is scheduled before the +0x28 store and its slots/regs shift (esp+0x18 vs +0x1c); esc216: 81 -> 79 with `scale` declared before `boxH` (the loop sum then loads p->scale first as the game; source operand order of the sum had no effect); m_30/draw placement before/after sz/pos and at the end: 79-96;this=ESI now matches but height arrives on the stack (original XMM6; ret 0x20 vs 0x1c) with the FeWrapLine 0x1C1060 stand-in (ECX/EDX/EDI/XMM3 reproduced, XmmBusy6 clobber) in the driver; the body also loads/stores in other order; tried: bool flag, local boxH/scale order, stand-in clobbers XmmBusy3/6 and g_fp vs known noinline sink; sv39_05: invSize = CVec2(1/height, 1/boxH) 122->113; sv63_06: `CVec2 sz(height, boxH); pos = *pos - *pivot * sz; size = sz;` 113->81 and height=XMM6/scale=XMM5 as in the game (FeTextCellSize 0x1C4950 MATCH); left: store order of m_2C/0x30/0x34/invSize.x and the draw-table load placement; best score 81)
Lays `text` out in the box: counts the wrapped lines to get the box height, then fills in the sprite.

The draw callbacks of the set-up functions (from drawtables.cpp until q21x). They take the callbacks' addresses in the whole-program link, which
keeps those plain cdecl, as in the game (esc692).

(q37x) g_2dTextDraw 0x3A7ADC, g_2dEllipsis 0x3A7B60 and g_2dTextDrawB 0x3A7B80 stand in render2d_r559.cpp, _r562.cpp and _r563.cpp, the files whose constants they lie among

## 0x001C28E0 FeTextBoxRectsA

FUNCTION: 0x001c28e0 (NONMATCHING h9d 66 -> 17, and MATCH once g_2dCorners / g_2dUVs are one object (cg1/twod.h): the write
pointers and n before the scale, *cursor stored after the x sum, `CVec2(ts.x, ts.y) * base` (game operand order), the pen as
one CVec2, `return n` at the end of the text (a behaviour fix). h8d 182 -> 81: y read after the first `x -= offset.x * sc.x` (-> 94), `tl + ext`;
81 -> 66: FeWrapLine's text parameter comes before its cursor. h3g 195 -> 182: font is the first parameter (its caller 0x1C2D90 sets EAX = &scale2 before ECX = font). w51q (195 unchanged): a file-local `float * CVec2` operator (`size * *scale2`, with r.x = s * v.x, and with the x read into a local first) gives the same bytes as `*scale2 * size` (VC canonicalises the commutative product: the first product keeps `movaps xmm1,xmm0; mulss xmm1,[eax]` however it is written; the 2nd product `sc = ts * base` is the reverse of the game's too); `base = *scale2; base.x *= size; ..` 271; w49ae (195 unchanged; conv lines SAME for it and FeWrapLine): the x product `*scale2 * size` is `movaps xmm1,xmm0; mulss xmm1,[eax]` (size in the register operand slot), the game loads scale2.x first; `CVec2(scale2->x * size, scale2->y * size)` 253 again; the y product already agrees, so only the first operand order of the first product differs; w26a (195 unchanged): the game's `movss xmm1,[eax]; mulss xmm1,xmm0` for scale2.x * size: `CVec2 base(scale2->x * size, scale2->y * size)` 253, `(size * scale2->x, ..)` 253, a copy `CVec2 sc2 = *scale2; sc2 * size` 242 (all lose the int-copy chain shape); esc216: 367 -> 210: `*corner++`/`*uv++` stores (the game steps both pointers by 8), base as `*scale2 * size`, texSize copied to a CVec2 local before the product, spr->pos.x read before the FeWrapLine call and x computed before the empty-line return; earlier note:size/scale arrive in XMM2/XMM3 instead of XMM0/XMM3, base.x is spilled across FeWrapLine (original keeps it in XMM4, spr->pos.x in XMM5 loaded before the call), glyph store ordering differs; flags slot reused as the line cursor via a cast of &flags (original does the same: the cursor lives at [ebp+0x14]); tried: operator* vs explicit ctor for scale2*size, bool local for the wrap flag, sc computed before/after the call, p as a local vs the flags slot; esc422: `int n = 0; CVec2 sc;` declared first (sc assigned later reuses base's slot, n alone at [ebp-4] as in the game) 210 -> 197, `sc = ts * base` (game loads base first) 195; left: scale2.x * size is `movaps xmm1,xmm0; mulss xmm1,[eax]` (game loads scale2.x first), the FeWrapLine argument set-up order (esi/ebx/flag push), the empty-line test's loads scheduled around the x computation, and the glyph loop below; best score 195)
Builds the rectangles of one wrapped line of a text box (cursor advances to the next line); returns the rect count, -1 if none were visible.

`float x = spr->pos.x;`
esc216: read before the FeWrapLine call (game xmm5 at entry)

`CVec2 ts = font->texSize;`
esc216: texSize copied to a temporary first (int moves), then multiplied

`sc = CVec2(ts.x, ts.y) * base;`
h9d: with `ts * base` ts.x is loaded and base.x the memory operand

`x = (spr->size.x - base.x * lineW) * align + x;`
esc216: before the empty-line return, as in the game

## 0x001C2BC0 Draw2DTextBoxA

FUNCTION: 0x001c2bc0 ?Draw2DTextBoxA@@YAXPAUCFeSpriteDef@@PAUCFeTextBoxCtx@@@Z
f38i 16 -> MATCH: the first five locals in the order text, font, size, scale2, tex (27 orders tried,
build/agent_f38i/p7.py: this one 0, the old size, text, font, tex, scale2 16, the rest 16-88). The registers are
picked in source order and the instructions scheduled afterwards: font is read while params (EAX) still has the
size read ahead of it, so font takes ECX; tex is read after the scale2 product, so font stays live in ECX over
the scale2.x copy, which takes EDX.
w2c 43 -> 16 (permuter 240 s): the locals reordered (first after line), scale2 initialised, n declared before
the loop, `over = (last != -1) && (line > last); if (over) break;`. esc412 163 -> 43: ctx->params re-read at
every use (the game reloads [esi+0xc] three times: no `p` local, 134), origin block-scoped in the draw.
Draw callback of SetupTextBox (set A): draws the wrapped lines one after the other, only those
between firstLine and lastLine.

`bool over;`
w2c (permuter 43 -> 16): declaration order and the `over` flag

`CFont *font = ctx->params->font;`
f38i: font before size (params stays in EAX, font takes ECX) and

## 0x001C2D90 Draw2DTextBoxShadowA

FUNCTION: 0x001c2d90 (MATCH m2c 9 -> 0: a volatile read of scale2.x in off.x's product. Before: h3g 69 -> 9: the lastLine test as a bool read right after firstLine (the shadow
stores then stand between it and the second read, so the game's reload appears: -> 40), `CVec2 off = scale2 * p->offset`
(-> 34), shadowAt = off + origin (-> 23), firstLine copied into first after line = 0 (-> 15), FeTextBoxRectsA's font
before scale2 (-> 9); CONV_EXPOSE(last) is no longer needed. Left: off.x's product loads p->offset.x first, the game
scale2.x; about 30 spellings of the product (temporaries, references, operand order, component stores) are 9 or worse.
History: h1g 92 -> 69: font read through ctx->params instead of p gives the game's reload of ctx->params before the lastLine test (`mov eax,[esi+0xc]`), and the off / shadow block follows; left: `cmp word [eax+0x16],-1` and the second read of lastLine in the else arm (ours keeps it in AX; ternary, reversed arms, p in one arm 84, a second pointer local 75, firstLine re-read 97); f43k 122 -> 92: CONV_EXPOSE(last), the game's [esp+0x28] (stored 0x1C2E92 / 0x1C2EA5, compared 0x1C2F57); f38i 166 -> 122: font declared right after p (before size) and tex after the scale2 product, the order that made 0x1C2BC0 MATCH; 28 positions of the pair built (build/agent_f38i/p14.py): font anywhere before scale2 with tex right after scale2 122, tex after the lineH product 125, the rest 137+. w49ae 188 -> 166: `const CFeTextBoxLayout *p = ctx->params` for size, the scale+size sum, offset and font (one load, as the game's eax), the sum written BEFORE the scale2 product into the variable that later holds lineH (`lineH = p->scale + p->size; scale2 = ..; lineH = lineH * scale2.y`: the game's xmm6 sum at +24, the prologue register homes ebx = spr / edi = font / esi = ctx and the xorps position now match); a separate `lineGap` variable 172, sum after the align load 175, per-component off 172, operand swaps of off / spr first: no change; left: the game's lastLine is `cmp word [eax+0x16],-1` on a RELOADED eax and re-read in the else arm (ours keeps AX: the reload is a rematerialisation because the game's scale2 copy clobbers eax where ours uses edx; not reproducible from source so far), the scale2 x/y copy order (game: y copy, align, x copy next to the off.x product that loads scale2.x first) and the draw-block argument set-up; older: w26a read only (188): the game reads lastLine as `cmp word [params+0x16],-1` and re-reads ctx->params and lastLine in the else arm (`mov eax,[esi+0xc]; movsx eax,word [eax+0x16]`), ours loads it once into AX; stores to the address-taken `shadow` do not kill the CSE; esc414 250 -> 199: scale2 and off declared then assigned (esc412; the game's temps at [esp+0x38] copied to 0x40/0x48), lineH right after scale2 (game sums scale+size into XMM6 at the top; 253 -> 228), the shadow origin a block-scoped declared-then-assigned `shadowAt` and the plain origin a separate direct-constructed local (game slots 0x50/0x58, 228 -> 199); worse: font/tex first as in 0x1c2bc0 (240); left: the game keeps spr in EBX (loaded in the prologue) and font in EDI, ours the reverse with spr pushed late, and the game re-reads ctx->params for the lastLine test (ours keeps lastLine in AX); earlier note: prologue schedule and register homes differ: the game keeps the zero in XMM7 and (scale+size)*scale2.y in XMM6 across the line loop and re-reads ctx->params; ours spills them; frame 0x64 and the call/Set2DTexture/draw shapes match; tried: scalar scale2/off, operator* forms, A-order locals (as 0x1c2bc0), ctx->params re-read instead of a local)
Draw callback of SetupTextBox (set A) with a drop shadow: each wrapped line is drawn twice, first in
black (own alpha) at the box offset, then in the sprite colour; lines outside firstLine..lastLine are skipped.

`CFont *font = ctx->params->font;`
f38i 166 -> 122: font before size, tex after scale2 (as 0x1C2BC0)

`float lineH = p->scale + p->size;`
w49ae: the game sums the two before the scale2 product (xmm6)

matching (m2c): scale2 * p->offset; the volatile read keeps scale2.x the left operand of the product (9 without)

## 0x001C3020 Draw2DTextBoxOutlineA

FUNCTION: 0x001c3020
j1p (43 -> MATCH): the box offset written out per component (43 -> 41: the product loads scale2.x first), then lineH before
align (-> 0; 121 with align first and tex later, 27 with lineH first but the vector operator). Older notes: (i2d 57 -> 43: font, size, scale2, tex in that order, as in 0x1C2BC0 (~30 hand forms, ~106 climbed). h14d (57 unchanged): ~900 more forms, 56 at best. h6d (57 unchanged): a climb over 465 prologue orders, none below 57. h3g 169 -> 57: the two offsets as CVec2 sums, `off + base` and `base - off`, declared in the
loop instead of components with y sums hoisted by hand (-> 140; y / lineH now sit in the game's XMM7 / XMM6), lineH
before tex (-> 73), tex read right after font (-> 57). Left: the scale2 copy goes through EAX in the game, which makes it
reload ctx->params; ours copies through ECX and keeps the pointer (about 60 prologue orders tried, CONV_EXPOSE(scale2)
gives 67 on the 73 form and was not used). History: f38i 179 -> 169: font before size, tex after scale2 and align (build/agent_f38i/p15.py, 12 orders: tex after align or after off 169, tex right after scale2 185, tex after lineH 194, the lineH sum split before scale2 as in 0x1C2D90 206-216). w49ae 182 -> 179: `align` read before the lineH sum (the game loads the flags before the scale2.y copy); the 0x1C2D90 form (p for size/offset/font, sum hoisted into lineH, reused) is 206 here: the game reloads ctx->params for lineH and off in this function (rematerialisation, eax clobbered by the y copy), ours keeps a copy in ecx; the zero stays in xmm6 / lineH xmm7 (game reversed); esc458: the game keeps y in XMM7 (its 0.0 also stores shadow.xyz, xorps at the top) and
lineH in XMM6, ours the reverse; `float y = 0.0f` at the top, right before lineH, or shadow.xyz = y: all 191 (worse);
esc414 206 -> 182: `p` kept for size/font/tex, lineH and off read ctx->params again (the game reloads [edi+0xc] after the scale2 copy), scale2/off declared then assigned; worse: no `p` at all (245: ours then hoists the lineH sum above scale2 and swaps XMM6/XMM7); left: ours still CSEs the reload (mov ecx,eax) and computes the lineH sum before the align load, so y/zero lands in XMM6 and lineH in XMM7 (the game: XMM7/XMM6), plus the slot shift that follows; earlier note: frame 0x74 matches and the callee/loop/draw shapes match; the game keeps the zero in XMM7 and lineH in XMM6 (ours the reverse) and its scale2/off temporaries sit 8 bytes higher (temp 0x38, copy 0x40); tried: block-scope vs function-scope origin locals, scalar scale2/off, operator* forms, lineH/align/off declaration orders)
The same with a four-way outline: black copies at (+x,+y), (-x,-y), (-x,+y), (+x,-y) of the scaled box
offset, then the sprite colour; every wrapped line is drawn.

`CFont *font = ctx->params->font;`
i2d 57 -> 43: font, size, scale2, tex, as in 0x1C2BC0

`float lineH = (ctx->params->scale + ctx->params->size) * scale2.y;`
j1p: before align

`off = CVec2(scale2.x * ctx->params->offset.x, scale2.y * ctx->params->offset.y);`
j1p: per component, scale2 loaded first

## 0x001C32C0 CFeSpriteDef::SetupAnchoredRect

esc224: declared with the register params last, (data, anchor, colour, pivot, size) = the game's entry
registers; esc234: the pivot copy into m_28 as one CVec2 copy (was two int copies) fixed the y product.
FUNCTION: 0x001c32c0

`*(CVec2 *)&m_28 = *pivot;`
a CVec2 copy: two int copies (pivot+1) flipped the y product's operands (esc234)

## 0x001C3380 FeTextCharPos

`CONV_STACK(text);`
i8x: 0xED6C0 reloads its members after the call: 68 -> 0 in the whole-program link

## 0x001C34A0 FeTextCharSize

`CONV_STACK(text);`
i8x: as in FeTextCharPos

## 0x001C35B0 FeDrawAnchoredRect

FUNCTION: 0x001c35b0 FeDrawAnchoredRect
h3g MATCH (105 -> 0): `size` declared inside the cell loop (105 -> 68), the cell index written `r * cols + c` (-> 61),
the layout read once per cell into a local for the reads before the callback and through the grid after it (-> 2),
and a named column index for the two reads before the callback (the [esi+ecx] operand order, -> 0).
History (105 and up): esc386: also loads p->x before the callee-saved pushes in the game (ours after); tried (esc386, all 105-108): g declared before p, size declared first, cols read before rows (108), base declared late. esc234: pos.x is updated in place (no `x` copy: the game stores pos.x after the call and reloads it) and the row's cell base advances by cols after the inner loop (`add [ebp+0xc], cols*12` runs even when the inner loop is skipped: `cells[base + c]`, `base += cols`); now the game's block shape, score 105 (the old running `base++` form scores 83 but advances base inside the inner loop only); left: register roles only: the game keeps ctx in EDI and c*12 / cols*12 in ESI (ours ctx ESI, c*12 EDI), rows in EBX, and reuses ctx's stack slot for the row base and spr's for the column down-counter (ours the reverse); tried (esc234): base declared after rows/cols, no view/p locals, a cell pointer local, rows re-read per row and cols per row (165), `r * cols + c` (105); earlier: float origin, pos+start copies, chained assign, local order, CVec2 ops, running cell index; best score 83 with `base++`; f12c, all 105: a running `cell` index started from base per row (local, in the for header either side, declared outside), base in the row loop's header (`r++, base += cols`), pos.y before `base += cols`, `r = base = 0`, base declared after cols. The game guards the row loop with `xor edx,edx; cmp ebx,edx` (rows against the zero that also initialises r*12 and base) where ours has `test rows,rows` and two zeros, and it keeps g->layout in EAX from the row head into the first cell iteration (ours reloads it at the inner loop head: the 3 extra instructions))
Draw callback of SetupAnchoredRect: walks the grid and calls each cell's draw function with its position
and size. `spr` is really the CVec2 position, `ctx` the grid.

## 0x001C3750 DrawFeCellFitB

FUNCTION: 0x001c3750
esc596: 6 -> MATCH with `out.size = xf->scale * out.size` (the game loads xf->scale.x first; the multiply's
operand order, as for `scaled = xf->scale * out.pos` above it). History: (esc216: 114 -> 78 with `CVec2 scaled;` declared then assigned; `CVec2 off, at;` declared up front: 94, both: 94;the fit loop, WStrCpy/HudFontTextWidth/WStrCat calls, switch/jump table, Setup* args and the xf/Vec4Min/draw tail are in the game's shape (WStrCpy is the plain WStrCopy 0x1B2DF0, R6e; esc40 dropped the -inlT56 link switch that kept a COMDAT copy out of line); differs: the ellipsis test keeps dots in a register copy (movaps xmm1,xmm2; addss xmm1,xmm0) where ours adds into the width register, the pos+limit*pivot temp multiplies limit.x first with the pivot pointer in EDX and text reloaded into EBX (ours pivot-first, ECX, EDX); tried: w+dots, limit<sum, !(sum<=limit), local pivot pointer, string literal for the ellipsis; esc234: w as a for-init (78), a named sum + break (100), w unscaled with the scale in the test (90), `(total = dots + w) > limit` (100), buf reused as the text pointer so it shares EBX as in the game (189: the frame changes), text initialised to cell->text first (191); best score 78; esc371: 78 -> 67 with DrawPromptText 0x8A340's (MATCH) fit loop: `textWidth` then `w = textWidth * height`, `if (limit->x < w)`, `while ((1 < n) && dots + w > limit->x) buf[--n] = 0;`, cell->font re-read in the loop: the dots copy (movaps xmm1,xmm2) now matches; left: text reloaded into EDX (game EBX), which cascades into pivot ECX (game EDX) and the off/at copy order and every case's push registers; the off.x operand order flips with unrelated edits (keep `font` local + two-step off/at); tried esc371: text = buf at the declaration (75), pivot local before off (67, operand order flipped))
Draws a styled cell's text transformed by xf like DrawFeCellTextXformA (0x1C3DB0), after fitting it to the
width limit->x (set B: draw callbacks 0x1C51A0 / 0x1C5500): the cell's string is copied into buf and cut back (with an
ellipsis) until it fits, the cell's height being the glyph width scale. buf may be null: then the cell's own
string is used unchanged. The origin is pos + limit * cell pivot.

`CVec2 scaled;`
esc216: declared, then assigned (0x1C3750/0x1C3A80 114 -> 78)

## 0x001C3A80 DrawFeCellFitA

FUNCTION: 0x001c3a80
esc596: 6 -> MATCH with `out.size = xf->scale * out.size` (as twin 0x1C3750). History: (esc216: 114 -> 78 with `CVec2 scaled;` declared then assigned (as 0x1c3750);the fit loop, WStrCpy/HudFontTextWidth/WStrCat calls, switch/jump table, Setup* args and the xf/Vec4Min/draw tail are in the game's shape (WStrCpy is the plain WStrCopy 0x1B2DF0, R6e; esc40 dropped the -inlT56 link switch that kept a COMDAT copy out of line); differs: the ellipsis test keeps dots in a register copy (movaps xmm1,xmm2; addss xmm1,xmm0) where ours adds into the width register, the pos+limit*pivot temp multiplies limit.x first with the pivot pointer in EDX and text reloaded into EBX (ours pivot-first, ECX, EDX); tried: w+dots, limit<sum, !(sum<=limit), local pivot pointer, string literal for the ellipsis; esc371: 78 -> 67 with 0x1C3750's fit-loop form (see there); left: text in EDX where the game has EBX)
Draws a styled cell's text transformed by xf like DrawFeCellTextXformA (0x1C3DB0), after fitting it to the
width limit->x (set A: draw callbacks 0x1C2080 / 0x1C2210): the cell's string is copied into buf and cut back (with an
ellipsis) until it fits, the cell's height being the glyph width scale. buf may be null: then the cell's own
string is used unchanged. The origin is pos + limit * cell pivot.

`if (limit->x < w) {`
esc371: the DrawPromptText 0x8A340 (MATCH) fit-loop form

`CVec2 scaled;`
esc216: declared, then assigned (0x1C3750/0x1C3A80 114 -> 78)

## 0x001C3DB0 DrawFeCellTextXformA

FUNCTION: 0x001c3db0 (h6d 88 -> MATCH: SetupStyledText (frontend/feicons.h) takes `scale` after `pivot`, no CONV_EXPOSE(scaled),
spr declared right after the empty-text test, `off = *offset * *pivot`; without the header order these edits give 102. The notes
below are from before that. h3g (88 unchanged): 0x1C4320's forms without CONV_EXPOSE(scaled): off at the top, `at` in a block, the product written twice, scaled in a block, pivot before or after: 102 at best. f43k 102 -> 88: CONV_EXPOSE(scaled), the game builds `scaled` / `out.pos` in stack slots and copies them through EAX/ECX/EDX (0x1C3F0E..0x1C3F9D: mulss -> [esp+0x20], copy to [esp+0x18], addss from it); the frame is now 0xb8 (game 0xb4 + the EBX push) and the registers of the copy chain match; f43a (102 unchanged): the whole diff is still the game's `push ebx` at entry (pivot in EBX, EDI only for &cell->scale and the Vec4Min copy); a `const CVec2 *sc = &cell->scale` local (in the arm, at the top, before pivot) to make the two live ranges overlap 107, a `text` local 107, `*offset * *pivot` with it 108; esc412 (126 unchanged): the 0x10 shift is NOT a missing object: the game pushes EBX (pivot) as a third callee-saved register and, under `and esp,-16`, the 4-byte push costs 12 bytes of pad (sub 0xb4 + 3 pushes = 0xc0, ours 0xa8 + 2 = 0xb0); the full diff is a pure +0x10 slot shift plus the pivot register, so the one lever is getting pivot into EBX: the game copies the off product temp into off with EAX and ECX interleaved with the at sums (ours copies with EAX alone first, leaving ECX free for pivot); tried esc412: `CVec2 off; off = ..` (131), `CVec2 at; at = ..` (131), both (137), `*offset * *pivot` (132). esc395: every game local sits 0x10 higher than ours and pivot is in callee-saved EBX; `CVec4 tint;` declared then assigned: 137. esc216: 147 -> 126 with `CVec2 scaled;` declared then assigned (as 0x1c3750);structure, stack args, callee conventions and op order match; the pivot pointer is lea ebx in the game (ours ecx, so the CVec2 temp copies schedule through eax/ecx differently) and the game frame is 0x10 larger (an extra 16-byte object below the temporaries); tried: offset/pivot operand order, pivot as CVec2 member vs cast, named off temp, white after the early return)
Draws a styled cell's string (set A) at pos + offset * cell pivot, transformed by xf like DrawFeIcon:
the sprite is set up in place (as FeDrawCellTextA does), then scaled, offset and tinted (clamped to
white) and drawn through its own callback. The third argument is unused.
w20b (twins 0x1C3750 / 0x1C3A80, score 102 unchanged): the twins' `out.size = xf->scale * out.size` here gives 107 (kept
`out.size * xf->scale`); `pivot` declared after `at` as in the twins 102, `*offset * *pivot` 108, no pivot local (`&cell->pivot`
in each call) 118. Still the pivot pointer in EDI where the game has EBX (the game keeps three callee-saved registers:
ebx = pivot, esi = cell, edi = the SetupStyledText register argument &cell->scale and later Vec4Min's &white copy), the frame
0x10 smaller and the early `mov ecx,[ebp+8]; movss xmm0,[ecx]` not hoisted; the Vec4Min tail itself is the twins' form.

`CVec2 scaled;`
esc216: declared, then assigned (0x1C3750/0x1C3A80 114 -> 78)

## 0x001C4030 DrawFeCellTextFit

FUNCTION: 0x001c4030
esc596: 20 -> 14 -> MATCH: `CVec2 off;` declared then assigned with the tail as `xf->scale * out.pos` /
`xf->offset + scaled` (14), then `float w` computed before the first test and reassigned inside it (the game's
fresh register for `dots + w`: w is live across the if, as in 0x1C3750's textWidth form). History: (esc585: still 20; the dots row is the game computing `dots + w` into a fresh
register (movaps xmm1,xmm2; addss xmm1,xmm0) where ours overwrites w (addss xmm0,xmm2); `w + dots`, `limit->x <
dots + w`, the test as an if/break, `float w;` then assigned (all 20), `cell->pivot * *limit` 37, `at` built in
one expression 20, permuter --gen mix 600 s 20; esc427 228 -> 20: cell->params re-read at every use instead of a `params` local (the game reloads [cell+0x24] after each call and the buf store: 244 -> 65 once the ellipsis is the L"\x2026" literal at 0x3A7B60), 0x1C3750's `buf[--n] = 0` loop (65), the xf tail as `out.pos * xf->scale` then `scaled + xf->offset` (19-22), `text = buf` before the font load (20); left: the dots copy (movaps xmm1,xmm2; addss xmm1,xmm0) and the off.x operand order (limit first in the game); the CVec2 operand orders flip with unrelated edits: `cell->pivot * *limit` fixes off but flips the tail (37), with `xf->offset + scaled` too: 57; 0x1C3750's textWidth/`if (limit->x < w)` first test: 43; esc40: the copy is now the plain WStrCopy 0x1B2DF0 (R6e), called out of line as in the game without inline_depth(0) or a link switch; left: from the entry, the game loads the cell (ebx=[ebp+0x18]) after `push ebx` and calls WStrCopy before the font-width setup, ours loads it into EDX first and keeps the text in EBX, and the ellipsis is the literal at 0x3A7B60 in the game where ours builds 0x2026,0 on the stack; the rest (fit loop, HudFontTextWidth/WStrCat calls, SetupTextBox args, xf transform and draw callback) is in the game's shape; tried: inline_depth(0) around the whole function (turns every CVec2/CVec4 operator into calls), __forceinline FitPlace/FitDraw helpers)
Draws a cell's text transformed by xf like DrawFeCellTextXformA, after fitting it to the width limit->x:
the cell's string is copied into buf and cut back (with an ellipsis) until it fits. buf may be null:
then the cell's own string is used unchanged. The origin is pos + limit * cell pivot.

esc427: cell->params is re-read after every call and store (the game reloads [cell+0x24]).

`if (w > limit->x) {`
esc596: w declared before the test (keeps `dots + w` in a fresh register)

`CVec2 off;`
esc596: declared, then assigned (20 -> 14 with the tail below)

`CVec2 scaled = xf->scale * out.pos;`
esc596: xf first with `off` declared-then-assigned (esc427's swapped form was best before)

## 0x001C4320 DrawFeIcon

---- 0x001C4320 icon draw --------------------------------------------------------------------------
FUNCTION: 0x001c4320 (w2c MATCH 11 -> 0 (permuter, 44 s): `CVec2 off;` declared at function scope, `off = *size * pivot` assigned and the product computed again inside `at = *pos + *size * pivot` (off is never read; the game's x operand order follows), tint local dropped: `Vec4Min(out.colour * xf->tint, white)`; history, all before that: esc668 36 -> 11: `at` in its own block closed after SetImage (esc667 rule 1): all 27 stack-slot rows gone. Left: the x half of `scaled + xf->offset` loads scaled first in the game (`movss xmm1,[scaled.x]; addss xmm1,[xf+0x20]`), ours the offset; y agrees. Tried esc668 (specs build/agent_esc668/s1c4320_*.py): at initialised / as one expression, with or without the scaled block (11, same code), offset + scaled 11, xf->scale first in either product 11, two statements through out.pos 13, tint assigned from xf->tint first 17, scaled declared then assigned / at function scope / copied / the sum or the at sum written twice (0x1C4510's forms) / a pointer to the offset or to out.pos 26, per-component sums 37-66, size product before the pos product 72. Before: frame (0xa8), locals and instruction sequence match; the CVec2 temporaries of the pos/size transform sit at different [esp+x] slots (game: product temps at +0x10, copies at +0x18, 8 unused bytes at +0x08; ours uses +0x08 as a third temp slot) and the pos offset add takes its operands the other way round in the y component; tried: named off/scaled locals, copy-out first vs direct, operator forms vs per-component, local declaration orders, SFeIconRect vs CFeSprite out, sv30: operand swaps of both products/adds (no code change), one-expression scale+offset, at reused for product (worse 39), block-scoped off/scaled; suspect: an inline helper taking the CVec2s by reference (esc51 Place-like) owns the temporaries; best score 36)
Draws one icon: the image sprite is placed at pos + size * pivot, then drawn transformed by
b (scaled, offset, tinted and clamped to white) through its own draw callback.
The declaration (fedraw.h) keeps `b` an int and `row` the row view; both are the icon's data here.

`CVec2 off;`
w2c (permuter): assigned, then the product is computed again for `at` (pure; off is not read)

`CVec2 at;`
esc668 (esc667 rule 1): its scope closes after SetImage takes its address (36 -> 11)

## 0x001C4510 DrawFeIconAnchored

FUNCTION: 0x001c4510
esc596: 26 -> 8 -> 2 -> MATCH: off and at declared then assigned with `xf->scale * out.pos` (8); then (permuter
--gen mix, two runs) a `box` alias for the size read, a copy of off before the at sum, `scaled + xf->offset`,
tint assigned from xf->tint first (2), and the at sum written twice (0). Each of these alone moves the score
between 8 and 30 (it toggles the x operand order of the two products): the order follows VC's internal temp
numbering, not the source order. History: (esc259 34 -> 26: ddc's body (CONV_STACK on a pos copy, spr declared first, at/off as expressions, tint declared then assigned); esc216: 40 -> 34 with `CVec2 off, at;` declared up front and assigned; off before at (118), a pivot pointer (42), size/colour copy order (46), operand swaps (34, no change);~16 instrs: x product and size*pivot operand order (game size-first/pivot-first, ours the reverse), temp store/load order of the second pos component, spr.size/colour loads scheduled after the pos temp, offset+scaled add order; frame, regs (EAX/ECX + 2 stack) and sprite/xform layout match; the compiler reverses only the x component of one product: swapping both products' operands flips product 2 x/y alike and product 1 x not at all, game wants x and y in opposite orders; tried: operand order of the two products (both swapped: still 40), scalar per-component sp.x/sp.y local (135), off local, store order of pos/size/colour, offset+scaled, scale*size; suspect: an inline sprite-placement helper (esc51 Place-like, operands by reference) not yet identified; esc234 tried: CFeSprite::Place (34-38), forceinline SetupRect-like helpers with pointer/reference params (40), a pivot pointer local for the second product (36), the real SetupRect 0x1C18A0 call (242: not inlined); the flipped x of `icon->pivot * icon->size` follows the first product's read of pivot.x (ltcg-matching.md esc234); best score 34)
Draws an image box placed at pos + size * pivot (minus box size * pivot), transformed by xf like
DrawFeIcon; the sprite fields are inlined here (icon = EAX, xf = ECX, pos and anchor on the stack).

`at = *pos + tmp1;`
esc596: repeated on purpose (permuter); without it the products' x operands swap (10)

## 0x001C4750 FeDrawCellText

FUNCTION: 0x001c4750 (esc561 MATCH 2 -> 0: SetupCaptionTextB declared with colour (ECX) after anchor/pivot, so the call evaluates it first and the pivot lea reuses EAX; history: 2 instrs: case 3 takes the anchor address into ECX where the game uses EAX, so the push differs (rest matches); tried: colour pointer local, text local (top and per-case), case-3 local colour/font/int/text, anchor/pivot declaration order, anchor/pivot pointer locals, spr at top, default: break, size copy local, extra=(int)cell local, const float zero local, scoped case-3 anchor/pivot copies (score 28), swapped anchor/pivot args (10), &spr.pos as anchor (7), second pivot local (28), text hoisted to function top (all 2), call through a pointer in the driver (all 2); esc390: case 3 first (42), `case 2: case 1:` (2), case 3 falling into `default: break` (2), if/else-if chain on a style local (42); suspect: scratch-register tie, maybe from the still-NONMATCHING real SetupFontText 0x1C1B20 in the harness; best score 2)
Lays a styled cell's string out (set B: draw callbacks 0x1C51A0 / 0x1C5500) and returns the size it took.

## 0x001C4850 FeDrawCellTextA

FUNCTION: 0x001c4850 (esc561 MATCH 2 -> 0: SetupCaptionText declared with colour (ECX) after anchor/pivot, as for twin 0x1C4750; history: 2 instrs: case 3 pushes the pivot address via ECX where the game uses EAX (rest matches); tried: colour pointer local, text local, case-3 local colour, anchor/pivot declaration order, case-3 font local, spr through a pointer, int style local, case-3 own return, out=anchor early store, default: break, *(int *)&cell extra all 2; if-wrapped body 48; suspect: scratch-register tie, maybe the direct call from the driver, which the game never makes; esc318 class: scratch-register tie only (2 regalloc rows; twin 0x1C4750 is on esc316's skip list); best score 2)
The same for set A (draw callbacks 0x1C2080 / 0x1C23E0); reached through the cell's callback table.

## 0x001C4A60 FeSpriteFunc_1C4A60

FUNCTION: 0x001c4a60
i3p (141 -> MATCH): the game reads the grid pointer again for the measure call and inside each clamp with nothing
stored in between, so the source reaches it on two paths: through a reference to the sprite's field and through the
field itself. VC does not share loads between the two (one path everywhere: 141).
Lays out the cells' sizes: every flexible row/column takes the largest cell it holds, the totals are
clamped to the grid's maximum (the last row/column gives way) and the sprite's size and position follow.

## 0x001C4F40 CFeSpriteDef::SetupCaptionTextB

---- 0x001C4FA0 text rectangles (set B) ----------------------------------------------------------
esc546: CFont::Find with the character as an int (the game's first lookup zero-extends it with movzx).

## 0x001C4FA0 FeTextRectsB

FUNCTION: 0x001c4fa0 (h9d 115 -> MATCH: the write pointers right after the first lookup (-> 56), one char variable for both
lookups (-> 50), both through Find, n next to the pointers (-> 0). h6d 149 -> 115, a climb over 2,000 forms: corner / uv before the first lookup, the first lookup
through Find and the loop's through FeFindGlyphInt, ts and scale declared then assigned, tl in one expression, `tl + ext`, n set just
before the loop. Left: the register homes w21c describes. History: w21c(twin 0x4B280 BoostGlowLayout, whose shape this already follows): `int n = 0` declared after x/y (174) or after corner/uv (174) is worse than at the top; the cause of the main gap is allocation: the game keeps NO register for ctx (re-read from [ebp+0xc] at every use, n lives in EAX with its 0 stored via [ebp-4]), ours puts ctx in EAX and n in the dead arg slot; the loop char load is `mov di,[edi]` in the game, movzx in ours (the reverse of 0xF6B40 and the twin); esc546 152 -> 149: the first lookup through FeFindGlyphInt (int char, word compare) gives the game's movzx + `cmp word ptr [ecx+0x1c], ax` (an int compare 161); left: text/font/spr homes (game font EDI, spr EBX, text parked in spr's slot [ebp+8]; ours font ESI, spr EDI, n's 0 in [ebp+0xc]); esc407 (152, no change): the game keeps n in EAX through the loop (inc eax, returned
as is; its 0 stored to [ebp-4] and reloaded once) and re-reads ctx from its arg slot at every Find, ours keeps
ctx in EAX and parks n in ctx's slot; tried: `if (*text == 0)` + Find(*text), break + one `return n`, `c = *++text`,
no CONV_STACK(ctx) (all 152), `int n` declared after x (181). esc216: 215 -> 152: `*corner++`/`*uv++` stores, `int n = 0` first, texSize copied to a CVec2 local (`ts`) before the product; left: the game zero-extends the first char (movzx) and keeps n in a slot at first, ctx in ECX/font in EDI at entry; tried: font before text, int c0, text read late, n next to the pointers (152-181); earlier note:structure and CVec2-temporary shape match (stack params, EBP frame, same op order); register allocation differs: ours keeps the corner/uv write pointers as base+constant offsets and the temporaries at other [ebp-x] slots (game steps edx/esi by 8, frame 0x44 vs ours 0x4c); tried: scalar floats (custom EAX/ECX convention, no CVec2 temps), CVec2 off/tl/ext locals with CONV_STACK on both params)
Lays the string out glyph by glyph from the sprite's top-left, writing one rectangle (two
corners, two UVs) per visible glyph into g_2dCorners / g_2dUVs; returns the rectangle count.

`CVec2 *corner = g_2dCorners;`
h9d: the write pointers and n right after the first lookup, before the scale

## 0x001C5230 Draw2DTextShadowB

FUNCTION: 0x001c5230
esc176: the draws go through cg1/twodtext.h's by-reference helpers (offset product and zero as reference
temporaries sharing [esp+0x18]). esc178: the font pointer read into a local at the top of the block (before
the shadow colour) is what folds `cmp edi,[g_2dTexture]` and loads the texture between the offset copy's
stores; with `ctx->font->texture` in the call the global was loaded into EAX first (30).
Text sprite with a drop shadow: the rectangles first in black (own alpha) at the scaled offset,
then in the sprite colour.

## 0x001C5330 HudDrawFontText

FUNCTION: 0x001c5330 ?HudDrawFontText@@YAXPAUCHudSprite@@PAX@Z (f38z MATCH 25 -> 0: no nx / ny locals at all: the ring offsets are written out each time (`Vec2(0.0f - origin.x, 0.0f - origin.y)`, `origin.x = 0.0f - origin.x`, the same Vec2 again); VC makes the nx / ny slots itself, computes ny only inside the second call's argument set-up and reads origin.x back for the last offset. With `float nx` named before the call and ny written in the argument 1 (the last offset reads the nx slot), a named CVec2 for the pair 44-93; history, formerly not matching: w21c (twin 0x1C5230 / 0x1C2110, 25): the twins pass the product as the call argument, this one has the named `origin` copy ([esp+0x10]/[esp+0x14] temp -> [esp+0x18]), so the twin form does not transfer; left rows: the game computes nx right after the first call (stores it to the arg temp [esp+0x20] and the nx slot [esp+0xc]) and ny only after the next `push 0x4a0ab0`, ours subss both together; `float nx; float ny; Vec2(nx = 0.0f - origin.x, ny = 0.0f - origin.y)` 25 -> 24 (not kept: assignments inside the argument), `float ny; Vec2(nx, ny = ..)` 25 (no change); esc178: 54 -> 53 (font local + CVec2 *scale); the font local that made 0x1c5230/0x1c2110 MATCH does not move the compare here, where the offset is the named `origin` rather than a reference temporary (ours still copies r -> origin only after both products, then `mov eax,[g_2dTexture]`); the y product's operand order follows the schedule, not the source (an explicit Vec2(scale.x*size.x, size.y*scale.y) still loads scale.y first); esc178 tried, all 53-55 unless noted: font local before/after shadow, font+origin before shadow (77), tex local before origin (68, EAX + spill) or after (54), origin assigned inside the call arg (54), tex-first helper (54), Set2DTexture + DrawRectsRef (54), Vec2(..) product (55), `CVec2 &origin = product` (165), by-value/by-ref outline helper (C2719 / not inlined), ny before nx (53), Vec2 maker with const float& params or ctor body (54), a read-only Draw2DRects/Strip stand-in (no score change in the whole TU); esc176: 129 -> 54 with named nx/ny, the two ring offsets as Vec2(...) reference temporaries and the zero as CVec2(0,0) through cg1/twodtext.h's helpers (every slot now = game); left: the Set2DTexture compare schedule (as 0x1c5230) and the product's operand loads (game x loads ctx scale first, y loads size first; ours the reverse; operator* operand order, explicit CVec2(..) ctor in either order: no fix); earlier notes: the offset temp sits at [esp+0x18] and the origin copy at [esp+0x10] (original: temp 0x10, origin 0x18, first product ctx.x*size.x then size.y*ctx.y, the origin copy sunk below the ctx->font load); the rest of the frame matches; tried: operator* operand order, named temp, assign vs copy-init, origin declared first/after shadow, explicit component products, forceinline helper; same slot swap as 0x1c5230)
Text sprite with a four-way outline: the rectangles in black (own alpha) at (+x,+y), (-x,-y),
(-x,+y), (+x,-y) of the scaled offset, then in the sprite colour. Reached through 0x3A7B88.

## 0x001C5500 DrawFeCaptionTextB

esc557: 111 -> 104 with a named `size = ctx->scale * spr->size` (spr->size loaded first, as in 0x1c23e0) and
shadow = size * style->shadow, outline = size * style->outline after the black zeros (spr->size * ctx->scale: 108;
outline after a2: 235). Left: the game loads style->shadow into XMM1/XMM2 before the size products are stored.
f1c: 2 -> MATCH: the scaled size is built with Vec2(spr->size.x * ctx->scale.x, spr->size.y * ctx->scale.y), not the
CVec2 operator*: the products are then plain argument expressions (both load spr first, in any written order),
where the operator's reference temporaries gave x and y different operand orders. With it the `spr_0` copy goes
and the `font` local comes back. History of the NONMATCHING drafts: (w3d 7 -> 2 (permuter 540 s):`CVec2 shadow; shadow = size * style->shadow` declared then assigned, the font read inline (`Set2DTexture(ctx->font->texture)`, no `font` local) and no y1 local (`shadow.y + outline.y` written in the first draw); left: only size.y's product operand order (game `movss xmm0,[spr+0xc]; mulss [ctx+0x14]`, ours reversed; `spr->size * ctx->scale` flips size.x instead: 19; per-field products 99, declared-then-assigned size 49); w2c score 14 -> 7: a `spr_0` local copy of spr used for every spr read, `col.w *= a2`, y2 written inline in its draw (permuter 240 s); left: size.y's product operand order and the XMM1/XMM2 swap of y1/y2; tried w2c: size as CVec2(ctx.x*spr.x, spr.y*ctx.y) 103, y2 named before y1 62; esc675: 104 -> 21 by the harness alone (the real render2d_006.cpp bodies of Draw2DRects / Flush2D in render2d_005.r2d6.cpp instead of stand-ins that stored their pointer arguments; the "shadow loaded into XMM1/XMM2 early" and "Set2DTexture compare" items below were that), 21 -> 14 with `black.w = a2` before the `col` copy. Left: size.y's product operands (game `movss xmm0,[spr+0xc]; mulss [ctx+0x14]`, ours the reverse; size.x is right) and XMM1/XMM2 swapped in y1/y2 with the subss after y1's store. Tried against the real callees: `spr->size * ctx->scale` 33, CVec2 size(x, y) constructor / field-by-field 106-110, named oy/sy floats for y1/y2 61-62, `outline.y + shadow.y` 22. Older notes, taken against the stand-ins: esc181: 252 -> 111. The draws go through cg1/twodtext.h's DrawRectsRef with the offsets as Vec2(...) reference temporaries, y1/y2 named before the first loop (the game keeps y1 in EBX and y2 in a slot), the black ring's Vec2(nx, ny) with nx stored back after the call, the font local, `shadow.y + outline.y` / `shadow.x + outline.x` operand order (136 -> 131), `outline = shadow * style->outline; shadow = shadow * style->shadow` (115 -> 111). Left: the game computes the shadow product first (its r temp in outline's slot [esp+0x18]) and the outline after, from the old size held in XMM0/XMM1; the Set2DTexture compare (ours hoists `mov eax,[g_2dTexture]` and the col.w product, the game folds the compare between them); the first loop carries outline.x in XMM0 across the back edge where the game reloads it. Tried (variants.py): font local before/after col.w, a texture local (EAX), `col.w *= a2`, do/while and i-- loops, a named x1, `-outline.x`, three named size/shadow/outline, a copy-then-multiply outline, outline through Vec2 (115), outline built from sx/sy floats; esc388: `shadow = style->shadow * shadow` (the game's operand order for that product: style field loaded, times s.x) 115)
FUNCTION: 0x001c5500
Set B of DrawFeCaptionText (0x1C23E0): the same outlined caption through the rectangle list. The game
runs the eight ring draws as two 2-pass loops (outline.x is negated each pass).

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
