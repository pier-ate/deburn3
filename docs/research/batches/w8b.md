# w8b: three score-2 near misses (0x14B3D0, 0x159E80, 0x1C5500)

Result: 1 new harness MATCH (0x14B3D0), 2 functions unchanged at score 2, no MATCH lost. Per-TU harness evidence only.
audio_015: 42/48 -> 43/48 (progress.py audio_015; whole tree 3452 -> 3453 matched).

| va | function | size | before -> after | status |
|----|----------|------|-----------------|--------|
| 0x14B3D0 | CAudioGame1150::Init (audio/audio_015.cpp) | 547 | 2 -> 0 | MATCH |
| 0x159E80 | FlowShotSetup (camera/C_vt_003A93D0.cpp) | 424 | 2 -> 2 | NONMATCHING |
| 0x1C5500 | DrawFeCaptionTextB (cg1/render2d/render2d_005.cpp) | 690 | 2 -> 2 | NONMATCHING |

Method: tools/variants.py with generated variant files (build/agent_w8b/gen*.py, v*.txt, results in
build/variants/<tu>/*.out; build/agent_w8b/sc.py prints a function's score per variant output). No permuter run.

## 0x14B3D0 (MATCH)

The residue was which three constants the scheduler hoists into XMM0/XMM2/XMM3 at entry (game 55 / 15 / 0.6,
ours 55 / 5.5 / 0.6) while the emitted store order was already the game's. Sweeping every one of the 20 constant
stores through every position of the list (one variant per position) found it: `Fld<float>(this, 0x53C) = 15.0f`
written after `0x554 = 1.0f` and before `0x544 = 5.5f` gives 0. Other positions of 0x53C gave 2-4, moving 0x544,
0x534 or 0x52C gave nothing better than 2. A pure reorder of independent stores (no value changes).

Rule (for ltcg-matching.md / RULES.md): the SOURCE position of an independent constant store steers which
constants the scheduler hoists into XMM registers at function entry even when the emitted store order does not
change. When the diff is only "game hoists constant A at entry, ours hoists B", sweep A's store through every
position of the store list (variants.py, ~10 s per variant) before trying anything structural. (0x14B3D0:
w2d/w3d's permuter, 4900 variants, missed it because its swap mutators exchange adjacent statements only.)

## 0x159E80 FlowShotSetup (NONMATCHING, 2)

Only the m_d0 byte / m_c4 dword store order differs (game: c8, d0, c4 with idx loaded into ECX early and the
byte into AL late; ours with source order c8, c4, d0 stores c4 then d0, same registers). Source with d0 before c4
makes the compiler hoist the byte into CL and load idx late (4): the early hoisted load is always the FIRST store
in source order, but the game hoists idx and stores it last. Tried this wave, all 2 or worse:
- m_d0 statement moved to each of the 11 positions of the store list, m_c4 likewise (20 variants): best 4
  (d0 just before c4 or c4 just after d0), the rest 5-54;
- the pair placed at every (i <= j) position pair, d0 before c4 (54 variants): best 5-6 (p8_8, p8_9);
- the c8 / d0 / c4 stores wrapped in blocks in every grouping (12 variants): 2, 2, 2, 2 for orders that keep
  c4 before d0, 4 (or 6) for d0 first; no combination gave the game's d0-first store order with idx hoisted.
Open: the hoist target (idx) is stored last, so something in the original makes the idx load early without
making its store early (a read of idx before the stores that the compiler folded, or a different type of
m_d0 / one1). Not found.

## 0x1C5500 DrawFeCaptionTextB (NONMATCHING, 2)

Still only size.y's product operand order (game `movss xmm0,[spr+0xc]; mulss xmm0,[ctx+0x14]`, ours reversed;
size.x is right). Finding: with the inlined CVec2 operator* the two components are NOT ordered by the source
expression. `ctx->scale * spr->size`: x loads spr first, y loads ctx first (score 2); `spr->size * ctx->scale`:
x ctx first, y spr first (14). The order follows the PARAMETER POSITION (x: second operand first because its
pointer register is already loaded; y: first operand first), also through a local helper with
`r.y = b.y * a.y` written either way, so the written order inside the operator does not matter (variants
h_ymix/xmix). Tried (all 2 or worse):
- helper `MulH(a, b)` with every combination of x/y written a*b or b*a, called both ways (2 / 14); by-value
  parameters do not compile (CVec2 align 8: C2719); ctor form `CVec2(a.x*b.x, a.y*b.y)` 88; y assigned before x 21-33;
- member operator* on a derived CVec2M (all four component orders, both call orders): `spr * ctx` 2, `ctx * spr` 14,
  i.e. the member form behaves like the free form with the arguments reversed;
- `scale` taken as `*(const CVec2 *)((const float *)ctx + 4)` (the Draw2DTextShadowA form) 2 / 14; a scale pointer local 14;
  CVec2 locals for either or both operands 74-102; reference local 2; no spr_0 copy 37-48;
  per-field products (mixed orders) 94-98; declaration order of ctx / spr_0 2; `style` read after the size line 30-39;
- 84 variants moving each of style / black.x/.y/.z / a2 / black.w / col through the prologue: nothing below 2.
Next lever not tried: a pointer-register allocation change so ctx's register (EDI) is also live before the first
product (then both components would follow source order and `spr->size * ctx->scale` would give spr first in both);
the game loads EDI right after the first movss, ours matches that, so the loaded-order rule above may need the
caller-side `ctx` use moved. A permuter run from the current source is the cheap next step.

## Files changed

- src/audio/audio_015.cpp: 0x14B3D0 `0x53C` store moved after `0x554` (annotation updated).

## Merge items

- ltcg-matching.md / RULES.md: the entry-hoisted-constant sweep rule above, evidence 0x14B3D0.
- ltcg-matching.md: the CVec2 operator* operand-order finding above (position-based, not expression-based), evidence 0x1C5500 variants.

## Follow-ups

- 0x159E80, 0x1C5500 stay at 2 (notes above for the next attempt).
- tools/permuter.py could get a "move one statement to every position" mutator (it found 0x14B3D0's fix only
  by sweep here); build/agent_w8b/gen1.py is a 40-line example.
