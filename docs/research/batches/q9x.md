q9x: src/hud, include lines and own constants in the game's order (rows 98-119 of config/xcu/link_order.csv), 2026-12-26

RESULT
22 of 22 files done. 111 of 111 functions of src/hud still MATCH in their harness (tuscore --cmp against my baseline: 0 lost, 0 changed in every file).
Start-up functions: all files "all" except hud_006 (18 of 19, see NOT DONE 2). .bss order: the game's in all 22.
Constant run: 19 files "all"; hudsigns 42/79, C_vt_003AB32C 53/56, hud_013 58/59 (see NOT DONE).
These are harness and object-level results only; no whole-program link was made.

row | file | start-up | constants (dwords) | .bss | matches
 98 | hudsigns.cpp        | 18/18 | 42/79   | same | 7/7
 99 | C_vt_003AB32C.cpp   | 20/20 | 53/56   | same | 7/7
100 | hud_001.cpp         | 18/18 | 66/66   | same | 6/6
101 | hud_002.cpp         | 17/17 | 51/51   | same | 3/3
102 | hud_003.cpp         | 23/23 | 58/58   | same | 1/1
103 | hud_004.cpp         | 18/18 | 57/57   | same | 3/3
104 | hud_005.cpp         | 17/17 | 51/51   | same | 2/2
105 | C_vt_003AB374.cpp   | 23/23 | 53/53   | same | 3/3
106 | hud_006.cpp         | 18/19 | 59/59   | same | 2/2
107 | hud_007.cpp         | 17/17 | 64/64   | same | 3/3
108 | hud_008.cpp         | 21/21 | 63/63   | same | 6/6
109 | hud_009.cpp         | 17/17 | 58/58   | same | 20/20
110 | C_vt_003AB3B0.cpp   | 17/17 | 65/65   | same | 3/3
111 | C_vt_003AB38C.cpp   | 17/17 | 256/256 | same | 8/8
112 | strikeout.cpp       | 26/26 | 152/152 | same | 14/14
113 | hud_012.cpp         | 48/48 | 90/90   | same | 9/9
114 | hud_013.cpp         | 19/19 | 58/59   | same | 3/3
115 | hud_014.cpp         | 19/19 | 59/59   | same | 3/3
116 | awards.cpp          | 19/19 | 65/65   | same | 3/3
117 | hud_r117.cpp        | 17/17 | 49/49   | same | 1/1
118 | hud_016.cpp         | 18/18 | 56/56   | same | 3/3
119 | hud_r119.cpp        | 3/3   | 20/20   | same | 1/1

Tables moved out of src/core/gamedata.cpp to the file that has them in the game's run: g_awardNames (awards.cpp), g_awardRowTab (C_vt_003AB38C.cpp),
g_strikeAwardDefs (strikeout.cpp, now const). Their stand-ins in the drivers are gone.

NOT DONE, AND WHY
1. hudsigns 42/79: the game has a 1.2 INSIDE screen.h's constants (between krBottomMargin and krSafeMarginHeight). It needs an optional constant in the header (merge item 1);
   behind it the run is the game's by eye, not checked by the tool.
2. hud_006 start-up function 19 (s_buttonUV): the instructions are the game's; the only two rows that differ are the call's target and the pushed address, which are those of our own
   build. I read this as a limit of the check, not as a difference; only a whole-program link shows it.
3. C_vt_003AB32C (last 3 dwords) and hud_013 (last one) are the texts " ", "+ " and the ellipsis: wide strings, not constants.
4. strikeout has 21 dwords MORE than the game behind its run: the file's `static const float kPip..` / `kSpin..`. As numbers they lose 0x54D90 and 0x56300. They will shift the
   constants of the files behind it in the final link.
5. Names are guesses throughout. Constants without a known reader stand in UnplacedConstants<row>.
6. GUESSED SOURCE, not evidence: in hud_012, 18 zero vectors (kMessagePosA.., kSlotPosA..) only take the compiler numbers that the .bss order asks for. The game may have had something
   else there. In strikeout and hud_012 the products behind plain numbers (0.0625 = 2/32, 0.525 = 0.7*0.75, 0.231 = 0.33*0.7, 21 = 7*3) have the right bits, no more.

MERGE ITEMS
1. include/core/consts/screen.h: optional constant 1.2f behind krPromptMargin (only segment 85 / hudsigns.cpp has it); then krSignShadowOffset leaves hudsigns.cpp.
2. config/xcu/header_profiles.csv: rows 110, 111, 117, 119 have the old file names (hud_010, hud_011, hud_015, hud_017). Make the table again (tools/hdrconsts.py table).
3. include/core/rdataconst.h: g_k389CB4, g_k389CB8 have no definition and no reader any more: delete them (and the two externs in harness/hud/hud_007.drv.cpp).
   g_k388E90 (hud_008.cpp:504) and g_k3895C8 (strikeout.cpp, last block) are defined but read nowhere: delete extern and definition.
4. src/frontend/widgets/C_vt_003AB500.cpp:457 reads g_k388F08 (22): use krBottomMargin; then hud_008.cpp:505 and the extern go.
5. g_k38875C (330) is krBreakerWidth of hud_001.cpp but is defined in C_vt_003AB500.cpp.
6. config/symbols.csv: no new rows.

RULES
Added to docs/research/header-constants.md "q9x: hud" (7 rules).
tools/ownwrite.py: new spec word `number krName ..` (optional header constants stay numbers in the code, the name goes to UnplacedConstants). Additive.

CHECKS
- progress.py --no-map: all hud files, C_vt_003AB4D0 50/50, C_vt_003AB500 60/60, widgets_007 18/18 (they include hud sources or headers).
- xcuvals.py --check hud: 0 wrong values (the first run had 13 rows, all from two comments of mine with the address of the first store: kBottomBarPosition, kBoostUV; corrected).
  148 of the 298 objects have no address and are not compared.
- annbind.py: 3 rows, none in hud (net/C_vt_003AC6E8, render/C_vt_003AB368, render/render_006).
- gate.py q9x: 89 errors, all "tracked file deleted" from the earlier file moves (q5x).
UNCHECKED: whole-program link, so also g_strikeAwardDefs as const and the string pointers of hudsigns there.

FILES CHANGED
src/hud: all 22 files listed above
src/core/gamedata.cpp (three tables out; q7x edits this file too)
include/hud/awardswidget.h (g_awardNames const)
harness/hud: awards.drv, C_vt_003AB38C.drv, strikeout.drv, hud_012.drv, hud_006.drv (real body of MakeUVRect)
tools/ownwrite.py, docs/research/header-constants.md
