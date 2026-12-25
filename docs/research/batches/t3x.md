t3x (Opus escalation, wave i): applying the solved C2.Dll mechanisms. STATUS: complete.
3 matched / 11 attempted / 19 assigned (0x1F450 was done by m32x, 0x16C4B0 left to s2x). 4 not attempted, 2 not looked at.

va | before -> after | status | builds | note
0x1CC910 | 17 -> 0 | MATCH, also in the link (relink t3x: 4153 -> 4154, 0 lost) | 16 | register choice: zero key 7 -> 13
0x1AF980 | 15 -> 0 | MATCH, also in the link (relink t3x2) | 3 (shared) | scheduling edge: which callee is an inline copy
0x1AFC90 | 10 -> 0 | MATCH, also in the link (relink t3x2) | 3 | same change
0x178E10 | 44 -> 34 | NONMATCHING (34 in the link too) | 7 | register choice: c0 / e0 now ESI / EDI
0x130C80 | 22 | NONMATCHING | 11 | cause computed, no source form found
0xF59B0 | 31 | NONMATCHING | 16 | constraints computed, no source form found
0x1BB6B0 | 49 | NONMATCHING | 16 | product built in player's own web
0x1C1060 | 15 (9 in scratch) | NONMATCHING | 42 | scratch rotation EAX/ECX/EDX
0x1A20F0 | 34 | NONMATCHING | 7 | stack slots, one counted reference short
0x171E30 | 60 (59 in scratch) | NONMATCHING | 17 | register choice
0x33130 | 19 (6 in scratch) | NONMATCHING | 14 | scheduling tie
0x1C8510 | 71 | not attempted | 0 | rows read only
0x1A7910 | 39 | not attempted | 0 | rows read only
0x25CC0 | 18 | not attempted | 0 | rows read, scheduler traced
0x16EC70 | 179 | not attempted | 0 | true score since cabd9a691
0x125E20, 0x105BD0 | 141, 51 | not attempted | 0 | NOT LOOKED AT (budget)
0x1F450 | - | done by m32x (51 -> 0) | 0 |
0x16C4B0 | - | s2x (52 -> 37, L2) | 0 |
0x21790 (link) | 6 | left to the coordinator | 0 |

WHAT WAS CHANGED
1. src/cg1/audio/audioengine.cpp 0x1CC910: the last `v->volume = 0.0f` in 4 equal arms. Predicted from the key: zero 7 against 1000.0's 10, needs
   11 or more. 3 stores (key 11) gave the right registers but a product the wrong way round; 4 stores fix both.
2. src/ai/ai_016.cpp 0x178E10: `p100[-4].v` for `c0->v` (the same address, this+0xC0).
3. src/cg1/math/math_001.cpp: SlabClip 0x1B0330 without `extern inline`.
4. harness/cg1/math/math_001.kdq.cpp: the stand-in of RecipExtent 0x162350 `extern inline __declspec(noinline)`.

MERGE ITEM (needed: the two link matches of 0x1AF980 / 0x1AFC90 were measured WITH this line; without it expect them to differ in the link)
  src/camera/cameratuning.cpp line 849 (not my file, not edited):
    old: CVec4 CMoveSegment::RecipExtent() const
    new: // t3x: the inline copy: its two callers (0x1AF980, 0x1AFC90) keep no XMM register over the call.
         extern inline __declspec(noinline) CVec4 CMoveSegment::RecipExtent() const
  Harness of cameratuning with it: 0x15F5E0, 0x160080 and 0x162350 all stay 0 (v.py printed no other score change).
  Relink t3x2 used a scratch copy of the file with this line: gained 0x1AF980 0x1AFC90 0x1CC910; listed as lost 0x15F5E0 0x160080 0x162A90.
  My reading: those three come from the scratch copy, not from the change. ltcgfull.opaque_consts finds the constants to rename by the TU's path in
  src/ (g_k395D78 here), and build/agent_t3x/ct/ has none; the link shows exactly that fold (`0.0f - x * k` -> `x * -k` in 0x160080).
  NOT proven by a link: my two relinks were used up. After the merge, relink with src/camera/cameratuning.cpp itself; expect 0 lost.

RULES
R1. Which callee is the inline copy (COMDAT) shows in the ORDER of the stores before a call. The scheduler gives an instruction one priority step per
    successor. A store of EDX has an edge to the call only if the call counts as writing EDX. In four places of 0x1AF980 / 0x1AFC90 only the EDX
    stores stood one step too high, never the ECX ones, so in the game the callee was known to keep EDX: a plain function, not `inline`.
