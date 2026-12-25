s2x (Opus escalation, 2026-12-25): stack slot model and operand model on the open functions with wrong slots

RESULT: no new MATCH. One harness context repaired (0x115130, 159 -> 109, the link's score). Two strong leads (0x5CA10 at 29, 0x16C4B0 at 37, both
only in scratch and only with dead locals). Of the thirteen named functions five were built, two only read and traced, six not attempted.

1. TABLE
va       | size (insns) | before -> after | status | builds | note
0x115130 | 878 | 159 -> 109 | NONMATCHING, harness repaired | 4   | the source is unchanged; the link already had 109
0x5CA10  | 825 | 60 unchanged | NONMATCHING, 29 in scratch | 69 (over the 60) | see L1
0x16C4B0 | 810 | 52 unchanged | NONMATCHING, 37 in scratch | 11  | see L2
0x5B670  | 730 | 239 unchanged (link 249) | NONMATCHING | 16     | see L3
0x10FCE0 | 371 | 89 unchanged | NONMATCHING | 27                 | see L4
0x5F0A0  | 257 | 59 unchanged | NONMATCHING | 0 (read, traced)   | see L5
0x4FCA0  | 293 | 7 unchanged  | NONMATCHING | 0 (read, traced)   | not slots: 7 rows EDI/ESI and ECX/EDX, every displacement is the game's
0x2EF90, 0x1A3470 | | 22, 52 unchanged | not attempted | 0       | listings compared only; neither is a slot problem
0x123FD0, 0x112E70, 0x32020, 0x34130 | | 475 (true), 119, 87, 42 | not attempted | 0 |
Builds are my own scratch builds (build/agent_s2x/builds.log). symscan.py's 10 builds on 0x5CA10 are not in the count.

2. TABLE MADE FIRST: slots that stand elsewhere in the game (build/agent_s1x/open.py; only functions where under 12 % of the rows differ otherwise)
0x5B670 31/56 | 0x123FD0 42/71 (old harness) | 0x115130 22/46 | 0x4FCA0 16/41 (FALSE: see rule 4) | 0x73CE0 11/11 | 0x112E70 8/44 | 0x16D420 5/14 |
0x5F0A0 3/8 | 0x149DB0 2/14 | 0x131F60 2/49 | 0x2A720 1/5 | 0x4B4D0 1/65 | 0x195DD0 1/15 | 0x118410 1/26 (old harness)
0x73CE0 is constantly shifted (0=18, 14=2c, 18=30 ..), so it may be a frame offset and not an order. I did not look at it.

3. FINDINGS
 (1) A memory-form __asm block (ClampF, MinF, Cos ..) adds 2 references only for objects whose address ESCAPES. Whether a local escapes depends on the
     callee it is handed to. A stand-in with CONV_STACK on a pointer parameter therefore changes the caller's slot order.
     Evidence, 0x115130: 0x125100's stand-in pinned its vector; `d` had 10 references, with the pin gone 8, and the score went 159 -> 109 = the link.
     CONV_STACK_ASM on it still kept the 2 (159). One case.
 (2) The slot model also holds for one EBP frame: 0x10FCE0, order and offsets SAME (s1x had this only from reading the code).
 (3) Forwarding reference parameters through another __forceinline layer adds no symbols: one and two extra layers around CutPoint in 0x5CA10 gave the
     same highest symbol number (2600) and the same score.
 (4) tools/slots.py can number the slots of the two sides 8 apart (0x4FCA0). Compare the [esp+x] of a few rows before believing a moved slot.
 (5) Loop padding followed the source, not only the code size: 0x5CA10 without the `const CVec2 &s / &d` references loses `jmp` + 2 lea. Cause not known.

4. LEADS
L1 0x5CA10. `const CVec2 &s = *span; const CVec2 &d = *dir;` written out as span-> / dir->: 825 instructions as in the game (828 before), but 146, because
   the operand order of 12 or so sums turns with the symbol numbers. Adding dead locals at the end: 0 -> 146, 11-44 -> 130, 77 -> 114, 110-143 -> 104,
   165-199 -> 29, 210-220 -> 44. So 165-199 dead locals, measured as +576 symbols for 187 of them (highest number 2600 -> 3176). With the 16-bit hash
   (mod 1024 for temporaries) about 448 symbols FEWER should do the same; not tested. The dead locals are a measuring device, not a source form.
   Left at 29, 15 rows: both dot products (game: y copied and multiplied by memory, x loaded first; ours the other way round) and the x sum of two cut
   points (rows 245, 402). The order inside the dots does not follow the source order (6 forms the same).
   Neutral or worse: CutPoint with a named result (146), with a named difference (726), `.v` colour copies (156), axis built by constructor (116 / 49).
   Copies: build/agent_s2x/copies/game_010_5ca10_norefs.cpp, .._nr187.cpp; variant file build/agent_s2x/v5ca10.py
