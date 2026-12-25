t7x (Opus escalation): t5x's leftovers with the computing tools (worktree wave-i, nothing committed)

va | before -> after | status | builds | note
0x125E20 | 141 -> 0 | MATCH (harness and relink) | 40 | src/traffic/C_vt_003B1188.cpp, was 23 in m10s's scratch form; real wheel arrays + computed slot order; one volatile read and three equal arms, all marked in the source (without the read 136, without t1's arms 6, without mag's arms 167)
0x16EC70 | 179 -> 26 | NONMATCHING, plain C++ | 31 | src/ai/ai_014.cpp; every instruction now; 26 in the relink too. Left: one XMM rotation, one tied pair of loads
0x1BB6B0 | 49 | NONMATCHING | 40 | both loops with game->m_players[i] 74 = second loop exact (note in source)
0x1C8510 | 71 | NONMATCHING | 30 | 11 in scratch (build/agent_t7x/s1c87.py "i1"): only `mov eax,esi` missing (note in source)
0x105BD0 | 51 | NONMATCHING | 11 | keys computed, equal arms on the zero stores are folded (note in source)
0x178E10 | 34 | NONMATCHING | 14 | members instead of p130 / p140 give the game's register for the late racer read, but no second read (note in source)
0x1A20F0 | 34 | NONMATCHING | 6 | typed entity / body structs: 34 with the `ent` pointer, 190-270 without it
0x16C4B0, 0x130C80, 0xF59B0, 0x1A7910, 0x171E30 | 30, 22, 31, 39, 60 | NOT BUILT (tool-call budget) | 0 | callee check and reading only