R2. The other half: a constant held in XMM5 over the whole function in ours but read from memory in the game means that some callee it crosses
    counts as clobber-all. Making SlabClip plain alone gave 60 / 52 (zero in XMM5); with RecipExtent as the inline copy both are 0.
    Look at ALL callees the web crosses before giving up on the first change.
R3. Equal arms on a constant's store raise that constant's key: each arm is a block with N = 1 and saving 2. They are merged after register allocation,
    so no code is left (0x1CC910).
R4. A pointer whose last use lies in a far block loses its place; write that use through another base with the same address (0x178E10, 44 -> 34).
R5. Equal arms with IDENTICAL stores are merged before the stack slots are counted, so they add no reference there (0x1A20F0).
R6. relink.py with a scratch copy of a TU whose harness has .nogl constants compiles those constants foldable: the "lost" rows of that TU mean nothing.

CORRECTION TO THE KEY FORMULA (docs/research/ltcg-matching.md "t2x: register choice" item 4; tools/regorder.py line 24)
  N = the webs REFERENCED (defined or used) in the block, not all webs alive in it. A web that only passes through is not in N and pays weight * N.
  Read off the printed block shares of 0x1CC910 and consistent with 0x130C80 and 0x178E10: three functions, not a proof from C2.Dll's code.

LEADS
0x130C80  colouring order. The 0.05 constant has key 86, the second length's `_sq` 80; the game colours `_sq` first. Needs 3 webs fewer in the first big
          block (38 -> 35) or one more web in the second length's block (5 -> 6). BLOCK_BORDER does not split the count; equal arms 55-105;
          volatile limit 29 and costs 0x127340.
0xF59B0   form hz (14): N1 = 20 / N2 = 16 is right; left: nx must come before size.x in strip 2, both key 80, pos 201 against 203.
0x178E10  left: the racer pointer's load before p140's push at the two late calls, and the scratch rotation.
0x1BB6B0  typed game-view for loop 2 gives its shape, but the arms change places (116-162).
0x1C1060  left at 9: the newline return in EAX and the last return in ECX.
0x1A20F0  leadProgress needs a 4th counted reference; then it shares i's slot 0x14. Also EDX / EDI, and two scheduling rows.
0x171E30  the XMM4 / XMM5 rows: comparing with `s.f` itself (no `sy` local) puts XMM4 / XMM5 right, but swaps one `addss xmm3,xmm4` (67). The front:
          h1 + volatile car + `int st` has the game's instructions, but racer needs a higher key than car (32 against 38) to get EAX (117-153).
0x33130   m18r's z1 (6): `and edx,0xff` and `addss xmm0,xmm4` have equal priority 43.00, so the source order decides (seq 3 against 14). 13 more forms
          (x in a local, the mask later or in equal arms) 6 to 148.
0x25CC0   3 real rows (a copy through EDX before the store); the other rows are jump offsets.
0x1A7910  g_frameTime read from memory in the game, kept in XMM2 in ours (1 extra row); operand order of one mulps / addps pair.
0x1C8510  the game keeps left's zero, y0 and y1 in memory ([esp+0x10/0x14/0x18]) though registers are free.

CHECKS
  progress.py: audioengine, ai_016, math_001 (27/27 at 0); tree 4169 / 4254 (includes other batches' work); cameratuning unchanged in src.
  Relink t3x (ai_016, audioengine): +1, 0 lost. Relink t3x2 (+ math_001, scratch cameratuning): +3, 3 listed as lost, see the merge item.
  difftest: 0x1CC910, 0x178E10, 0x1AF980, 0x1AFC90 400/400 trials without a difference but verdict WEAK (cover 85 / 56 / 89 / 80%); 0x1B0330 SAME.
  xcuvals --operands (math_001, audioengine): 0 rows. argroles, switchcheck, annbind: 0 rows. fieldcheck 0x178E10: 0 flagged. gate.py t3x: 0 errors.
  padscan: only 0x1CC910 (0 at all 64 pads); not run on 0x1AF980 / 0x1AFC90.
Behaviour: no change intended; all four source changes keep the meaning.
symbols.csv: no new rows. Split corrections: none.
Files: src/cg1/audio/audioengine.cpp src/ai/ai_016.cpp src/cg1/math/math_001.cpp harness/cg1/math/math_001.kdq.cpp
