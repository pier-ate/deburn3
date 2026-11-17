# f1c: two score-2 near misses (0x1C5500, 0x159E80)

Result: 1 new harness MATCH (0x1C5500), 0 lost (tuscore --cmp: render2d_005 35 -> 36 of 51, C_vt_003A93D0 11/15
unchanged). 0x159E80 stays at 2; its mechanism is narrowed down below.

| va | size | status | attempts | note |
|---|---|---|---|---|
| 0x1C5500 | 690 | MATCH (was 2) | 14 variants | DrawFeCaptionTextB: size built with `Vec2(spr->size.x * ctx->scale.x, spr->size.y * ctx->scale.y)` instead of the CVec2 `operator*` |
| 0x159E80 | 424 | NONMATCHING 2 -> 2 | ~130 variants + 4 hand builds | FlowShotSetup: scratch-register choice of the one1 / idx copies; source unchanged (note added) |

## 0x1C5500 DrawFeCaptionTextB: MATCH

Cause: the game did not use a CVec2 x CVec2 operator for the scaled size. In the game both components have the
shape `movss xmm0,[spr+k]; mulss xmm0,[ctx+k']` (spr first), in set A (0x1C23E0, both pointers already in
registers) as well as in set B (ctx not loaded yet at x). With the inlined `operator*(const CVec2 &, const CVec2 &)`
the two components never get the same order (x: second argument first, y: first argument first, whatever the
operator body writes: w8b), because the operands are reached through the operator's reference temporaries.
Written as `Vec2(spr->size.x * ctx->scale.x, spr->size.y * ctx->scale.y)` (cg1/twodtext.h's by-value builder, already
used for the draw offsets) the products are plain argument expressions: both components load spr first, the result
is still built in the helper's `r` and copied out through an integer register as in the game, and the written
operand order no longer matters (all four x/y order combinations MATCH).

With that form the two permuter artefacts could be removed and the function still matches: the `spr_0` copy of
`spr` is gone, and the `font` local is back (`const CFont *font = ctx->font; Set2DTexture(font->texture);`).
`CVec2 shadow; shadow = size * style->shadow;` (declared then assigned) is still needed (initialised form: 33).

Variants (score): Vec2 spr*ctx 0, ctx*spr 0, mixed 0 / 0, with `spr` instead of `spr_0` 0; no spr_0 + inline font 37;
no spr_0 + font local 0 (kept); helper `Scale2(const CVec2 &, float, float)` 47 / 35; pointer-parameter helper 14 / 2;
member `Scaled()` 2.

## 0x159E80 FlowShotSetup: NONMATCHING, 2 (unchanged)

What the difference is. The three statements copy stack parameters into the rig through a scratch register:
game `six -> eax`, `one1 -> al`, `idx -> ecx`, stores in the order c8, d0, c4; the idx load is hoisted into the
matrix copy, the one1 load cannot pass the c8 store (same register). Ours with source order c8, c4, d0 picks
the same registers and the same loads, so only the two stores are crossed (2). Ours with the game's store order
c8, d0, c4 picks `one1 -> cl` (hoisted) and `idx -> eax` (4).

