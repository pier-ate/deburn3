s3x (Opus escalation, 2026-12-25): 1 of 9 matched, 2 improved, 6 unchanged, 0 lost

1. TABLE ("before -> after" is what is in src)
va       | size | before -> after | status | builds | note
0x34130  | -   | 42 -> 29       | NONMATCHING | 51 | colour read through a reference behind the fade; left: case 5's x87 steps one place late against the vector stores, case 4's lit.w * seg->v order (6 forms no effect)
0x1A3470 | -   | 52 unchanged   | NONMATCHING | 7  | registers (path / node / point index), not slots; without CONV_EXPOSE(path) 77-221
0x2EF90  | -   | 16 unchanged   | NONMATCHING | 11 | two scheduling rows only (xorps, one load); 10 forms of the c0 / v1c stores 16-75
0x32020  | -   | 87 -> 80       | NONMATCHING | 47 | the loops use copies of k and vLo made after the join
0x112E70 | -   | 119 -> 0       | MATCH (harness, and whole-program relink) | 37 | contains two MATCH_VOLATILE reads of `pair` and one member re-read through a reference
0x5F0A0  | -   | 59 unchanged   | NONMATCHING | 16 | best scratch form is still m16r's 24
0x5CA10  | -   | 60 unchanged   | NONMATCHING | 25 | see L3
0x123FD0 | -   | 475 unchanged  | NONMATCHING | 6  | one set only; see L4
0x10FCE0 | 371 | 89 unchanged   | NONMATCHING | 7  | one set only; see L5
0x1205E0 | -   | 0 -> 0         | MATCH kept  | 2  | a pin dropped (needed for 0x112E70)
Sizes are left open where I did not record them.

2. FINDINGS (evidence is one function each unless stated)
 (1) CONV_STACK_ASM on a pointer parameter of a callee (real body or harness copy) makes the callers' vectors escape and moves their slots. 0x1205E0's pin on
     `point` did that to 0x112E70. Two callers in the driver that pass their own locals give the same stack convention without the pin.
 (2) A member read again through a reference (`const CMatrix *&modelB = slotB->model;`) gives the game's register copy (0x112E70, 0x113153).
 (3) A local read through a reference (`CVec4 &colour = segColour;`) makes `colour.w * fade` multiply in the register that holds colour.w (0x34130).
 (4) `x2 = x * one` copies made after an if/else join give the game's single spill behind the join (0x32020).
 (5) A stack parameter re-read from its home at late calls frees its register web from those calls' wishes (0x112E70, `pair` EDI -> ESI: 0x113553, 0x1135BA).
     Only the volatile form did it; res, own local, reference and helper gave 187-356.
 (6) `slotorder.py --load T --what` prints the original table first and the changed one after the line `with ..`.

3. LEADS
 L1 0x32020: 1.0f must beat `inv` for XMM4 (keys 159 / 166). A volatile k2 gives that at the same score 80; arms in the order vHi, k, vLo give
    XMM0/2/3 (90, fewer other rows). Not combined successfully.
 L2 0x5F0A0: without the equal arms, with the car tested first (helper, two references, or written out), i goes to EDI and request index to EBP: 113-119. The
    pair compared as __int64: 143-164 (63 with the colour first). With CONV_EXPOSE(i) added: 98. So dropping the equal arms does not by itself give the
    game's colour slot: s2x's lead L5 is neither confirmed nor usable as it stands.
 L3 0x5CA10: a copy inside the difference (`out = CVec2(p.x - q.x, p.y - q.y); return out;`, as 0x485F0's matching source has) makes 0x5CA10 130
    instead of 146 without the span / dir references, and 165 dead locals then give 29. s2x reached 29 with the same and with other counts, so this does not
    locate the missing symbols. Still 29 with the same left-overs (two dot products, two `+ a.x` orders). The axis as two floats: 486-559 (other slots).
    The dead locals were a measuring device; nothing of this is in src.
 L4 0x123FD0: our 0x12E450 has the game's shape (0x12E452 calls 0x129770 first), so 475 is the true score. The frame is 0x10 too big and doImp stands at 0x1C
    (game 0x34). References for the wheel position 477, position copied by its row 475. `bool doImp` 389, NOT taken: the game stores a dword there.
 L5 0x10FCE0: natural d2 211, through a copying difference helper 199-201, d2(s->x - r->x, ..) 104, d2 computed again for the second half 379, a
    reference for the second half no effect. I ran regorder on the 89 form: d2.y (key 221) is coloured before d1.x (188) because it is reduced in place.
    The game loads it from its slot, so the reduced form in src cannot be right; the zero's register stays open for the natural form.

4. CHECKS
 - tuscore against the state before the batch: surfaces 1 gained, render_004 and render_007 1 better each, playercarrumble unchanged; 0 lost in all four.
 - Relink s3x1 on ltcgfull_i21 (surfaces + playercarrumble): 4160 -> 4161, gained 0x112E70, lost 0.
 - Relink 2: s3x2, the final sources of all four src files: 4160 -> 4161, gained 0x112E70, lost 0.
 - difftest: 0x34130 SAME (76 % covered). 0x112E70 and 0x32020 WEAK (85 % / 99 % covered), so not clean: only weak differences, which I did not trace.
   0x1205E0 DIFF, with the same counts on the i21 snapshot, i.e. from before this batch. Its instructions agree; the game compares with the .data float
   0x3EBF68 (2.0), ours with a literal. One reference to that address in the XBE. Probably the tool's random globals; I did not prove it.
 - fieldcheck: 0x34130 clean. 0x32020 one FLOAT row (-1 against 0 at +0x1d); constset finds the same constants on both sides, so a register pairing.
 - switchcheck, argroles, annbind: nothing for these functions. gate.py s3x: 0 errors, 0 warnings. xcuvals was not run.

5. BEHAVIOUR: no change intended.

6. MERGE ITEMS
 - docs/research/ltcg-matching.md: findings (1)-(5). docs/RULES.md: one line for (1).
 - 0x1205E0: 2.0f could read a named global at 0x3EBF68 (.data) instead of the literal; not tried.
 - harness/vehicle/surfaces.impulse.cpp has no comment on the dropped pin; the reason is in src/vehicle/playercarrumble.cpp.

7. FILES CHANGED
 src/render/render_004.cpp, src/render/render_007.cpp, src/vehicle/surfaces.cpp, src/vehicle/playercarrumble.cpp (0x1205E0 only),
 harness/vehicle/surfaces.impulse.cpp, harness/vehicle/playercarrumble.drv.cpp
 Split corrections: none. symbols.csv rows: none.
