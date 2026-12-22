h9w: front-end widgets, seventh pass (decomp-escalation, Opus)
Result: 1 new MATCH (0xD0D80), 10 functions closer by source or harness work, the arrow texture behaviour bug fixed; 0 matches lost.

va       | file            | insns | status      | score        | attempts | note
0xD0D80  | C_vt_003AB538   | 477 | MATCH         | 346 -> 0     | ~900 builds | CB3MessageBoxComponent::Slot0
0xC6720  | C_vt_003AB530   | 1240| NONMATCHING   | 839 -> 748   | 160  | two folded negative factors as statements of their own; white / tint slots left
0xF1410  | C_vt_003AB558   | 622 | NONMATCHING   | 482 -> 44    | ~2500| same instruction count, 10 moved rows left
0xCC440  | C_vt_003AB5A0   | 583 | NONMATCHING   | 515 -> 146   | ~1500| slots of n and hold / t exchanged; +264 builds of the D0D80 levers: no change
0xEFF90  | C_vt_003AB4C8   | 602 | NONMATCHING   | 369 -> 108   | ~1700| 95 exists in scratch (ef7.best) but needs an unused x0 in case 2 (dead code): not applied
0xE33B0  | C_vt_003AB588   | -   | NONMATCHING   | 322 -> 87    | ~700 | g_fe_557A60 loaded into a register in the game; only a volatile read gives it (75-81): not kept
0xE2D80  | C_vt_003AB588   | -   | NONMATCHING   | 42 -> 39     | ~200 |
0xDA0B0  | C_vt_003AB4D0   | 535 | NONMATCHING   | 630 -> 502   | 2    | harness: real FormatTitleText body (snapshot 499)
0xD19F0  | C_vt_003AB538   | 264 | NONMATCHING   | 360 -> 329   | ~580 | this / constant 1 in ESI / EDI crossed
0xC7FF0  | C_vt_003AB490   | -   | NONMATCHING   | 424 -> 404   | -    | from the arrow texture array
0xEBE20  | widgets_007     | 296 | NONMATCHING   | 109 -> 104   | 197  | from the array; climb moved nothing
0xD8530  | C_vt_003AB4D0   | 1190| NONMATCHING   | 783          | 10   | harness context, see below; nothing applied
0xD5AD0  | C_vt_003AB5D0   | -   | NONMATCHING   | 123          | 302  | 121 in scratch: EBP / EDI swap + entry pushes; not applied
0xBAB00  | C_vt_003AB560   | -   | NONMATCHING   | 122          | 256  | no form moves it
0xD2020  | C_vt_003AB538   | 592 | NONMATCHING   | 40           | 301  | table descriptor / cell loop forms: no form moves it
0xE3980, 0xEE490, 0xCD560, 0xEEFD0      | NONMATCHING 90/52/13/14  | 51   | the Free hoist family; no form better
0xCE080, 0xCE140, 0xCD7F0, 0xD3060, 0xE7A70, 0xE6200, 0xD0860, 0xCA8F0 | unchanged | sweep | callee parameter orders only (below)
0xCCC90, 0xE0080, 0xEA220, 0xC24E0, 0xBA6A0, 0xE9C50, 0xC28B0 | unchanged | read only | earlier notes cover the forms
Not attempted: 0xC4AC0, 0xB7E60, 0xE0740, 0xCC080, 0xE84E0, 0xE8BC0, 0xB8BC0 (parameter sweep only, nothing found), 0xD6D20, 0xDC3E0, 0xDB4E0, 0xDF960 (compared
with the snapshot only), 0xEC2E0, 0xEAC60, 0xE9DA0, 0xEF600.
From the array in others' files: 0x95510 314 -> 262, 0x90FC0 942 -> 918, 0x73CE0 397 -> 326.

BEHAVIOUR
1. g_feArrowTexture (0x464654) was one pointer but indexed as an array. It is now CTexture *[32], declared once in the new
   include/frontend/fetextures.h; the inner names are references to its elements; all users and harness definitions converted.
2. Two leads that are NOT bugs: 0xC6720's -0.25 (constset: game only) was in our source and folded by VC;
   0xD19F0's slot loops test the same flags as the game.

NEW RULES (each seen on the functions named)
1. `x * -K + c` folds the sign away; `v = x; v *= -K; v += c;` keeps the game's constant (0xC6720 839 -> 767). constset.py's
   game_only column finds such places.
