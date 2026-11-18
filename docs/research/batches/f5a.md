# f5a: finishing round, near misses by bytes (physics_002, traffic_003, C_vt_003B1188, physics_004)

1 MATCH, 3 improved, 1 unchanged, 0 lost (5 assigned, 5 attempted). Per-TU `tuscore.py --cmp` against the
baselines saved at the start (build/agent_f5a/*_before.json): physics_002 42 -> 43 of 58, traffic_003 5/8,
C_vt_003B1188 19/28, physics_004 0/1; no other function of the four TUs changed score. ltcgfull not run (brief).

## Functions

| va | size | before -> after | status | variants built | note |
|---|---|---|---|---|---|
| 0x127CC0 PartBoxFromVerts | 1013 | 32 -> 0 | MATCH | 30 | the helper returns the x distance, the caller adds it (`c[8].x += EdgeDistX(..)`) |
| 0x12FEE0 CPartEffects::Func_12FEE0 | 2077 | 22 -> 6 | NONMATCHING | 27 | AssignRef on the four hits[i].dirTime stores moves `pop edi` / `pop esi` (esc631) |
| 0x1A6B40 CB3TrafficVehicle::Update | 1737 | 35 -> 11 | NONMATCHING | 30 | trailer removal as two arms with the same call |
| 0x122830 CVehicle::Func_122830 | 1002 | 39 -> 18 | NONMATCHING | 35 | +0x1C0..+0x1C8 cleared from an `_mm_setzero_ps()` value: a second zero web |
| 0x132950 CVehicleTuning::SetDefaults | 951 | 30 -> 30 | NONMATCHING | 16 | store scheduling; note only |

## What worked

1. **0x127CC0: a void helper that stores vs a helper that returns the value.** The old `FitBoxX(p, c0, c1, base)`
   did `p->x = lerp + (c0->x - p->x) + base` inside the helper; VC then evaluated each division's denominator
   first (XMM1) where the game evaluates the numerator first (XMM0). No form of the division moved that (locals
   in both orders, `t /= den`, InvLerp / Div / Dz sub-helpers by value or reference, AssignRef, returning the
   stored value: all 32; sub-helpers by value 136). With `EdgeDistX(p, c0, c1)` returning
   `t * (c1->x - c0->x) + (c0->x - p->x)` and the caller writing `box->c[8].x += EdgeDistX(..)` /
   `box->c[10].x = EdgeDistX(..) + u.x` the function matches in all five forms tried (pointer or reference
   parameters, `+=` or `= .. + x`, num/den locals or one expression). The helper is also the more natural
   source: the signed x distance from a point to the corner edge.
2. **0x12FEE0: esc631's dead-tuple lever on a run of float stores.** The game's `pop edi` / `pop esi` sit among
   the last hit record's stores; ours popped 28 stores earlier. AssignRef (include/core/assign.h, now included
   by physics_002.cpp) on the four `hits[i].dirTime` stores gives the game's placement (22 -> 6). The grid:
   dirTime.w only 14, all seven stores 15, pos only 15, CVec4 operator= for m_140 / m_150 22, chained 61.
3. **0x1A6B40: two arms with one call each.** The game's `cmp [g_trafficFrozen]; je A; cmp ecx; je end; jmp
   remove; A: cmp ecx; je end; test [m_174],2; jne end; remove: call` is
   `if (frozen) { if (m_trailer) m_trailer->Remove(); } else if (m_trailer && !(m_174 & 2)) m_trailer->Remove();`
   (VC merges the calls; f3's shared-tail rule in the other direction). 35 -> 11.
4. **0x122830: one zero web or two.** Diagnostic first: replacing the three `= 0.0f` stores at +0x1C0 with 1.0f
   (behaviour change, not kept) made every tail register row match. So in the game the zero used after
   BindPartFx and the zero used in the tail are separate values; as plain `0.0f` stores VC shares one zero
   register web that spans the part loop's calls, and that long web is coloured after the short 9999.0f one
   (zero XMM1 / 9999 XMM0 everywhere, and the tail's xorps at the block head instead of at its first use).
   `ZeroVec3(float *v)` (a TU-local `__forceinline` helper: `__m128 zero = _mm_setzero_ps()` + three
   `_mm_store_ss`) for +0x1C0..+0x1C8 splits the web: 39 -> 18, and the `char *mode` slot from esc622 is no
   longer needed (plain `+0x20C = 2`). Left: 6 moved rows (`mov ecx,[ebp+8]` before the xorps, two pre-header
   spill stores after the `lea edi`).

## Not solved

- **0x12FEE0 (6):** the partBase copy in the third loop. Source address = model + (0xB60 - damage) + dst; the
  game adds model + delta into ECX and indexes with dst, ours adds delta + dst into EDI and indexes with model.
  28 forms of the copy changed nothing (list in the FUNCTION note). The second loop's inputs() copy has ours'
  shape in the game too, so the third loop's source differs in a way not found.
- **0x1A6B40 (11):** after Drive() the game keeps zero in XMM2 and 0.5 in XMM3, ours the reverse. Diagnostics
  show a colouring tie that follows use counts (0.5 with two uses, or one more zero use, gives the game's
  registers but changes code). Splitting the zero web as in 0x122830 by writing the two loops' `d.y = 0.0f`
  through `_mm_store_ss` breaks the loops (79-124). Forms tried are in the note.
- **0x132950 (30):** 16 more assignment orders, none better. The game's tail needs XMM5/XMM6 (45.0 and 0.9
  loaded while five constants still wait for their stores); ours never does. The .rdata order of the pool
  constants 0x3B1750..0x3B17B0 is the reverse of the game's final load order, so it carries no source order.

## Rules worth keeping (merge items for docs/RULES.md / ltcg-matching.md)

- (f5a) A void inline helper that computes AND stores (`p->x = expr + base`) versus one that RETURNS the value
  with the store in the caller (`p->x += Helper(..)`) changes the evaluation order of a division inside it:
  0x127CC0 32 -> MATCH, the game's numerator-first `movss xmm0 / subss / movss xmm1 / subss / divss`. Where a
  division's operands are loaded in the other order and the result is added to the destination's old value,
  try the returning helper before permuting the division.
- (f5a) Two zero register webs: when the game re-materialises `xorps` at the first use after a call-heavy
  stretch and gives zero the low XMM register while ours has the xorps at the block head and zero in the
  higher register (a short constant such as 9999.0f got the low one), the game's zero stores before and after
  the stretch are different values. Test with a diagnostic (first group `= 1.0f`); if the rows clear, write one
  group through `__m128 zero = _mm_setzero_ps()` + `_mm_store_ss` (0x122830 39 -> 18; `_mm_set_ss(0.0f)` and a
  CVec4 zero read as .x do not split the web). Doing it on the long tail group instead was worse (28).
- (f5a) esc631 also works on a run of float stores before the epilogue: AssignRef on the four `dirTime` stores
  of each record, not on all seven and not on the last one alone (0x12FEE0 22 -> 6).
- (f5a) `if (A) { if (P) f(); } else if (P && Q) f();` gives `je; cmp; je end; jmp call` (0x1A6B40);
  `P && (A || Q)` and `A ? P : (P && Q)` give other layouts.

## Changes that add or remove helper calls (for the full-link check)

- src/physics/physics_002.cpp: `FitBoxX` (TU-local `static __forceinline`, 4 expansions in 0x127CC0) removed,
  replaced by `EdgeDistX` (TU-local `static __forceinline`, 4 expansions in 0x127CC0). `AssignRef`
  (`static inline` template in include/core/assign.h, new include in this TU) used 4 times in the hits loop of
  0x12FEE0 (16 expansions after unrolling). AssignRef is `static inline`, not forced: check in ltcgfull that
  it still expands in 0x12FEE0 (esc688's BlendKeysInline case).
- src/traffic/C_vt_003B1188.cpp: new TU-local `static __forceinline ZeroVec3`, one expansion in 0x122830.
- src/traffic/traffic_003.cpp: `m_trailer->Remove()` (CB3TrafficVehicle::Remove 0x1A75A0) is now written twice
  in Update's route-less arm; the compiled code has one call as before (and as the game).

## Files changed

- src/physics/physics_002.cpp (0x127CC0 body + helper, 0x12FEE0 hits loop + note, `#include "core/assign.h"`)
- src/traffic/traffic_003.cpp (0x1A6B40 trailer test + note)
- src/traffic/C_vt_003B1188.cpp (ZeroVec3 helper, 0x122830 body + note)
- src/physics/physics_004.cpp (note only)
- No harness, header, config or docs changes besides this report. No behaviour changes.

## Follow-ups

- tools/tryfn.py `--variants ... --no-log` still logs attempts: two behaviour-changing diagnostics were logged
  (0x122830 attempt 21 `d_a_one` score 18, 0x1A6B40 `d_brake025`); 0x122830's best.cpp may hold the diagnostic
  body (same score as the applied source). Variants files and specs are in build/agent_f5a/ (mkvar.py builds a
  variants file from (old, new) replacement lists).
- 0x122830: the remaining 6 moved rows; the tail's +0x490 / +0xFF0 / +0x1000 groups look like vector setters
  that return their object (the dead `add eax,K`), which may be where the game's second zero comes from.
- 0x1A6B40: find the extra zero use (or missing 0.5 use) that leaves no code; `route->m_18` in a local and the
  doubled `0.0f >= m_18` test both give the game's registers at the cost of 1-2 instructions.
- No symbols.csv rows, no split corrections.
