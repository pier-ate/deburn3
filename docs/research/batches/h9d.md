h9d (Opus escalation): HUD, in-game text, menu screens, 2D library
==================================================================

1 new MATCH in the tree as it stands (0x1C4FA0), a second one (0x1C28E0) once the merge item below is applied. 0 lost.

READ FIRST: MERGE ITEM 1 (include/cg1/twod.h) belongs to this batch. Without it 0x4E960 scores 173, WORSE than the 140 before
this batch; with it 8. The other scores also depend on it (columns "tree" = as handed over, "+header" = measured in a scratch
copy of the tree with the header change applied). If the header is not taken, put SkewX / LayoutSlantedText in
src/hud/C_vt_003AB32C.cpp back to HEAD.

va       | size | status: before -> tree -> +header        | attempts | note
0x1C4FA0 |  509 | 115 -> MATCH -> MATCH                    | ~240     | FeTextRectsB: write pointers and n right after the first lookup
0x1C28E0 |  735 | NONMATCHING 66 -> 17 -> MATCH            | ~590     | FeTextBoxRectsA: behaviour fix, see below
0x4E960  |      | NONMATCHING 140 -> 173 -> 8              | ~3,000   | LayoutSlantedText: one tie left
0x1C1CB0 |      | NONMATCHING 242 -> 169 -> 8              | ~700     | FeTextRectsA: the same two rows as 0x4E960
0x5DFD0  | 1768 | NONMATCHING 1166 -> 85 -> 34             | ~1,500   | MeasurePromptText; its caller 0x5AA60 stays MATCH
0x5B670  |      | NONMATCHING 642 -> 579 -> 579            | ~330     | PromptDrawB
0x5F4A0  |      | MATCH, unchanged                         | 8 forms + 1 relink | item 5: not solved, nothing kept
0x5DD40  |      | NONMATCHING 99                           | 57       | mut.py one-step sweep (1 pass, complete): no gain
0x5C380  |      | NONMATCHING 188                          | 164      | mut.py, stopped by its time limit: no gain
0x1C4A60 |      | NONMATCHING 158                          | 27       | mut.py (complete): no gain
0x1C2D90 |      | NONMATCHING 9                            | 96       | operand forms of the off / scale2 products: none below 9
0x1C3020 |      | NONMATCHING 57                           | 105      | 54 with `CVec2(off.x, off.y) + base`, not kept (no reason for the form)
Not attempted: 0x73490, 0x54700, 0x5AC20, 0x5F0A0, 0x1C1060, 0x1C59A0, 0x1C8510, 0x1C8870, 0x4FCA0, 0x4E450, 0x57FA0,
0x58F80, 0x7F1E0, 0x5A010, 0x1C2790, 0x82010, 0x78DD0, 0x774B0, 0x759F0, 0x56570, 0x59D20. The budget went to the functions
that kept falling. A mut.py batch over 0x73490, 0x54700, 0x5F0A0, 0x1C3020 and 0x5A010 was stopped before it reported, so there
is no result for them. 0x50A70 / 0x50F60 are in C_vt_003AB374.cpp (another agent's). src/frontend/screens/C_vt_003AC0AC.cpp
does not exist.

NEW RULES
1. g_2dCorners (0x49FAD0) and g_2dUVs (0x4A0AB0 = +0xFE0) behave as ONE object in the game. A corner store then may alias a UV
   load, so VC keeps the game's order of corner and UV copies; with two extern arrays it moves the UV copies over the corner
   stores. Evidence: 0x4E960 173 -> 8, 0x1C1CB0 169 -> 8, 0x1C28E0 17 -> 0, 0x5DFD0 85 -> 34, each with the header as the only
   change; no function of the 18 TUs that name the arrays lost its MATCH (harness only, no whole-program link of the header).
2. Text layout functions set their write pointers (and n) right AFTER the first glyph lookup, before the scale. The position
   decides the registers of char, font and sprite: 0x1C4FA0 115 -> 56 for this alone, 0x4E960 79 -> 8, 0x1C1CB0 16 -> 10 (n).
   In 0x1C28E0 they come before the scale and the call.
3. `CVec2(a.x, a.y) * b` swaps which operand of the x product is loaded first compared with `a * b` (0x1C28E0 22 -> 7). It is
   not general: no gain at 0x1C2D90.
4. In a function with a parameter in EAX and guarded statics, reading the field again (`scale->x / scale->y`, `scale->y * 0.5f`)
   instead of a local kept the parameter in EAX and so kept the caller's MATCH (0x5DFD0: 516 with 0x5AA60 lost -> 325 with it
   kept). File-scope `static const float` values make a static table dynamically initialised (guard bits as in the game).
