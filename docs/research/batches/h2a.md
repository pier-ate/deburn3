h2a (Opus): AI, continuation of h1a
===================================

Matched: 0x16E5E0, 0x1734C0, 0x178B80. Improved: 0x16EC70, 0x176290. Tried without gain: 0x178630, 0x178E10, 0x171E30,
0x175190, 0x16A3E0, 0x177B90. Read only: 0x174740, 0x169E80. Not attempted: 0x1772A0, 0x169540, 0x16C4B0.
A harness MATCH is per-function evidence only.

va       | status                       | attempts | note
0x16E5E0 | MATCH (43 -> 0)              | ~155     | AddBox: car position through a by-value getter (22), swept end moved in place and `start` built last (0)
0x1734C0 | MATCH (24 -> 0)              | ~60 + permuter | one `return speed`, speed raised between the boost's load and its steps (5); boost read through o->m_car (0)
0x178B80 | MATCH (73 -> 0)              | ~45      | the slot test is RoadRangeClear 0x173C40 expanded inline
0x16EC70 | NONMATCHING (122 -> 34)      | ~700 + permuter | operations in the game's order; left: one XMM rotation, rows 2 / 3 load order, the head's racer load
0x176290 | NONMATCHING (733 -> 624)     | ~32      | same RoadRangeClear lever (682), the lane hop's `next` as a dword (624)
0x178630 | NONMATCHING (30)             | 19       | full paths, Node() accessor, node-carried walk, SegNodeClearInline
0x178E10 | NONMATCHING (44)             | 4 + permuter 600 s | typed members 90-95
0x171E30 | NONMATCHING (134)            | ~95      | getters, switch / `- 1` mode test, predicates, no locals
0x177B90 | NONMATCHING (658)            | 1        | node tests rewritten with SegNodeClearInline: same code
0x175190 | NONMATCHING (17)             | 4        | SegNodeClearInline 85
0x16A3E0 | NONMATCHING (73)             | 18       | inline predicates 80-107
0x174740 | NONMATCHING (62)             | 0        | diff read only
0x169E80 | NONMATCHING (29)             | 0        | diff read only
0x1772A0, 0x169540, 0x16C4B0 | not-attempted | 0     |

New rules
---------
1. `slot != 0xFF && g_roadSegs[slot].m_track->ClearAhead(node, 1)` in AI code is the inlined RoadRangeClear 0x173C40: write it as a
   `static __forceinline bool` that returns false for 0xFF and otherwise returns ClearAhead. Spelled out in the condition, the same test
   gives other spill slots and another place for the "blocked" arm. 0x178B80: 73 -> 33 with the first test, 33 -> 0 with the loop's test too
   (there ClearAhead is expanded as well). 0x176290: 733 -> 682. No effect on 0x178630 / 0x177B90, worse on 0x175190 (17 -> 85).
   The arm order matters: `if (!Clear(..)) k = 4; else k = ..` matches, `if (Clear(..)) k = ..; else k = 4;` stays at 33.
2. A position or direction the game copies with integer moves through a stack temp is a by-value getter inline (0x16E5E0 43 -> 22,
   0x16EC70 122 -> 116).
3. An address-taken vector the game stores late, among the call's pushes: update the other vector in place and build this one last from a
   saved __m128 (0x16E5E0 22 -> 0).
4. A tuning float the game reads twice: read the global at each use, no local (0x16EC70 116 -> 106).
5. Matrix rows: read a row before the store into an escaped matrix if the game loads it with the others, and compute both steps and the
   by-value copy before the first position add (0x16EC70 106 -> 34). A block around the tail gives the head's vectors their slots (77 -> 34).
6. Two arms that both set the result: one shared return, with the parameter reassigned in both (0x1734C0 24 -> 5). A field read through the
   owner (`o->m_car`) instead of the live `car` local swapped two spill slots (5 -> 0).

Rejected results
----------------
0x16EC70: permuter bodies at 68 / 54 / 53 store m1.row[3] before the position is moved, which changes behaviour. Not applied.

Lead not followed: UpdateTarget 0x175B10's WalkToDriverSeg spells out the same slot test as rule 1 (`checkClear` arm).

Merge items: none. Split corrections: none. Behaviour bugs: none found. symbols.csv rows: none.
No shared header and no harness file changed.

Files changed
-------------
src/ai/ai_014.cpp
src/ai/ai_016.cpp
src/ai/ai_003.cpp (annotation of 0x16A3E0 only)

Closing checks
--------------
progress.py --force --no-map on ai/ai_014, ai/ai_016, ai/ai_003 after the last edit: all built, no DRIFT or error line.
tuscore.py --cmp against the start of the batch:
  ai_014  15 -> 16 of 20 at score 0; 1 gained, 0 lost (0x16EC70 122 -> 34)
  ai_016  69 -> 71 of 83 at score 0; 2 gained, 0 lost (0x176290 733 -> 624)
  ai_003   7 of 11, no score changed
Permuter on 0x16EC70 from the 34 form: 2125 variants, 600 s, 34 -> 34.
Not run (outside this batch): the whole-program link.
