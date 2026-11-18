# f9a (finishing round f9, batch a)

11 functions scoring 26-60 in 7 TUs, none worked this week. **2 MATCH, 1 large gain, 8 unchanged, 0 lost**
(per-TU `tuscore.py --cmp` against baselines taken before the first edit; all 7 TUs rebuilt at the end).
No permuter, no ltcgfull. About 105 tool calls.

## Functions

| va | size | before -> after | status | attempts | note |
|---|---|---|---|---|---|
| 0x1A9170 | 491 | 38 -> 0 | MATCH | 5 | `CVec4 rel; rel = Vec4Sub(..); m_racerAhead[i] = rel.Dot(..);` in the first loop (the esc369 form of the sibling 0x1A9360) |
| 0x19E430 | 376 | 50 -> 0 | MATCH | 30 | the four distances through a TU-local `ClampedDistanceAt`: the clamp as one selection, `int i = (whole > count) ? count : whole;` |
| 0x19E860 | 824 | 47 -> 7 | NONMATCHING | 62 | lane byte read twice, lane base in an int local, table through a block-local pointer; 3 rows left |
| 0x1A3AE0 | 918 | 50 -> 50 | NONMATCHING | 7 | section/stage byte homes (DL/CL exchanged) and one unfolded `cmp`; every local form is worse |
| 0x19F3B0 | 418 | 34 -> 34 | NONMATCHING | 10 | Place set-up: the game loads all three values before the first push |
| 0x1A1000 | 210 | 28 -> 28 | NONMATCHING | 4 | XMM homes; one `p` variable plus a copy of the first value looks right but scores 29 |
| 0x19B1E0 | 599 | 54 -> 54 | NONMATCHING | 6 | all six forms give the same code |
| 0x164DB0 | 477 | 51 -> 51 | NONMATCHING | 6 | all six forms give the same code |
| 0x1664E0 | 435 | 42 -> 42 | NONMATCHING | 0 | diff read against the esc345/esc671/esc672 notes only; nothing new, no build spent |
| 0x23DE0 | 928 | 42 -> 42 | NONMATCHING | 8 | EAX/ECX/EDX names from phase 1's PlayEffect set-up on; xmmclobber clean |
| 0x25CC0 | 632 | 35 -> 35 | NONMATCHING | 8 | all eight local combinations give the same code; xmmclobber clean |

Every NONMATCHING function has an `f9a` note above its definition listing the forms and scores.

## What worked

**0x1A9170 CB3TrafficVehicle::DoTrafficBehaviour.** The only real rows were in the first loop: the game loads
row3 before the racer position, subtracts into XMM2 and copies the difference for the multiply. The chained
temporary `Vec4Sub(a, b).Dot(c)` does not give that; a declared-then-assigned local does (as esc369 found for
0x1A9360 in the same TU). The loop-head padding difference (`jmp; lea esp,[esp]; nop`) went with it, so it was a
consequence of the code size, not a separate problem. `rel` declared outside the loop and a named `float ahead`
also match; `row[2].Dot(rel)` stays at 38 and a `float *` walk gives 14.

**0x19E430 CTraffic::NearestNeighbour.** Pure register homes (game i=ESI, prev=EBX, ahead=EDI, entries=ECX,
count=EDX). Eight caller-side forms did nothing. A TU-local copy of `CDistancePath::DistanceAt` showed the
inlinee's form decides it: `int i` declared ahead of count/entries gave 41, and writing the clamp as one selection
instead of `if (i > count) i = count;` gave MATCH. Both forms emit the same `cmp; cmovg`; the difference is that
`i` is defined once. The header form is still right elsewhere: QueueCars 0x19E860 in the same TU goes 7 -> 199
with the selection form, so the game has two source forms and the header is unchanged.

**0x19E860 CTrafficLights::QueueCars (47 -> 7).** Three steps, each measured: the lane byte read twice instead
of through a `last` local (35; the loop test and the 1-byte jump shift went with it), the lane base in an `int`
local (19), the table through a second pointer local (7). Left: the game adds the index in place and keeps the
table in ESI, ours forms the index in ESI with `lea`. About 45 further forms did not move it (listed in the note).
Caveat: `unsigned char *lane = laneCars;` is a copy of the function-level local. It is worth 12 points and the
same score comes from declaring it at the loop top; reading `g_laneCars` there instead costs 7-12. If the alias
is not wanted in a NONMATCHING function, dropping that one line leaves 19.

