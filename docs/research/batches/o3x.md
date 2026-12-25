Batch o3x (Opus escalation), 2026-12-26: 0xF2010 InitFeGlyphUvs (PS2 map: CB3Button2dObject::Construct()), src/frontend/render/render_001.cpp

RESULT: 1 of 1 reached MATCH, in the harness and in the whole-program link.

va       | size (insns) | before -> after | status | builds                                                      | note
0xF2010  | 0x122 (65)   | 6 -> 0          | MATCH  | 19 (4 compile-only benches, 10 partial links, 5 TU builds)  | aligned entry: an 8-aligned local that leaves no code + a dropped call from an aligned function
Relinks: 2 of 2 on build/ltcgfull_i29 (o3x_1, and o3x_2 with the final code; only comments changed after it).
  both: 4248 -> 4248; gained 0xF2010, LOST 0x1B64E0 CXNetLink::UpdateUsers (score 2: two independent loads swapped, `mov ebp,[esp+0x18]` / `mov bl,[esp+0xf]`). TO DECIDE BY THE COORDINATOR.
  It is on the list of known flippers (build/coord/i_common.md:21) and differs in 11 earlier relinks (i3s_a, i3s_all, k2v_i, k2x_p4, k3c_a, k3c_b, m34x_a, m5x, m6x, t7x_1, t7x_2), but it matches in i29
  and in the recent relinks o5x_3, o4x_2, o4x_3, o4x_5 and n14x (on i29 by their brief), so on this snapshot it is my change that turns it. Its file is not touched. The compile order in front of it is the same as in
  the snapshot (order.py: it is function 601, the first difference is at 1669), so I suspect the number of symbols in the program; not checked. The next full link has other symbol counts, so
  whether it turns there is open. If it does, the places to vary are the helper's host function (SetupFlagBox, DrawFeButtonSprite or main instead of SetupButton) and the helper names; not tried,
  because both relinks were used.
  The callers' files in o3x_2: src/frontend/loadscreen.cpp 44/44 and src/game/gameobj.cpp 53/53 at score 0; src/frontend/render/render_001.cpp 5/5.

WHAT IT WAS
LTCG had made 0xF2010 an ALIGNED ENTRY (rule R7b): it trusts its caller's stack, and such a function keeps its register saves at the entry, so `push esi` stands right behind `sub esp`
and the scheduler puts it between the two xors. Two things are needed:
 1. an 8-aligned object of its own (weight 2). Now `CVec2 imageSize(krButton2dObjectL2ImageSizeX, krButton2dObjectL2ImageSizeY);` it leaves no code.
 2. a caller that is itself aligned. The only call left in the game (0x63050) is not. In our source it is a call that VC drops:
    `static __forceinline void RebuildGlyphUvs(bool rebuild) { if (rebuild) InitFeGlyphUvs(); }`, called with false at the end of SetupButton 0xF2140. The alignment pass runs on the call graph AS
    WRITTEN, before inlining, so it sees the edge SetupButton -> RebuildGlyphUvs -> InitFeGlyphUvs although no instruction is left of it.
The compiler's own flags in o3x_2 (tools/alignpass.py --dump build/relink/o3x_2): 0xF2010 entry, weight 2, own aligned object; RebuildGlyphUvs entry+pad, weight 1; 0x63050 none, weight 1;
0x15A60 none, weight 0. All agree with the game's frames.
What is proven and what is not: the mechanism is proven for our link. That the ORIGINAL had a second reference in an aligned function is my inference from it; where that stood, or whether it was a
debug path, a dropped branch or a taken address, the game does not show. RebuildGlyphUvs is therefore a matching device and is marked as one in the source.
Rule 98 of i_common.md ("a match resting on an aligned local while the game has no `and esp` is false") was written for matches that hold only in the harness. This one holds in the link as well.