2. Compare the harness DLL with the snapshot DLL directly (dllcmp.py with two dirs --mask), not only each with the game: the first call
   whose argument registers differ names the bad stand-in. A stand-in that leaves EAX untouched lets the caller reuse EAX as the
   pointer it passed (0xDA0B0: two-store FormatTitleText -> real body, 630 -> 502). conv lines say SAME for it.
3. `* 320.0f` written in both arms of a left / right test, with `off = 1.0f - t` named before it (0xF1410 264 -> 105).
4. A loop over parallel sprite arrays based at a later array: a pointer set inside an explicit `if (count > 0)` around a do-while,
   the earlier arrays at [-n] (0xF1410 105 -> 69; 0xEFF90's +0x5C base).
5. One function-scope CVec2 for all position writes gives the game's shared slot (0xF1410, 0xCC440, 0xD0D80, 0xEFF90).
6. A flash: `timer += dt` then an inline returning `timer < 0.4f ? timer * k : -1.0f` (0xE33B0, 0xEFF90, 0xF1410, 0xCC440, 0xD0D80);
   the held sprite's flash value through `float *drawData = (float *)&sprite->invSize; drawData[3] = ..`.
7. A row count as `n = 0; if .. n = a; else if .. n = 3; if (n == 0) return;` puts the `n = 3` block behind the switch (0xCC440 515 -> ~195).
8. Slots by declaration scope: t per case, one function-scope `int i` for some loops, another case's loop with its own (0xD0D80 8 -> 0).
9. Signed ints for the cursor compares (0xD0D80 346 -> 8 together with 5 and 6).
10. A string picked by a flag where the table is loaded before the test: an inline taking (flag, table, a, b) (0xD19F0 347 -> 329).
11. Moving a loop into a helper can cost (0xF1410 44 -> 83): apply a climbed form exactly, then re-score.

0xD8530 HARNESS CONTEXT (783 against 646 in the snapshot)
Frame 0x78 in ours, 0x68 in the snapshot, 0x58 in the game. Escaping all 153 data symbols: worse (896, and matches lost). The pins on
SUiPanel::Init 0x1C0520 (origin, scale, color) are part of it: with the real body 0xD8530 is 772, but 0xDAED0 goes 47 -> 116 (its snapshot
score is 120), so not applied. The rest is not found.

PARAMETER-ORDER SWEEP (build/agent_h5h/auto.py; scratch only). Covered: every callee of 0xCE080, 0xCE140, 0xCD7F0, 0xD3060, 0xE7A70, 0xE6200,
0xD0860, 0xD2020, 0xCA8F0, 0xE2D80, 0xB8BC0, 0xBAB00 (auto.py caps a callee's orders, and a TU at 15 minutes). Stopped by me before the
end: 0xE0740 and everything after it in build/agent_h9w/sweep.sh.
- MERGE: CFeSpriteDef::SetupFontText with `height` first (or `font` last): 0xD3060 26 -> 15. Checked over 27 files that call it: no other
  score changes. Not measured: widgets_007 (go.py cannot build it), and 0x1C1B20 itself (its mangled name changes, so its annotation
  has to be updated before it can be scored). Apply with: tools/reorderargs.py SetupFontText 7 6012345
- NOT worth it: Func_D0890 order 01342: 0xD0860 27 -> 9 but 0xD0890 MATCH -> 4; all 120 orders of Func_D0860 on top: no better.
- NOT worth it: Func_CF0D0 order 021: 0xCE080 73 -> 71, eight matches lost.

MERGE ITEMS
1. config/data_cppescape.csv: rows 0x00464660 g_fe464660 and 0x0046467C g_feTexture46467C -> one row 0x00464654,g_feArrowTexture
   (they were for 0xBA100 and 0xD5DD0).
2. config/symbols.csv: 0x00464654 is CTexture *[32] (existing row, note only).
3. Separate externs still inside the array, in others' files: g_46469C [18], g_feButtonTexture [12], g_feFlagBoxTexture [13],
   g_fePanelTexA-D [7] [6] [8] [9], g_feTabTexSmall [28], g_feTexture4646C8 [29]. g_feTexture464650 is the word before the array.
   The array is part of g_carSlots (+0x63C), filled by LoadFeSlotTextures.
4. online/C_vt_003ABF34.cpp, g_fe_405490: the XBE has three CVec2: 0x405490 (0.5, 0), 0x405498 (0, 176), 0x4054A0 (0.5, 0.5). Declare
   g_fe_405498 and g_fe_4054A0 and use them for `&g_fe_405490 + 1 / + 2` (about lines 856, 871, 873, 875; harness C_vt_003ABF34.rows.cpp).
5. Same file, g_fe_56EBB8: a single float set at run time; 0x56EBDC is another global with 3 references of its own. Declare
   `extern float g_fe_56EBDC;` for `(&g_fe_56EBB8)[9]` (about lines 256, 327, 366). 0x56EBBC also has 2 references of its own.
6. Not verified from build/agent_h8w/small.txt: g_73B938, g_fx7547D8, g_netStampLead8, g_playerCar (render_006), g_hudHidden, g_raceViewReset.

symbols.csv rows: none new.

CHECKS
progress.py --force --no-map on every changed TU (21): no ERROR, no DRIFT. tuscore against the baselines taken before my first edit: 0 matches lost,
nothing worse; also better: 0x50F60 82 -> 79. Dependents not edited by me: C_vt_003ABF34, C_vt_003ABFEC, C_vt_003AC044, C_vt_003ABF14, screens_004,
hud_009, net_002 build.
BROKEN, NOT BY THIS BATCH: frontend/screens/C_vt_003AC03C.cpp does not build: harness/frontend/screens/C_vt_003AC03C.drv.cpp:277-278 defines
g_carTextIds[2], error C2369 "different subscripts". No file of mine declares that name; the driver includes camera/cartables.h, and h8d
(c945ebe67) brought in the full car name text table. Its match (0x81140) is not measured until the driver's definition is resized or removed.
No whole-program relink was run.

CHANGED FILES
include/frontend/fetextures.h (new), include/frontend/C_vt_003AB5D8.h, include/frontend/fetitle.h, include/hud/letterboxwidget.h
src/net/net_005.cpp, src/frontend/online/C_vt_003ABF94.cpp, src/frontend/online/C_vt_003ABFAC.cpp, src/frontend/screens/C_vt_003ABEBC.cpp
src/frontend/widgets/C_vt_003AB480.cpp, src/frontend/widgets/C_vt_003AB490.cpp, src/frontend/widgets/C_vt_003AB4C8.cpp,
src/frontend/widgets/C_vt_003AB4D0.cpp, src/frontend/widgets/C_vt_003AB4F0.cpp, src/frontend/widgets/C_vt_003AB518.cpp,
src/frontend/widgets/C_vt_003AB530.cpp, src/frontend/widgets/C_vt_003AB538.cpp, src/frontend/widgets/C_vt_003AB558.cpp,
src/frontend/widgets/C_vt_003AB560.cpp, src/frontend/widgets/C_vt_003AB588.cpp, src/frontend/widgets/C_vt_003AB598.cpp,
src/frontend/widgets/C_vt_003AB5A0.cpp, src/frontend/widgets/C_vt_003AB5D8.cpp, src/frontend/widgets/widgets_007.cpp
harness/frontend/widgets/C_vt_003AB480.drv.cpp, harness/frontend/widgets/C_vt_003AB490.c8f10.cpp, harness/frontend/widgets/C_vt_003AB490.drv.cpp,
harness/frontend/widgets/C_vt_003AB4D0.da0b0.cpp, harness/frontend/widgets/C_vt_003AB4D0.dc3e0.cpp, harness/frontend/widgets/C_vt_003AB4F0.drv.cpp,
harness/frontend/widgets/C_vt_003AB518.drv.cpp, harness/frontend/widgets/C_vt_003AB588.setup.cpp, harness/frontend/widgets/C_vt_003AB598.drv.cpp,
harness/frontend/widgets/C_vt_003AB5D8.drv.cpp, harness/frontend/widgets/widgets_006.drv.cpp, harness/frontend/widgets/widgets_007.drv.cpp
harness/hud/C_vt_003AB374.drv.cpp, harness/net/net_005.drv.cpp, harness/frontend/online/C_vt_003ABF94.roster.cpp,
harness/frontend/online/C_vt_003ABFAC.activate.cpp, harness/frontend/screens/C_vt_003ABEBC.drv.cpp
