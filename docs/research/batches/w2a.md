# w2a: render/C_vt_003AB368, render/render_006, render/radialblur, render/render_007

Result: 0 new MATCH (harness 3445 -> 3445, 0 lost). One function improved (0x365d0 AddPoint 144 -> 120) and one
convention root cause found and fixed in source. Everything else got a fair try with no gain. ~95 tool calls.

## Functions

| va | size | before -> after | status | note |
|---|---|---|---|---|
| 0x365d0 CTrail::AddPoint | 486 | 144 -> 120 | NONMATCHING (improved) | see "What worked" |
| 0x4d310 MessagesUpdate | 1261 | 16 -> 16 | NONMATCHING | base/low declared/assigned in 5 other orders (104-129 or 25); the spill-slot swap (game base=[esp+0x14], low=[esp+0x10]) is not source-order driven |
| 0x17f7e0 CoronaFxDraw | 802 | 16 -> 16 | NONMATCHING | `dir` at function scope 16; named `neg` temp 16; namesearch.py (dir,col,neg) INSENSITIVE (19 builds all 16) |
| 0x32dc0 SetupFlareA | 880 | 20 -> 20 | NONMATCHING | permuter 300 s (6 jobs, ~1200 iters) found nothing below 20 |
| 0x31ab0 DrawPart | 860 | 21 -> 21 | NONMATCHING | permuter 360 s found nothing below 21 |
| 0x35a80 CStreak::Update | 370 | 23 -> 23 | NONMATCHING | all 6 declaration orders of limit/d/max, float*-stores into max, float[4] max (align16, cast/_mm_load_ps/memcpy), a `max.x = max.w` dead use, `CVec4 *lp = &limit`: 23 or worse. One variable for max and d: right instructions but 27 (see below) |
| 0x315c0 SetBlurGeometry | 203 | 54 -> 54 | NONMATCHING | CVec4 `*=` (223), `row * scale` (56), named temp (57), q-locals (54): no change |
| 0x36250 CTrailPool::Init | 353 | 55 -> 55 | NONMATCHING | groups[3] store placement (A/B/C orders) 78 |
| 0x4bfc0, 0x2ef90, others | | not attempted | not-attempted | long notes, many recorded attempts; budget went to the above |

## What worked (0x365d0)

1. Convention. The note said big = ECX / height = XMM4 here against AL / XMM5 in the game. The GPR half is a source-form
   effect: a pool pointer built as `CTrailPool *pool = pools; if (big) pool++;` makes `this` + offset an in-place add on a
   register and big stays in EAX (conv line now `DIFF(xmm)` only). Forms tested (conv of big): `if (big) pool = &pools[1];
   else pool = &pools[0];` ECX (the old one); `char *p = (char *)this; if (big) p += 0x94; else p += 0x40` ECX;
   `(char *)this + (big ? 0x94 : 0x40)` EAX (142); `&pools[big ? 1 : 0]` and `pools + (big ? 1 : 0)` ECX (156);
   `&pools[big]` EAX (176); `(char *)this + 0x40; if (big) += 0x54` EAX (142); `this` as pool then +0x94/+0x40 per arm ECX
   (144). With `this` unpinned (no CONV_STACK_THIS) big stays ECX, so the pins are not the cause.
2. Body. Permuter (300 s, 142 -> 120) found: in the bounce branch store `pos.z` after loading `vel.y`, split `pos.w` into
   `pos.w = (py - height) - bounce * t; pos.w -= t * (t * (def->gravity * 0.5f));`, store `vel.x` after `vel.y`, and the
   chained `ring->lastTime = group->time[slot] = time;` (both branches). Behaviour is the same (the second statement
   re-reads the stored float; all SSE). Kept in src/render/render_007.cpp.
3. Left (120): height XMM4 vs game XMM5; the game keeps the pool in EBX and promotes `pos` to EBP at entry (`mov ebp,[esp+0x10]`,
   first use `pos.z` much later), ours keeps pool in EBP and promotes `vel` to EBX; the game's arms are `add ebx,0x94` /
   `add ebx,0x40` against ours `add ebp,0x40` / `add ebp,0x54` (the form that gives EAX is the 0x40-then-0x54 one); game shares
   the vel.x store and the time stores between the bounce and plain branches (tail), ours duplicates the stores (a goto tail
   variant: 126 insns vs 130 but score 158).

## Findings without a fix

- 0x35a80: the game's slot map is limit=[esp+0x20] and {max, minps temps, d}=[esp+0x30]; ours coalesces max with limit and puts
  {d, temps} at 0x30. All declaration orders give the same. The one-variable form (`d` carries the max constants, then `limit = d`,
  then `d = dir`) reproduces every instruction but the temps then take a third slot (frame 0x44 vs 0x34, score 27). So the game has
  max and limit overlapping while d/temps/max share one slot: not reachable by declaration order or by named copies.
- 0x315c0: game loads all four rows into XMM0-3 before the scale load and multiplies rows 3,2,1,0; every source form tried
  forward-substitutes the single-use loads (the note's class), including CVec4::operator*= and operator*.
- 0x17f7e0: temp (game 0x40) and `dir` (0x50, shared with the quads' `col`) swapped vs ours; namesearch says names/orders do not move it.
- 0x4d310: stack homes of base/low swapped (game base [esp+0x14], low [esp+0x10]); the four reloads after Play follow from it.
  Tried: low assigned before base (104), low from the full expression (129), rate declared last (25), base copied from low (129).

## New rule (for ltcg-matching.md / RULES.md, one line)

(w2a) A member whose game convention has the first non-`this` param in EAX but ours puts it in ECX (this on the stack): build the
pointer derived from `this` as an in-place add: `CTrailPool *pool = pools; if (big) pool++;` instead of `if (big) pool = &pools[1]; else
pool = &pools[0];` (CTrail::AddPoint 0x365D0: big ECX -> EAX, the GPR half of the conv verdict agrees; 144 -> 142 alone, 120 with the
store reorder). Evidence: render_007.cpp 0x365D0, variants in this report.

## Merge items

None (no shared header or stand-in touched). Possible follow-up for a header owner: none.

## Files changed

- src/render/render_007.cpp (CTrail::AddPoint body and its note; 0x35a80 touched and reverted to the original text)
- src/render/render_006.cpp and src/render/C_vt_003AB368.cpp: edited during tests and reverted to the original text.

## Follow-ups

- 0x365d0: try promoting `pos` (an early read of pos, e.g. the pos.x integer load before the first branch) and the shared vel.x/time tail
  to get pool=EBX/pos=EBP; run the permuter again from the 120 base for longer.
- tools/variants.py is the fastest loop here (3 s per variant); tools/namesearch.py reports INSENSITIVE quickly for slot-swap cases.

## Proposed config/symbols.csv rows

None.