Rules found (all from variants of this function, build/variants/camera__C_vt_003A93D0/*.out):
1. Stores of this kind keep source order (c4/d0 never crossed in ~130 variants), so the game's source order is
   c8, d0, c4.
2. Consecutive `frame load -> field store` GPR copies take their scratch register by position: each avoids the
   register of the copy before it (eax, ecx, eax, ecx ... while EDX holds `pos`); the ECX one is then hoisted as
   far up as ECX is free. Loads through a pointer (`pos->x`) do not take part: they take eax again.
   Evidence: c8,c4,d0 -> eax/ecx/eax; c8,d0,c4 -> eax/cl/eax; `v->m_owner = e` moved before c8 -> e eax, six ecx,
   one1 al, idx ecx; moved between c8 and d0 -> six eax, e ecx, one1 al, idx ecx.
3. The choice is made on the instruction form, not on the IL: every IL-equivalent rewrite of c8, d0, c4 gives
   eax/cl/eax (4): by-value, by-reference and member inline setters in every parameter order and grouping (17),
   `int n = idx` / `unsigned` / one-int struct copies taken before the d0 statement (8, all copy-propagated), a
   duplicate `m_c4 = idx` before d0 (removed early), pointer locals for the fields (9: 11-19), char / unsigned
   char casts, an `int one1` parameter with a `(char)` store, a 1-byte struct `one1` parameter (driver changed
   for the test, reverted), volatile reads of one1 / six and volatile stores to c8 / d0 / c4 (9: no effect at
   all), dropping the CONV_STACK pins of six / idx / one1 (no effect; dropping all 13 changes other code: 21-22),
   `float w = b` at four places (propagated), CONV_EXPOSE on one1 / idx / six (the exposed load is no longer
   hoisted but keeps its register: 10-19).
4. A float (XMM) copy next to the group does not change the GPR choice (`m_bc = d` moved before c8: still cl).
5. A GPR user between the c8 and d0 statements does: with `v->m_owner = e` or `rig->m_mode = mode` there, one1
   gets al and idx ecx as in the game, but that store is then emitted there too (25 / 44; moving `mode` late
   also takes it out of ECX: the convention changes). `CVec4 *dir = &rig->m_90` declared there also gives
   one1 al, but dir then holds ECX for good and idx gets eax (17).

So the game has something that occupies ECX when the d0 statement is compiled and has released it by the c4
statement, without emitting an instruction between the c8 and d0 stores. Not found. Not it: the dir pointer
(any placement, 15 variants: 8-39), an aggregate copy of pos's xyz (33), the xyz copy as an inline helper
(4 / 10), the seven earlier stores moved into the group (28 variants, 20-61), d0 before c8 (6).

Next attempt should look for a one-use ECX value at that point that the original computed and the optimiser
dropped late, e.g. a second real use of `idx` or of `e` in the original (the stream index is re-read from
m_c4 in the ground step; if the original read it from the parameter in an expression that folds away), or a
pairing rule for these copies that starts at the matrix copy (the six load is hoisted over the last row store
in both builds).

## New matching rules

- (0x1C5500) A component-wise CVec2 product whose two components load the SAME operand first in the game is not
  the inlined `operator*(const CVec2 &, const CVec2 &)`: that operator gives x "second argument first" and y
  "first argument first" in either argument order. Write it as `Vec2(a.x * b.x, a.y * b.y)` (cg1/twodtext.h); the
  r temp and the integer copy-out stay the same. Candidate: 0x1C23E0 DrawFeCaptionText (same game shape at
  0x1C2408-0x1C242E, source still `ctx->scale * spr->size`).
- (0x159E80) Consecutive stack-parameter -> field copies take eax / ecx alternately by statement position when
  EDX is busy, and the ECX load is hoisted; no IL-equivalent rewrite changes it (rules 2-3 above). When the
  game's registers do not alternate, look for a missing statement between them, not for another spelling.

## Merge items

- docs/RULES.md / ltcg-matching.md: the two rules above (evidence: 0x1C5500 variants V1-V9, 0x159E80 rule list).
- No header or driver changes. No symbols.csv rows.

## Files changed

- src/cg1/render2d/render2d_005.cpp: 0x1C5500 body (size through Vec2, `spr_0` removed, `font` local), annotation
  now plain `// FUNCTION: 0x001c5500` with the history kept as a comment above it.
- src/camera/C_vt_003A93D0.cpp: comment only (f1c note above FlowShotSetup's description); code and driver unchanged.

## Follow-ups

- 0x1C23E0 DrawFeCaptionText (211): try the Vec2 form for `size` (not owned by this batch).
- 0x159E80: see "Next attempt" above. The CONV_STACK pins of six / idx / one1 are not needed for the convention
  (variants N1-N6 score the same); left in place.
