Batch h3e (physics_002, score, vehicle_001, C_vt_003B1108), continuation of h2e

va | size | status | attempts | note
0x0012AD60 | 1309 | MATCH (310 -> 0) | 14 | CPartEffects::PlayEffect. GetBoxFrom<true> with a constant part instead of the hand-made PlayPart copy (156), the two boxes as locals of PlayEffect's own blocks (31), push direction stored through the pointer that is then passed to MovePartClamped (0).
0x001994D0 | 1453 | NONMATCHING (340 -> 116) | ~60 | CAwardTracker::Credit. Revenge award through PostHere (an inline Post with parameters), track / model ids as CgsID, two variant arms, `points` loaded late. The prologue agrees row for row. Left: +0x173 read once instead of twice, variant compared in memory, scratch registers one step rotated from the slam arm on.
0x00194A80 | 1114 | NONMATCHING (152 -> 8) | ~110 | DetectNonSlamTakedowns. Racers read as a nested member of g_world, hit tests through CarHitWithin. Left: [edi+ecx] vs [ecx+edi], g_frameTime loaded first in the grade sum.
0x0012A210 | 1681 | NONMATCHING (6, no change) | 6 | the last vector sum keeps keep0 / row 2 in XMM3 / XMM2 (game XMM2 / XMM3); all other forms 6-169.
0x00104E20 | 783 | NONMATCHING (6, no change) | 14 | case 3 stores m_dur before m_on. m_dur through a pointer gives case 3 the game's order and breaks the other four cases (38).
0x0012EBA0 | 3189 | NONMATCHING (208, no change) | 21 | XMM choice of 1.4 / 0.5 and the box slots.
0x0012E4D0 | 1733 | NONMATCHING (248, no change) | 13 | Func_12D640 gets the game's EBX through a wrapper, but then `this` goes to the stack (329-333, 0x12F820 / 0x12FA40 would lose their MATCH). No fx local: 244, not kept (casts everywhere).
0x001073E0 | 1370 | NONMATCHING (72, no change) | 16 | 69-77 for all harmless forms; normal in XMM2 (game XMM1), imp / v slots.
0x00192EA0 | 1870 | NONMATCHING (43, no change) | 17 | key lookup helpers 50-104; racer in ESI first, node in found's slot.
0x001987A0 | 503 | NONMATCHING (31, no change) | 10 | 41-92.
0x00128A20 | 514 | not-attempted (26) | 0 | source and note read only.
0x00128D40 | 636 | not-attempted (33) | 0 | source and note read only.
0x00130C80 | 2123 | not-attempted (80) | 0 | source and note read only.
0x0010A490 | 1089 | not-attempted (133) | 0 | source and note read only.
0x001935F0 | 3014 | not-attempted (341) | 0 | source read only; next one to do. Try the forms that worked in 0x1994D0: its air block has a Post(0x75, ..) expanded by hand too.
0x00195DD0 | 2075 | not-attempted (707) | 0 |

Totals: 1 matched, 2 improved, 7 tried without gain, 6 not attempted.

Final checks, progress.py --force --no-map + tuscore.py --cmp against the bases taken at the start; no DRIFT line, no match lost:
  physics_002 45 -> 46/58; score 64/73; vehicle_001 17/19; C_vt_003B1108 27/31.
Two form counts in comments (0x1994D0, 0x12E4D0) were corrected after that run; no code changed.

NEW MATCHING RULES
1. A block that repeats a member function's body (hand-expanded) should be an inline helper WITH PARAMETERS. The game's early
   `mov esi,ebx` / `mov edi,0xA7` are the parameter copies; they also free registers for the whole function.
   0x1994D0: 340 -> 315, combo moved from ESI to the game's EBP. Same for existing inlines: call GetBoxFrom with a constant
   part, do not write a copy (0x12AD60).
2. Two-int id compares (`a.lo != x || a.hi != y`) that are really a CgsID: write them as one 64-bit compare. The code is the same
   two cmp / jne, but strength reduction then bases the loop pointer on another field. 0x1994D0: zones moved to sectionMin, cars
   to variant, as in the game (142 -> 116 together with the CgsID local, which also gives the game's 8-byte slot pair).
3. Two copies of the same assignments in the game (`mov [msg],eax` twice, one jmp to a shared tail) mean two source arms, not an
   `||` test. 0x1994D0: 315 -> 206.
4. diffiv `mov r,<addr>; sub r,ptr` before a loop: read the global as a nested member of its enclosing object, the innermost
   offset equal to the one the walker uses. 0x194A80. The score rose first (152 -> 194), so judge by the rows, not the score.
5. Repeated tests through a member-of-member pointer: an inline helper that takes the owning object and re-reads the pointer.
   A named pointer to the sub-object undoes it (0x194A80: 8 -> 219).
6. Stores to a member vector that is then passed by address: one named pointer for the stores and the argument decides where
   the address is computed (0x12AD60: 31 -> 0).
7. Address-taken box locals belong in blocks of the caller, not in a helper (0x12AD60: 156 -> 31).
8. Redundant parentheses in one float sum can flip the operand order of another sum in the same function (0x194A80; pairs cancel).

BEHAVIOUR BUGS: none found.
SPLIT CORRECTIONS: none.
MERGE ITEMS: none. No shared header and no harness file changed.
symbols.csv ROWS: none.

FILES CHANGED
  src/physics/physics_002.cpp      (0x12AD60; notes on 0x12EBA0, 0x12E4D0, 0x12A210)
  src/score/score.cpp              (0x194A80, 0x1994D0; notes on 0x1987A0, 0x192EA0)
  src/vehicle/vehicle_001.cpp      (note on 0x104E20 only)
  src/vehicle/C_vt_003B1108.cpp    (note on 0x1073E0 only)
Scratch: build/agent_h3e/ (v.py runner, one spec file per round).
