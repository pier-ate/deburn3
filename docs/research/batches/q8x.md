q8x (Opus), 2026-12-26: header constants of src/render and src/frontend/render, batch 3

RESULT
18 files have their include lines, 13 of them also own constants: 190 of these files' 198, 58 of their 59 own start-up functions equal (one differs in 5 instructions).
No match lost in the 18 files, nor in the 22 other files whose harness includes one of them. 11 files with 210 own constants and 69 own start-up functions were left:
q5x's uncommitted changes are in them. No whole progress.py run (other agents were editing), no whole-program link, nothing committed.

PER FILE (start-up functions, .bss order and const run: `hdrconsts.py file` after the last edit; matches: tuscore --cmp with the scores of before)
row | file | own constants | start-up functions equal | .bss order | const run | matches
58  | render/eatrax.cpp            | 24  | 38 of 38 (21 own; before: 17) | same      | 73 of 73   | 5/5
92  | render/render_022.cpp        | 8   | 22 of 22 (5 own)   | same      | 58 of 58   | 3/3
96  | render/render_026.cpp        | 6   | 21 of 22 (7 own)   | DIFFERENT | 33 of 33   | 2/2
75  | render/render_012.cpp        | 121 | 3 of 3             | same      | 18 of 139 as counted, see below | 1/1
76  | render/render_014.cpp        | 12, 4 done | 17 of 17    | same      | 54 of 62   | 3/3
73  | render/skids.cpp             | 1   | 17 of 17           | same      | 50 of 50   | 10/10
90  | render/sparks.cpp            | 6   | 17 of 17           | same      | 55 of 55   | 11/11
80  | render/render_016.cpp        | 1   | 17 of 17           | same      | 50 of 50   | 2/2
95  | render/render_024.cpp        | 1   | 15 of 15           | same      | 28 of 28   | 1/1
81  | render/render_018.cpp        | 0   | 0 of 0             | same      | 6 of 6     | 2/2
88  | render/render_019.cpp        | 0   | 0 of 0             | same      | 6 of 6     | 1/1
89  | render/render_020.cpp        | 0   | 17 of 17           | same      | 49 of 49   | 4/4
94  | render/render_023.cpp        | 0   | 15 of 15           | same      | 27 of 27   | 3/3 (*)
67  | render/render_007.cpp        | 0   | not measured (**)  | -         | -          | 15/15
329 | frontend/render/render_r329.cpp | 3  | 32 of 32 (15 own) | same     | 55 of 55   | 2/2
330 | frontend/render/render_003.cpp  | 3  | 4 of 4 (1 own)    | same     | 21 of 21   | 1/1
336 | frontend/render/render_008.cpp  | 10 | 26 of 26 (9 own)  | same     | 62 of 62   | 4/4
338 | frontend/render/render_010.cpp  | 2  | 18 of 18 (1 own)  | same     | 54 of 54   | 2/2
(*) My baseline of row 94 was of another file (render_024: I changed my script while it ran), so for render_023 "0 lost" rests only on all 3 functions matching now.
(**) hdrconsts.py copies the source to build/hdrconsts, where `#include "traildefs.inc"` (render_007.cpp:975) is not found. The include lines are in, the check is not done.
render_013.cpp (part of row 76) was changed too: two definitions moved to render_014.cpp; 0x3C0D0 still matches.

NOT EQUAL YET
- render_026, 0x2647B0 (fills 0x54F358): 5 instructions of 42 differ: in both sums the game loads the size first. About 45 forms tried; 38 of them are in build/agent_q8x/v96b.txt to v96g.txt.
- render_026, .bss order: g_hudGridRight has bucket 321, its place needs 375 or more. The name is in 16 files and many drivers, several of them outside my fence. Names that fit:
  g_hudGridRightV 456, g_hudGridBottom 560, krBarBottom 687, g_hudGridBottomV 739. (By their values g_hudGridLeft/Right are the bar's top and bottom.)
- render_014, 8 dwords: g_fxPoolSizes / g_fxPoolStarts (0x387470, 0x387480) are const in the game and stand in this file's run; physics/corona.h declares them `extern int` (q7x's folder).
- render_012: `file` stops counting at an alignment gap in front of the first table. Compared by hand in the map of its test link: all 7 tables lie at the game's distances
  from one another (each +0x168), their values are the ones the XBE gave gamedata.cpp.

LEFT: dirty, not by me (row | file | own constants / own start-up functions)
63 radialblur 6/0 | 64 render_004 2/6 | 66 render_006 1/6 | 72 render_009 3/0 | 77 graphicsmgr 100/0 | 79 water 2/0 | 82 shadow 0/0 | 97 C_vt_003AB368 72/54
328 frontend/render/render_001 2/0 | 331 fe3d 4/0 | 333 frontend/render/render_004 18/3 (render_r329 was dirty only by me)
None has a core/consts include line. q5x's report says that batch is finished, so they are free once its changes are landed; row 97 first. The facts for each are ready in
build/agent_q8x/fROW.txt (ownconsts); lROW.txt (where the source has the value) only for 77, 79, 97 and 333.
Rows with no file yet: 59-62, 65 (73 constants), 68, 69 (3 start-up functions), 70, 71, 74, 78, 83-85, 87, 91, 93, 332, 334, 335.
Files with no row of their own by link_order.csv: render_005, 008, 010, 011, 013, 015, 017, shaderdata; frontend/render render_005, render_007. Not touched but for render_013.

