# w8d report

| va | size | status | before -> after | note |
|---|---|---|---|---|
| 0x12EBA0 Func_12EBA0 (physics_002.cpp) | 3189 | NONMATCHING | 957 -> 299 (orig 693 insns, ours 692) | 8 builds that moved the score, ~25 variants |
| 0x11C7C0 CPlayerCar_TyreBicycle (playercarrumble.cpp) | 3225 | not-attempted (diagnosed only) | 1124 (unchanged) | see "Backup" |

No MATCH lost in physics_002 (tools/tuscore.py --cmp against the pre-edit save: 1 changed, 0 lost; 41/58 before and after). GetBox 0x128D40 stays at 33.

## 0x12EBA0: what was wrong (in order of effect)
Not missing stores (all five damage flags, level/pending and the wear value were present); the draft was wrong in how
the game reads and keeps values.
1. No `m` / `d` / `an` / `kind` locals. The game re-reads `fx->model`, `fx->damage` and `fx->m_038` at every use
   (`mov ecx,[eax+0x18]`, `mov edx,[eax+0x14]` per use; anchor address = `lea edx,[edx+ecx+0xa0]` = model->anchors[slot].b).
   Hoisting them cost a callee-saved push, a stack spill of `kind` and an extra `lea`: 957 -> 648.
2. `inv = 1.0f / Abs(a4.x - a5.x)` is computed twice (once for n4/n5, again for n1/n2), and the wear sum is written one
   product per statement (`w = f5*0.5f; w = w + f4*0.35f; ...`). In one expression VC factors `f4*c + f3*c + ..` into
   `(f4+f3+f2+f1)*c` (one mulss); the game has four mulss: 648 -> 518.
3. `fx->m_070 = w; fx->m_070 = MinF(w, 1.0f)` (game: store, then `movss [esp+0x11c]; minss xmm0,[esp+0x18]` through stack
   temps) instead of an if-clamp. The detach flags are float stores of 1.0f (`movss [d+0xF78],xmm0` from pool 0x3B168C),
   not an int 0x3F800000 store, and the category `fx->def->model->m_00d` (`cmp byte [ecx+0xd],N`) is read per use.
   `hi = !m_038 ? 0.25f : g_partWearHi` (game: constant first, `je` over the global load); `pending |= 1` before
   `level = 2` gives the game's `mov dl,[+0x1015]; or dl,1; mov [+0x1014],2; mov [+0x1015],dl`: 518 -> 481.
