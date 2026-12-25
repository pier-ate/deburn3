t4x (Opus escalation, 2026-12-25): the instruction scheduler and the scratch-register ring of C2.Dll. STATUS: finished
5 functions worked on with builds, 3 new MATCHes, 0 lost; 10 assigned.

va | size | before -> after | status | builds | note
0x17FB10 | 291 insns | 6 -> 0 | MATCH, harness + link | 34 | CONV_STACK removed (a pinned pointer may alias), two named locals, one MATCH_VOLATILE read; padscan 0 at 16 of 16 pads (step 4)
0x149B30 | 113 insns | 6 -> 0 | MATCH, harness + link | 15 | plain C++: `CEngineDsp &dsp = g_engineDsp;` inside the loop
0x11ECF0 | 573 insns | 2 -> 0 | MATCH, harness + link | 23 | plain C++: +0x13C0 stored in each arm instead of through a joined local; COMPUTED with tools/scratchorder.py, 3 builds after 143 blind forms
0xDDCF0 | 326 insns | 2 | NONMATCHING | 12 | cause known (rule 1): the game reloads `parent` in FRONT of the layer argument (EAX still free), ours behind it. After it the ring
        falls into step again. Tried: volatile read 26, reference, named slot, forwarder (layer, const int &parent), other sum forms 2, equal arms 80-205, array 105.
0xD6D20 | 787 insns | 2 | NONMATCHING | 3 | the two reloads have EQUAL priority: their order is the order the allocator inserted them (split live-range numbers), not the scheduler's
0x12A210 | 384 insns | 2 | NONMATCHING | 0 | read only: not the scheduler (order 16 of 16), the operand mulps writes into. The sort that decides it was not traced
0x4FCA0 | 293 insns | 7 | NONMATCHING | 0 | neither scheduler nor ring: order 17 of 17, no differing row is a scratch temporary. Left: web colouring (tools/regorder.py)
0x25CC0 | 177 insns | 18 | NONMATCHING | 0 | read only. The game has one value more, `mov edx,eax` (a copy of the kind in front of `*last`); it is EDX, not EAX, because EAX is still in use.
        Probably a ring temporary too, which would explain the turned registers behind it (inferred, not built)
0x1AF980 | 222 insns | - | already MATCH (t3x) | 0 | used as a check of the scheduler model
0x12FEE0 | - | - | not attempted | 0 | out of calls