Callee checks (all twelve, before any variant)
  Link score (ltcgfull_i22) = harness score for 0x1BB6B0, 0x1C8510, 0x125E20, 0x16EC70, 0x105BD0, 0x130C80, 0xF59B0, 0x178E10, 0x171E30. 0x16C4B0 is not
  comparable (i22 is older than t5x's edit); 0x1A20F0 and 0x1A7910 were not compared. First four: no unresolved symbols, spillscan nothing.
  xmmclobber, game against ours: 0x178E10 -> 0x174BE0 (ours lacks XMM5-7), 0x1A20F0 -> 0x1A5880 and 0x1A7910 -> 0x19DFD0 (ours clobbers all, the game XMM0-4 /
  XMM0-3), 0xF59B0 -> 0x43BF0 (ours ECX only, game EAX ECX EDX). None of the rows shows a register kept live over the call on either side, so by esc416 no change is
  expected; NOT tested by a build.
  ptrescape PINNED-OURS: 0x178E10 -> 0x1792F0 `seg`: pin dropped, no change. NOT tested: 0x1A20F0 -> 0x1A6B40 (trafficmodels.update.cpp:26), 0x1A7910 -> 0x19DFD0
  (traffic_003.axle.cpp:27), 0x105BD0 -> 0x105FC0 (vehicle_001.cpp:977). xmmkeep 0x171E30: the game keeps XMM4 over Normalise, ours XMM5.

New rules (each seen in ONE function)
R1 (0x125E20 26 -> 12) Loop over two member arrays: write `car->m_wheels[i].x` and `car->m_wheelMatrix[i]->..` at every use, through one typed base, no pointer or
   reference locals. That fixes the order of the `mov [slot],start` in front of the loop AND lets the matrix pointer be read in front of the float store. It did not
   carry over to 0x178E10 (60 for 34) or 0x1A20F0 (190+ for 34).
R2 (0x125E20 12 -> 3 -> 0) Two stack slots exchanged, equal reference counts: the slots follow whose LAST reference comes first in the IL. Write the factors' statements
   in that order, and the sum itself in equal arms (`if (c) mag += edge; else mag += edge;`), which keeps both statements in place.
   build/agent_t7x/sosearch.py TRACE.json a b searches a slotorder.py trace for the move that exchanges slots a and b.
R3 (0x125E20) The operand order of the sum follows the variables' numbers: `float edge = 0.0f;` in front of `mag` (a dead store, no code) numbers edge first.
   A bare declaration there does nothing (3).
R4 (0x16EC70 179 -> 26) A matrix whose rows are all copied: try whole copies (`m1 = *car->m_matrix; .. m2 = m1;`) even where the game stores one row early and the others
   late. Row 3 taken out of m1 in front of the velocity, both sums behind the position copy (94 with the copies alone, 38 with one sum earlier).
   The older row-by-row form had been tuned on stand-ins (34) and stood at 179 with the real callees: re-derive the form after such a change.
R5 (0x105BD0) In a zero's key a store into a STACK slot counts 0; only stores through a pointer count.

Leads
L1 0x16EC70 (regorder.py --blocks): v0 key 256, cover 192, dt 180, rows 0-1 128 (N 16). By the key formula the game's order (cover, dt, rows, v0) needs one more counted
   use of cover, two of dt, one each of rows 0-1. `r ? step : step` makes a new value instead (79). At the head the matrix and racer loads tie on priority and the
   source place decides; three ways of reading the matrix first 26, two 177.
L2 0x105BD0: z key 13, shared zero -8; the zero must come first. With `bool far1` 15 against 6.
L3 0x178E10: the game's late racer read is a value in EAX loaded at its place in the argument list. a1 (members) has the value but joins it with the loop's read;
   needed is something that ends the join and is not a store the load has to wait for (store through a bool pointer 62; volatile read 50, comes first).
L4 0x171E30: the game takes velocity and matrix from one car pointer (`lea edx,[eax+C0h]; .. mov eax,[eax+204h]`); see t5x L8 for the missing count.

Checks
  tuscore --cmp against my baselines: C_vt_003B1188 +1, 0 lost; ai_014 1 better, 0 lost; render2d_006, C_vt_003AC6F8, vehicle_001 unchanged; ai_016 1 gained by another
  agent, 0 lost. Full progress.py not run (one filter per changed file).
  difftest: 0x125E20 SAME (400/400 trials, cover 99%); 0x16EC70 SAME on 26 usable trials only (cover 98%), so weaker evidence.
  fieldcheck: 0x125E20 0 rows (it printed one function checked; a MATCH / NONMATCHING filter, so do not read it as proof for both); argroles 0 rows on both;
  xcuvals --operands no row for either; switchcheck nothing; annbind 0; gate 0 errors; padscan C_vt_003B1188: no change over 64 pads.
  Two relinks on build/ltcgfull_i22: t7x_1 (C_vt_003B1188 + ai_014) and t7x_2 (C_vt_003B1188 alone), both 4174 -> 4172: gained 0x125E20, lost 0x6FDA0 and 0x7A1C0
  (b3x's slot renames, announced) and 0x1B64E0. 0x1B64E0 is on i_common.md's list of functions that flip (two instructions exchanged, file not touched), but it was lost in
  both links and I had no relink left for a null link: NOT proved independent of the 0x125E20 change. The next full link should look at it.

Behaviour: no change intended in 0x125E20 and 0x16EC70 (same arithmetic; difftest above).
Merge items: none needed. For the header owner: SCrashWheel / SCrashWheels (C_vt_003B1188.cpp) name fields that CPlayerWheel / CWheelState (include/vehicle) leave as padding:
  radius +0x00, spin +0x0C, contact height +0x24, on-ground flag +0x63, wheel matrix pointers at car +0xCC8.
Files changed: src/traffic/C_vt_003B1188.cpp, src/ai/ai_014.cpp; notes only: src/ai/ai_016.cpp, src/vehicle/vehicle_001.cpp, src/cg1/render2d/render2d_006.cpp,
  src/cg1/online/C_vt_003AC6F8.cpp. No symbols.csv rows, no split corrections. Scratch: build/agent_t7x/, build/relink/t7x_1, t7x_2.
