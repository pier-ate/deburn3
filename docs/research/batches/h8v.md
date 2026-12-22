h8v: vehicles and traffic, seventh pass (decomp-escalation, Opus)
==================================================================

Scores are tuscore.py harness scores, start -> end. No MATCH lost in any changed TU.

Sizes were not looked up (`-`); attempts are approximate build counts of this pass.
va | size | status | attempts | note
0x10F8D0 | -   | MATCH (22 -> 0)       | ~40 | ca / cb declared together, cb from the call, ca after it, Vec4Add(ca, cb); denominator in three statements, b first
0x11BC60 | -   | MATCH (17 -> 0)       | ~25 | CSurfaceId::SetType in each arm; the stream element written again after the section query
0x113960 | -   | NONMATCHING 81 -> 13  | ~60 | SlotAssign(work.contactNormal, -dir): only operator= under inline_depth(0). 0 with merge item 1
0x10E690 | -   | NONMATCHING 57 -> 2   | ~700 | tail mean in two statements (57 -> 17); oth->m_matrix read into a local before TransformPoint (17 -> 2). Left: result slot, frame 0x68 / 0x58
0x121560 | -   | NONMATCHING 38 -> 2   | ~400 | `float w = wheel; w *= (m_final * m_ratio[gear - 1]);`. The two rows left are the limit / w reload order f29a called a harness artifact
0x10A490 | -   | NONMATCHING 25 -> 6   | ~15000 | 0x10F8D0's form; left: r and tmp hold each other's stack slots only
0x116E30 | -   | NONMATCHING 96 -> 60  | ~20 | segment ends through an inlined SetEnd. Left: k's stack slot and what follows from it
0x1A7910 | -   | NONMATCHING 90 -> 76  | ~800 | axle position copied through a named reference
0x105BD0 | -   | NONMATCHING 75 -> 71  | ~700 | int form of the != 1.0f store through a re-read d; left: z / shared zero registers swapped, loop slots
0x113890 | -   | NONMATCHING 40        | ~900 | 33 with merge item 1
0x10DD20 | -   | NONMATCHING 193       | ~80 | 175 with merge item 2

Tried, unchanged (scores): 0x10B500 125 (declaration order alone gives 119-120: slot noise, not applied), 0x1084E0 314 (39 forms of
the row / centre / axis statements 330-402), 0x110420 45 (108 of 300 forms of the cue walk built), 0x111750 37, 0x110AF0 14, 0x18D790 27,
0x18C510 15, 0x11A810 18, 0x11F890 20, 0x117520 17, 0x11A8F0 6, 0x107950 65, 0x122500 11, 0x122830 18, 0x125100 13, 0x18FFB0 64,
0x118410 358 (23 forms of the matrix / quaternion block; an inlined helper returning the quaternion 354, not applied),
0x121B50 27 (21 with x / y inside the loop, not applied: it divides again on every pass with the volatile y).

0x125E20 141 (140 by inlining one local, noise, not applied), 0x10FCE0 212 (207 after a 622-build climb: a1 / a2 order and one len per
half, not applied).
Not reached: the one-step sweep (mut.py) for 0x11AEF0 (stopped part way), 0x10FCE0, 0x112E70, 0x10DD20, 0x1084E0; no new source forms were
tried for 0x115130, 0x111CD0, 0x10AC20, 0x126520, 0x117870, 0x11ECF0. mut.py is the first thing to run on these.

Coordinator's request (h8b): 0x11BE50 in playercarrumble.cpp: saveA / saveB are __m128 arrays with `.v` on the CVec4 side of the four
copies (no array-constructor call). The harness MATCH holds (0), nothing else in the TU changed.

Whole-program relinks: none run (memory limit in the brief). Expectations below are not verified.
  0x116E30: ltcgfull_h6 already had k's slot; its 37 other rows were the address computations this edit fixes.
  0x121560: a w41 whole-program link had the game's order for the two rows left (note f29a).

