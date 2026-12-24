m4p (Opus escalation, wave i): physics, online screens, debug, effects
STATUS: finished.
Assigned 28, built for 27, matched 0, three lower scores in src, 0 lost.
"builds" = hand-chosen forms compiled in this batch (counted from build/agent_m4p/res.tsv).

RELINK (one, build/relink/m4p_a, on ltcgfull_i15 with entitymgr, C_vt_003ABE74 and physics_002 replaced): 0 gained; the three lower
scores are the same there (0x1AE340 87 -> 68, 0x12B390 337 -> 306, 0xA9D10 19 -> 12). The tool prints 0x458C0 as lost (4031 -> 4030).
That is the rename m3p described: the i15 object still calls it DivideInPlace; scored under that name it is 0 in this link.

va | harness score before -> now | status | builds | note
0x1AE340 | 89 -> 68 | NONMATCHING | 105, 45 OVER the limit of 60 (plus 23 for BeginFrame) | in src: world->views[flag] / world->racers[flag] at each use; harness: BlurSetup stand-in. Every instruction is the game's (score 0) once the caller is unaligned, but then 0x1AE2A0 goes 0 -> 15: see OPEN
0x12B390 | 334 -> 306 | NONMATCHING | 27 | in src: the part loop's A at function scope, the wheel loop's sum from the weight read again. Frame still 0x2a4 (game 0x294); saved registers agree
0xA9D10 | 19 -> 12 | NONMATCHING | 42 | in src: `int row = old + 1` before the colour loop; the register rotation behind the loop is gone, only the loop's set-up differs
0x12A210 | 2 | NONMATCHING | 57 | products and sum forms 6-272
0x12C860 | 4 | NONMATCHING | 19 | accessors, volatile reads 4-47
0x12FEE0 | 6 | NONMATCHING | 21 | slot reference, equal arms, byte offsets 6-447
0x17FB10 | 6 | NONMATCHING | 22 | AssignRef / volatile / equal arms 6-156; 5 with a border 6-42
0x17E8A0 | 8 | NONMATCHING | 24 | AssignRef on the directions 8-11; 4 with a border 8-16
0x17F360 | 8 | NONMATCHING | 22 | 8-481; a border stops the unrolling (392)
0x184BE0 | 38 | NONMATCHING | 22 | 35 with two volatile globals, not in src
0x183140 | 6 | NONMATCHING | 22 | 6-130
0x130C80 | 22 | NONMATCHING | 20 | the width limit in every form 22-158
0x131F60 | 59 | NONMATCHING | 21 | pose rows 59-398
0x17C170 | 73 (3 reachable with a volatile store) | NONMATCHING | 39 | entry test stays `cmp ecx,eax`
0x12D640 | 70 | NONMATCHING | 19 | random steps 70-131
0x9BF20 | 2 | NONMATCHING | 19 | 2-45
0xA3460 | 2 | NONMATCHING | 19 | 2-12
0x97520 | 9 | NONMATCHING | 26 | AssignRef 9-64, borders 19-36
0x9C360 | 10 | NONMATCHING | 17 | 10-103
0x90FC0 | 16 | NONMATCHING | 29 | orders, AssignRef 16-164, borders 62-95
0x9C910 | 16 | NONMATCHING | 19 | borders 29-32; 15 with three volatile reads, not in src
0xA4220 | 18 | NONMATCHING | 18 | 18-203
0x95190 | 39 | NONMATCHING | 11 | the 0xB27 block behind the function's end 42
0xB1EA0 | 14 | NONMATCHING | 16 | 14-260
0xB0AC0 | 32 | NONMATCHING | 17 | 32-175
0x1AB820 | 183 | NONMATCHING | 12 | 183-199
0x1ADD60 | 110 | NONMATCHING | 13 | 110-242
0xA76D0 | 3 | not-attempted | 0 | blocked by a scratch register tie (the sum in DX, ours AX); the forms and the permuter run of earlier batches are all 3 or worse

OPEN: 0x1AE340 and 0x1AE2A0 (BeginFrame)
- Prepare gets the game's `and esp,-8` only when both callers in the driver are entered at unknown alignment. BeginFrame is then one of
  them, and its `pop ebx` moves up in front of the loop (0 -> 15).
- Tried for both at once: an unaligned root for BeginReplayFrame before, after or in the stand-in files (5 of 11 compiled), Prepare called
  from a root of its own, one shared inline call site, 22 forms of BeginFrame's body. No form gives 0 for both.
- In the whole-program link Prepare has no `and esp,-8` either, so a driver change alone would match the harness only.

RULES (each seen in one function only: leads, not proven rules)
1. A record of an array used at several places in a function: index it at each use (`w->views[flag].x`), do not take one byte pointer for all.
   The compiler shares the sum itself, and with it the game's spill slots and registers. 0x1AE340 89 -> 68 (all but the alignment;
   the BlurSetup stand-in fix is part of that number).
2. A row number that a rolled loop multiplies: compute `row = old + 1` in a local in front of the loop. It ended the scratch-register rotation
   of everything behind the loop (0xA9D10 19 -> 12).
3. `sum += w` that copies w first where the game adds into the loaded sum: read the weight again from memory (`s = *wt; s += sum;`).
   0x12B390 334 -> 318 alone, 306 with rule 4.
4. An aggregate used by one loop, declared at function scope: slots nearer to the game (0x12B390 334 -> 322 alone). Moving the second
   loop's copy out too is worse (357).
5. BLOCK_BORDER: 36 builds in 7 functions with rows a few places early or late, none better. No effect in 0x17E8A0, 0x183140 and at the
   head of 0x17FB10; 10 to 80 worse where the game schedules other work across the same point; in a loop it stops unrolling (0x17F360).

BEHAVIOUR DIFFERENCES: none found. branchmap --slack 0, argroles, switchcheck and constset give no rows on the three changed functions;
fieldcheck gives one on 0xA9D10 (displacement 0x4f0 against 0x360), which is the same address because `row` already holds old + 1.

SPLIT CORRECTIONS: none.
MERGE ITEMS: none (no shared header changed).
SYMBOLS: none.

FILES CHANGED
code: src/debug/entitymgr.cpp, src/physics/physics_002.cpp, src/frontend/online/C_vt_003ABE74.cpp, harness/debug/entitymgr.prep.cpp
notes only: src/physics/corona.cpp, src/physics/physics_003.cpp, src/fx/C_vt_003B122C.cpp, and in src/frontend/online/:
C_vt_003ABECC.cpp, C_vt_003ABF34.cpp, C_vt_003ABF84.cpp, C_vt_003ABE7C.cpp, C_vt_003ABFAC.cpp, C_vt_003ABF9C.cpp, C_vt_003ABF94.cpp
