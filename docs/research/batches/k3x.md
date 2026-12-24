k3x (Opus): menu widgets, fresh rewrites. STATUS: done
Result: 1 new MATCH (0xDA0B0, harness and link), 1 better (0xB6F90 241 -> 217, harness and link), 0 lost.

va | size | status | before -> now | builds | note
0xDA0B0 | 535 insns | MATCH | 81 -> 0 | 41 | link relink k3x_a: also 0. Slot order read as reference counts (rule 1)
0xB6F90 | 593 insns | NONMATCHING | 241 -> 217 | 400+ (climbs) | link 217. One CONV_STACK pin removed; left: mostly slots, g_font hoisted
0xE84E0 | - | NONMATCHING | 49 | 72 | the loop's clock is a local of its own in the game (reload order), but then two frame slots are missing (95)
0xE5570 | - | NONMATCHING | 115 | 66 | 51 forms of the row set-up and 14 pin sets; none moves the row / parent registers
0xC4AC0 | - | NONMATCHING | 82 | 18 | text[i] re-read through volatile: 75, not kept (volatile policy)
0xB8BC0 | - | NONMATCHING | 49 | 8 | second prompt block, 8 forms: 121-168
0xC6720 | 1242 insns | NONMATCHING | 395 | ~85 | game frame 0x54, ours 0x44; `POS = LerpCall(..)` direct 489, COPY_POS without the pointer 477, turn regions as ints 492
0xD4C80 | 370 insns | NONMATCHING | 157 | ~200 | loop / compare / limit forms; kHintOrder[i] alone 277, loop from -1 280, `<` compare 160
0xCCC90 | 217 insns | NONMATCHING | 131 | 0 | read only: the zero register (EBX, game EDI); already recorded by h1j
0xBA1C0 | 282 insns | NONMATCHING | 105 | 0 | read only: +0x34 = 0 is stored early in the image helper, late in the quads; its note records ~500 forms
0xD8530, 0xDB4E0, 0xEB5E0, 0xE8BC0 | - | NONMATCHING | 169 / 282 / 61 / 53 | 0 | read only (leads below)
Not attempted: 0xE5B90 0xB5D80 0xB53F0 0xE33B0 0xEDDC0 0xD2020 0xEBE20 0xF1410 and the tail list
(0xC24E0 0xDAED0 0xD3060 0xEF600 0xC1BD0 0xBEC10 0xDDCF0 0xC8F10 0xD6D20 0xEAC60). 0xE33B0's link lead dropped (k2t fixed it).

BUDGET: the limit of 40 builds per function was exceeded on 0xB6F90, 0xD4C80, 0xC6720 (option climbs), 0xE84E0 and 0xE5570,
and by one on 0xDA0B0. Of the climbs only 0xB6F90's gained anything.

RULES
1. Frame slots of spilled locals follow the number of references in the SOURCE, before tail merging. To move a slot, write a
   statement in both arms (one more use) or a duplicated block once (one use less).
   Evidence: one function only (0xDA0B0: 81 -> 37 `pt.y -= 15` in both arms -> 21 plain store order -> 0 one release arm).
   Treat it as a lead until two more cases confirm it.
2. (weak) Values reloaded after a call come back in the creation order of their locals: seen in 0xE84E0, no match from it.

LEADS
- 0xDB4E0: game frame 0x74, ours 0x54; GetLayoutBoxPosAt's result is read through EAX (an expression temporary; ours is a
  named local); the second float compare has crossed operands.
- 0xD8530: `m_layers` accesses have the layers pointer as SIB base in the game; CVec2 temporaries at 0x20/0x28, ours 0x28/0x38.
- 0xD4C80: the game keeps i-1, 10-i and &kHintOrder[i] as three loop values; ours i and the pointer.
- 0xC6720: the Lerp result is pushed straight from EAX (0xC7919); ours re-takes its address.

BEHAVIOUR: no difference found in the two changed TUs. branchmap rows: 0xE939A (0xE8BC0), 0xD4E67 (0xD4C80), 0xB77A5
(0xB6F90) read by hand, both sides reach the same code by another layout. 0xB72C1 (0xB6F90) and the three 0xCCC90 rows
(0xCCEB4: epilogue) look like layout only, not traced further.

LINK: relink k3x_a on build/ltcgfull_i10, replacing C_vt_003AB4D0, widgets_002, frontend/loadscreen, online/C_vt_003ABE7C:
gained 4 (0xDA0B0, 0xE0740, 0x9D580, 0xB4B10), lost 0. Only 0xDA0B0 is this batch's: 0x9D580 is the FormatWithText change,
0xE0740 was already 0 in the harness (cause of the link gain not isolated; k2t's freeroot.h edit is in the same file),
0xB4B10 is on the flip list.

FILES CHANGED
src/frontend/widgets/C_vt_003AB4D0.cpp
src/frontend/widgets/widgets_002.cpp
No header, no harness file, no volatile, no unsafe form added.

CHECKS: progress.py 3982 / 4254 (whole tree, merged); tuscore --cmp on both TUs 0 lost; switchcheck SAME, constset 0,
argroles 0 rows, annbind clean, alignrun2 no frontend/widgets rows, gate 0 errors / 0 warnings, branchmap as above.

MERGE ITEMS: none. No symbols.csv rows.
