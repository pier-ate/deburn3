q6x: the files' own constants, src/frontend/widgets (batch 3 of docs/research/header-constants.md), 2026-12-26
All numbers: harness and `python tools/hdrconsts.py file SRC`, rebuilt after q1x's switch was merged (vec4.h, input.h). No whole-program link was made.

RESULT
22 files written with their own constants, 20 of them with every start-up function and the .bss order equal: 1,120 of 1,124 start-up functions (header ones
included), 229 of 229 harness matches, 0 lost. A 23rd (widgets_007) has the include lines only. The rest of the folder is unchanged.

row | file | start-up functions equal | .bss order | const run, dwords equal | harness MATCH | note
285 | C_vt_003AB560 | 43/43 | same | 86/86 | 7/7
286 | C_vt_003AB508 | 45/45 | same | 67/67 | 2/2
287 | C_vt_003AB4E0 | 50/50 | same | 94/94 | 29/29
294 | C_vt_003AB4B0 | 53/53 | same | 77/77 | 4/4
295 | C_vt_003AB480 | 58/58 | same | 85/101 | 7/7 | rest: tables and texts of functions; ours lacks x0102
297 | C_vt_003AB490 | 67/67 | same | 86/86 | 13/13 | one of three runs of the check said 71/86, minutes later 86/86 without an edit of mine; not explained (another agent's edit?)
298 | C_vt_003AB4C0 | 49/49 | same | 78/78 | 13/13
299 | C_vt_003AB568 | 45/45 | same | 68/68 | 5/5
300 | C_vt_003AB4F8 | 44/44 | same | 70/70 | 2/2
302 | C_vt_003AB5C0 | 49/49 | same | 75/75 | 5/5
305 | C_vt_003AB580 | 43/45 | same | 74/74 | 3/3 | left: i43, i44, two CVec2 that screens_012 reads (0x570D40, 0x407888)
306 | C_vt_003AB5A8 | 56/56 | same | 81/110 | 30/30 | rest: tables and texts of functions
307 | C_vt_003AB498 | 44/44 | same | 68/68 | 5/5
309 | C_vt_003AB538 | 52/52 | same | 77/77 | 13/13
310 | C_vt_003AB5C8 | 57/57 | same | 74/74 | 7/7
311 | C_vt_003AB4A0 | 46/46 | same | 70/70 | 4/4
313 | C_vt_003AB598 | 48/48 | same | 71/71 | 4/4
314 | C_vt_003AB570 | 49/49 | same | 71/71 | 5/5
317 | C_vt_003AB588 | 66/66 | same | 80/81 | 6/6 | last dword: the text L" "
318 | C_vt_003AB500 | 63/65 | same | 139/139 | 60/60 | left: two CFeUVRect objects (0x5719F8, 0x571A88) that LTCG makes data in ours
324 | C_vt_003AB510 | 49/49 | same | 75/75 | 4/4
325 | C_vt_003AB528 | 44/44 | same | 69/69 | 1/1

319 | widgets_007 | 44/82 | differs | 22/107 | 18/18 | NOT done: include lines only, see below

NOT DONE (source unchanged; constants / start-up functions left as in p7x's table)
282 widgets_002 31/6 (spec ready but for one name with bucket 93 at i46; three candidates fit the bucket (krScoreStampTime, krLateCueRowDelay, krCueMedalGap), but
  with one of them the tool then finds no fit at i37), 284 AB4F0 8/13 (UV rectangles), 312 AB5D0 33/13 (g_feLayoutPos[7] = separate vectors), 326 AB4C8 18/11,
283 AB478 32/7, 304 AB5A0 8/5, 290 AB540 4/6, 327 AB558 8/5, 293 AB518 40/1, 281 AB488 36/1, 291 AB5B8 12/1, 296 AB530 29/2, 288 AB578 7/0, 289 carstats 29/0
  (q4x may edit it), 303 widgets_003 4/3 and 320 widgets_008 5/0 (no file of ours).
Left out by order: widgets_004/005/006/009/011, AB4D0, AB548.

widgets_007, what is known. With all constants named (text: build/agent_q6x/w007_named.txt, spec s319.txt) the const run is 107/107 and the .bss order the game's, with 49 of 82
start-up functions equal (i49 folds kSelectedRowSize.x to 256.0f, everything behind it is not compared), but 0xEB5E0 and 0xEAC60 differ by one row each:
`[esi+eax+8]` for the game's `[eax+esi+8]`. Tried without effect: 19 constants back to numbers, 0-8 unused declarations in front, own constants not const, texts back at their
functions, no barrier, no UnplacedConstants, without 0xE9D20 (q5x's move is not the cause: HEAD plus that function is 18/18). The old text behind the same include lines is 18/18,
so it is the block or the replaced names, not the headers. I took the old text back (0 lost is required): the file as it is now = HEAD + 0xE9D20 + include lines.
CHECK by q5x: the function 0xE9D20 was put back by my script at the same place, with q5x's marker lines.

RULES: docs/research/header-constants.md "q6x" (recipe and 13 rules), one line in docs/RULES.md.

TOOLS
new: tools/ownconsts.py (facts of a row: own constants, start-up code, who reads what, bucket intervals), tools/ownwrite.py (writes them from a spec), include/core/consts/barrier.h.
changed: tools/hdrconsts.py `file` (a source with its own include lines is compiled as it is), include/core/vec4.h and include/game/input.h (joined with q1x's edit).
krUnitScale for kVec4One: right in all 22 files (runs and matches hold after the rebuild). The forced include is not used for these files (hdrlink.py OWN_INCLUDE), so no double order.

MERGE ITEMS
1. include/core/consts/layout.h lines 43, 45 and oldnames.h line 44: krScrollSpanY -> krTileGridSizeY (bucket 138). widgets_007 shows the name's bucket must be 126..145;
   krScrollSpanY has 146. Changes the .bss order in every file with layout.h: not measured in others; recheck all finished files (build/agent_q6x/check.sh ROW ..) and
   `python tools/hdrconsts.py check`. s319.txt works around it with `bucket i27 138`.
2. build/agent_q6x/cross.csv: old `extern float g_fe_..` names in other folders for constants these files own now. `python tools/ownwrite.py --cross build/agent_q6x/cross.csv`
   lists them, --apply writes. NOT TESTED. Until then the owners keep `extern const float g_..` definitions with a "q6x: until" comment. They cost symbol numbers behind the block only.
3. 317: kBarBorder is (4, 4) (0x408300), not (4, 0): the xcuvals check found it.
4. CLAUDE.md command lines:
   python tools/ownconsts.py ROW|SRC [--all] [--src]     # (q6x) a file's own constants from the XBE
   python tools/ownwrite.py SPEC.txt [--from FILE] [--apply] | --lits ROW | --cross CROSS.csv [--apply]

5. **NEEDED WITH THIS BATCH, else C_vt_003AC03C (5 functions) does not link in its harness.** harness/frontend/screens/C_vt_003AC03C.drv.cpp includes AB4E0's source and uses three of its
   old names. I did not edit it (another folder). Measured on a scratch copy (build/agent_q6x/ac03c.py): with the lines below 5/5; without the order line 4/5 (0x81320 gets `and esp, -8`).
   first line, new:  // HARNESS-ORDER: drv-first
   line 118, delete: extern float g_fe_570064;
   line 128:         &g_fe_570064                 ->  (void *)&krSecondCaptionY
   line 263, delete: extern float g_fe_57005C;  extern float g_fe_570014;
   line 272:         &g_fe_570014, &g_fe_57005C   ->  (void *)&krIconHelpFontHeightPixels, (void *)&krMenuPromptRightEdgeOnScreen

symbols.csv rows: none.

CHECKS
xcuvals.py --check frontend/widgets: 0 wrong values.
annbind.py: no output, no hit.
gate.py q6x: exits with 68 errors, all "tracked file deleted" (the file moves of q5x in the same tree); nothing about my files.
Files whose harness includes a changed source: C_vt_003AC014 3/3, C_vt_003AB518 9/9, C_vt_003AC044 6/6, C_vt_003AB538 13/13; C_vt_003AC03C fails to link (merge item 5).
frontend/online: 17 files match completely, 12 do NOT link now (C_vt_003ABDEC, ABDFC, ABE04, ABE14, ABE54, ABE7C, ABE84, ABF34, ABF94, AC0B8, AC0F0, online_004), so they are unchecked against my
  changes. Looked at in ABDEC and online_004: the missing symbols are CPad::AnyButton, CInput::OutputRumble, CInput::SetRumbleEnabled, CMenuInput::Update (now in src/app/app_003.cpp), none of
  mine; their *.input.cpp drivers were changed by the file moves, not by me. The other ten were not looked at one by one. Re-run `progress.py --no-map frontend/online/` when the moves have landed.
