i1o: online menu screens (Opus)

5 new MATCH, 5 improved, 0 lost. before = build/coord/base_i (same as build/agent_i1o/base.json).

== Results (harness scores)
va | size | status | attempts | note
0x92B30 | - | MATCH (97 -> 0) | ~50 | `return` after case 9, `break` after case 7; no name local in case 7; the two stores in both arms
0x923F0 | - | MATCH (226 -> 0) | ~200 | `break` after the back cue of cases 0 and 1 (48); case 19 calls PollDialog19, an equal twin of PollDialog4 (0)
0xA6820 | - | MATCH (87 -> 0) | ~90 | alloc + conversion whole per arm; the cue's played arm frees the text and returns
0xB3340 | - | MATCH (148 -> 0) | ~110 | real members instead of byte-offset locals; list pointer set per arm after the count
0xB1190 | - | MATCH (128 -> 0) | ~1000 | real members, one inline SetListPos, the reload + list + sound tail whole in every arm, row counts in locals
0xB0AC0 | - | NONMATCHING 137 -> 32 | ~300 | real lobby / buddy callee bodies in the harness, buddy arm tests its own result. Left: count EDI / cursor EBX swapped
0x95190 | - | NONMATCHING 117 -> 39 | ~230 | a whole FeSetPrompt per text, start sound's first arm returns, timer local. Left: the 0xB27 load at the function's end
0x9AFE0 | - | NONMATCHING 114 -> 76 | ~140 | bodies through inlined InitChoice / InitRange. Left: header keeps 5 in ECX; style 5 not forwarded
0x9B530 | - | NONMATCHING 283 -> 131 | 1 | same helpers
0x9BBA0 | - | NONMATCHING 342 -> 121 | 1 | same helpers
0xAEE30 | - | NONMATCHING 57 | 32 | parameter orders, static form (108), real GetCarId / WStrNCpy, id locals / helper: none moves it
0xABE10 | - | NONMATCHING 73 | 17 | item 2's `enabled = !connected` always folds (best 72, not applied)
0xA4CB0 198, 0x9D580 109, 0xAA4D0 327, 0x932B0 97, 0x9EE60 6, 0x8F580 640 | unchanged | 19-77 each | only the return/break climber (build/agent_i1o/rball.py): no gain
0xB1660 224 | not-attempted | source read only
0xAF380 28, 0xAF090 158, 0xAE800 194, 0xA05B0 238, 0xA4220 266, 0x9E880 14, 0x9C910 16, 0xB15A0 19, 0xB1EA0 23,
0x97EE0 22, 0xA16E0 14, 0xA2C20 12, 0x9FA60 10, 0xA01F0 43 | not worked on by hand (budget)
Already better in the link snapshot ltcgfull_h20 than in the harness: 0xB15A0 (0 there), 0x97520 (0), 0xAE800 160, 0xA3460 285,
0xA3D80 275, 0x9CB60 637, 0xA9A90 185, 0x995F0 268: repair the harness before tuning these.

== Rules
1. `return` vs `break` at the end of a switch arm (or after an inlined cue) decides which copy of a merged tail survives
   (0x92B30, 0x923F0 226 -> 48, 0xB0AC0).
2. Two arms the game keeps apart although both call one address = two equal functions folded by /OPT:ICF (0x923F0 48 -> 0).
3. A tail the game reaches with `push reg; jmp` from several arms = the whole tail written in every arm, no goto. A goto gives
   one copy and other registers (0xB1190 90 -> 35).
4. `a.pos = ..; a.count = m_total` through an inline helper with int parameters makes the count an int (dword) load between
   the adds (0xB1190; the store pair written out loads a word).
5. Byte-offset pointer locals (`(T *)((char *)this + n)`) take callee-saved registers; declare the members (0xB3340 148 -> 35,
   0xB1190).
6. Menu rows are inlined COption::InitChoice / InitRange with BodyDisabled as an argument, one whole call per arm (0x9AFE0
   family). Candidates elsewhere: any SMenuBody filled field by field (grep `->m_0e =`).
7. The call result of a comparison in a local, adjusted afterwards (`rows - 1`), puts the adjustment after the other operand
   (0xB1190 6 -> 0).
8. A call result tested before stores common to both arms = the stores written in each arm (0x92B30 3 -> 0).

== Behaviour bugs
0xB0AC0: with a page above 2 the game shows the result prompt (`jne 0xB0C46` at 0xB0B8D); the old source returned without it.
Fixed. Probably unreachable (the pages seem to be 0-2).

== Split corrections
none

== Merge items
- include/frontend/online/screens_C_vt_003ABE34.h and screens_C_vt_003ABF9C.h: padding members (m_pad04, m_pad118, m_pad0f6)
  replaced by named members. Size and every other member are unchanged, but this goes beyond "added declarations only": please check.
- screens_C_vt_003ABF94.h: added PollDialog19().
- InitBodyChoice / InitBodyRange now exist as TU-local copies in ABF1C and ABECC (ABE84 has InitBodyChoice): could move to a header.
- 0x923F0 without ICF calls two addresses in the whole-program link (address-only difference; B3_LTCGFULL_ICF=1 folds them).

== Files changed
src/frontend/online/C_vt_003ABF94.cpp C_vt_003ABFA4.cpp C_vt_003ABE34.cpp C_vt_003ABF9C.cpp C_vt_003ABECC.cpp
src/frontend/online/C_vt_003AC094.cpp C_vt_003AC0F0.cpp (notes only)
include/frontend/online/screens_C_vt_003ABE34.h screens_C_vt_003ABF94.h screens_C_vt_003ABF9C.h
harness/frontend/online/C_vt_003ABF9C.drv.cpp C_vt_003ABF9C.b0ac0.cpp C_vt_003ABF9C.buddy.nogl.cpp

== Checks
progress --force + tuscore --cmp on the seven source TUs and on ABF34 and screens_019, which use the changed headers: 0 lost.
AC170, AC1CC, loadscreen, screens_017 had no baseline file; all their functions score 0.
argroles: 10 functions, 233 paired call sites, no rows. constset: no rows. switchcheck: 14 SAME; NONMATCHING only ARMS? (weak) on
0x932B0 and 0x995F0, neither changed here. annbind 0, websubst_check 0 bad.
No relink was run: the link effect of these changes is unmeasured.

== Symbols
none
