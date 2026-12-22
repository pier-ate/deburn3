Batch h4e: physics and score, fourth pass
=========================================
2 new MATCH, 3 improved, 0 lost (tuscore.py --cmp against the state before the batch, after progress.py --force on the
three TUs, no DRIFT). Harness evidence only.

va       | size | status              | attempts | note
0x1994D0 |      | MATCH (was 116)     | ~65 | CAwardTracker::Credit
0x128A20 |      | MATCH (was 26)      | ~40 | CPartFx::NearestParts
0x1073E0 |      | NONMATCHING 72 -> 7 | ~70 | MATCH in a scratch copy with the merge item below
0x10A490 |      | NONMATCHING 133 -> 25 | ~800 (hill climb) | Func_10A490; left: r / tmp hold each other's slots, two movaps copies at ca + cb
0x1935F0 |      | NONMATCHING 341 -> 226 | ~45 | ScoreUpdate
0x194A80 |      | NONMATCHING 8       | ~180 | no change (7 only with a meaningless pointer alias: not applied)
0x128D40 |      | NONMATCHING 33      | 9 | no change, every form 33
0x130C80 |      | NONMATCHING 80      | ~260 | no change; a hill climb over operand orders gives 75 (build/agent_h4e/e4.best), not applied
0x192EA0 |      | NONMATCHING 43      | 1 | 42 without CONV_STACK(idx) in KeyFind (harness/score/score.keys.cpp:25), not applied
0x195DD0 |      | not attempted       | 0 | 707; budget spent
Other low scorers (0x197040, 0x198E60, 0x1959A0, 0x1987A0, 0x12C860, 0x12CEF0, 0x12FEE0, 0x109560): not attempted.
(0x12C860 was only seen as a side effect: a position array in a shared helper takes it 10 -> 69.)

New rules
---------
1. Where the game calls Min / Max out of line, call them directly. A `static __forceinline` wrapper round the call
   (ScMin / ScMax) adds an argument temp, which takes a scratch-register turn and rotates EAX / ECX / EDX from the first
   call on: 0x1994D0 87 -> 10 (Min) -> 0 (Max). Same cause as the MvpMaxOutOfLine note at 0x194EE0 / 0x196BE0. The
   function must not need the wrapper's inline_depth(0); here plain Min / Max stay out of line by themselves.
2. A member read again into the second pointer local, instead of a copy of the first local, stops VC sharing a byte load
   between a switch and a later compare (0x1994D0 116 -> 87).
3. A small local array of scalars shares a stack slot with 16-byte aggregates; plain scalars never do. A scalar pair in
   a vector's slot = `int x[2]` / `float y[2]` (0x128A20 26 -> 4).
4. NormaliseLength's inline body stores the length before the division (0x128A20 4 -> 0).
5. Matrices that share one slot must each live in their own disjoint block; a function-scope one never shares
   (0x10A490 133 -> 99). The remaining 74 rows were pure statement order: a hill climb over the orders of the two
   crosses found 25 in 370 builds.
6. CONV_STACK on an out pointer in a harness copy of a callee makes the caller's vector escape (0x1073E0 72 -> 43).
7. A late push at a call = parameter order (TriangleBoxTest, 9 -> 2). Accumulators cleared before the object's flag
   fields give `xor r,r` before a leading byte store (2 -> 0). `touch = n * k; touch += pos; sum += touch;`.
8. A `goto` to a shared "not started" arm puts that arm first; the same test as one `(A) || (B)` with the arm as its
   else puts it last, as the game does (0x1935F0 341 -> 282). A value derived from a global is computed at each use when
   the game re-reads the global (282 -> 239, `n / 4 + 1`).

Merge items (headers / files I do not own)
------------------------------------------
A. TriangleBoxTest's parameters are (box, c, b, a, out):
     bool TriangleBoxTest(const CAabb *box, const CVec4 *c, const CVec4 *b, const CVec4 *a, CVec4 *out)
   Change include/cg1/math_001.h:150 and src/cg1/math/math_001.cpp: definition (line 753) and its calls,
     1035 (bx, &c, &b, &a, &normal), 1056 (bx, &c2, &b2, &d, &normal), 1556 ((const CAabb *)sphere, &hit.a, &hit.b, &hit.c, &n);
   the copy in harness/vehicle/C_vt_003B1108.tbt.cpp; and the call in Func_1073E0 (src/vehicle/C_vt_003B1108.cpp),
     TriangleBoxTest((const CAabb *) & pos, &list->tris[i].row[0], &list->tris[i].row[1], &list->tris[i].row[2], &n)
   Result in a scratch copy: 0x1073E0 7 -> MATCH; math_001: 0x1B1050 stays 0, no function of that TU moves.
   All callers must change together (same types: a missed call compiles and swaps two corners).

Leads for other files
---------------------
- Rule 1: GmMin / GmMax (src/gamemodes/gamemodes_007.cpp:1677) and MinOutOfLine (src/vehicle/vehicle_005.cpp:148) are
  the same kind of wrapper; try direct calls in their NONMATCHING users.
- Rule 5: surfaces.cpp Func_10F8D0 (22) has the same two-cross tail as 0x10A490; try the applied order
  (wa1 = shuffle(wa, C9), ra1 = shuffle(ra, D2) before the second body's cross, then wa2, ra2, ca).

Behaviour bugs
--------------
None found. Note for 0x1935F0: a form with the +0x260 store after the inlined Post scored lower at first but would also
store when the award is refused; the game stores it only with the award (0x194058, skipped by the jne at 0x194006). The
applied form keeps it inside.

config/symbols.csv rows: none. Split corrections: none.

Files changed
-------------
src/physics/physics_002.cpp
src/score/score.cpp
src/vehicle/C_vt_003B1108.cpp
harness/vehicle/C_vt_003B1108.tbt.cpp
build/reports/h4e.txt
Scratch: build/agent_h4e/ (v.py variant runner, hc.py hill climber).
