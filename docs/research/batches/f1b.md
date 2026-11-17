# f1b: Func_DE220 0xDE220 fourth pass (frontend/widgets/C_vt_003AB4D0.cpp)

Result: 0 MATCH, 0 lost (tools/tuscore.py --cmp: 25/45, 0 changed, 0 gained, 0 lost). Score stays 33 (1073 vs 1073
instructions; 8 moved + 4 stack-slot + 3 operand rows, the same rows as w11a). Harness-only evidence, no full-link claim.
About 90 tool calls, 24 builds (9-20 s each).

| va | size | status | attempts | note |
|---|---|---|---|---|
| 0xDE220 | 5249 | NONMATCHING | 24 builds | 33 -> 33; both leftovers diagnosed further, neither moved |

0xD8530, 0xDB4E0, 0xDC3E0, 0xE0250, 0xE1CA0 not touched.

## Source change kept (score-neutral, same code)

- `ZoomUV` reads `centre` directly (`uv0 = centre - centre * s; uv1 = centre * s + centre;`). w9c's `CVec2 c(centre.x,
  centre.y)` copy is redundant now: with and without it the function compiles to the same instructions (33, same rows).
- The NONMATCHING annotation of Func_DE220 (f1b findings and attempt list).

## What the two leftovers are (measured, not solved)

### 1. Case 0's first `c * s` temporary (4 stack-slot rows, +2af..+2ca)

Names: U = uv0's slot 0x10, B = uv1 / centre's slot 0x18, F = slot 0x8, A = slot 0x20, P = slot 0x28. Per zoom the
objects are r_cs1 (first product), T1 (its return copy), r_sub, r_cs2, T2, r_add.

| instance | r_cs1 | T1 | r_sub | r_cs2 | T2 | r_add |
|---|---|---|---|---|---|---|
| game case 0 | U | B | F | B | F | A |
| ours case 0 | F | B | F | B | F | A |
| cases 1, 3, 4 (first zoom), 5, 7, 8 (both sides) | A | B | A | A | B | A |
| case 4 second zoom (both sides) | A | P | A | P | A | P |

Diagnostics (scratch copies, never kept):

- **Slot 0x8 is the stack home of case 4's `fade`** (the float that lives across the first SetImage call:
  `movss [esp+8],xmm4; jbe; movss [esp+8],xmm2`, reloaded as `[esp+0xc]` after one push). With the fade argument
  replaced by `1.0f` (no home) case 0 packs exactly like case 1 (r's in one slot, T's in uv1's slot) and uv0 / uv1 swap
  their frame order (uv1 0x10, uv0 0x18). So case 0 is not special by its own statements (w11a's finding stands): it is
  the only zoom that runs before any temporary slot exists, and it borrows the homes of dead named variables.
- A model that reproduces every row of the table except ours' r_cs1 of case 0: temporaries are placed in code order;
  each takes the most recently freed temporary slot (cases 1+: A, created by case 0's r_add); if none is free it borrows
  the home of a named variable that is dead at that point, in the order B, U, F (centre is still read when r_cs1 is
  written, so B is busy for r_cs1 and free for T1); otherwise a new slot. Game case 0: r_cs1 -> U, T1 -> B, r_sub -> F
  (U is busy: uv0 is being written), r_cs2 -> B, T2 -> F, r_add -> new (A). Case 4's second zoom: U, B, F are all live
  (uv0 / uv1 escaped to the first call, fade pending), so it alternates A and pivot's home P.
- **The single difference: ours never lends uv0's home U to a temporary** (r_cs1 goes on to F; without `fade` it
  opens a new slot; with centre built without an operator temporary it takes B, and T1 then skips U for F). In the game
  U is lent once (to case 0's r_cs1) and holds centre's operator temporary on both sides. What makes uv0 unavailable
  before its first store in ours was not found. Ruled out by builds: case 0's `a`; case 0 written without ZoomUV
  (`uv0 = centre - centre * s` in the case: same code); the `c` copy; declaration order and position of uv0 / uv1 /
  centre / texA / texB; the zoom factor by value, named local or const reference.

### 2. The top block (8 moved + 3 operand rows, +4e..+74)

Numbering: 2 = `[r.x] = xmm1`, 3 = load uv1.y, 4 = mulss, 5 = `[r.y] = xmm1`, 6 = `eax = [r.x]`, 7 = `ecx = [r.y]`,
8 = `[centre.x] = eax`, 10 = `eax = m_region`, 11 = `shl eax,3`, 14 = `xorps xmm1` (the blanking zero).

- Game: 2 3 6 4 8 10 11 5 14 7. Ours: 2 6 3 4 5 14 7 8 10 ... 11.
- `[centre.x] = eax` always sits directly before the next write of EAX (the region load) and `[centre.y] = ecx`
  directly before the texA load into ECX, on both sides: the stores of the copy are emitted when their register is
  needed. So the question is only when the region load is issued: in the game right after the mulss (the three integer
  instructions fill the multiply's latency), in ours after `ecx = [r.y]`.
- The game's order is what "code order plus latency filling" gives if the copy is ordered load x, store x, load y,
  store y; ours is what it gives for load x, load y, store x, store y (store x cannot pass load y). The zoom copies
  (r -> T, r_sub -> uv0) are in the first order on both sides. No source form produced the first order for the
  r -> centre copy.
- With the tex statements moved after the blanking block, rows +4e..+5a become the game's (2 3 6 4), but the region
  load then lands at the block's end (139). So the position of 6 follows EAX's next use; nothing in the multiplies.

Variants built (score; none kept):

| variant | score |
|---|---|
| `const CVec2 &centre = uv1 * 0.5f` (reference to the temporary) | 451 |
| `CVec2 centre(uv1.x * 0.5f, uv1.y * 0.5f)` (no operator temporary; centre is enregistered) | 435 |
| member-wise float copy from a block-local `r` | 664 (optimised to the same as the row above) |
| centre through a `static __forceinline CVec2 BackdropCentre()` helper | 33, same code |
| `const CVec2 centre`, `CVec2 centre(uv1 * 0.5f)` | 33, same code |
| centre + texA + texB after the blanking block | 188 |
| centre at the top, texA / texB after the blanking block | 139 |
| texA / texB before centre | 122 (region load at +b instead of the 0x204 sprite load) |
| `const int *tex = &kPickerFrontTex[m_region * 2]` | 67 (lea instead of shl) |
| case 0 zoom inline with a `c` copy | 380 (case 1 becomes the first ZoomUV instance and changes its operand roles) |
| case 0 zoom inline reading centre | 33, same code |
| ZoomUV's factor as `const float &` | 33, same slots |
| a block-local read of `centre.x` after the copy (diagnostic) | copy order unchanged |

## New rules (proposed RULES.md lines)

- (f1b) Operator temporaries of inlined CVec2 expressions are placed in code order: the most recently freed temporary
  slot first, else the home of a named variable that is dead at that point, else a new slot. The FIRST instance in a
  function therefore borrows named homes (0xDE220 case 0: uv1/centre's, uv0's, case 4's `fade`) while every later one
  reuses the slot the first one opened. A float that lives across a call in ANOTHER case adds a home and changes the first
  instance's slots (0xDE220: `fade` in case 4; replacing it by a constant makes case 0 pack like case 1). Do not look
  for the cause in the first instance's own statements.
- (f1b) The stores of an 8-byte copy done through integer registers are emitted when the register is needed again
  (0xDE220: `[centre.x] = eax` directly before the m_region load, `[centre.y] = ecx` directly before the texA load).
  A `!o` block around such a copy is a question of when the next user of the register is issued.
- (f1b) A helper-local copy of a by-reference CVec2 (`CVec2 c(centre.x, centre.y)`) compiles to the same code as
  reading the reference (0xDE220, all nine ZoomUV instances).

## Merge items

None for shared headers.

## Files changed

- src/frontend/widgets/C_vt_003AB4D0.cpp: ZoomUV body (no `c` copy), the FUNCTION annotation of Func_DE220.
- No harness or header changes. Scratch build/agent_f1b/ removed.

## Follow-ups

- A toy for the borrow rule: one function with a CVec2 operator temporary at the top, a switch whose first case runs an
  inlined two-statement operator expression into two by-reference outputs, and a float that lives across a call in a later
  case. Find what decides whether the first output's home is lent to the first temporary; that is the 4 slot rows here.
- The r -> centre copy order (load x, store x, load y, store y) is the lever for the other 11 rows; the zoom copies have
  it on both sides, the top copy only in the game.

## proposed config/symbols.csv rows

None.