Rules
-----
1. A register rotation (EAX/ECX/EDX one step off from some call on) can come from a pointer member read inside a call argument.
   Read the pointer into a named local just before the call: `CMatrix *om = oth->m_matrix; rel = TransformPoint(m, om->row[3]);`
   (0x10E690 17 -> 2: ended the rotation to the end of the function; hoisting the row's address does the same).
2. `x = a * K + b * K` with one constant folds to one multiply. `p = a * K; p += b * K;` keeps the game's two (0x10E690 57 -> 17).
3. `float w = p; w *= (expr);` for `float w = p * expr;` can move XMM numbering far below the statement (0x121560 38 -> 2 in a clamp
   150 lines down, which no local form had moved). The parentheses matter: `w *= a * b` scored 10.
4. Reciprocal sum: `d = 1/b; d += 1/a; d += dot;` fixes the divss order when no expression order does (0x10F8D0 2 -> 0).
5. `CVec4 ca, cb;` declared together, cb assigned from a call, ca computed after it, then Vec4Add(ca, cb) gives two movaps copies
   (0x10F8D0 22 -> 2, 0x10A490 25 -> 6; in 0x10A490 the sum also has to be initialised outside the matrix block: 99 -> 6).
6. `x = -y` with both operators out of line: only operator= goes in the inline_depth(0) wrapper, the negation stays at the call
   (0x113960 81 -> 13: register copy instead of lea).
7. An argument set-up order no source form moves is the callee's parameter order (0x108EF0, 0x1084E0, 0x10D9E0 below).

Merge items
-----------
1. include/vehicle/vehiclesim.h (definitions in src/vehicle/C_vt_003B1108.cpp, callers there, in surfaces.cpp and in the drivers):
     python tools/reorderargs.py Func_108EF0 8 34560712     -> (b, m, c, p4, a, s1, pt, dir)
     python tools/reorderargs.py Func_1084E0 6 120345       -> (b, c, a, s1, pt, dir)
   Gains, proven in a scratch copy of surfaces: 0x113960 13 -> 0 (MATCH), 0x113890 40 -> 33. Losses: none in surfaces with both applied;
   none in C_vt_003B1108 with each applied alone (both together not built there; playercarrumble and other users not checked).
   Do not use 210345 for Func_1084E0: it loses 0x108EF0.
2. include/vehicle/crashprops.h, src/vehicle/crashprops.cpp, harness/vehicle/crashprops.drv.cpp:
     python tools/reorderargs.py Func_10D9E0 4 3021         -> (pt, box, quadrant, edge)
   Gain: 0x10DD20 193 -> 175. No other function of crashprops changes; no user outside it.

Negatives worth keeping
-----------------------
- Parameter order sweep of every callee (one at a time) of 0x10DD20, 0x112E70, 0x115130, 0x111CD0, 0x110420, 0x111750, 0x10FCE0, 0x110AF0
  and 0x113890, with the merge items as the base: no further gain. 0x118410's sweep was stopped part way, no gain until then.
- 0x10A490: 65 hand forms for the r / tmp slots (names, order, helpers, second temporaries, chained copies).
- 0x10E690: a const pointer to TransformPoint's result with separate vectors gives the shared slot, but above hi / lo (13).

Tools (scratch, build/agent_h8v/)
---------------------------------
- mut.py TU VA [--time S] [--pre SPEC:NAME]: one-step source edits of one function (hoist a sub-expression into a typed local, inline a
  local, split a declaration or a sum, swap operands, move a statement), greedy. Found 0x121560 and 0x1A7910 in 1-4 minutes each. Its edits
  are NOT behaviour-checked: it proposed reading delta.y before delta was recomputed in 0x1A7910 (71, rejected). Read every hit.
- sw.py TU VA,..: parameter order sweep over all callees of the given functions.

Behaviour bugs
--------------
None found. No symbols.csv rows.

Changed files
-------------
src/vehicle/surfaces.cpp
src/vehicle/crashprops.cpp
src/vehicle/C_vt_003B1108.cpp
src/vehicle/vehicle_001.cpp
src/vehicle/vehicle_007.cpp
src/vehicle/playercarrumble.cpp
src/traffic/traffic_001.cpp
src/traffic/traffic_003.cpp
