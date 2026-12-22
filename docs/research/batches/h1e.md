Batch h1e (physics_002, score, vehicle_001, C_vt_003B1108)
3 new harness MATCHes, 4 other functions improved, 0 MATCH lost (tuscore.py --cmp against the baselines taken at the start).

va | size | status (old -> new score) | attempts | note
0x195490 | 0x503 | MATCH (22 -> 0) | 8 | delay tunable g_score3F73D8 read as MATCH_VOLATILE in `K + left` (rule M5)
0x105340 | 0x756 | MATCH (120 -> 0) | ~250 (scripted grids) + permuter lead | inlined progress members through the +0xC8 back pointer, pedal arms written out, sign union MATCH_VOLATILE, five redundant parentheses (rule 1)
0x12FA40 | 0x497 | MATCH (35 -> 0) | 21 | the owner id is one 64-bit store after the car store
0x12CEF0 | 0x390 | NONMATCHING (111 -> 8) | ~70 + permuter 420 s | `d * ratio` in a local before the ratio test; model y read before the call in the else arm (MATCH_VOLATILE); left: 8 SIB base/index swaps [pose + n*64]
0x128A20 | 0x202 | NONMATCHING (70 -> 26) | 35 + permuter 200 s (25, not applied) | *nearB re-read (MATCH_VOLATILE), Vec4Sub(*pos, p).Dot(dir) without locals; left: stack slots only
0x192EA0 | 0x74e | NONMATCHING (97 -> 43) | ~20 | InitScoreEvt's +0x13 byte stored after the vtable store, 0x5B9 flags as a 6-byte loop, no `grid` local; left: racer in EAX at the start (game ESI), node/idx slot
0x1987A0 | 0x1f7 | NONMATCHING (37 -> 31) | 30 + permuter | flash tests are `A && B / else if (C && D)`, not nested ifs
0x194A80 | - | NONMATCHING (152, unchanged) | 4 | note only
0x1073E0 | - | NONMATCHING (72, unchanged) | 21 | note only
0x104E20 | - | NONMATCHING (167) | 0 | not-attempted (diff read: car EBX vs ESI, slot EDX vs EBX)
0x10A490 | - | NONMATCHING (133) | 0 | not-attempted (diff read: one slot for d/t/w needs tmp ranked above r)
0x128D40 | - | NONMATCHING (33) | 0 | not-attempted (diff read: part/this home swap only)
0x130C80, 0x12A8B0, 0x12EBA0, 0x12E4D0 | - | NONMATCHING (175, 205, 208, 248) | 0 | not-attempted (budget)

New rules
1. Redundant parentheses are not neutral: they change VC's internal numbering and so decide which memory operand of a
   commutative float sum is loaded first, anywhere in the function. 0x105340 with the same statements scores 0, 2, 13, 55
   or 60 depending only on which of 9 arithmetic / compare sub-expressions are parenthesised (80 subsets: 10 reach 0,
   build/agent_h1e/mk_a17.py). When the only rows left are swapped `movss [a]; addss [b]` pairs, run a grid over
   parenthesis subsets first. It did NOT move SIB base/index order (0x12CEF0) or register homes.
2. Two dword stores of a 64-bit id's halves vs one `*(CgsID *)p = id`: the single store delays the load of the next
   stored parameter and moves every later EAX/ECX/EDX temp (0x12FA40 35 -> 0). Its place in the run matters (6-38).
3. A conditional store whose product the game computes before the `jbe`: compute it into a local before the test
   (`CVec4 axis = d * ratio; if (ratio > k) row = axis;`, 0x12CEF0 111 -> 56); it also fixed an XMM3/XMM4 swap.
4. A load the game keeps in an XMM register across a call while ours sinks it below the call: only a MATCH_VOLATILE
   read in that arm holds it (0x12CEF0 56 -> 8). The same read stops a store being forwarded to a later load (0x128A20).
5. An operand register the game multiplies in place (`mulps xmm3,xmm0`, no copy) = the difference is a temporary:
   `Vec4Sub(*pos, pb).Dot(dir)`, not a named CVec4 (0x128A20 44 -> 26).
6. Reading a member through another access path (progress back pointer p->m_C8 for r->m_1198) stops VC hoisting a load
   common to two arms above the branch; arms written out with if/else instead of gotos to shared tails give the game's
   block layout (0x105340 120 -> 71).
7. Rule M5 (volatile tunable) also unshares a value that was just compared (0x195490).
8. Nested if vs `&&` / else-if differs when the failed inner test falls into the next pair (0x1987A0).

Every MATCH_VOLATILE added has a comment with the forms tried: 0x195490, 0x105340 (sign union), 0x12CEF0, 0x128A20.

Behaviour bugs: none found. Split corrections: none. symbols.csv rows: none.

Merge items
- include/physics/cardamage.h +0x008 `int m_008[2]` is the piece owner's CgsID (0x12FA40): declaring it `CgsID m_owner`
  would remove the cast; the two zero stores in physics_002.cpp (0x12AD60 / 0x1314D0 area) need checking.

Files changed
src/score/score.cpp
src/vehicle/vehicle_001.cpp
src/vehicle/C_vt_003B1108.cpp (annotation only)
src/physics/physics_002.cpp
harness/score/score.keys.cpp
