Batch t8x (Opus, wave i): the functions t7x left. 0 new matches / 11 attempted / 11 assigned; 3 functions much better in src; 0 matches lost.

va       | size | status | attempts | note
0x130C80 | 22 | NONMATCHING 22 | 32 builds | unchanged; note in src
0x16C4B0 | 30 | NONMATCHING 30 | 6 builds | unchanged (15 needs dead symbols, not kept)
0xF59B0  | 31 | NONMATCHING 31 | 10 builds | unchanged; note in src
0x1A7910 | 39 | NONMATCHING 39 | 39 builds | unchanged; a form at 41 has only two causes left (L2); note in src
0x171E30 | 60 | NONMATCHING 60 | 20 builds | unchanged; register lever for racer / car found (R3, L4); note in src
0x16EC70 | 26 | NONMATCHING 26 | 5 builds | unchanged; note in src
0x1C8510 | 71 -> 11 | NONMATCHING 11 | 28 builds | in src (t7x's form); only `mov eax,esi` before the clamp's cmp is missing
0x178E10 | 34 | NONMATCHING 34 | 5 builds | unchanged
0x1A20F0 | 34 -> 22 | NONMATCHING 22 | 26 builds | in src; both arms of the racer loop are now the game's
0x1BB6B0 | 49 -> 31 | NONMATCHING 31 | 32 builds | in src; 206 of 206 instructions
0x105BD0 | 51 | NONMATCHING 51 | 3 builds | unchanged
(the size column holds the score before -> after; scores are tuscore.py's.)

Rules
R1 Equal arms (`if (c) S; else S;`) that split a block without leaving code need a condition VC cannot prove and that is already in a register: an unread pointer parameter
   (`verts`, 0x130C80) or `(int)p > 3` on a live pointer (0x1A20F0). A pointer that was dereferenced before folds as `if (p)`: the arms never exist and the score does not move
   (0x16EC70 with `r`; 0x1A20F0 h6: `if (ent)` 143, `if ((int)ent > 3)` 22). Float conditions and members leave a test or a dead load.
R2 (0x1A20F0, 34 -> 22) Such an arm on a store also keeps the condition's variable LIVE to that place: `ent` then conflicts with the scratch registers, goes to EDI, and the loop
   counter goes to its stack slot. Only the store of the loaded vector works; the same arms on the int stores (m_60, m_64, active) give 143.
R3 (0x171E30) Arms count per block in a register's key: the store `m_9d4 = 0` in two equal arms on the racer leaves racer / car crossed (144, 154); in three arms (one test
   nested in the other) the racer's key passes the car's (33 against 30 in regorder.py --blocks) and they take the game's EAX / ECX (129, four arms the same).
R4 BLOCK_BORDER does not change the register keys (0x130C80: same keys, 22), but it does decide which address a load uses: behind `player = base + i * 0x64` the test reads
   [player+1C0h], without it [offset+base+1C0h] (0x1BB6B0, 49 -> 31).
R5 An unsigned member read again at a clamp is not joined with the earlier read of it (0x1C8510: `cmp ebp,[mem]`, 13-23).

Leads
L1 0x130C80: 0.05's key is 86 and must fall between 60 and 80. 4 to 11 fewer XMM values in block 0, or one more in the second length's block.
L2 0x1A7910: from the form of the src note (41): (a) operand order of `k * g_frameTime` in the 2250 arm, not decided by symbol numbers (384 / 576 dead locals 55);
   (b) fwd and the splat tie at key 72 in _mm_mul_ps and fwd, defined first, takes XMM0; the splat needs one use more.
L3 0xF59B0: in the volatile size.y form 1.0 has key 144, top 140; two more temporaries in that block make the tie at 160 the game needs.
L4 0x171E30: from q3 (129, build/agent_t8x/s171c.py) or u2 (73, s171e.py): the row address `lea` must take EDX (the car it is built from lives on in EAX, ECX holds the first
   dword), and the matrix load must come before the copied dwords; the zero's XMM4 is separate.
L5 0x1BB6B0: in a loop written with typed rows the second loop is exact when the first is typed too; the first loop then always forms the row address first (17 forms, 74).
   With a raw first loop the typed second one gets the index-first test the game has in the FIRST loop. What makes a first loop do this is open.
L6 0x1A20F0: leadProgress must share the slot of `i` and not that of `cursor` (slotorder.py traces it: slots are tried newest first, so it must be coloured before the
   `cursor` temporary, i.e. have a higher count or be defined earlier). Equal arms on either store of it fold before the counting (22). Then `progress[0]` / leadProgress
   store order (follows the slot?) and the vtable load of Velocity above the last three matrix-row stores.
L7 0x16C4B0: the division forms (1.0f / n * m_490, sums by +=) all give 30 or 54.

Pins (tools/pinprune.py): 0x1A20F0 -> 0x1A6B40 dropping the pin SAME, exporting 35. 0x1A7910 -> 0x19DFD0 dropping SAME, exporting LOSS (3 worse). In both the real body did not
   build in the scratch link (missing helper / other struct), so that variant is untested. 0x105BD0 -> 0x105FC0: NOT tested, pinprune skipped it (its ptrescape row is older
   than the source; run ptrescape.py first).

Merge items: none. Split corrections: none. symbols.csv rows: none.

Checks
  tuscore --cmp against baselines taken before my edits, all nine TUs: 3 better, 0 gained, 0 lost.
  progress.py per changed file (whole tree 4193 / 4254, unchanged); no full run.
  difftest: 0x1BB6B0 SAME (146 usable trials, cover 98%); 0x1C8510 SAME (400 trials, but cover only 51%); 0x1A20F0 SAME on 5 usable trials only (cover 81%): weak evidence.
  fieldcheck 0 flagged and argroles 0 rows for the three; switchcheck: no rows; annbind clean; gate 0 errors, 0 warnings.
  One relink on build/ltcgfull_i22 (t8x_1: the three objects together): 4174 -> 4172, gained 0, lost 0x6FDA0 and 0x7A1C0 (the two renamed ones, announced in the task).
  No null link was run; the second relink was not used. padscan and xcuvals were not run.

Behaviour: no change intended (same arithmetic and stores; the equal arms store the same value).
Files changed: src/cg1/render2d/render2d_006.cpp, src/world/trafficmodels.cpp, src/cg1/online/C_vt_003AC6F8.cpp; notes only: src/physics/physics_002.cpp,
  src/frontend/render/fe3d.cpp, src/traffic/traffic_003.cpp, src/ai/ai_014.cpp, src/ai/ai_016.cpp.
Scratch: build/agent_t8x/, build/relink/t8x_1/.
