i4o: online menu screens, pass 3 (Opus)

baseline = build/agent_i4o/base.json (300 functions, 252 matching; last harness builds, 2026-12-24). Harness: 252 -> 256, 0 lost.
After the FreeInline change in include/frontend/feheap.h (i4w's push tie) every frontend/online TU was rebuilt: no change other than my own.

== Results (harness scores)
va | size | status | attempts | note
0xAF090 | 153 insns | MATCH (42 -> 0)  | ~4,000 generated | cell pivots are CVec2 temporaries inside the loop, box vectors in their own block, (-1, -1) pair built before m_1c. NOT in the link (33, see below)
0xAE800 | 344 insns | MATCH (194 -> 0) | ~4,500 generated | block from the title mark to the icon, header store order, row records in full, g_feTextures escaped in the harness
0xA86D0 | 215 insns | MATCH (75 -> 0)  | 408 generated    | nine macro copies are one unrolled `for`, m_4c before text, header store order
0x96520 | -         | MATCH (10 -> 0)  | 1 (i4s's recipe, its merge item A) | PollLinkDrop: the dead m_14 read, volatile, written after the stamp
0xB1660 | 213 insns | NONMATCHING 224 -> 7  | ~12,000 generated | struct 8 bytes short (behaviour bug), `first = i * 5` after j. Left: three head stores rotated (+0xC90, +0xC98, colsB[4].flag)
0xA4220 | 286 insns | NONMATCHING 266 -> 18 | ~1,400 generated | `at` is the centre moved in place; ic store order. Left: one product's x operand order, one temporary's slots
0x96BA0 | 215 insns | NONMATCHING 253 -> 42 | ~4,800 generated | `draw` flag tested after the switch; BoardRowText's record copy. Left: the head: the game's 0.0 register is live before the 150.0 store
0x977D0 | 192 insns | NONMATCHING 93 -> 56  | several hundred | list setter per arm, items by reference (93 -> 60), SetupPanelEx this-on-stack caller in the harness (60 -> 56). Left: ours pools 0 in ECX
Read, nothing new found: 0xABE10 73 (item 2: the game re-tests the loaded flag, `sete cl`; i1o's 16 forms stand), 0xAEE30 57 and 0xAF380 28 (this and
index in swapped registers in both), 0xB0AC0 32 (count and names cursor swapped EDI/EBX), 0x9FA60 10 (the notes in the source stand).
Not worked on: 0x9BF20 2, 0xA3460 10, 0xA2C20 8, 0x9EE60 6, 0xA0BF0 2, 0xA6140 2, 0xA76D0 3, 0x95190 39, 0xA9D10 93, 0x932B0 97, 0x9D580 109, 0x8E8D0 142,
0xA30D0 172, 0xA4CB0 198, 0xA9A90 217, 0x95510 262, 0xA3D80 300, 0xAA4D0 327, 0x96FE0 389, 0xA1AC0 518, 0x8F580 640, 0xACB90 666, 0x9CB60 705, 0x90FC0 918,
and the harness gaps 0xB15A0 19, 0x97520 9.
Leads: 0xA3D80: every stack slot is 4 off and the game pops WStrNCat's argument per call (`add esp,4`) where ours merges two (`add esp,8`).
0x96FE0 copies the same template record as 0x96BA0 (rule 6's TU). 0xA1AC0 and 0xACB90 start with a long run of header stores like 0xA86D0: try bat4.py.

== Relink (build/relink/i4o over build/ltcgfull_i3, seven changed src files): 3838 -> 3841
gained 0x96520, 0xA86D0, 0xAE800, 0xA01F0, 0xA05B0 (the last two: i2o's sources, newer than the snapshot).
0xAF090 not gained: 169 -> 33, 153 = 153 instructions. In the link the zero sits in XMM2 (game XMM4) and three constants are not kept in registers over
  the loop. Probable cause, not tested: Func_ED140's real body clobbers more XMM registers in our link than in the game (esc418 made the harness one precise).
lost 0x186030 (corona.cpp, not mine): one swapped pair of constant loads (score 6). It differs in 14 of the 32 other relinks in build/relink, among them
  ones from other agents that do not touch it, and matches in the full runs i1-i4, so it follows the link's state; I did not find what flips it.
lost 0x3D690 (graphicsmgr.cpp, not mine): `not emitted`, its source changed after the snapshot (i4s reported and checked the same).

== Behaviour fixes
1. 0xB1660: SSettingsCell lacked the 8 bytes at +0x38: text size, font, text and +0x4C were stored 8 bytes too low (+0x38..+0x44; the game stores
   +0x40..+0x4C: 0xB18E8 mov [edx+0x68], 0xB191B movss [edx+0x60], edx = cell - 0x20). The settings table's texts were never set.
storec: the six 0xA1AC0 rows are false (values per field agree: +0x3A0 = 0,0, +0x3B0 = 24, +0x7E0 = 0.5,0.5; only the base registers differ).
The 0xACB90 row (+0x0: ours stores 7.0f through a pointer) is NOT traced: open.

== Rules
1. A CVec2 temporary with constant components written inside a loop is stored once in FRONT of the loop (0xAF090): a pair of constant stores
   to the stack before a loop is not proof of a function-scope local. Read the scopes from the slots: temporaries and locals whose scopes
   do not overlap share slots, so a slot used for two things = two blocks (0xAF090 42 -> 19, 0xAE800 194 -> 147).
2. A buffer that shares slots with vector temporaries on both sides lives in its own block, from the statement where the temporaries move to
   another slot (0xAE800: `{ char name[13]; .. }`).
3. A vector whose x is read back from its slot, changed and stored to the same slot is the SAME variable changed in place (`at.x += 10.0f`),
   not a second vector built from the first (0xA4220).
4. A global pointer loaded only after a run of member stores (ours hoists the load above them) = the global is address-taken: escape it in
   the driver (g_feTextures, 0xAE800 42 -> 0). It also fixed the order of the vector stores in front of the load.
5. Repeated records written out by a macro whose later copies store in another order than the first ones: write a plain `for` and let VC unroll it
   (0xA86D0 rows 3-8).
6. Two switch arms that share a clear block whose index is NOT folded (`imul eax,edx,0x3C` in the i == 0 arm): the arms only set a flag, tested
   after the switch (`if (draw) {..} else {clear}`). VC threads the jumps, which also gives the game's block layout (0x96BA0 253 -> 47).
7. `lea ecx,[ebx+ebx*4]` once per outer iteration = a named `int first = i * 5;` (0xB1660's second nest, 150 -> 86 for the function; declared after
   `int j = 0;` it also takes the game's place behind the inner counter's xor).
8. Tool: build/agent_i4o/bat4.py (many bodies of one member function in one link, 6-25 forms a second instead of 1-3, with an order search over
   independent stores; it found 0xA86D0 in 44 s). Large bodies stop inlining RawAt<> there: write the plain cast in the generated text, RawAt in src.

== Split corrections: none.   == Symbols: none new.

== Merge items
A. Coordinator's lead 1 (harness copies of the push: online_standins.h:322, ABE34.enter, ABE54.help, ABF94.act, AC0C0.drv, xblserver.drv): not changed.
   No unmatched function I looked at shows the ECX/EDX tie; I did not scan for others.
B. Func_ED140's XMM clobbers in the link (see 0xAF090 above).

== Unsafe forms
0x96520: `*(MATCH_VOLATILE int *)&g_xnetLink.m_14`, a dead read with no effect on behaviour (the project's MATCH_VOLATILE macro). No others.

== Files changed
src/frontend/online/: C_vt_003AC094.cpp, C_vt_003ABF34.cpp, C_vt_003ABF9C.cpp, C_vt_003ABE04.cpp, C_vt_003ABF84.cpp, online_004.cpp, xblserver.cpp
harness/frontend/online/: C_vt_003AC094.slot0.cpp (g_feTextures escaped), C_vt_003ABE04.activate.cpp (exported SetupPanelEx caller)
No other driver includes the two harness files. No shared header changed.

== Checks
all.py cmp against base.json after the last edit: 8 functions changed, all better, 0 lost. annbind clean. switchcheck: two weak ARMS? rows (0x96FE0,
0xAEE30, neither changed by me). constset and argroles on the eight changed functions: 0 rows.
