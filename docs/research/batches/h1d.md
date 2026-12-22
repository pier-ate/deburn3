h1d (Opus): traffic. 5 new MATCH, 3 assigned functions improved, 0 lost.
Scores from tools/tuscore.py --cmp against the baselines saved before the first edit (build/agent_h1d/*.base.json).
Harness MATCH = per-function evidence only.
TU totals at score 0: trafficmodels 51 -> 54 of 66, C_vt_003B1188 20 -> 22 of 28, traffic_001 10 of 13, traffic_003 5 of 8.

va       | status                        | forms | note
0x1A5910 | MATCH (106 -> 0)              | ~60   | CRoadNode::StepLink; rules 1-4
0x1A28B0 | MATCH (113 -> 0)              | ~60   | UpdateTrafficSections; rules 5-8
0x1A6680 | MATCH (131 -> 0)              | 33    | CRoadNode::PickOffset; rule 10
0x122270 | MATCH (148 -> 0)              | ~130  | PartIntegrate; rules 11, 13, 14
0x125490 | MATCH (229 -> 0)              | ~90   | CCarView::Func_125490; rules 11, 12
0x1A3470 | NONMATCHING 97 -> 52          | ~150  | StepLaneSpan; rule 9. Left: node EBX vs EDI and point index swapped, `end = hi` placement. Permuter candidate
0x1A0750 | NONMATCHING 93 -> 83          | ~160  | CTrafficRoute::FindLink; loop body matches. Left: cur EAX -> EBP copy and keep loaded into AL after _ftol2
0x120F30 | NONMATCHING 89 -> 83          | few   | PoolCarUpdate; calls CVehicle::CrashStep (h1c). Left: stack slots
0x1A8640 | NONMATCHING 103, unchanged    | 14    | UpdateTrailerPosition; m pointer reloads; forms in the annotation
0x107950 | NONMATCHING 65, unchanged     | 13    | BoxContactTriangles; zero kept in EAX at the loop head; forms in the annotation
0x121560 | NONMATCHING 38, not attempted | 0     | read only; about 50 forms logged by f16a-f29a
0x1A3AE0 | NONMATCHING 44, not attempted | 0     | read only; 60+ forms logged earlier
0x1A7910 | NONMATCHING 171, not attempted| 0     |
0x1A20F0 | NONMATCHING 192, not attempted| 0     |
0x19FFA0 | NONMATCHING 239, not attempted| 0     | try rule 11 first: its left-over diff is scalar slots
0x1A6B40 | NONMATCHING 15, not attempted | 0     | low priority
Side effect: 0x126520 497 -> 496.

## New rules
1. Same constant stored in every arm of an if/else chain: write it once after the chain (VC tail-duplicates it into the
   arms); written per arm, ours hoists it above the first test. 0x1A5910 (95 / 168 -> 41).
2. An open-coded block can be an existing member expanded: the pos / path / edge-bit block of StepLink is CRoadNode::CanUse
   0x1A6610, here a TU-local `static __forceinline` copy taking `int point`, called with an `unsigned short` local
   (0x1A5910 39 -> 0; `int` local 39; plain `inline` stays a call, 182).
3. A bool helper as one expression, `return (bits & mask) != 0;`, gives `setne al; test al,al` when inlined
   (if / return true / false: 40 in the same function).
4. Ring push: update tail before count (39 vs 85 count-first).
5. A copy of the outer index declared inside the inner loop body (`int racerIndex = r;`) keeps that access indexed while
   the accesses through r stay strength-reduced. 0x1A28B0 37 -> 0 (declared outside the inner loop: 73).
6. Re-read the member instead of a local when the game does arithmetic VC could fold:
   `if (m_section[r] == 1) prev = m_section[r] - 1;` keeps `dec cl`. 0x1A28B0 88 -> 78.
7. CONV_EXPOSE on a counter only after checking in the game which value the slot holds: exposing j 78 -> 37; f43l's
   CONV_EXPOSE(key) in the same function was wrong ([esp+0x28] is the racer pointer) and is removed.
8. Plain indexed outer loop and `while (m[r] > 0) { ..; m[r]--; }` beat hand-written pointer walks: 0x1A28B0 113 -> 84.
9. Bound clamp in the loop body: `if (next) { int stop = ..; end = (stop <= hi) ? stop : hi; }`, carried `start` assigned
   before the next find: every slot right, 0x1A3470 97 -> 52 (`if (next && stop <= hi) end = stop`: 216).
10. A test that sends control to a shared statement in the middle of the code is its own `else if` repeating the statement:
    `if (a || b || c) *pos = t; else if (rnd * r <= t) *pos = t; else ..`. One OR chain puts the store after the else body.
    0x1A6680 131 -> 4. Then `!(s <= 0.0f)` for the game's `comiss 0,s; jae` (4 -> 0; `s > 0.0f` and `0.0f < s` both 4).
11. Splat factors stored to separate slots before the products (extends h1b rule 3): copy them to float locals, in the
    game's store order, and multiply with `_mm_mul_ps(v, _mm_load1_ps(&f))` written out. Float locals passed to
    CVec4::operator*(float) or a by-ref inline helper do not do it. The locals' scope matters: one block per result vector.
    0x122270 148 -> 53; 0x125490 229 -> 48, whereas all factors at function scope gave 232 to 343 there.
12. A frame larger by whole 16-byte slots with a gap around one used slot: the vectors are elements of one local array.
    0x125490: six corners in `CVec4 corner[6]`, 44 -> 0 (the game's frame 0x8c, ours was 0x3c).
13. The game reloads a vector right after storing it: access the field through the object each time, not through a
    `CVec4 &` local. 0x122270 46 -> 29. Naming x + y before Vec4Add(xy, z) then fixed the sum's registers (29 -> 4).
14. The game repeats `lea eax,[slot]` for a second out-pointer call: each result is a block-scoped local; they share the slot.
    0x122270 4 -> 0.
15. h1c's member instead of a dummy-EDX __fastcall confirmed: 0x120F30 89 -> 83.

## Behaviour bugs
None found.

## Merge items
- The forwarder Mvp_CrashParts_123000 in src/vehicle/playercarrumble.cpp:4758 is now the only mention of that name in
  src/, harness/ and include/ (grep): its owner can delete it.
- NodeCanUse (trafficmodels.cpp) is a TU-local copy of CRoadNode::CanUse 0x1A6610: keep the two in step.
- Next ltcgfull run: check 0x1A5910 (NodeCanUse), 0x120F30 (CrashStep), 0x122270 and 0x125490.
- Rules 11 and 12 are worth a cheap sweep: NONMATCHING vector functions whose game frame is 0x10 or more larger than ours.

## Split corrections / symbols.csv rows
None.

## Files changed
src/world/trafficmodels.cpp
src/traffic/C_vt_003B1188.cpp
src/traffic/traffic_001.cpp
src/traffic/traffic_003.cpp   (annotation only)
harness/traffic/traffic_001.tow.cpp   (stand-in is now CVehicle::CrashStep)
build/reports/h1d.txt
Scratch: build/agent_h1d/ (v.py = variant runner, *.py = specs)
