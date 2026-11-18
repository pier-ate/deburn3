# f2d: near misses in frontend/widgets and cg1/render2d (2026-11-18)

3 MATCH of 6 assigned (2360 bytes), 0 lost. Scratch: build/agent_f2d/ (variant files and their generators).
Measured with `progress.py <TU>` + `tuscore.py --save/--cmp` per TU, then one incremental whole-tree
`progress.py` (39 TUs rebuilt, the harnesses that link render2d_006's real bodies): no function changed status
outside the three gains (per-function diff of build/progress.json before/after: empty).

## Functions

| va | size | before -> after | status | attempts | note |
|---|---|---|---|---|---|
| 0xD0890 | 1255 | 7 -> 0 | MATCH | 10 variants | MsgBoxFontText (TU-local SetupFontText copy): font + text stored through ONE `void **slots = (void **)&spr->invSize` pointer |
| 0x1C7EC0 | 765 | 2 -> 0 | MATCH | 1 | loop increments in the order `corners++; colours++; v++;` |
| 0x1C6500 | 340 | 2 -> 0 | MATCH | 12 variants | `parent` read through its own `(CFeSpriteDef *)(node + 1)` cast, declared before `s`; node typed `CFeBlock *` |
| 0xF0910 | 914 | 4 -> 4 | NONMATCHING | 15 variants | esc563 free-list register tie (skip class); only the m_D8 site |
| 0xEA640 | 784 | 4 -> 4 | NONMATCHING | 0 own (twin of 0xF0910) | same 4 rows, same class |
| 0x1C6850 | 102 | 2 -> 2 | NONMATCHING | 6 variants | SIB base/index order; known cause = parameter declaration order (tree-wide merge item, below) |

## What worked

1. **0xD0890 (store order of two punned pointer stores).** The game's inlined copy of
   CFeSpriteDef::SetupFontText stores the text (+0x24) and then, one instruction later, the font (+0x20), although
   the out-of-line body 0x1C1B20 stores font, text. With two named slot pointers (`CFont **fontSlot`,
   `const unsigned short **textSlot`) ours kept the source order; swapping the statements scores 185 (the font gets
   spilled). Writing both stores through one pointer to the pair, `void **slots = (void **)&spr->invSize;
   slots[0] = font; slots[1] = (void *)text;`, gives the game's order: 7 -> MATCH. Other forms from the same grid
   (build/agent_f2d/gen_d0890.py): text slot as a direct cast 2, font slot as a direct cast 9, a `font` local 144,
   1/w before sw 46, font store after sw 185, a `text` local 7, slots declared before the width call 7.
2. **0x1C6500 (commutative operand order of the first multiply).** The game loads `s->pos.x` first in
   scaled.x but `savedSize.y` first in scaled.y. With `parent = *(CGt2dFrame **)s->m_38` ours loaded savedSize first
   in both. Reading the parent through its own cast of the block, before `s` is declared
   (`const CGt2dFrame *parent = *(CGt2dFrame **)((CFeSpriteDef *)(node + 1))->m_38; CFeSpriteDef *s = ...`), gives
   the game's order: 2 -> MATCH. The operand order follows which expression the pointer value was first built for,
   not the multiply's source operand order (32-variant operand grid and 2 permuter runs before had found nothing).
   Neutral or worse from the same grid: `scaled` declared outside the loop 12, const-ref aliases of
   savedSize/savedPos 14, `spr.pos` in two steps 72, `scaled += savedPos` 62, non-const parent 2, the parent
   expression inside the multiply 2, pos read as `*(const CVec2 *)(node + 8)` 16.
3. **0x1C7EC0 (pointer increment order at a loop tail).** The matched twin 0x1C7960 has the source order
   points++, uvs++, colours++, vert++ and the game emits colours, vert, points, uvs. Ported: source
   `corners++; colours++; v++;` emits the game's `add esi,0x10` (colours, stack-homed) / `add edx,0x18` (v) /
   `add edi,8` (corners). The earlier notes tried (colours, corners, v), (corners, v, colours) and (v, colours,
   corners) only.

## Proposed rules (one line each for docs/RULES.md; evidence above)

- (f2d) Two adjacent pointer-sized stores into a punned pair (font/text into a CVec2) that the game emits in the
  reverse of the out-of-line body's order: store both through ONE pointer to the pair (`void **slots =
  (void **)&spr->invSize; slots[0] = a; slots[1] = b;`), not two named slot pointers and not swapped statements
  (0xD0890 7 -> MATCH; swapped statements 185).
- (f2d) A commutative float operand order that no operand swap moves can follow the pointer the operand is read
  through: read the other pointer through its own cast of the base (declared before the shared typed pointer
  local) instead of through that local (0x1C6500 2 -> MATCH: `parent` from `((CFeSpriteDef *)(node + 1))->m_38`
  declared before `s`).
- (f2d) Loop-tail increments of several pointers where one is stack-homed (reloaded, incremented, stored back):
  write the loop pointer LAST and the stack-homed one just before it (`corners++; colours++; v++;` emits colours,
  v, corners: 0x1C7EC0 2 -> MATCH, as twin 0x1C7960); check a matched twin's increment order first.
- (f2d, negative) esc563 free-list tie: 15 more helper forms on 0xF0910 (one pointer / `void **` views of the list
  and of the block, own-cast heap reads, reference and pointer-to-member forms, shared heap/head variable) all
  leave the 4 rows. Still a skip class.

## Not matched

- **0xF0910 / 0xEA640**: only the 4 rows of the esc563 class remain (list in a callee-saved register: the game
  takes the heap in ECX then EDX, ours EDX then ECX). In 0xF0910 the m_D4 site (list = ECX) matches and only the
  last site (m_D8, list = ESI, the dead node register) differs; the same holds for the last site of 0xEA640. Forms
  tried are in 0xF0910's FUNCTION note (generators build/agent_f2d/gen_f0910.py, gen_f0910b.py).
- **0x1C6850**: `[eax+edx+4]` vs ours `[edx+eax+4]`. Six more address forms (in-place pointer add, list-stride
  index, byte-advanced list pointer, an index copy declared first, in-place shift / in-place add of m_layers) all
  score 2. The known cause stays the parameter declaration order (esc270 / esc621).

## Merge items

- (unchanged, tree-wide, not applied) `CFeTexDict::Alloc(int layer, int parent)` declaration order: MATCHes
  0x1C6850 in its harness (attempts 15/16, esc621) but needs the header and ~384 call sites swapped, and
  esc621 lost 0xEE710 / 0xE3F20 with a wrapper form.
- render2d_005's own SetupFontText 0x1C1B20 already MATCHes with the two named slot pointers: do NOT port the
  `void **slots` form there; it is for the inlined TU-local copy in C_vt_003AB538.cpp only. Other TU-local
  SetupFontText copies whose remaining rows are a font/text store swap are candidates
  (`grep -rn "fontSlot = font" src`: widgets_007.cpp, render2d_005.cpp).
- No shared header, harness, symbols.csv or docs file was changed. No behaviour changes.

## Files changed

- src/cg1/render2d/render2d_006.cpp (0x1C7EC0, 0x1C6500 bodies and notes; 0x1C6850 note)
- src/frontend/widgets/C_vt_003AB538.cpp (MsgBoxFontText; 0xD0890 note)
- src/frontend/widgets/C_vt_003AB4C8.cpp (0xF0910 note only)
- src/frontend/widgets/widgets_007.cpp (0xEA640 note only)

## Follow-ups

- widgets_007.cpp has its own TU-local font-text copy (`fontSlot = font`): check FeListUpdate 0xEC2E0 /
  FeListScroll 0xEAC60 rows for the same font/text store swap before trying the `slots` form there.
- The "own cast before the shared local" lever (0x1C6500) is cheap to try on other 2-4 score functions whose only
  rows are a swapped `movss a,[m1]; mulss a,[m2]` pair (tools/sumorder.py lists them).
- Proposed config/symbols.csv rows: none.