L2 0x16C4B0. About 130 symbols more (44 dead locals; 132 of them too) give 37, 810 of 810 instructions: the reciprocal's copy and the pad are then the
   game's. Left, 23 rows: EAX / ECX / EDX rotation from row 216 on, and `mov eax,ebx` in front of `lea edx,[ebx+1AD0h]`. Four forms of the owner / car
   assignment on top of it: 44, 44, 81, 185. CarPosition() for the third position copy: 197.
L3 0x5B670. The game stores `inv` directly; ours builds a temporary and copies it. Written directly (`CVec2 inv(a, b)`), inv.x takes the XMM register that the
   game gives to 1.0f, 290. inv as `float inv[2]` 322-401. Get() on either factor, or a named 1.0f, makes no difference (290).
   In the game the colours (0x20 bytes) stand in front of far2 / offB: their count must be at least as dense, i.e. 32 references or more instead of 26 if
   those have 8. By finding (1) three more asm blocks in their scope would give that. Not built.
L4 0x10FCE0. The natural `CVec2 d2 = *s - *r;` has one 8-byte slot too many because d2.x is reloaded from memory for the second half (reference 5 of d2),
   so d2 lives across the first half and cannot share. Ours keeps 0.0f in XMM7 there; the game makes it again (0x10FCE0 rows 47, 90, 147). So this is the
   zero's register, not the slot. No effect: clamp helpers, named zero, division forms (211); `lo` by memset or as an int 0: 127, frame right (m13v's form);
   8 symbol counts on that: 127, then 147-159.
L5 0x5F0A0. In the game the colour has the most references (5) and stands lowest; in m16r's 24 form `uses` is written in two equal arms and so counts more.
   The equal arms are therefore probably wrong, and the slot row is not a separate problem. No form tried.
L6 0x115130, slots only (plus `add eax,30h`, one fmul order, one pad). Members of the game's two 0x10 slots: {car pos, first rv, second rv} at 0x90 and
   {nd, first pos, second `at`} at 0x80. The model gives the game's order only when nd's slot is MADE before the car position's, and one more slot is made
   before myPos's (12 of 720 orders). No natural change of one or two counts gives all 25 slots; the best is 24 of 25: car pos one reference fewer AND one pool
   vector joined with a temporary of the car loop. No source form found, none built for it.

5. MERGE ITEMS
 - docs/research/ltcg-matching.md "s1x: how C2.Dll orders stack slots": add findings (1) and (2).
 - rules file: "(s2x) An asm block counts only ESCAPING locals; a stand-in that pins a pointer parameter (CONV_STACK) changes the caller's slot order. One case,
   0x115130 159 -> 109. Check the pins (tools/ptrescape.py, PINNED-OURS) before slotorder.py --what."

6. CHECKS
 progress.py vehicle/surfaces.cpp --no-map: 4165 / 4254 for the whole tree (other agents' work included; none of it mine). tuscore --cmp surfaces: only 0x115130
 changed, 0 lost; game_010: 0 changed, 0 lost (both run again after the last edit). annbind: no hit. gate.py s2x: 0 errors, 0 warnings.
 No relink used (0 of 2): no new match. difftest and fieldcheck not run: no function's code changed.

7. DEVIATION FROM THE BRIEF: 0x5CA10 took 69 builds against a limit of 60.
8. BEHAVIOUR: unchanged, no bug found.
9. FILES CHANGED: harness/vehicle/surfaces.p525.cpp (0x125100 stand-in reads its vector, no pin); notes only: src/vehicle/surfaces.cpp (0x115130),
   src/game/game_010.cpp (0x5CA10). Scratch tools in build/agent_s2x: var.py (variants with score, other rows, slots), obj.py / perm.py / cre.py (search for the
   counts or creation order that give the game's slots), mem.py (slot of each paired row).