RULE 1, THE EAX / ECX / EDX ROTATION (new tool tools/scratchorder.py; model = compiler 226 of 226 choices in 7 functions: 0xDDCF0 75, 0x11ECF0 30, 0x4FCA0 35,
0x25CC0 11, 0x59D20 20, 0x17FB10 41, 0x149B30 14; gives the mechanism behind rules 76, 133, 134, 184):
  python tools/scratchorder.py 0x<va> [--src COPY] [--rows A B]
  a. A value with ONE use inside its block is a TEMPORARY, not a web: tools/regorder.py does not show it. Its register is chosen in a pass over the
     finished code (0x10775782, picker 0x10775ACC), front to back, BEFORE the scheduler moves instructions.
  b. A temporary made by `mov` from a register keeps that register if it is free (from the code; no case seen in the 7 functions). Every other one takes
     the first free register from the RING POINTER on (EAX, ECX, EDX, round and round; a register in use or with a web living in it is skipped); the
     pointer then stands behind it. Nothing free: the first free register of the full list, the pointer stays.
  c. The pointer starts at EAX in each function; no call, block end or loop resets it. (The code has one more reset, at a tuple 0x2D3 under a flag: not seen.)
  So: run the tool, find the first `<<<` row, count: the game's register says where ITS pointer stood, i.e. how many temporaries (mod 3) are too many or
  too few IN FRONT. Then change one value in front between temporary and web:
     web -> temporary: store in each arm instead of a joined local (0x11ECF0: `mov eax,[t+190]` became a temporary); `x != 0` instead of `a && b`
     (0x11ECF0: the setne's result). Both proven by trace.
     temporary -> web: rule 76's `T z = v; use(z ? z : z)` (not re-tested here).
  Loads that only feed a compare (`mov al,[m]; test al,al`) do NOT count: they are made from `cmp byte [m],0` later (0x11ECF0).
  Regions of rows that agree behind a wrong one prove nothing: the pointer falls into step again as soon as a register is skipped (0xDDCF0).

RULE 2 (0x149B30, one function; 0x1079A796, the strength reducer): several `mov [slot],start` of loop pointers in front of a loop stand in the order in which the loop
  pass creates the pointers. `ref.member[i]` came later than `global.member[i]`. Pointer order wrong = give one of the arrays a reference (or take it away).
  The order of the switch arms does nothing (5 orders); a named pointer in front of the loop costs 100 rows.
RULE 3 (0x17FB10): t1x's operand hash for a LOAD through a named pointer is (number of the pointer * 0x2000 + 8) mod 65536: only the number mod 8 counts.
  One more or one fewer named local in front changes it. Test 1 to 3 named locals before DEAD_LOCALS.

RULE 4, THE SCHEDULER (new tool tools/schedorder.py; 0x1078734C .. 0x107B550A, ONE list scheduler, behind register allocation and frame layout):
  python tools/schedorder.py 0x<va> [--src COPY]     regions with rows that differ from the game: cycle, original place (seq), height, successors, priority
  python tools/schedorder.py 0x<va> --pair 14 16     why instruction 14 stands before 16 (numbers of the listing)
  python tools/schedorder.py 0x<va> --what "swap 14 16" | "up 14 3" | "cut 14 32" | "prio 14 -4096"    the order after a change (model, no build)
  a. Region = up to the next label, jump, call, return, __asm block, or 81 instructions (finder 0x107B4E2F).
  b. priority = height + number of successors (+ 32 if the instruction reads memory; + 8192 if it feeds the compare before the region's jump).
     height = 1 + the largest height + latency of the instructions that depend on it. Highest priority first; EQUAL: order of the source (seq).
     Up to 3 instructions per cycle, one per unit, only if the operands are ready.
  c. Dependencies: registers, and memory that may alias. A load through an unknown pointer is a predecessor of every later store to an object whose
     address was taken: each such store adds 1 to the load's priority.
  d. Pushes and `add esp`: weak edges. They can be crossed; the displacement [esp+n] of what moved over them is corrected afterwards.
  So loads rise as far as their inputs allow, stores sink. Two loads crossed = one has a successor (an aliasing store behind it) or a level more,
  or, with equal numbers, the statements stand in the other order.
  CHECKED: order 330 of 330 regions in 9 functions (0x17FB10 10, 0x149B30 11, 0xD6D20 103, 0x1AF980 24, 0x11ECF0 100, 0x12A210 16, 0xDDCF0 17, 0x4FCA0 17, 0x25CC0 32).
  NOT EXPLAINED: the recomputed priority differs in 21 of 3,395 instructions (0xD6D20 4, 0x1AF980 6, 0x12A210 6, 0xDDCF0 3, 0x4FCA0 2). The order is computed from the
  compiler's own priorities, so it is right there too, but `--what` starts from the recomputed ones and can be wrong around such a row. The tool exits 1 for them.

LEADS
  0xDDCF0: needs `[reload parent] [push]` in front of `lea eax,[i+layer]` in SOURCE order. 0x59D20 has that order (MATCH): its `pool + 1` is named outside the statement, so
           the lea is made again at the call. In the loop here the sum depends on i.
  0xD6D20: n's split number must rise above / fall below count's: other web numbers or another split before them (build/agent_t4x/relo.py prints them).
  0x25CC0: start from the ring: which form leaves a copy of the kind while its web still lives.
  Every open function with turned EAX / ECX / EDX: scratchorder.py first (5 s), regorder.py only if the first `<<<` row is not in its list.

BEHAVIOUR: no change. 0x11ECF0's flag +0x152A: inside `if (c[0x1528])`, so `c[0x1529] != 0` is the same value as before.

CHECKS
  progress.py per TU: tree 4175 of 4254 (other agents' work included). tuscore --cmp: corona 54/54, audio_014 53/53, playercarrumble 52/56; 1 gained each, 0 lost.
  relink on build/ltcgfull_i21 (1 of 2 used; no null relink of my own): 3 gained (the three above, score 0 in the link by dllcmp), lost 0. Output build/relink/t4x_a.
  difftest 400 of 400: 0x17FB10 SAME, 0x149B30 SAME, 0x11ECF0 WEAK (one trial with writes and one argument of 0x121560 that only the game's side has).
  I did not follow the WEAK rows up; the instructions of 0x11ECF0 itself are the game's.
  xcuvals --operands 0 rows; argroles 0 rows; switchcheck 0; annbind clean; gate.py t4x 0 errors, 0 warnings. tools/test_schedorder.py --build: 8 tests pass.
  padscan only for 0x17FB10 (0x149B30 and 0x11ECF0 do not hang on symbol numbers).

FILES CHANGED
  src/physics/corona.cpp, src/audio/audio_014.cpp, src/vehicle/playercarrumble.cpp (hunks marked t4x)
  tools/schedorder.py, tools/scratchorder.py, tools/test_schedorder.py (new)

MERGE ITEMS
  docs/RULES.md, one line: "EAX / ECX / EDX turned: `python tools/scratchorder.py 0x<va>`: single-use values take the next free register of a ring that starts at EAX and is never
    reset; make one value in front of the first wrong row a temporary (store in each arm) or a web. Instructions exchanged: `python tools/schedorder.py 0x<va> --pair A B`."
  docs/research/ltcg-matching.md: new section "t4x: the instruction scheduler and the scratch registers" = rules 1 to 4 above, then python tools/docsplit.py. (Both tools name
    "t4x" sections of that file in their help.)
  CLAUDE.md, two command lines: `python tools/schedorder.py 0x<va> [--pair A B] [--what ..]` (order of instructions) and `python tools/scratchorder.py 0x<va>` (EAX / ECX / EDX).
  build/coord/i_rules_late.md: rules 76, 133, 134 and 184 can point to rule 1 here.

config/symbols.csv rows: none
