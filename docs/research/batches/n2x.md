n2x (Opus): 0xF31E0 DrawGlobe -> MATCH; 0xB0AC0 (32) and 0x4A740 (329) unchanged

va      | insns | before -> after | status      | builds | note
0xF31E0 | 2094  | 110 -> 0        | MATCH       | 28     | harness 8/8; whole-program relink on build/ltcgfull_i27: 4,232 -> 4,233, 0 lost
0xB0AC0 | 176   | 32              | NONMATCHING | 42     | 40 forms in place and 72 in one link; none below 32
0x4A740 | 319   | 329             | NONMATCHING | 23     | m14r's lead rebuilt (382) and 21 more forms; none below 329
Matched 1 of 3. Builds = every single variant (controls too) plus one per many-forms link. Traced links are not in that number (0xB0AC0: about 10).

0xF31E0, THE FOUR SPOTS OF m67x
 (a) 0xF33F2, `pitchDeg * weight` loads pitchDeg first: one variable `weight` for the sprite's alpha, the grid lines' brightness and the globe's share of the flattened
     position. It is numbered before pitchDeg then. Plain C++; the three uses do not overlap.
 (d) 0xF49B7, order of three reloads: no local for the last flush's count (`Flush2DInline(g_2dBatchCount)`).
 (b) 0xF3664-0xF36CC, the constant 1 in a register, and (c) the padding behind it: made by the HARNESS, not by the source. The driver's BindShadowTexture wrote two
     globals of its own; the game's (0x43BF0) sets four stage states. With the real body in the driver 100 -> 0.
 The driver also keeps two unused globals: without them (d) comes in another order there (14). The whole-program link does not need them.

RULES (merge items for docs/RULES.md and docs/research/ltcg-matching.md; I did not edit those files)
 1. Before working on a near miss, score it in the newest whole-program link (dllcmp.py / fullscore.py). Rows that only the harness shows belong to the driver, not to the
    source. 0xF31E0: 110 in the harness, 16 in build/ltcgfull_i27; two of its four spots were not there. 0xB0AC0: 32 in both.
 2. A stand-in that is much shorter than the game's callee can leave a constant in a register behind the call. 0xF31E0: the real BindShadowTexture alone 100 -> 0; with
    the real BeginDebugDraw and ResetAlphaBlend as well 8; with RenderWare's state arrays undefined +12. Why the short one did it was not traced.
 3. One variable for values whose uses do not overlap changes operand order, because it is numbered where it first appears (0xF33F2).
 4. Register order: one more value named in a block raises the key of the variables used there. 0xB0AC0: count 31 -> 33 with the board id or the status named.
 5. C2.Dll 0x10782978: before a round only values with fewer than two references are given up; a value whose saving is 0 or less goes to the end of the list first and
    is given up when it is taken again (0x107896f0). Read in the compiler and seen in the trace of 0xF31E0.
 6. A many-forms link with a member function rewritten as a free one is not a test of its forms. 0xB0AC0: the control scores 167 there against 32, and the loop head
    `i = 0, count = 0` equals the control there but scores 80 in place. In place a build takes about 0.5 s: build/agent_n2x/sg.py.

LEADS
- 0xB0AC0: the names pointer (key 28) must be taken before count (key 31). Two values fewer in the block of the request (it uses 0, index, this, 2, count, 1), or one more in
  the block of the list store (16, pointer, count) or where the pointer starts (nothing else there).
- 0xB0AC0, OPEN: 18 loop forms (struct for list and names, flat array, slot pointer, copy helpers, declaration orders ..) were only built in the many-forms link, which rule 6
  says proves nothing. They are ready to run in place: `python build/agent_n2x/sg.py build/agent_n2x/f_b4.py`. Free memory stayed below 1.8 GB, so I did not build them.
  They would bring the function to its limit of 60.
- 0x4A740: nothing new.

CHECKS
- progress.py --no-map: fe3d.cpp 8/8, C_vt_003ABF9C.cpp 14/15, C_vt_003AB368.cpp 25/27. tuscore.py --cmp: 0 lost in the three files.
  0x4B4D0 50 -> 0 shows up there too: that is n5x's work, not mine. One comment in C_vt_003ABF9C.cpp was shortened after its last build.
- Relinks: 2 of 2 on build/ltcgfull_i27 (n2x_a without scoring, n2x_b scored: gained 0xF31E0, lost 0). No null relink was run.
- difftest.py 0xF31E0: SAME, 94 of 94 trials, 61% of the blocks reached.
- 0xF31E0: datacheck, constset, argroles, switchcheck, xcuvals --operands: no rows. annbind 0.
- gate.py n2x: 0 errors, 1 warning: the driver's g_rwBoundTexture (0x75DB70) also has the names g_2dBoundTexture and g_rwXbStageTexture; src/render/shadow.cpp uses the same one.
- fieldcheck had nothing to test (it skips matching functions). Not done: a full-tree progress run, any PC build, a play test.
- Memory rule broken once: the last progress.py of C_vt_003ABF9C.cpp linked with about 1.6 GB free. My command went on after the wait for 1.8 GB had run out.

BEHAVIOUR: no difference. The source changes in DrawGlobe only name values differently.

FILES CHANGED
 src/frontend/render/fe3d.cpp            DrawGlobe, its annotation
 harness/frontend/render/fe3d.drv.cpp    BindShadowTexture = the real body
 src/frontend/online/C_vt_003ABF9C.cpp   comment only (0xB0AC0)
 src/render/C_vt_003AB368.cpp            comment only (the annotation of 0x4A740; n5x works in the same file)
Scratch: build/agent_n2x/ (notes.md, specs, tools), build/relink/n2x_b.