(a) WHAT LTCG TESTS (C2.Dll 13.10.3077, base 0x10700000)
- 0x107758F4 keeps the saves at the entry if fn+3Ch > 0, or fn+90h & 3, or fn+8Ch & 40180h, or symbol+20h & 1400h, or a global switch is off. Otherwise the shrink-wrapping pass 0x107952EF places them.
- fn+3Ch: 0x10775867 leaves 8 only for an aligned entry (node flag 800h). An own aligned object (fn+8Ch & 400000h) sets the realign bit fn+46h & 1 (`and esp`) in every other case.
- The node flag decides, not the order in which caller and callee are compiled, and not the caller's frame as such: one aligned caller anywhere in the call graph as written is enough.
- Arithmetic (model of tools/alignpass.py, confirmed by the flags above): weight = sum of (call sites x callee's weight), +2 with an own aligned object, else -1, held in 0..7. The callee must stay at
  weight 2 here: 0x63050 then has 1 and 0x15A60 has 0, so neither becomes an aligned entry. By the model a weight of 3 (one inline helper with an aligned object inside) would make both aligned
  entries, and 0x63050 would pad. Not tested. So: no CVec2 parameter helpers or operators in 0xF2010.
- An uncalled function is no root: a dead caller sets no flags. Roots are functions something outside refers to (exported, virtual, address taken).
- A provider with an otherwise empty frame does get `and esp` (28 of the 161 providers of i29), so 0x63050 (plain `push ebx; push edi`) is no provider in the game.
- 0x63050 itself (our build, equal to the game's): realign bit, but an empty frame, so no `and esp`; its saves still stand at the entry.

(b) CALLERS AND SIMILAR CASES
- One call site each: main 0x156442 -> 0x15A60 -> 0x15C74 -> 0x63050 -> 0x63556 -> 0xF2010. 0x63050 does not pad.
- 4,334 game functions scanned (build/agent_o3x/pairs.py): five look like aligned entries without a caller that aligns. 0x7A030, 0xADEE0, 0xB08A0 and 0xCD190 are reached by tail jumps only.
  0x1C81C0 Draw2DTriangles is the one real case (called misaligned from 0x48C00); it matches in i29, where it is an aligned entry of weight 1.
- Shrink-wrapping alone cannot give the game's order: of the 2,103 functions of i29 with a save in block 1, 155 have a block 1 that names no callee-saved register, and every one of these has two or
  more successors (p1.py, p3.py). Block 1 of 0xF2010 has one.

(c) THE ORIGINAL (PS2 map DNAT_200.MAP)
- static CB3MenuImageUVs _gaButtonInnerUVs[], _gaButtonOuterUVs[]; the class has an empty default constructor and an out-of-line member _CalculateUV(float x 6, unsigned int) in B3MenuImages.cpp.
  krButton2dObjectL2ImageSizeX / Y are constants of the file. The map lists each symbol only at its first reference, so it does not show whether Construct() calls _CalculateUV.
- The unsigned parameter explains the loop. `for (int i = 0; i < 11; i++)` with the plain body is unrolled (447 instructions in the bench); with two tests of a constant flags argument in the inlined
  helper it stays rolled and gives exactly the instructions of the old do-while form.
- The UV class is four floats, not two CVec2: in an aligned entry a and b stand at 4 mod 8.

RULES (proposed; docs are merge items, I did not edit them)
1. docs/RULES.md, one line:
   - (o3x) A callee-saved push that stands at the entry although the register is used only in a loop, in a function without `and esp` whose block 1 touches no callee-saved register, = an ALIGNED ENTRY (R7b)
     whose 8-aligned local left no code. If its only caller has a plain frame, add an aligned caller whose call VC drops: `static __forceinline void F(bool b) { if (b) Callee(); }` called with false from a
     function with an aligned frame (0xF2010 6 -> MATCH, also in the link; the dead local alone: harness 0, link 49). Keep the callee's weight at 2, else its real callers start to pad.
     A plain `for` over a small constant count stays rolled when the inlined body tests a constant flags argument with `f & 1` (447 -> 63 instructions).
2. docs/research/ltcg-conventions.md, R7b, after "The graph is the one as written": "(o3x) So a call that inlining deletes (`if (false) Callee();` through an inline helper's parameter) still makes the callee
   an aligned entry: 0xF2010."
3. docs/research/ltcg-matching.md, new section "o3x: an aligned entry whose aligned caller left no code; constant flag arguments keep a loop rolled (2026-12-26)" from "WHAT IT WAS", (a) and the table below.
   Which constant tests keep the `for` rolled (compile-only bench build/agent_o3x/s3.py, flags argument 0, image size 128 x 64):
     rolled (63 instructions): `if (f & 1) swap`, the same on locals before the stores, `f & 1 ? a : b`, `switch (f)`, `if (tw == 0.0f) return`, `if (tw > 0.0f) {..}`, `if (!this) return`
     unrolled (447):           no test, `if (f == 0) {..} else {..}`, `if (f) {..}`
   (`switch` and `if (tw > 0.0f)` give 63 instructions in another order: diff 68 and 34.)
4. final-link.md / the flipper list: 0x1B64E0 turned here with an unchanged compile order in front of it, so the changed walk (f42o) is not its only trigger.

LEADS
- alignpass.py --scan could list matched functions that need a device like this one: functions with an aligned entry in the game and no aligned caller in our graph. After this batch I know of none.
- Names: g_feGlyphUvA / UvB are the PS2 map's _gaButtonInnerUVs / _gaButtonOuterUVs, g_feGlyphSizeA / PosA / SizeB / PosB its kaButtonInnerSizes / InnerTexelTopLefts / OuterSizes / OuterTexelTopLefts, and by
  its place in front of them g_feButtonSizes should be kaButtonSizes. Renaming touches include/frontend/feicons.h, src/core/vecdata.cpp and src/core/zerodata.cpp: not done.
- 0x1B64E0 would be worth a source form that does not depend on the rest of the program (which of the two reloads comes first at the end of the function).

MERGE ITEMS: the four doc texts above. No header, driver or config change is needed. SPLIT CORRECTIONS: none. SYMBOLS: no new rows (0x000F2010 is in config/symbols.csv).
LANDING: use an explicit file list (landbatch.py --only src/frontend/render/render_001.cpp ..). This report names files of other agents (loadscreen.cpp, gameobj.cpp, vecdata.cpp), which stagebatch would stage.

CHECKS
- progress.py --no-map frontend/render/render_001.cpp: 5/5 matched. tuscore.py --cmp against the baseline taken before the first edit: 0xF2010 6 -> 0, 1 gained, 0 lost.
- difftest.py 0xF2010 0xF2140: SAME on the harness build (400/400 each); 0xF2010 0xF2140 0x63050: SAME on o3x_2 (400, 400, 372 trials).
- gate.py o3x: 0 errors, no warning for my file (the warnings it prints, 7 at the last run, are not mine: the gate also reads files this report only names, such as src/frontend/loadscreen.cpp, which another agent is editing). annbind.py: clean. switchcheck.py, xcuvals.py --operands: nothing for this file. datacheck.py --all, argroles.py: no row for 0xF2010 / 0xF2140 (no paired call sites).
- fieldcheck.py: ran, but it reads only open functions, so it says nothing here.
- Not done: a full progress.py, a whole-program run of the whole tree, a play test.

BEHAVIOUR: unchanged (difftest above). RebuildGlyphUvs(false) leaves no instruction: SetupButton still scores 0.
FILES CHANGED: src/frontend/render/render_001.cpp (0xF2010 rewritten, RebuildGlyphUvs and its call in SetupButton, constants, CMenuImageUVs, notes). Nothing else in the tree.
SCRATCH: build/agent_o3x/ (co.py + s1..s4.py benches, sub4.py partial links, p1.py / p3.py / vanish.py save placement, order.py compile order, emptyf.py / provf.py alignment flags against prologues);
build/relink/o3x_2. Traced links of unchanged objects are not in the build count (about seven).