4. THE BIG ONE, 481 -> 299: GetBoxFrom's two min/max asm blocks, expanded five times. In the game each asm block is
   preceded by its own `mov [esp+0x14],ecx` (out) and `mov [esp+0x1c],edx` (&out->max), twice per box, and the `out`
   home is the SAME slot as the scale temp of operator*(float) (`lea edx,[esp+0x14]`; slotrefs: 31 refs on one slot).
   Ours stored `out` once at the top of the inlined body in a slot of its own, which also kept the scale temp apart and
   pushed every later slot. Per-asm-block copies reproduce the game's whole set-up (every instruction of both blocks,
   both homes):
   ```
   CDebugBox *o1 = out; const CVec4 *pa = &out->max;  __asm {... mov edi, o1 ...}
   CDebugBox *o2 = out; pa = &out->max;               __asm {... mov edi, o2 ...}
   ```
   (o1 declared BEFORE pa gives the game's lea order `lea ecx,&min; lea edx,&max`; `pa` as ONE variable assigned twice
   puts it in the higher home 0x1c; two variables pa/pb or one shared o1 flip the homes.) Applied only through
   `template <bool Split> GetBoxFrom`: the same edit in the shared body took the out-of-line GetBox 0x128D40 from 33 to 97
   (there `out` is a real parameter in its stack home, esc200's note), so `GetBox` uses `GetBoxFrom<false>` (unchanged text).
   Why the template (if (Split) {..} else {..}) scored better than the plain edit (299 vs 511): the o1/o2/pa locals are
   scoped inside the branch, which changes how the five expansions share slots.

## What is left in 0x12EBA0 (299)
- Frame 0x128 vs 0x118 (+0x10): slotrefs (tools/slotrefs.py game.lst vs ours) now agree slot for slot except that the
  game's f1 spill (`[esp+0x110]`: 2 stores, 3 loads) sits ABOVE the five boxes and f4 shares the 0x14 slot with the
  scale temp / out / `r`, while ours puts f1+f4+f5 spills together in one slot BELOW the boxes (S=0x74, 7 refs). The
  four 4-byte spills above the boxes in the game are f1, f3, w and MinF(w); ours has three.
- Box order in the frame: game b5, b0, b1, b6, b4 (lowest address first), ours b1, b4, b5, b0, b6. tools/namesearch.py
  (two runs, ~25 builds, random rename of b0..b6) found no order change: names are not the lever here (the five boxes
  are not the 3+ locals of esc671 with equal counts; the order follows something else, perhaps the order the f values
  are produced).
- Constants: the game keeps 0.4 / 1.4 / 0.5 in xmm4 / xmm2 / xmm3 (loaded before the scale temp is stored); ours xmm4 /
  xmm1 / xmm2: ~100 regalloc rows are only this renumbering. The jump offsets and masked pool addresses are the other
  operand rows.
- Tried and rejected: a single array `CDebugBox box[5]` in the game's order (496, frame 0x128), `dm = fx->damage` local
  for level/pending (the tail's edx/ecx alternation then differs: 501), a `float sc` copy in ModelAnchor (no change),
  `o1 = out` shared by both asm blocks (499: homes right, asm operands swapped).

## New rules (for ltcg-matching.md / RULES.md, one line each)
- (w8d) An inlined helper whose body ends in `__asm` blocks that read a pointer PARAMETER (`mov edi, out`): the game
  re-stores the pointer (and each derived address) to its stack home before EVERY asm block, in a slot shared with other
  4-byte temps; write a per-block local copy (`CDebugBox *o1 = out;` before the first block, `o2` before the second,
  the derived `pa` one variable assigned twice) and make it a template/branch variant when the out-of-line body must keep
  the plain parameter (0x12EBA0 957 -> 299, GetBox 0x128D40 stays 33; the plain edit made GetBox 97).
- (w8d) `a*c + b*c + d*c` in one expression is factored by VC to `(a+b+d)*c`; the game's separate mulss per term needs
  one product per statement (`w = w + f4 * 0.35f;`), 0x12EBA0.
- (w8d) A large draft scoring 0.3/size can be member re-reads, not structure: when the game shows `mov ecx,[eax+0x18]`
  before every use of a model/damage pointer, remove the local (0x12EBA0: 957 -> 648 from this alone).

## Behaviour fixes
None found (every damage store, flag and the wear formula matched the game's).

## Merge items
None for headers. `GetBoxFrom` is now `template <bool Split>` inside physics_002.cpp (file-local); a ModelAnchor float
local was tried and reverted.

## Backup: 0x11C7C0 CPlayerCar_TyreBicycle (diagnosis only, no edits)
Score 1124, game 609 insns vs ours 541 (97 missing, 61 extra, 141 moved), game frame 0x124 vs ours 0x104. Not missing
stores (the car writes +0x1164, +0x1524, +0xABC, +0x9FC, +0xB7C/+0xC3C, +0x14A8 all appear on both sides). The loop
(steps 4, game +0x1a0) differs because the game keeps its four trig values in memory variables: each result goes
`fsin; fstp [esp+0xc4]; movss xmm1,[esp+0xc4]; movss [esp+0x30],xmm1` (and cos [0x34], steer sin [0x38], cos [0x3c]),
then each use re-copies with integer moves (`mov edx,[esp+0x34]; mov [esp+0x64],edx; movss xmm4,[esp+0x64]`). Ours
`fstp` directly into the variable's temp and keeps the value in XMM. That is the signature of the trig values being
passed to an inlined helper by reference / by address (a `const float &` parameter or an `__asm` helper that
takes the address), i.e. the same family as the Abs `x` slot in 0x12EBA0. Suggested next step: find which inlined
helper takes (sin, cos, steer) by reference (the slip-force computation: `fz*nss + cs*fx`, `ATan2(flat, ..)`) and call
it with named float locals, then re-diff; also the game's loop head sits at +0x1a0 behind `lea esp,[esp]` padding.

## Files changed
- src/physics/physics_002.cpp (Func_12EBA0 body, two helpers `DamageF` / `DamageSetF`, `template <bool Split> GetBoxFrom`,
  `GetBoxFrom<false>` in GetBox, FUNCTION note of 0x12EBA0).
- docs/research/batches/w8d.md (this report).
- Scratch: build/agent_w8d/ (diffs, listings, original copy physics_002.orig.cpp).

## Follow-ups
1. 0x12EBA0: move f1's spill above the boxes (reduce its IL count: e.g. f1 consumed once into the sum before the
   v/hi chain), put f4 in the shared 0x14 slot, then the box order; then the xmm constant numbering.
2. 0x11C7C0: the by-reference trig helper above.
3. Other inlined bodies ending in `__asm` that read a parameter and expanded several times in one function: look for
   `mov [esp+N],reg` pairs twice per expansion (the same cause).