## Proposed rules

- (f9a) A clamp written as one selection (`int i = (w > n) ? n : w;`) and as a reassignment (`i = w; if (i > n)
  i = n;`) emit the same `cmp; cmovg`, but the single definition changes the register homes of everything around
  it. 0x19E430 50 -> MATCH with the selection in a TU-local copy of DistanceAt; 0x19E860 7 -> 199 the other way.
  When a header inline is right in one caller and gives pure home swaps in another, try the other clamp form in a
  TU-local `static __forceinline` copy.
- (f9a) `Vec4Sub(a, b).Dot(c)` as a chained temporary against `CVec4 rel; rel = Vec4Sub(a, b); rel.Dot(c)`: the
  second loads b first and copies the difference before the multiply (0x1A9170 38 -> MATCH, after 0x1A9360 in
  esc369). No effect where the difference is already a named local (0x164DB0, three forms, same code).
- (f9a) A table byte the game tests and then uses: read it twice in source rather than through a local, and put
  the index base in an int local (0x19E860 47 -> 35 -> 19).
- (f9a) Triage: when a first set of 6-8 local/temporary variants all give identical code (0x25CC0, 0x19B1E0,
  0x164DB0), locals are forwarded and that function is not movable that way; stop and look for a helper's form.

## Helper call changes (ltcgfull was not run)

- **0x19E430** no longer expands `CDistancePath::DistanceAt` (4 expansions removed); it expands the new TU-local
  `static __forceinline ClampedDistanceAt` (world_013.cpp) 4 times. No out-of-line call is added or removed in
  the harness build. DistanceAt keeps its other callers (QueueCars in the same TU, and others).
- **0x1A9170**: same helpers, same number of calls (`Vec4Sub`, `CVec4::Dot`), only the temporary is named.
- **0x19E860**: no helper change.

Please run ltcgfull once for these two TUs' functions before landing, as (f2) asks for any helper change.

## Merge items

- `include/world/distancetable.h`: no change wanted. A comment on `DistanceAt` pointing at world_013.cpp's
  `ClampedDistanceAt` would stop someone unifying the two forms.
- Lead for other DistanceAt callers that are NONMATCHING with pure home swaps: try the selection form there.
- docs/RULES.md: the four (f9a) lines above.
- config/symbols.csv: no new addresses.

## Files changed

- src/traffic/traffic_005.cpp (0x1A9170 body + note)
- src/world/world_013.cpp (ClampedDistanceAt, 0x19E430 body + note, 0x19E860 body + note)
- src/world/trafficmodels.cpp, src/world/world_006.cpp, src/race/race_001.cpp, src/gamemodes/gamemodes_003.cpp,
  src/gamemodes/gamemodes_007.cpp (notes only)
- docs/research/batches/f9a.md

No harness, header, tool or config file was touched. No behaviour change.

## Follow-ups

- 0x19E860 (7): the last three rows are which of index/table gets ESI; the table wants to be the longer-lived
  value. Not tried: a helper that takes the table pointer as a parameter.
- 0x1A1000 (28): arms 1 and 2 keep the percentage live after the multiply (`movss xmm1,[m_24]; mulss xmm1,xmm0`)
  while arm 3 folds the memory operand. The caller passes pointers into the same car, so a shared tail or an
  inlined helper that still uses `p` after the store is the likely shape.
- 0x23DE0 (42) and 0x1664E0 (42) share a symptom: the game reuses the register of a dead pointer for the next
  value (`movsx eax,[eax+0x19BC]`) where ours takes a fresh one, and everything after rotates.
- 0x19B1E0 (54): ours merges the looping arm's tail into the pingpong `direction == -1` tail by exchanging two
  registers; the game keeps both copies. No source form tried here or in esc666 prevents it.
- variants.py cost 1-3 minutes per variant on trafficmodels and race_001 although `progress.py <tu>.cpp` rebuilds
  those TUs in 4-6 s; for those two TUs editing src and running progress.py is far quicker.
