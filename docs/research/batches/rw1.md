rw1: groundwork for a matching decompilation of RenderWare's graphics half, and its first files (final)

RESULT
34 files in src/renderware/: 185 of 190 functions match (16,487 of 21,658 bytes), 5 are marked NONMATCHING.
In all 34 files the annotated functions and variables stand in the game's order and the variables' contents are equal.
A match is per-function evidence only (own bytes plus every call and data target). No link was made with any of these objects.
Nothing was committed or staged.

COUNTS PER FILE (match / functions)
os/xbox/osintf 1/1
src: babbox 1/1, bacamera 14/18, baframe 14/14, baimras 3/3, baraster 12/12, basync 6/6, batypehf 2/2
src/pipe/p2: bapipe 2/2, p2core 5/5, p2heap 5/5, p2renderstate 1/1, xbox/im3dpipe 4/4
src/plcore: babinary 5/5, bacolor 2/2, baerr 3/3, bafsys 3/3, bamemory 18/19, baresour 7/7, bastream 5/5, batkbin 1/1, batkreg 7/7,
  resmem 5/5, rwgrp 2/2, rwstring 6/6
world: babinwor 7/7, bageomet 6/6, balight 6/6, bamateri 8/8, bamatlst 3/3, basector 4/4, baworld 8/8, pipe/p2/bapipew 4/4,
  pipe/p2/xbox/wrldpipe 5/5

va         | size | status      | note
0x001D7D90 | 2887 | NONMATCHING | CameraBuildPerspClipPlanes, 405 rows: order of the float operations differs all over
0x001D88E0 |  410 | NONMATCHING | CameraBuildPerspViewMatrix, 83 rows: order of the products, XMM registers
0x001D8A80 | 1306 | NONMATCHING | CameraBuildParallelClipPlanes, 202 rows: our frame is 16 bytes smaller
0x001D8FA0 |  408 | NONMATCHING | CameraBuildParallelViewMatrix, 59 rows (46 at best); about 4,000 spellings tried
0x001E0B40 |  168 | NONMATCHING | _rwFreeListFreeReal, 2 rows: base and index of one address change places
All other 185: MATCH (list in build/reports/rwmatch.json).

PROVED
- Flags /O2 /G6 /arch:SSE, C, no /GL, the XDK's CL 13.10.3077. Absent, shown by lost matches: /Ob1, /Ob0, /Ox, /Oi-, /Op, /Oa, /Ow, /G7, /Oy-,
  /O1, /Os. Each row proves this only for the files it changes; the table is in the doc.
- resmem.c does not fit the common flags: one function matches only with /Ob1. The other explanation is a dropped function that also called it.
- File boundaries: .text, .rdata (19 files), .data (29) and .bss (39) have the files in one order without overlaps.
- The range in the task was not right: the graphics half ends at 0x1F5670, not 0x1F5000. 0x24D5E0-0x24DAD2 is RenderWare Audio; only
  0x24D5A0 (56 bytes, batkbin.c) belongs to graphics there.
- 33 of the 34 files carry their $Id string, equal to the game's. rwgrp.c has none in the game's string list.

GUESSED OR OPEN
- Names. 602 functions: 236 exact, 129 high, 60 medium, 78 guess, 99 without a name. "exact" is about the code, not the name. At the end I
  tested the hand-given names against RenderWare 3.7: 57 that claimed a 3.7 origin do not occur there, and are now marked guess (nearly all
  the Xb names). 17 names in our own sources are not known from RenderWare 3.7 either; their rows say so.
- File names rwgrp.c and p2define.c (no $Id), and the last object 0x1F4EA0-0x1F5670 (unnamed).
- /G6 against /G5 and /GB give the same code. /GS, /GX, /MT: nothing so far decides them.
- Error names E_RW_NULLP (0x80000016) and E_RW_ENGINESTATUS (0x80000018), the struct RpWorldListEntry.
- Whose data 0x3C0848-0x3C0948 is (only RenderWare Audio code reads it); the order of the COMMON variables (7 files, not in file order).
- The meaning of the four open camera functions was compared by reading only. They were never run.

NOT CHECKED
- progress.py, ltcgfull.py and the link tools were not run. That they ignore src/renderware/ was checked on their file lists: they take
  *.cpp only, and srcsets.whole_program() returns the same 641 game files as before.
- gate.py --all-src gave no line about src/renderware/; its extension list has .c, but whether it saw these untracked files was not checked. Its 3 errors are in game files.
- tools/srcsets.py is a global input of progress.py, so the next full progress run recomputes every file.
- docs/README.md has no row for the new doc and CLAUDE.md no entry for the new tools (told not to touch it).
- No symbols.csv rows are proposed: the names live in config/renderware_functions.csv until the user decides about the sources.

PACKAGES (bytes of code still open)
A core                 98 fns, 24,677: exact shape 1,523, near 23,154
    badevice bavector bamatrix baimage batextur baresamp palquant
B pipeline and world  113 fns, 21,602: exact shape 2,645, near 18,957
    baim3d p2define p2dep p2resort baclump bamesh bameshop baworobj
C driver              101 fns, 27,043: all from the disassembly
    xbcache xbrendst xbraster xbdevice xbmemory xb2drend xbsprite
D formats, pipelines  101 fns, 25,114: all from the disassembly
    xbconvrt xbtexdic nodeXBoxSubmitNoLight native xbvtxfmt xbpixelshader nodeXBoxWorldSectorAllInOne xblights nodeXBoxAtomicAllInOne xbpipe,
    the unnamed last object
The four camera functions (5,003 bytes) are extra; try them again after bavector and bamatrix. "Near" = RenderWare 3.7 has the function or one
with the same role. Expect trouble in float-heavy code (bavector, bamatrix, palquant, baresamp): 4 of the 5 open functions are of that kind.

FINAL LINK: plan only, in the doc ("Into the final link"). ealink.py is the model. First candidates: baraster.c, basync.c.

NEW RULES: in the doc ("Rules that decided matches"). The two that matter most for the packages:
- zero variables without an initialiser get the compiler's own order; with "= 0" they keep the source's order (7 files needed it);
- static functions get register arguments even without /GL, so static or not decides a match (0x1E83A0).

FILES
Changed: tools/srcsets.py (src/renderware/ is left out of whole_program)
New: tools/rwmatch.py  tools/rwvary.py  tools/test_rwmatch.py (13 tests, pass)
     config/renderware_functions.csv  config/renderware_data.csv
     docs/research/renderware-matching.md
     include/renderware/: rprights.h rpworld.h rwcore.h rwmath.h rwplcore.h rwresmem.h rwstream.h rxheap.h rxpipe.h
     src/renderware/os/xbox/osintf.c
     src/renderware/src/: babbox.c bacamera.c baframe.c baimras.c baraster.c basync.c batypehf.c
     src/renderware/src/pipe/p2/: bapipe.c p2core.c p2heap.c p2renderstate.c xbox/im3dpipe.c
     src/renderware/src/plcore/: babinary.c bacolor.c baerr.c bafsys.c bamemory.c baresour.c bastream.c batkbin.c batkreg.c resmem.c rwgrp.c
       rwstring.c
     src/renderware/world/: babinwor.c bageomet.c balight.c bamateri.c bamatlst.c basector.c baworld.c pipe/p2/bapipew.c pipe/p2/xbox/wrldpipe.c
Untracked scratch: build/agent_rw1/ (mkmap.py regenerates both CSVs from names.py, align.pkl and the fetched 3.7 files in build/rw37:
keep both directories while the packages run).