WRONG VALUES
xcuvals.py --check render and --check frontend/render: 0 wrong values, 0 files that do not compile. The 5 it showed on the way (kFrameUVUVs, kArrowRowShift; q5x's report has the first) were
wrong addresses in comments ownwrite.py wrote, not wrong data; fixed in the two files and in the tool. No real wrong value was found.

NAMES THAT CLAIM LITTLE
- In UnplacedConstants (no known reader): eatrax (krPanelRate 1.2; its other entries are texture numbers the code has as numbers, because names cost 103 rows), render_022 krSwingWidth,
  krSwingHeight, krBlurMaxSpeed, krBlurFarDistance; render_026 krBarFirstPixel; render_016 krGlowShare; render_024 krMatrixQuarter; render_014 krShapeFour, krShapePointSix; render_008
  krTabHeight; render_010 krBoxBevelBlend (its number is also in the code of 0xF9CE0, where the name costs 135 rows).
- Names of derived constants were partly picked for their .bss place (kUpImageArea, kPadArrowLeftUV, kBarFrameTexRect): the hash fits, the word is ours.
- render_r329: arrows up / down / left / right is my reading of the texture rectangles; nobody looked at the screen.

MERGE ITEMS
1. physics/corona.h:399-400 -> `extern const int`, harness/physics/corona.p357.cpp:16-17 the same, then move both tables from core/gamedata.cpp to render_014.cpp behind krShapeTintLimit.
2. g_hudGridRight -> a name that fits (above), in all files at once; then take `bucket i16 384` out of build/agent_q8x/s96.txt.
3. header_profiles.csv: make the `src` column again (`python tools/hdrconsts.py table`). It names files by an old plan; `hdrconsts.py file` prints the row from it, my spec tools used
   link_order.csv.
4. render_013.cpp + render_014.cpp are one file (row 76), 0x3C0D0 in front.
5. tools/ownconsts.py numbers(): the third compiler number for a function with a stack frame is wrong for row 329. I did not change it, q6x's specs were made with it.
   build/agent_q8x/snum.py ROW prints the real numbers and buckets (a compile without /GL, COFF symbols, a few seconds): worth moving to tools/.
6. tools/hdrconsts.py file: include path of the source's own folder (render_007's traildefs.inc); alignment gaps in the const run.
7. ownwrite.py --apply writes build/agent_q6x/cross.csv, a fixed path in another agent's folder; my runs changed that file.
8. config/symbols.csv: the g_feTab*, g_feFlag*, g_feMenuPulseColour, g_feBevelSize, g_blurDir rows keep the old names.
9. Old names no source reads any more, left in the drivers: render_001.data.nogl.cpp:7-14, render_001.drv.cpp:32, render_003.drv.cpp:14 (frontend/render), widgets/C_vt_003AB5D0.drv.cpp:64-67.

NEW RULES: docs/research/header-constants.md "q8x" (9 rules), one line in docs/RULES.md.

TOOLS (small changes)
ownconsts.py: vectors that are only partly computed no longer take part in the .bss order; fixed places are kept in the fit.
ownwrite.py: `iN mutable NAME = expr`; `literal cN` wins over given places; array types keep their dimension with `= = expr`; a second run also takes out its own second comment line;
  a derived object's address comment is the object's, not the first store's. q6x's specs were not run again with these changes.

NOT CHECKED
- The whole tree together: one progress.py and one whole-program link are needed before landing (definitions left core/zerodata.cpp and core/gamedata.cpp, new ones came in).
- B3_HEADER_CONSTS=1 (hdrlink.py): its OWN_INCLUDE pattern matches the include lines I wrote, but I made no link with it.
- gate.py, argroles, switchcheck were not run. annbind shows 2 rows in the two folders, both in files I did not edit (C_vt_003AB368:164, render_006:915).
- port/: a grep for the removed names in port/ found none; no port build.

FILES CHANGED
src/render: eatrax render_007 render_012 render_013 render_014 render_016 render_018 render_019 render_020 render_022 render_023 render_024 render_026 skids sparks (.cpp)
src/frontend/render: render_003 render_008 render_010 render_r329 (.cpp)
src/core: zerodata.cpp (g_blurDir, g_feFlag*, g_feMenuPulseColour, g_feBevelSize out), gamedata.cpp (the g_shape* tables and CShapeDef out). Both also have other agents' changes.
include/render/texrect.h (new)
harness/render: render_012.drv.cpp render_013.drv.cpp | harness/frontend/render: render_008.drv.cpp render_010.data.nogl.cpp
tools: ownconsts.py ownwrite.py | docs: research/header-constants.md RULES.md
Scratch: build/agent_q8x/ (specs sROW.txt, go.sh, others.sh, snum.py, initdiff.py, ivar.py)

PROPOSED symbols.csv rows
0x003EBDA4,g_sideArrowWidth,data,float 12.0,medium,q8x,pad picture's left and right arrow (render_r329)
0x003EBDA8,g_sideArrowHeight,data,float 15.0,medium,q8x,
0x003EBDAC,g_sideArrowTextureX,data,float 18.0,medium,q8x,
0x004A1D74,g_sideArrowTextureY,data,float 0,medium,q8x,
0x004A1D78,g_upArrowTextureX,data,float 0,medium,q8x,
0x004A1D7C,g_upArrowTextureY,data,float 0,medium,q8x,
0x0054F358,kBarFrameTexRect,data,CTexRect,low,q8x,texture rectangle; no reader known (render_026)
