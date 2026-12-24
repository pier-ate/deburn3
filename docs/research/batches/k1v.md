k1v (Opus): traffic, world, game modes, assets, app, profile + scan of j1v's rules
STATUS: complete

RESULT: no new MATCH, 0 lost. RenderTraffic 0x1A4710 149 -> 5 in the harness, 152 -> 5 in the link. 11 functions built, 1 improved.

va | insns | status | builds | note
0x1A4710 | 913 | NONMATCHING 149 -> 5 | about 125 | changed in src. Over the 40-build limit: every batch was still improving
         |     | (430, 325, 62, 30, 10, 5); the last two batches (24 builds) gave nothing and I stopped.
0x1C340 | 485 | NONMATCHING 189 | 37 | see lead L1
0x1A3AE0 | 294 | NONMATCHING 44 | 24 | 39 with `int next = ++world->m_section;` in case 7; NOT applied: it then lacks one of the game's two movzx
0x156AB0 | 163 | NONMATCHING 45 | 14 | sums through arrays / matrices, order of the rows after the loop: 98-179
0x125E20 | 358 | NONMATCHING 141 | 13 | rule 1 below on every pair of scalars / vectors: 147-266
0x26C20 | 34 | NONMATCHING 7 | 24 | g_session as g_game.current (the same object, 0x4D5370), owner->Slot7() as in the copy inside 0x26050
0x21790 | 56 | NONMATCHING 11 | 12 | folded null tests, addresses from the file array / callback slot: 11-39
0x2B690 | 366 | NONMATCHING 18 | 38 | volatile accesses fold as well; a separate local takes EDI (72)
0x2A720 | 315 | NONMATCHING 21 | 98 | over the limit; count / id order x racer index x score forms; plain global or member give the same code
0x1A13F0 | 653 | NONMATCHING 5 | 55 | over the limit; 1 with a literal 5000.0f, but that costs AwardTotal 0x17DBE0 its link match (f39d): not applied
0x1AE340 | - | NONMATCHING 89 | 33 | needs an unaligned entry; every form that gives it loses 6 matches or scores 172
Read only, nothing built: 0x166C90, 0x1C8F70, 0x19FFA0, 0x167150, 0x1EFE0, 0x25CC0, 0x19D400, 0x23DE0, 0x13D10 (their notes list
130 to 2,000 earlier forms each). Not started: 0x1AB820 and 0x1ADD60 (link score = harness score, so the harness is not at fault).

PART 1, SCAN: 171 unmatched functions with a score of 30 or less outside my folders; 116 of them went through the float-chain
commuter (build/agent_k1v/commall.py, class operands never swapped), about 1,400 variants: NO improvement in any function.
Log build/agent_k1v/commall.log. Rules (b) and (c) were NOT tested; sumorder.py and slotscan.py were not run (own row classifier
instead, build/agent_k1v/symp.txt). Candidates left for them:
  crossed slots: 0xDAED0 0xED530 0x149DB0 0x50A70 0x367C0 0x54700 0x4FCA0 0x110AF0 0x4D310 0x1987A0
  crossed XMM:   0x19A10 0xEFF90 0x12A210 0xD4080 0x1792F0 0xC07E0 0x50F60 0x117520 0x1CC910 0x31AB0 0x2EF90 0x130C80 0x17CBB0 0xCA8F0

RULES (one function each so far, 0x1A4710)
1. Two values computed together and always used together can be one object in the game. Their slots then cannot be shared with
   short-lived scalars, and every later slot moves. Near / far squared LOD distance as `float lodDist2[2]`: 325 -> 56. The model box
   as one struct: 430 -> 323. Sign: our frame is 0x10 bigger than the game's, or a uniform slot shift.
2. j1v rule 1 can look wrong on its own: one shared vel / origin pair scored 430 against 149, and is right once rule 1 is applied too.
   Test it together with the frame size, not alone.
3. One counter `i` declared outside several loops (30 -> 10): only for the loops whose counter sits in the same slot in the game.
4. A copy loop whose pointer sits at a member's offset (`[ecx-8]`, `[ecx]`) is a walking pointer to that member, with the counter
   cleared before the count test (10 -> 5).
5. Do not write a local CVec4[2]: the harness expands its constructor, the whole-program link calls the array constructor iterator
   (0x1A4710: harness 5, link 297). A struct of two CVec4 has no such call.

LEADS
L1 0x1C340: the game clears `level` (xor ebp,ebp, 0x1C4CF) after the `id == 0` test in UnlockByKeys, not before FindVehicleIdByKey. That
   form scores 226 because EBP is then free and `any` takes it.
L2 [k + ids] against [ids + k]: the same one-byte operand order is left in 0x1A4710, 0x1A3AE0, 0x1A13F0 and 0x18CBC0 (vehicle/vehiclemodel,
   score 2). About 11 forms in 0x1A4710 and 34 in 0x1A13F0 do not move it. A cause found for one is worth trying on all four.
L3 0x1A4710: the two LOD products load [view+0x90] first, the game the global.

CHECKS: tuscore 57/66 at 0 before and after, 0 lost. switchcheck, constset, argroles, annbind: no rows on 0x1A4710. branchmap --slack 0:
no rows on the 11 functions. storec: 8 rows, all on 0x1A13F0, read by hand: a false alarm. Our loop pointer sits 4 bytes lower and the
constants sit in other registers; with both taken into account every field gets the game's value.

LINK
k1v_a (snapshot ltcgfull_i9, CVec4[2] form): gained 0, lost 0; 0x1A4710 152 -> 297 (rule 5), so that form was replaced.
k1v_b (final form): 3928 -> 3928, gained 0, lost 0; 0x1A4710 152 -> 5, 0x1A2B20 29 -> 27. It adds one symbol, SModelBox's
constructor; none of the symbol-count flippers moved.

PROCESS: I started k1v_b once without waiting for the result of the running-link check, while k1b_a was linking (about 11:58:42). I
stopped my own link soon after and started it again behind build/agent_k1v/gated.py, which waits until no other relink runs.

UNSAFE CODE: none added. BEHAVIOUR BUGS: none found. MERGE ITEMS: none. SYMBOLS: none.
FILES CHANGED: src/world/trafficmodels.cpp
