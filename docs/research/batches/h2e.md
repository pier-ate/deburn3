Batch h2e (physics_002, score, vehicle_001, C_vt_003B1108)
Result: 1 MATCH, 3 improved, 2 tried without gain, 8 not attempted; 0 lost, 0 worse.
physics_002 45/58 (was 44), vehicle_001 17/19, C_vt_003B1108 27/31, score.cpp untouched.

va | size | status (old -> new score) | attempts | note
0x12A8B0 | 0x34e | MATCH (205 -> 0) | ~60 | rewritten at normal inline depth with typed SCarDamage / SCarPartModel arrays; driver escapes g_frameTime
0x12A210 | 0x68f | NONMATCHING (284 -> 6) | ~75 + permuter 240 s | same rewrite; both triangle solves are one inline helper with out pointers; left: XMM2/XMM3 at the last sum
0x130C80 | - | NONMATCHING (175 -> 80) | ~75 + permuter 170 s | see rules 9 and 10. The permuter reaches 32, but only with three meaningless aliases that work together only (second pointer for e2, one for verts, index 3 in a local): NOT applied
0x104E20 | 0x30f | NONMATCHING (167 -> 6) | ~95 + permuter 140 s | see rules 11 and 12; left: case 3 stores m_dur before m_on
0x12E4D0 | - | NONMATCHING (248, no change) | 18 | frame 0x124 vs our 0x114; facts in the annotation
0x10A490 | - | NONMATCHING (133, no change) | ~45 | one shared CMat3 gives the game's frame and r / tmp slots but scores 190 (175 with the crosses last); a block form scores 132, not kept; facts in the annotation
0x128D40 | - | not-attempted (33) | 0 | only read: ESI/EDI + XMM0/XMM1 rotation, long history
0x12EBA0 | - | not-attempted (208) | 0 | budget
0x12CEF0, 0x128A20, 0x192EA0, 0x1987A0, 0x194A80, 0x1073E0 | - | not-attempted | 0 | budget; scores as h1e left them (8, 26, 43, 31, 152, 72)

New rules (scores are harness scores of the named function)
1. Byte-offset drafts under a function-wide inline_depth(0) rewritten at normal depth with indexed canonical arrays
   (`((SCarDamage *)m_pose)->partPairB[i * 2 + k]`) give the game's strength-reduced walks and address forms; only the one
   out-of-line helper goes into an inline_depth(0) wrapper. 0x12A8B0, 0x12A210. 0x12AD60 PlayEffect (310) is a candidate.
2. Escape a global that is written every frame (g_frameTime) in the driver: the game reloads it per loop pass (0x12A8B0 136 -> 81).
3. A repeated computation with two results is an inline helper with out pointers: it keeps the products at their definition
   and gives the game's frame and slots (0x12A210 239 -> 141).
4. Difference of two by-value matrix rows: copy the right operand (`Vec4Sub(row(b), CopyVec(row(a)))`) for two return slots
   plus the memory subps (0x12A8B0 46 -> 2).
5. Load order of two call results: take their addresses in separate statements, then subtract (0x12A8B0 2 -> 0; guarded by
   `#if defined(_M_IX86)` with a portable #else).
6. `CVec4 end; end = ...;` (declared, then assigned) is a different local from `CVec4 end = ...;` (0x12A210 28 -> 6;
   0x130C80 front / rear 117 -> 84: it swaps the helper temporary's slot with the local's).
7. An accessor inline that takes the object instead of a cast macro changes register homes (0x12A8B0 0 -> 176).
8. A splat factor in its own float before _mm_load1_ps (0x12A8B0 136 -> 104).
9. A division the game does late although its denominator is computed early: pass the denominator to an inline that
   multiplies by `1.0f / dz` (0x130C80 175 -> 164); `inv` before the calls divides at once.
10. `mov edx, ecx` before two member reads, with ECX still live: those reads go through the member pointer again
   (`m_state->`) while the others use the local (`c->`). Only that mix works: 105 against 145-218 for the other 15 mixes with
   a box local or without (0x130C80).
11. A switch whose cases set two locals for a shared store tail can be one inline call per case with constants: the compiler
   merges the tails itself, and the case whose constant is already in a register keeps its own copy (0x104E20 156 -> 61;
   the slot and `car` registers follow). It also removes the goto past the tail that esc635 needed.
12. A byte store sinking behind later float stores of the same object: write the store after it through a named pointer
   (`float *timer = &e->m_timer; e->m_on = 1; *timer = hold;`), 0x104E20 23 -> 6. The order of the plain stores does not matter.
13. Two store triples with the same shape (0x104E20's early return and tail) are one inline with a float parameter: the
   value is loaded before the first store (167 -> 163; plain locals and chained assignments did not reach the full tail).
14. `K * (a * b)` instead of `a * b * K` for an x87 product moves the multiplication by K behind the integer work (36 -> 23).

Behaviour: no bug found in the functions changed. 0x104E20's out-of-range flagB still starts no ease, now without a goto.

Merge item done: include/physics/cardamage.h SCarPartFx +0x008 is `CgsID m_owner` (was `int m_008[2]`), with core/defs.h
included; both users are in physics_002.cpp. Rebuilt all 15 src TUs that include it, directly or through partfx.h, corona.h
or carphyscallees.h: 0 score changes outside physics_002.

Merge items open: none.
symbols.csv rows: none.
Split corrections: none.

Files changed
src/physics/physics_002.cpp
src/vehicle/vehicle_001.cpp
src/vehicle/C_vt_003B1108.cpp (annotation only)
include/physics/cardamage.h
harness/physics/physics_002.drv.cpp