5. A pen as one CVec2 with y stored first, copied through `at = CVec2(pen.x, pen.y)`, fixed most stack slots of 0x5DFD0
   (215 -> 117). There, adding or removing one local swaps the slots of three CVec2s (34 <-> 102, 67 <-> 110), so test such
   edits in pairs.
6. A harness .bss global that lands just below g_2dCorners collides with `g_2dCorners[count - 4]` addresses; give it a non-zero
   initialiser (0xF8B90 0 -> 2 -> 0 in the header test).

BEHAVIOUR DIFFERENCES
- FIXED, 0x1C28E0 (jump at 0x1C2B1B): at the end of a line's text the game returns n as it is; only a line that ends in a line
  break turns 0 into -1. Ours returned -1 in both cases. The callers stop at 0 and skip a line at -1, so a line whose glyphs are
  all invisible now ends the text box, as in the game. Seen in the disassembly, not checked in xemu.

FORMS NOT USED
- 0x5DFD0: CONV_STACK(view) and other neutral toggles that only move slots.
- 0x5F4A0: the track copied into an SCarId, low word first (the 0x5F7B0 form), and three other forms are 0 in the harness, but
  the SCarId form is still 2 in the relink with the h8d files: the same flip. Not kept; eventrecords.cpp is unchanged. The other
  forms were not relinked.

WHAT IS LEFT
- 0x4E960, 0x1C1CB0: the game spills and advances c[3]'s pointer before c[1]'s, ours after.
- 0x5DFD0: the game keeps pen.x in XMM3 over the loop end and forms the sum in a copy of glyphScale.x; ours re-reads pen.x.
- 0x5B670: the game keeps two products per cosine average, ours folds them; `inv` stays in memory in the game.

MERGE ITEMS
1. include/cg1/twod.h + 18 harness files: the two arrays as one object `S2dScratch g_2dScratch` with g_2dCorners / g_2dUVs as
   macros. `python build/agent_h9d/verts_apply.py D:/Projects/burnout3recomp` lists the files, `--apply` writes them. It also
   initialises three floats in harness/frontend/render/render_005.data.nogl.cpp (keeps 0xF8B90); that part was added to the
   script at the end and only dry-run, the same edit was tested by hand in the scratch copy.
   Several of these files belong to other agents, so apply it when they have landed, then rebuild every TU that includes twod.h
   (I compared only the 18 TUs that name the arrays).
   Also gained there: 0xF7710 375 -> 365, 0xF86A0 282 -> 271, 0xC9B00 543 -> 526, 0x4B4D0 686 -> 680, 0x2DF00 500 -> 455.
   These numbers are from earlier in the batch; other agents have changed files since.
2. config/symbols.csv: 0x0049FAD0 g_2dCorners and 0x004A0AB0 g_2dUVs become one object (g_2dScratch) with item 1.
3. tools/webbuild.py ("src/cg1/render2d/render2d_005.cpp" entry, wb4): it replaces `g_2dCorners[n] = g_2dCorners[n - 1]; ...` in
   FeTextRectsA, which now reads `c[0] = c[-1]; u[0] = u[-1];`. The web build needs the new text (needed with or without item 1).
4. port/src/frontend/widgets/widgets_002.cpp names the arrays; check it with item 1. The port was not built.

Split corrections: none. symbols.csv rows: none new. New XDK functions called: none.

CHECKS
- tuscore compare against the start of the batch for render2d_005, game_010, C_vt_003AB32C: 0 lost, 1 gained, 0x4E960 worse as
  explained. progress.py --force --no-map on the same three and eventrecords: no DRIFT or ERROR line. annbind.py: exit 0.
- Relinks: 1 of 4 (h8d files on build/ltcgfull_h7), made BEFORE the 0x1C28E0 and 0x1C4FA0 edits and without the header. There
  0x5F4A0 was 0 -> 2 as before; no other function of my TUs was lost. No relink of the final state.
- fieldcheck.py on the six edited functions: one low-confidence row (0x5B670, 1.5 against 0.5), read as misaligned constant loads.
- No background job left; build/relink/h9d_1 deleted.

CHANGED FILES
src/cg1/render2d/render2d_005.cpp
src/game/game_010.cpp
src/hud/C_vt_003AB32C.cpp
