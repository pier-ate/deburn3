# f6b: offline frontend widgets, near misses

Fifth finishing round, batch b: five functions in five widget TUs. 1 MATCH, 2 improved, 2 unchanged,
0 MATCH lost (tools/tuscore.py --save / --cmp per TU, harness scores only; ltcgfull not run).

| va | size | before -> after | status | attempts | note |
|---|---|---|---|---|---|
| 0xC24E0 | 943 | 9 -> 2 | NONMATCHING | 16 forms | the three lerp loops index the states (`FE_B8_STATE[i]`, i < 4) and walk only the sprite pointer; left: the hoisted &zero temp is ECX, the game's EAX (2 regalloc rows) |
| 0xEF170 | 724 | 12 -> 0 | MATCH | 9 forms | flag stores, then root, then layer; m_10 as a plain member store |
| 0xC5670 | 939 | 16 -> 16 | NONMATCHING | 5 forms | esc563 skip class (free-list push of the inlined root free) plus the `this` reload that follows from it; `self` alias removed (same score) |
| 0xC8F10 | 757 | 17 -> 17 | NONMATCHING | 4 forms | case 6-9: texture temp ECX vs EDX; one scratch temp short before the texture read; source unchanged |
| 0xBFCB0 | 865 | 18 -> 4 | NONMATCHING | 5 forms | orbit block as four plain member stores, distance first; left: frame 0x38 vs 0x28 (4 stack-slot rows) |

## What worked

- **0xEF170 (MATCH).** The prologue was a live-range question, not a rotation one. The game has layer in EDX
  and root in ECX because root's load comes BEFORE layer's spill to [ebp-4], so the two overlap. Our source read
  layer first; VC then spilled it before loading root and both took ECX (and body EDX, loaded early). Source
  order `m_active = true; m_0B = false; root = ...; layer = m_layer;` gives the game's registers (12 -> 7), and
  with that order the esc612 `int *bs = &m_10` slot pointer is wrong (it put the +0xE0 store before the spill):
  a plain `m_10 = (int)body` MATCHes. AssignRef on the +0xE0 store and moving that store around did nothing.
- **0xC24E0 (9 -> 2).** The game initialises the state walker AFTER the hoisted `&zero` spill in the state-6
  loop's preheader. A walked `int *sp` is a source assignment and is emitted before the hoisted invariant; an
  indexed `FE_B8_STATE[i]` is strength-reduced, and VC puts the induction pointer's initialisation after the
  hoisted code, which is the game's order. All three lerp loops take the index form with the same score, so
  all three use it. Left: the hoisted temp's register (ECX, game EAX): unchanged by i declared before pp, a
  new pp local, `int st` / `const CVec4 &from` / `const CVec4 *to` locals, `sp = &STATE[i]`, STATE[0] in a
  local; worse with pp set above the if (21), `pp += 2` in the body (4), Zero4() as the argument (89), walked
  sp + indexed sprites (18), `sp[i]` from a `sp = STATE` local (75).
- **0xBFCB0 (18 -> 4).** The game loads the 9.0f at the branch join into XMM1 and stores it last, after the
  next call's `push eax`. That is a FIRST statement whose store VC sinks: `m_84 = 9.0f; m_88 = turn;
  m_8c = 1.0f; m_80 = 1.0f;` as plain member stores reproduces every row (the same order inside the
  `__forceinline` CarViewSetOrbit helper: 15). The helper had no other user and is removed. Left: the two
  colours' slots (frame 0x38 vs 0x28). One shared `colour` for both arms gives the game's frame and slots but
  Place's `movaps xmm0,[colour]` is then scheduled after the pos/size stores (8; not kept); `CVec4(colour.v)`
  as the Place argument: 47.

## What did not

- **0xC5670.** All 12 rows are the inlined FeFreeRootSprite free-list push with the list in a callee-saved
  register (ltcg-matching.md, esc563 skip class) and its consequence: with EDX taken by the heap the game
  reloads `this` into EAX after the last store, ours into EDX before it. Driver experiments (reverted): the
  real 0x1C1610 body as a driver inline, list first 36 (the list moves to ECX), block first 16; as a plain
  function in its own harness file LTCG calls it instead of inlining (354). The `CB3EventSummaryComponent
  *self = this` alias is no longer needed for the prologue and is removed (plain `m_60`, same 16).
- **0xC8F10.** With the m_14 store before the texture read both sit where the game has them, but the texture
  takes ECX (game EDX), which moves &at's `lea` from before the colour push (game, ECX) to after it (EDX): 21
  for the read inline in the call, an `img` local after the store with size/pv after it, and an `img` local
  after `at` with a named `const CVec2 *where = &at`. Re-reading the sprite as `w->m_14` for the call: 52.
  Source left at the 17 form; note extended.

## Rules worth keeping (one line each for docs/RULES.md)

- (f6b) Two scratch values in ONE register where the game has two (or the reverse) = their live ranges
  overlap or not: order the source so the second value's load precedes (or follows) the first one's spill.
  0xEF170: flags, root, layer (root loaded before layer's spill: layer EDX, root ECX) 12 -> MATCH.
- (f6b) A loop pointer the game initialises AFTER a hoisted invariant in the preheader is a strength-reduced
  index (`state[i]`), not a walked pointer: a walked pointer's `p = base` is a source assignment and comes
  first (0xC24E0 9 -> 2).
- (f6b) A constant the game loads into its own register at a join and stores LAST is the FIRST statement of
  the run (VC sinks that store): `m_84 = 9.0f; m_88 = turn; m_8c = 1.0f; m_80 = 1.0f;` (0xBFCB0 18 -> 4); an
  inline setter helper with the same order does not (15).
- (f6b) Grep docs/research/ltcg-matching*.md for the VA before working a register tie: 0xC5670 is listed in
  the esc563 skip class.

## Helper call changes (for the full-link check)

- src/frontend/widgets/carstats.cpp: the TU-local `static __forceinline CarViewSetOrbit` is deleted (its one
  expansion in 0xBFCB0 is now four member stores). No out-of-line helper gains or loses a call.
- No other call added or removed. 0xC24E0 keeps the same Lerp / MaxOutOfLine / SetZero4 expansions;
  0xEF170 and 0xC5670 keep their calls.

## Merge items

- None for shared headers. harness/frontend/widgets/widget_standins.h unchanged.

## Files changed

- src/frontend/widgets/C_vt_003AB5B8.cpp (0xC24E0 loops + note)
- src/frontend/widgets/C_vt_003AB4C8.cpp (0xEF170 MATCH + note)
- src/frontend/widgets/C_vt_003AB480.cpp (0xC5670: `self` alias removed + note)
- src/frontend/widgets/C_vt_003AB490.cpp (0xC8F10: note only)
- src/frontend/widgets/carstats.cpp (0xBFCB0 orbit stores, helper removed + note)
- No harness file changed (the C_vt_003AB480 driver experiments are reverted; the scratch
  C_vt_003AB480.freeroot.cpp is deleted).

## Split corrections / symbols

- None.

## Follow-ups

- 0xC24E0: 2 rows, the register of the hoisted `&zero` temp. The game's EAX is also the sprite pointer's
  register, ours ECX the state pointer's; a form where the sprite pointer is the last value created might do it.
- 0xBFCB0: a form of the shared colour whose Place load is scheduled before the pos/size stores would MATCH
  (8 with the plain shared local).
- 0xC8F10: one more scratch temp between Alloc's `this` (ECX) and the texture read in the game.
