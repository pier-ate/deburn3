Batch i6x (Opus): menu widgets, the large functions first
STATUS: done. 1 new MATCH, 3 improved, 0 lost in the harness and in the link.

Sizes are not listed: instruction counts (game) where they were measured. Scores are tuscore.py / progress.py, start -> end.
"soft" = missing + extra rows / 2 with stack slots and addresses masked. Attempts: "n/k" = the count was not kept.

va | insns | status | attempts | note
0xCF820 | n/k | MATCH (33 -> 0) | 5 builds | FeDrawArrowCell, also matches in the whole-program link; rule 1
0xEAC60 | n/k | NONMATCHING 291 -> 4 | n/k climb + 195 real builds | left: base/index order of [eax+ecx] and [eax+edx] in mode 1's two
        inlined string loops, and mode 0's `add ebx,0x20` (the game has it after `add edi,0x1c`, ours before). The last 195 builds
        (compare / copy helper forms, loop tail forms) found nothing better.
0xB6F90 | 593 | NONMATCHING 691 -> 282 | n/k climb | soft 265 -> 49, ours 597 insns. Left: mostly stack slots; g_font is hoisted out of the
        glyph loop. The soft number got 2 worse in the last step (374 -> 282 real, 47 -> 49 soft).
0xCE2B0 | 551 | NONMATCHING 593 -> 401 | n/k climb | soft 166 -> 101, ours 527 insns. Not close: each arm's cell index (`mov ebx,row`), the
        metric loop (the game does not strength-reduce it, ours does), the header's store order.
0xB5D80 | n/k | NONMATCHING 175 | read only | about 75 forms are on record from earlier batches; no new idea
0xCF2E0 | n/k | NONMATCHING 133 | read only | needs a header change, see merge items
0xCCC90 | n/k | NONMATCHING 131 | 1 | the second call site the task asked for: 148, worse, reverted (the driver is as before)
0xE5570 | 281 | NONMATCHING 115 | 516 real builds | node block's parent / row homes (EDI / EDX), the index operand orders, CONV pins, the anchor
        expression: nothing better
0xE5B90 | n/k | NONMATCHING 113 | about 1,130 | nothing better in the real score; see observation A
0xBA1C0 | 282 | NONMATCHING 108 | 802 real builds + 913 batch forms | store orders in the image / quad helpers, reference vs value for the
        three globals: nothing better. In the BATCH climber 0xBA1C0's baseline is wrong (soft 89 vs 18), do not use it there.
0xEDDC0 | n/k | NONMATCHING 46 | 541 | row helpers and index orders: no change
0xEBE20 | n/k | NONMATCHING 45 | 697 | no change (the task's 104 / 92 for these two were older scores)
Diff read, nothing tried: 0xCD7F0 69, 0xEB5E0 61, 0xCE080 53, 0xE8BC0 53, 0xBDD90 38, 0xB53F0 37, 0xCE140 34, 0xECB60 8.
Not opened: 0xF1DB0, 0xE84E0, 0xD2020, 0xE33B0, 0xD19F0, 0xF1410, 0xED530, 0xCBE40, 0xCC080, 0xE9C50, 0xBBB90, 0xC07E0, 0xBCBA0,
0xBEC10, 0xE7A70, 0xED6C0.

"At least four well": four functions improved; one matches, one scores 4, two (0xB6F90, 0xCE2B0) still need real work.

RULES (candidates)
1. Common code of two arms (0xCF820, 33 -> 0): when the game loads the condition BEFORE a group of stores that both arms need,
   write the stores at the head of both arms. VC hoists them after the `test`. Written once above the `if` they come before the
   load. The flag was also read into a bool first; a form without that local was not tested with the winning order.
2. CVec2 results (0xB6F90): the game builds each result in a temporary and copies it as two ints. Write whole CVec2 expressions
   and give each intermediate value a named CVec2 (half, adv, pos): soft 265 -> 201 for the first, real 374 -> 282 for the last
   step, which also changed gl's product, CONV_STACK(c) and a named zero vector. The matched twin BuildFeTextRects 0xF6B40 shows
   the form.
3. A late part guarded by a flag goes in `if (flag) { .. }` with its own locals, not behind an early return (0xB6F90: frees EBX).
4. Scaling both halves of a CVec2 in place through `static __forceinline void ScaleRef(float &v, float s) { v *= s; }`:
   0xB6F90 soft 89 -> 44 in one step.
5. 0xEAC60: `v = -v;` before the minus sign is written; the declaration order of the arrays sets their slots; read the text
   pointer back from the array that was just written.
6. 0xCE2B0: a cell test through an inline predicate, `IsCell(r,c,4,12) || IsCell(r,c,4,14)`, tests r twice as the game does.
Observation A (not kept): in 0xE5B90's case 0x40 the game writes the tag as `((unsigned short *)w)[t + mode]` with mode known to be
   0. That gives the game's code in that arm but moves another block (165 against 113).
Observation B: two loops the game does not strength-reduce although ours does, 0xCE2B0's metric loop and 0xB5D80 case 6. Both
   compare the counter with a constant in the body. No source form found.

LINK (tools/relink.py on build/ltcgfull_i5, 3,878; both allowed relinks used; no null relink of i5 was made)
i6x_a (before 0xCF820 and the last 0xB6F90 step): 3,879, gained 0x186030, lost 0.
i6x_b (final sources): 3,879, gained 0xCF820 and 0x186030, "lost" 0x1314D0.
- 0x1314D0 is not a loss: i7p reordered PartMeshRefit's parameters in physics_002.cpp between the two links, so the snapshot's
  object still has the old mangled name. dllcmp.py scores it 0 in the snapshot AND in i6x_b.
- 0x186030 (corona.cpp) is not one of my files; I did not look for the cause. Do not credit it to this batch.

BEHAVIOUR
- 0xB6F90: our text buffer held 4 characters (3 digits); it is 12 now. The game's own buffer size is not established. I did not
  check whether the game ever shows a number above 999 here. Nothing else: the four changed functions have no constset, argroles or
  switchcheck row.

MERGE ITEMS
- 0xCF2E0 (133): its CFeIdPair parameter looks passed by value in the game. A shared header plus 25 call sites; not tested.

MATCHING-ONLY FORMS: no unsafe form was added. New pin: CONV_STACK(c) on a local in 0xB6F90 (already there: CONV_EXPOSE(ctx)).
0xCE2B0 uses CONV_STACK(row).

CHECKS: progress.py --force and tuscore on widgets_002, widgets_007, C_vt_003AB5A8, C_vt_003AB5A0 (0 lost); switchcheck SAME;
constset and argroles 0 rows for the four functions; annbind clean; gate i6x 0 errors, 0 warnings.
For widgets_007 no baseline file was saved before the edits; it was compared with the scores at HEAD.

FILES CHANGED
src/frontend/widgets/widgets_002.cpp, src/frontend/widgets/widgets_007.cpp, src/frontend/widgets/C_vt_003AB5A8.cpp
(harness/frontend/widgets/C_vt_003AB5A0.drv.cpp was edited and put back; other changed files in the tree are not mine.)
Scratch: build/agent_i6x (rc.py = climber with one faithful harness build per form), build/relink/i6x_a, build/relink/i6x_b.

PROPOSED symbols.csv ROWS: none.
