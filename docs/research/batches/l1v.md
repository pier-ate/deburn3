l1v (Opus): vehicles and physics
STATUS: complete. 2 new MATCH, 2 improved, 0 lost; 15 of 28 targets worked on. Final link (relink of i12): 3988 -> 3990, lost 0.

va | status | before -> now | builds | note
0x12CEF0 | MATCH | 8 -> 0 | ~43 | `const int &part = n;` for the pose index gives the game's base / index order. Contains the MATCH_VOLATILE read of m_model->ent[n].b.y that was there before (kept: the function matches)
0x104E20 | MATCH | 6 -> 0 | 10 | switch case 3 stores m_on before m_dur: its own helper StartSlotEaseOnFirst
0x18F060 | NONMATCHING | 428 -> 389 | ~55 (over 40, falling) | the game's frame 0x1B4; invWindow reused as text scale, pivot reused as rectangle size and 16-aligned; TransformPoint called directly under inline_depth(0)
0x12B390 | NONMATCHING | 372 -> 337 | ~85 (over 40, falling) | scaled axes as vectors of their own, a sum of its own in the wheel loop, wt set after j. 243 (9 masked rows) with a volatile read of fx->damage: NOT kept (rule 9), form is in the note
0x115130 | NONMATCHING | 328 | ~20 | no better form; how the kick vectors are written changes nothing; the mgr register follows 0x111750 (game ESI, ours EDI)
0x123FD0 | NONMATCHING | 345 | 31 | `lp = nrm * p; sumN += lp` gives the game's dead store but 417 (cut-TU base 360); walked mount / impulse pointers 365-484; the i11 link scored 310
0x105BD0 | NONMATCHING | 51 | 33 | lead in the source note: a bool local for the != 1.0f test scores 53 but leaves 20 masked rows instead of 32
0x11ECF0 | NONMATCHING | 39 | 9 | GapShare as if / else, pointer or value forms 85-222, others 39-131
0x110420 | NONMATCHING | 39 | 11 | references for sec / row / counts: 39; int n 44; own countdown 51
0x12C860 | NONMATCHING | 10 | 21 | references for i or m_pose: 10-112
0x12A210 | NONMATCHING | 6 | 13 | references 6 (row reference 50), named copies 226-298
0x12FEE0 | NONMATCHING | 6 | 10 | references for i / damage / def in the partBase copy: all 6
0x130C80 | NONMATCHING | 22 | 9 | NearPts helpers, a local limit: 22; a reference to the limit 31 and costs 0x127340
0x18CBC0 | NONMATCHING | 2 | 21 | reference / sizeof / signed forms of the byte count: 2 or 161-292
0x18D790 | NONMATCHING | 27 | 8 | references 27 or 44
not worked on (13): 0x10AC20 0x118410 0x1084E0 (no new idea after k3p) 0x111750 0x10FCE0 0x112E70 0x11AEF0 0x131F60 0x12D640 0x11C7C0 0x11D460 0x11A810 0x18C510 (last two: diff and notes read only)
Three of the big ones were taken (0x18F060, 0x12B390, 0x115130) and 0x123FD0 in part. They were reworked block by block against the disassembly, not rewritten from nothing.

RULES
1. [base + index*n] with the two registers exchanged and nothing else wrong: read the index through a const reference local
   (`const int &part = n;`), not a copy. 0x12CEF0: reference 2 rows, `int part = n` 11-13, plain n 8; going back to n in the
   Vec4Cross lines gives 0. An accessor function taking the index by reference does not do it. ONE positive case only: the same
   idea did nothing useful in 0x12C860, 0x12FEE0, 0x18CBC0, 0x110420, so it is a cheap first try, not a law.
2. One switch case with another store order than its siblings: give that case its own helper, do not tune the shared one (0x104E20).
3. An accumulator per loop, not one shared by two loops (0x12B390, 305 -> 290 on top of the volatile lead; alone it is neutral, 337 / 337).
4. `{ CVec4 t = axis; t *= w; row += t; }` against `row + axis * w`: the first copies the axis and multiplies the copy
   (0x12B390, 287 -> 258 -> 249 on top of the lead).
5. Frame and slots both differ: look for one address-taken vector used twice (0x18F060: invWindow is later the text scale).
6. A CVec4 result read through EAX: call the function directly under inline_depth(0), no inline wrapper (0x18F060, 396 -> 389).

LEADS
- 0x12B390: something between TransformPoint(B, mp) and the MakeBasis / LookBasis arms makes the game read fx->damage twice. The
  natural form of that is worth ~95 points. After it: mp's slot (0x110, ours 0x60), `addss` direction in the wheel loop.
- 0x105BD0: see the note; the remaining rows are z in BL and the int 0/1.
- 0x18F060: `anchor.y = sy - bar - lineH * 0.9f` scores 431 but has the game's spill at 0x8C.

BEHAVIOUR: no difference found in the four changed functions (branchmap --slack 0: 0 rows; constset: 0; argroles: nothing crossed;
switchcheck: SAME in the three changed TUs).
UNSAFE FORMS (dead temporaries, uninitialised reads): none added.
MERGE ITEMS: none; no shared header and no harness file changed. No new symbols.csv rows.

CHECKS
progress --force: physics_002 52/58, vehicle_001 18/19, vehicle_012 3/4. cmpall over 378 functions: 344 -> 346 at 0, none lost or worse.
annbind clean; gate 0 errors, 0 warnings.
relink l1v_a on ltcgfull_i12 (one link used): gained 0x104E20, 0x12CEF0; lost 0. Only comments were edited after the link.

FILES CHANGED
src/physics/physics_002.cpp, src/vehicle/vehicle_001.cpp, src/vehicle/vehicle_012.cpp
