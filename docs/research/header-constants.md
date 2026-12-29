# Header constants: the part of the image that repeats once per source file (p7x, 2026-12-26)

The game's source files include a common set of headers with `const float` constants, constants derived from them, constant vectors and
inline functions. Every file keeps its own copy: in .rdata (0x3830E8-0x3AA000), in the start-up code (.text$yc and its table, .CRT$XCU
at 0x3B2390), in .bss and in .data. This is item 2 of the work list in [final-link.md](final-link.md) "p2x".

**State.** The headers are written: `include/core/consts/` (28 files; nothing in src/ includes them yet). `config/xcu/header_profiles.csv` says
which file includes which of them, in which order. Compiled in scratch modules, one per file of the game, they give the game's constants,
start-up functions and order for all 580 files behind g_game's own (table below). That is a comparison piece by piece, not a proof. Since q1x
the link tools can switch them on (`B3_HEADER_CONSTS=1`, section "q1x"): in the whole-program link all 12,228 start-up functions of header constants in
our 485 files are the game's, in order, and no function is lost but for ties. What a file adds itself is the work that is left.

| compared with the XBE (`python tools/hdrconsts.py check`, 3 minutes) | same | of |
|---|---|---|
| start-up functions of header constants: code and order | 13,156 | 13,156 |
| files whose header constants have the game's order in .bss | 524 | 524 |
| files without start-up code of their own: every .bss offset | 379 | 393 (the other 14 have objects of their own between the constants) |
| const runs: header constants in the game's order, the rest counted as the file's own | 580 | 580 |
| const runs of files without constants of their own: every dword | 273 | 273 |
| groups of constant vectors at the file's place in .data | 528 | 531 (segment 351 has one group less in the game, 400 and 506 one more; no constant behind them shows it) |

The 13,958 entries of the start-up table are all accounted for: g_game's constructor, 13,160 of headers (13,156 above, and two each in segments 4
and 401, which have the frame time and nothing else), 797 of single files. Of the 39,878 dwords of the const block, 27,679 (110,716 bytes) come from
headers and 12,199 (48,796 bytes) from single files. In .data the vectors take 80,656 bytes between 0x3F7CA0 and 0x4182A0, in .bss the
zero vectors 8,640 bytes between 0x4A1FC0 and 0x4A4390.

## The headers

22 pieces can be told apart: each of them is missing in some file, or stands elsewhere, or has a gap in front of it in which another file has
something. Pieces that always come together in this order may have been one header in the game (irradiance, halves, heightrange, twentyfive). File
names, constant names and what a constant is for are ours, unless the arithmetic says it: the PS2 map has no float constants of headers,
only the style (`kr`, `kn`). "Old" is the block name in config/xcu/xcu_blocks.csv and core/hconst.

| code | header | files | constants kept in .rdata, in order (optional ones in brackets) | derived constants (start-up code, .bss) | old |
|---|---|---|---|---|---|
| U | units.h | 459 | 2.2369363 0.44704 [3.28084 0.00062137119] | | |
| b m M | mathconsts.h, moremaths.h, allmaths.h | 47 / 23 / 519 | pi/180 180/pi [pi] pi/2 [2 pi, sqrt 2, 1/(2 pi)] 1/65536 [2 .01 .01 .01 .999 .1] 1 [0.25] | | |
| A | worldaxes.h | 540 | | vectors 0, X, Y, Z | |
| 1 | unitscale.h | 568 | 1 | | |
| B | matrixaxes.h | 511 | | vectors X, Y, Z, W | |
| R | randomconsts.h, randomfloat.h | 11 / 521 | [2^32] | 2^-32 | H1 |
| T | frametime.h | 512 | [0.5] 1/29.97 | 2952 and 3708 frames in seconds | H2 |
| C | objectaxes.h | 459 | | vectors X, Y, Z | |
| S | speeds.h | 459 | 1 | 50 mph in m/s | H3 |
| 3 | smallranges.h | 483 | -3 3 | | |
| I | irradiance.h | 456 | 2 .75 .5 .8, the five spherical-harmonics factors (0.429043 ..), sqrt 3 | | |
| h | halves.h | 456 | .5 .6 | | |
| H | heightrange.h | 456 | -500 500 | | |
| 2 | twentyfive.h | 456 | 25 | | |
| F | fadelevel.h | 451 | .35 | | |
| 5 | fifty.h | 422 | 50 10 | | |
| W | screen.h | 417 | 30 22 [30] 27 36 [nine of the HUD] .125 .875 [174 27] | 11: 640, 480, 610, 458, 36, 27, 27, 36, 60, 420, 60 | H5 |
| V | movetime.h | 438 | .2 8 500 | 1/.2 | H4.0 |
| K | fardistance.h | 437 | 1000 | 1/1000 | H4.1 |
| D | distances.h | 274 | .001 | | |
| L | layout.h | 218 | 320 240 30 22 .4 [84] .4 [30 40 85 410 384] 16 1 64 32 4 2 0 0 [80 400 600] | 26, the 16-pixel grid of the menus | H6 |
| Z | highlightfade.h | 87 | (.35 of fadelevel.h) | .35, .35 * 2/3 | H7 |

- **mathconsts, moremaths and allmaths are one header read by more or fewer inline functions.** 47 files keep the short form, 23 also pi, 2 and three times
  .01, 519 also sqrt 2, .999 and .1. So two more headers with inline functions stand on the first.
- **distances.h.** 274 files have .001 behind fardistance.h, and exactly those 274 also keep the feet and miles of units.h: one header's
  inline functions read all three. (Two more files read the feet themselves, segments 114 and 458; two have a .001 of their own, 351 and 363.)
- **units, objectaxes and speeds come together** in the same 459 files. objectaxes stands directly in front of speeds.h, except in segments 392 and 465
  (in front of frametime.h).
- **The random scale comes from an integer**: 11 files have 2^-32 without the 2^32 in .rdata, so it is `1.0f / (float)kuRandomMax`.

## Which file includes what

`config/xcu/header_profiles.csv`, 589 rows in link order, one per const run: `const_va..const_end`, the segment of the start-up table (empty: the
file has no start-up code), `data_va` of its vectors, `headers`, `own_reads` (optional header constants it keeps), `own_consts` and
`own_inits` (how many constants and start-up functions are its own), `src` (from config/tu_split.csv). `python tools/hdrconsts.py table` writes it
from the XBE.

91 different lists, 54 of them in one file only. The most common, with the codes above:

| files | list | files | list |
|---|---|---|---|
| 84 | UMA1BRTCS3IhH2F5WVKDL | 16 | b1 |
| 80 | UMA1BRTCS3IhH2F5WVKDLZ | 16 | UMA1BRTCS3IhH2FVK |
| 68 | UMA1BRTCS3IhH2F5WVK | 15 | UMA1BRT**3CS**IhH2F5WVKD |
| 44 | MA1BRT | 13 | UMA1BRTCS3IhH2F |
| 34 | UMA1BRTCS3IhH2F5WVKD | 10 | UMA1BRT**3CS**IhH2F5WVK |
| 33 | UMA1BRT**3CS**IhH2F5WVKDL | 9 | UMA1BRT**5CS**3IhH2WFVK |
| 22 | UMA1BRTCS3IhH2F**VK5W** | 8 | **R**UMA1BTCS3IhH2F5WVK |

- One order fits nearly everything: U M A 1 B R T C S 3 I h H 2 F 5 W V K D L Z. A file that includes one header early moves that one forward (3 before
  CS; 5 before CS; VK before 5W; R in front, segments 67, 69, 70, 80, 114, 273-275, 288, 296, 300, 375, 385, 432; T in front, segments 25, 26, 155, 228, 398).
- **In every file the constants in .rdata, the start-up functions and the vectors follow the same order**, that of the definitions. 13,156 start-up functions
  and 580 runs show no exception.
- **The const runs show files the start-up table cannot**: 56 rows have constants but no start-up code. The table of 527 segments
  ([xcu-segmentation.md](xcu-segmentation.md)) is therefore not the whole list of files, and tu_split.csv has no name for them.
- Rows 0-7 stand in front of g_game's file and row 8 is that file (segment 0). Their derived constants are plain .data, in definition order: that is the
  evidence for the order of A, B, C among the floats.
- **Our files.** 486 of the 530 files in src/ (without EA) have a row; 39 rows name a file src/ does not have (ai_006..ai_013, flow_008..: merged into
  others), 64 rows have no name, and 44 files of ours have no row (boottask, fs/hddfile, savedevice, math/intersection ..: merged or split otherwise than the game).

## What the compiler does (VC7.1, /GL + /LTCG)

1. **A literal `const float` leaves one copy per file in .rdata if something in the file reads it**: the start value of another header variable, an inline function
   in a header, even one nobody calls, or the file's own code. Nobody reads it: nothing is left. It takes no number and has no start-up code, so an unread
   constant can stand in a header without any trace.
2. **A derived constant gets a start-up function and a float in .bss**, in every file, read or not:

   | form | start-up function |
   |---|---|
   | `= krA` (a copy), `= krA - krB`, `= 2952.0f * krA`, `= 1.0f / krA`, `= (float)knA`, `= 1.0f / (float)kuA` | yes |
   | `= 640.0f`, `= knA` (converted without a cast), `= knA / 29.97f`, `= 1.0f / (float)0xffffffff` | no, folded by the front end |

   Hence the grid's `(float)knMenuWidth` and the random scale's `(float)kuRandomMax`: the cast is in the source.
3. **Divisions by constants are joined unless brackets keep them apart.** `(w / t) / h` and `(1.0f / h) * (w / t)` give two `mulss`, as in the game (W/16/64,
   H/16/32); `w / t / h` gives one with the product.
4. **A const object with a constructor** (`const CConstVector kXAxis(1.0f, 0.0f, 0.0f);`) is run at link time and becomes data, but it takes two compiler numbers like
   a derived constant (three with a destructor).
5. **The barrier.** LTCG runs start-up functions itself, in link order, until one it cannot run; everything behind that one stays code. A constructor that only writes memory
   is no barrier; a call of native code is, and so is `atexit`, that is, any destructor:

   | first start-up function of the link | derived constants of the files behind it |
   |---|---|
   | constructor visible to LTCG, no destructor (src/game/gameobj.cpp today: `SRaceObjInit`) | folded, no start-up code |
   | the same, and the constructor calls native code | start-up functions |
   | the same, with a destructor, or `atexit` written out | start-up functions |

   In the game it is g_game's: `mov esi, &g_game; call 0x15790`, then `atexit(0x2CC1F0)` (segment 0, 0x257580); 0x2CC1F0 calls CFeStreamBuffer::Release 0x1C9600 for the member at
   +0x2D0CC, so that class has a destructor and CB3Game the implicit one. Since q1x ours has it too (include/app/feloadtask.h, src/game/gameobj.cpp).

## The names decide the order in .bss

[bss-order.md](bss-order.md) has the model: a derived constant is number k of its file, and its place follows from min(hash of its name, hash of
`$S<2k>`), highest first. With the vectors counted (rule 4) the open questions there are answered:

- **The "11 start-up functions in front of H1" are 8 in front of the random scale** (worldaxes and matrixaxes, four vectors each) **and 3 in front of the 50 mph**
  (objectaxes). Both have the same effect on the later constants, which is why 22 numbers fitted most files.
- The files that did not fit (25, 465, 89, 304, 155, 471 ..) have another order of the pieces, or no matrixaxes (segment 431).

One name per constant has to be right for all 524 files at once. The names in core/consts are: checked by the model and by the linker. The intervals of hash values
left for a name, where they are narrow (0..1023; the name must hash into it, research/phase1/bsshash/predict.py `bucket`):

| constant | interval | constant | interval | constant | interval |
|---|---|---|---|---|---|
| krRandomIntToUnit | 300-306 | krHudTextTop | 700-915 | krScrollSpanY | 125-147 |
| krShortMovieSeconds | 213-299 | krLetterboxTopBarHeight | 389-572 | krTileMapCellsY | 94-124 |
| krLongMovieLength | 309-385 | krMenuTotalWidth | 389-507 | krTiledWidthU | 166-206 |
| krInvMoveTime | 286-299 | krMenuPageCentreX | 211-262 | krGridHeightV, krLayoutColumns | 390-573 |
| krScreenRight | 698-738 | krMenuInnerMaxX | 212-263 | krHelpBarRowHeight | 388-400 |
| krScreenBottomY | 167-207 | krInvFontScaleX | 701-916 | krBodyTop | 18-93 |
| krSafeBorderX | 16-91 | krScrollPixelsX | 387-399 | krContentOuterHeight | 212-263 |
| krOverscanMarginY | 94-124 | krHighlightFadeTime | 301-307 | krContentTextRows | 167-207 |
| krSubtitleRowHeight | 17-92 | | | | |

(krInvMoveTime: 214-299 by itself, 286 upwards with the names chosen for krShortMovieSeconds and krContentHeight.) The others only have to be high enough (from about 390
or 700). The intervals replace the list in bss-order.md, which had the wrong numbers in front. **Never rename, add or remove a derived constant or a CConstVector**
without `hdrconsts.py check`; literals can be renamed, corrected and added freely.

## Turning it on

**What it does to our functions.** Five files, each as a scratch copy with its headers in front (`hdrconsts.py file`), the harness with a barrier object in front:

| file | segment | harness, before -> after | header start-up functions | .bss order | const run equal up to |
|---|---|---|---|---|---|
| hud/escapedistance | 90 | 3 -> 3 | 17 of 17 | same | dword 47 of 57 (a 27 of its own) |
| hud/buttonprompt | 93 | 2 -> 2 | 17 of 17 | same | 47 of 59 (.9) |
| hud/laptimer | 94 | 3 -> 3 | 17 of 17 | same | 45 of 64 (56 40 ..: optional constants of screen.h; our source has literals) |
| hud/hudmanager | 96 | 16 -> 16 | 17 of 17 | same | 19 of 58 (.4) |
| frontend/widgets/trackselector | 285 | 5 -> 5 | 43 of 43 | same | 66 of 68 (8 26) |

The same five in the place of their objects in ltcgfull_i30 (`relink.py`): 29 of their 29 functions match. In the rest of the program 0x5F4A0 was lost and 0xF31E0
gained against a relink without any change; both are known ties of LTCG's symbol numbers. That link had no barrier (rule 5), so it measured the new
symbols, not the start-up code. **Not measured:** a link with the barrier, and one with all files. Ties are to be expected there; `relink.py --pad` is the remedy.

**The switch is history (q21x): the include lines are in the files and there is no forced include.** What it was: (built by q1x: `B3_HEADER_CONSTS=1`, tools/hdrlink.py; numbers in section "q1x"). Nothing in src/ changes at first. For each file with a row the link
tool writes a small header, the lines of `hdrconsts.py include` plus `#include "core/consts/oldnames.h"`, and compiles the file with `/FI<that header>` and
`/DB3_HEADER_CONSTS`. oldnames.h shuts core/hconst/h1.h..h7.h and maps their placeholder names (kH5_610 ..; 318 files use them) to the new ones. The harness
keeps core/hconst until the files carry the includes themselves. A file that has them already (batch 3, the 63 files under "Still open") guards them with
B3_HEADER_CONSTS and gets no forced include, only the define. g_game's destructor is in the source for good.

## Still open

- **12,199 constants and 797 start-up functions of single files.** Their values and order are in the XBE, `hdrconsts.py file` shows the first one that differs. Many of the
  constants stand in our sources as literals (they then come from the literal pool) or as `g_k<address>` references.
- **773 of these constants, in 63 files, stand between two headers' constants** (most of them in segment 463): the file's own class header was included
  in the middle of the common ones. The forced include cannot give that order; those files need the include lines in the source, their own constants between them.
- Some of these places are the same in several files, so they are small headers not split off yet: .6 in front of layout.h (segments 283, 290, 295, 301, 313), 30 in front of
  smallranges.h (35, 39, 40, 44), 4.5 there (31, 34, 36), .0254 in front of speeds.h (77, 78), 1 in front of fadelevel.h (349, 453, 455).
- 14 files have .bss objects of their own without start-up code between the constants; only the order of the header constants can be compared there.
- The 64 rows without a name, the 39 names without a file and our 44 files without a row.
- What the constants are for: .2, 8, 500, 1000, 25, .35, 50, 10, -3, 3, .5, .6, the 2952 and 3708 frames.
- Which constant of equal value a function reads: one for the whole program (section "q1x"). 177 of the 186 values in the block are read from another place in our
  link; `hdrlink.py measure DIR -v` lists them.

## Batches

| # | batch | size | agents | needs |
|---|---|---|---|---|
| 2 | Rows and files: a file of ours or a new name for every row, in config/tu_split.csv; which of our 44 files belong to which row | table done (q2x, "Rows and files" below); the low-confidence boundaries and the rest of the moves are open | one | |
| 1 | **Done (q1x).** The switch: forced include in ltcgfull.py, relink.py and finallink.py; g_game's destructor (0x2CC1F0); one whole-program link with it on for the 486 files, against the same with it off; the ties | 3 tools, 1 source file | one, first | |
| 3 | The files' own constants and start-up functions, by folder: turn the literals into file-level `const float`s in the game's order, `file` command until both lines say "all", harness MATCHes kept | see below | one per line below, in parallel | nobody else in the folder; batch 1 only for the final measurement |
| 4 | **Done (q21x, tools/oldnames_out.py).** Old names out: core/hconst names in 318 source and 5 harness files replaced by the new ones, include lines written into the files, core/hconst and oldnames.h deleted | mechanical, a script in tools/ | one | 1 |
| 5 | `g_k<address>` references that lie in a file's own run read the file's constant | after 3, per folder | with 3 | |

Batch 3, own constants / start-up functions left (files with a row; 266 of the 589 rows need nothing):

| folder | files | constants | start-up functions |
|---|---|---|---|
| assets (11 files; one table of 869), cg1/audio (2; one table of 2,015) | 13 | 4,910 | 4 |
| frontend/widgets (q6x: 22 files written, 20 complete; section "q6x") | 49 | 763 before q6x | 395 before q6x |
| physics (one table of 587), score (372) | 17 | 1,223 | 11 |
| audio (349), app, game, race, fx | 55 | 869 | 20 |
| render, frontend/render | 45 | 551 | 136 |
| hud | 22 | 466 | 71 |
| frontend/flow, frontend/online, frontend/screens, frontend | 151 | 945 | 116 |
| vehicle, camera, gamemodes, traffic, world, ai | 103 | 685 | 25 |
| cg1/online, net, online, track, cg1/movie and the rest | 70 | 155 | 19 |
| rows without a name (batch 2 first; one table of 891) | 64 | 1,632 | 0 |

The tables are not single constants but arrays (tools/gentables.py makes such initialisers from the XBE). A constant that stands *between* two headers' constants comes from a header:
the file's own (then the file gets its include lines now, with the constants between them), or one that several files share (then a small new header, or an optional literal in the
neighbour: it leaves no trace in the other files, rule 1).

## q6x: a file's own constants, the recipe (2026-12-26)

Done in frontend/widgets: 22 files, 1,120 of 1,124 start-up functions equal, the .bss order the game's in all 22, 229 of 229 harness matches kept. State per file and what is left:
docs/research/batches/q6x.md (until it is filed: build/reports/q6x.txt). These numbers are per file (harness + `hdrconsts.py file`); the whole-program link with them is not made yet.

**Recipe** (ROW = the file's row in config/xcu/header_profiles.csv):

1. `python tools/progress.py --no-map FILE.cpp`, `python tools/tuscore.py SRC --save base.json`.
2. `python tools/ownconsts.py ROW`: every constant `cN` of the file's part of the run, every own start-up function `iN` with its code, who reads the result, the interval its
   name's bucket must lie in, and how many *hidden objects* stand in front of it (rule 4). `python tools/ownwrite.py --lits ROW`: the source lines where each value stands.
3. Write a spec (format: head of tools/ownwrite.py): `cN krName`, `iN krName = expression`; several name candidates (`kr{Row,Line}{Pitch,Step}`), the tool takes the first set that gives the order.
4. `python tools/ownwrite.py SPEC` (dry run, read it), then `--apply`; it can be applied again after a change of the spec. Edit by hand what it cannot replace (indexed arrays, vectors).
5. progress.py, `tuscore.py SRC --cmp base.json`, `python tools/hdrconsts.py file SRC` until it says "all" twice and nothing is lost. A lost match: rule 7.
6. At the end `python tools/xcuvals.py --check FOLDER` (it found a vector (4, 0) that is (4, 4)), and the files whose harness includes the source.

**Rules**

1. The compiler puts the *value* of a named literal constant into the code; the constant stays in the run if anything read it. So the names of equal values are chosen by meaning and by the place in the run.
2. A start-up function that loads a value which is not in the file's own run is a product or sum of literals that are there, folded by the compiler: `krTilePixels * 7.0f`. `= 0.4f` gives no
   start-up function. The last digits tell the expression: `1.0f - 0.9f` = 0.100000024, `1.0f - krTextLineScale` = 0.39999998 (0xAB538's i47; `krHalfPivot * 0.8f` is 0.4), `360.0f / (krArrowSize * krPi)` = 0x3F92AD5C.
3. Vectors in .data behind the header vectors are `const CVec2` / `const CVec4F` objects of the file; their address order is their order in the source.
4. Every derived constant takes two compiler numbers (`$S<n>`), and so does every vector object that LTCG turns into data: the hidden objects. A vector of which only a part is computed counts too.
5. In a harness a derived constant folds into its readers unless a start-up function in front of it cannot be run at link time: `core/consts/barrier.h`, first include (empty in the whole-program link).
6. A derived constant that another file or a template argument uses needs `extern const float`.
7. A name instead of a number can change the order of instructions or the registers of hoisted constants (0xE33B0, 0xC7FF0, 0xCE2B0, 0xD1E10, 0xD2020, 0xE9DA0): leave the number at that place (`literal cN`), one constant after the other.
   This does not always help: 0xEB5E0 and 0xEAC60 (widgets/recordlist) keep a swapped base and index with all 19 suspects back as numbers; that file has the include lines only.
8. Tables and texts between the constants are objects of the file too (`extern const UTF16 kNoTimeText[] = {..}`, `const float krNumberColumns[2] = {..}`): put them into the block at their place.
9. A constant without a known reader leaves no trace: the tool reads it in an inline function `UnplacedConstants<ROW>` that nobody calls. Each one is an open question, not a finding.
10. Own names must differ from the headers' (krListTop, krRowPitch are taken; the tool stops).
11. Drivers that use an old `g_fe_..` float as a sink need an object of their own.
12. `float x[3]` with a start-up function: the order of the operands of the first element differs from the others' (row 310: `{ a[0] + b - c, b + a[1] - c, b + a[2] - c }`).
13. A `const CVec2` that a start-up function reads by `.x` only can fold to its number (row 319's i49, open); one whose address is used elsewhere is read from memory (rows 309, 317).

**The header name krScrollSpanY is wrong:** row 319 narrows its bucket to 126..145 (p7x had 125..147), it has 146. Proposal: `krTileGridSizeY` (138); not renamed yet, every file with layout.h has to be checked after it.

## Rows and files (q2x, 2026-12-26)

Batch 2. Every row of the profile table is one source file of the game, in link order, and so is the code: the 4,257 functions in address order, cut
into 586 groups, one per row (3 rows have no code of their own). `tools/filerows.py` finds the cut, `config/xcu/row_functions.csv` holds it.

**What ties a function to a row exactly:** it indexes a table in the row's constants, reads a float the row's start-up code writes, reads the row's
header vectors (0x3F7CA0) or its zero vector (the i-th 16 bytes from 0x4A1FC0 belong to the i-th row with worldaxes.h), or the row's start-up code
calls it. A scalar constant is only a hint (equal values share an address), and so is the place of a global in .bss.

**Rules that place the boundaries:**

1. **One class = one file.** The 56 menu states with an `OnMessage` in 0x64500-0x6FC8F stand against exactly the 56 rows 129-184 that have
   highlightfade.h, and the four states that read data of their own (0x698E0, 0x6B920, 0x6BC40, 0x6D4C0) fall on the rows that own it. The ten pages
   0x6FCF0-0x74680 stand against rows 186-195 the same way. Another vtable class therefore means another file, unless a rule says why not.
2. **Header-inline copies stand at the head of the first file that needs them** (0x114E0-0x11F10, 0x13B80, 0x1A8F0): they mark a file's start and do not
   belong to the class they are members of.
3. **A small inline virtual stands where the vtable is made**, not in the file of its class: 0x15570-0x157xx, the game modes' one-liners, are in the
   file of g_game's constructor.
4. The constructor and the drawing function of one 2D object are one file (rows 328-343).

**Confidence.** `start` in row_functions.csv is the probability of the cut over all cuts, with the evidence as weights: 262 high (>= 0.9), 124 medium, 199
low. These are weights, not a measured error rate. Solid: rows 126-327 (menus, pages, screens, online screens, widgets). Weak: rows 35-57 (game modes),
59-97 (render), 121-125, and most of 344-588, where many neighbouring rows have the same headers and no constants. Corrections go into
`config/xcu/row_rules.csv` with their reason, then `python tools/filerows.py --write`.

**The plan** (written by the same command): `link_order.csv` (all files in the game's order; a row's target file and what it consists of now),
`file_moves.csv` (function, from, to, row, confidence), `file_sort.csv` (files whose functions are not in address order, for tools/funcsort.py).
A PS2 file name is given for 64 rows (`ps2_file`); the target keeps our present name. `ltcgfull.py --order addr` follows the plan by itself as soon as the
files are cut: it orders them by their lowest function.

**Doing it:** `tools/filesplit.py` moves functions into a new file: each harness then holds the other half as source, so both links have the code they had.
`tools/filemerge.py --try` puts one file into another, joins the two drivers and takes everything back unless every function of the file and of all
harnesses that include it still matches. A name both drivers define goes from the second one; what stops a merge is mostly two stand-ins of one
function with different bodies, or a function two harness files bring in as source. Those need the hand.

### More files cut and joined (q5x, 2026-12-26)

**The game modes have files now** (rows 36-51, rules in row_rules.csv). Three facts agree there:

- the classes stand in the order of the code, one block each: 0x3A9B18, 0x3A9048, 0x3A9D50, 0x3A99A8, 0x3A9170, 0x3A9770, CModeSlots, 0x3A93E8, 0x3A9280,
  0x3A9EA0, 0x3AA240, 0x3A9528, CModeCOnline, 0x3A98A0 (config/vtable_slots.csv);
- **a method that several vtables hold stands in the file of their common base class** (0x27700), or, when the linker folded equal copies, in the first
  file that has one: 0x25930 and 0x25970 are in both 0x3A99A8's and 0x3A9B18's tables. A class label taken from any one of the vtables cuts such a
  file in pieces, which is what the first plan did;
- the rows' own constants: of the whole game only 0x27AD0 reads row 44's 4.8, and 0x25050 / 0x25500 / 0x25AB0 read 4.5 / 140 / 180, the three of row 41.

**A row's own constant is evidence only when few functions of the game read the value.** Constants with at most three readers and at most two owning rows
agree with the present cut 142 times and disagree 120 times; most of the 120 are far away and accidental. Useful is a rare value read NEAR the row:
that moved 0x38200 (1/96, one reader) to row 71. Rows 59-97, 121-125 and 344-588 have no more evidence of this kind; their cuts stay low.

**Tools:**

- `filesplit.py --try` writes, builds both files and every harness that includes the old one, and puts everything back on a miss; `--undo NEW.cpp` later. An
  annotation in front of declarations moves down to its function, one `#pragma inline_depth` pair around several functions becomes one pair each, a
  plain function the other half calls gets a prototype.
- `filemerge.py` tries three ways (one joined driver; both drivers, double stand-ins taken from A's; or from B's) with `harnessrepair.py`, which takes the
  double definitions out by the compiler's own messages. `filemerge.py --move OLD NEW 0x..` puts single functions into a file that exists.
- `sortfiles.py` puts files into address order (file_sort.csv), one at a time, and keeps only what still matches.
- `tusplit.py` makes config/tu_split.csv from row_functions.csv and the annotations in src/ (`filerows.py --write` runs it; `--check`). The row's start-up
  segment stands on one line only, that of the file with most of the row's functions, which is how datadefs.py finds the owner of a start-up constant.
- **A failed merge finished by hand is checked with a whole `progress.py --no-map`**, not with the file alone: 24 other harnesses hold menuinput.cpp as
  source and lost their link when it grew. `harnessrepair.py TU --write` gives such a harness `/FORCE:UNRESOLVED`.
- Two files that define the same stand-in headers' globals in one link: `#define HARNESS_SECOND` in front of the second one's includes
  (fe_standins.h, screen_standins.h, online_standins.h then only declare).

## q1x: the switch, measured (2026-12-26)

**How to use it.** `B3_HEADER_CONSTS=1 python tools/ltcgfull.py` (off by default: another baseline; ltcgfull.json records `header_consts`). relink.py follows the
snapshot it is given. finallink.py takes the snapshot's objects and gets `--own-inits`. `python tools/hdrlink.py measure DIR [-v]` compares a link with the
XBE; -v lists what is left per file (start-up functions, constants, values read from another place): the work list of batches 2, 3 and 5.

| whole-program link (B3_LTCGFULL_ROOT_ORDER=1, tree of b1b4262de) | off, before | off, with the destructor | on | the game |
|---|---|---|---|---|
| functions that match (of 4,257) | 4,255 | 4,255 | 4,256 | |
| which differ | 0x5C380, 0x5F4A0 | 0x2AEA0, 0x303D0 | 0x5F4A0 | |
| start-up functions | 76 | 5,643 | 13,081 | 13,958 |
| equal to the game's: code, and order within the file | | 204 | 12,486 | |
| of them header constants, in the 485 files with start-up code | | 199 | **12,228 of 12,228** | |
| files with the game's .bss order of these / with every offset | | | 485 / 351 | |
| files whose whole part of the table is the game's, nothing missing or added | | | 345 | |
| const runs / equal to the last dword / without a wrong dword | 0 | 0 | 486 / 132 / 384 | |
| dwords of them in the right place | | | 25,429 | 35,020 |

| final link (finallink.py as in final-link.md "p2x", finaldiff.py) | off (whole start-up blob, `--init-cut 0xA00`) | on (`--own-inits`) |
|---|---|---|
| functions identical / equal but for addresses / different / not emitted | 1,759 / 2,471 / 17 / 10 | 1,759 / 2,472 / 16 / 10 |
| equal functions with every data address the game's / some moved | 1,735 / 404 | 1,772 / 368 |
| start-up functions carried over from the original | 13,958 less 0xA00 bytes | 1,243 (229 more left out: 600 of ours have no counterpart and take their room) |
| our start-up functions with the game's bytes once their data is redirected | | 12,249 of 12,486 |

- **The barrier.** 0x257580 is the only start-up function of the game that calls `atexit` (all 13,958 entries checked; the CRT's 0x24334D has no other caller), so g_game's is the
  only destructor missing in our source, and none is there too many. `CFeStreamBuffer` has constructor and destructor for good: 0x15790 stores what the constructor
  sets (+0x14 = 4, +4 = 0, +0 = 0), 0x18CBC0 has one as a local (two calls of Release at its exits). All 427 functions of the 12 files that see the class match.
  In `ltcgfull` atexit is unresolved; that is a barrier as well.
- **The lone 1.0 (unitscale.h) is CVec4's.** The game's Normalise splats 1.0 from 0x3832AC: dword 15 of its file's constants, the second of the two 1.0s. With the
  switch on include/core/vec4.h takes krUnitScale. Of the files without it five are ours: four of them do not include vec4.h, and render2d/batch2d, which does, has six
  constants too many.
- **A named constant in a header of ours that the game does not have is a difference in every file that includes it** (a dword in .rdata, two symbol numbers).
  There were three outside core/hconst: kVec4One, kVec4ZeroLenSq (vec4.h), kPadDeadZone (input.h). Without them, under the switch, 93 more const runs are equal to
  the last dword (39 before). The link with them still in it lost 0x5C380 as well: a tie, below.
- **One address per value: the first function LTCG compiles that reads it decides.** It walks from the last file to the first, callees before callers. Is the value read by name
  there, that file's constant serves the whole program, literals and other files' constants of the same value included; is it a literal, the pool does, and no
  constant is read any more (13 small links, build/agent_q1x/pool.py, pool2.py: the callee's constant beats the caller's, an inline function's is that of the first file
  that has it). So a file need not read its own copy, as was assumed above; the game's 186 values in the const block each name one constant that has to be read by name
  *first*, and its 612 others one that must not. Ours: 9 of the 186 at the right constant, 5 more in the right file, 30 in another file, 142 in the
  pool, and 15 of the 612 at a constant (`measure -v`).
  Not checked against the game's own order: 109 of the 186 have no reader in a file behind the constant's, 77 have, so the call graph matters there; and 81 have no reader in
  the file that holds the constant at all (18 of these files are not ours): an inline function, an `extern const`, or a function that we have in the wrong file.
- **64, 0.53125 and -8 are read from D3D's part of the image** (0x35BF1C, 0x35BEE0, 0x35BF14; 273 reads): the first function compiled with such a literal was one of the
  library (64: D3D::LazySetPointParams 0x35799F, 0.53125: D3DDevice_SetScreenSpaceOffset 0x34E4E7), so the pool constant went there. 64 is also krTitleBarPixels, which one start-up
  function per file with layout.h reads: 221 start-up functions and 25 others read D3D's. In ours the start-up function of the last such file (frontend/render/buttonsprite) comes before
  LazySetPointParams, and all read that file's constant: 196 of the 202 header start-up functions whose bytes still differ. With the switch off ours is D3D's too.
  A fact about the order of the walk that `config/ltcgfull_root_order.txt` could carry; not tried.
- **Files without a row**: cheats, C_vt_003ABFB4, C_vt_003AC084, C_vt_003ABECC, C_vt_003ABDFC, online/rankresults, widgets_004 and widgets_005 still bring the 22 derived constants of
  core/hconst, render/shaderdata 213 start-up functions of its own: most of our 595 without a counterpart. They go with batch 2.
- **The headers settle no tie by themselves.** Pads (of 64) at which a function matches, tools/padscan.py, without -> with its headers and a barrier in front:

  | 0x5F0A0 | 0x5F4A0 | 0x5FD30 | 0x5C380 | 0xBA6A0 | 0x2AEA0 | 0xF31E0 | 0xB4B10 | 0x303D0 | 0x66C40 (new) | 0x73CE0, 0x186030 | 0x1B64E0 |
  |---|---|---|---|---|---|---|---|---|---|---|---|
  | 62 -> 45 | 2 -> 4 | 19 -> 13 | 22 -> 22 | 38 -> 48 | 42 -> 42 | 58 -> 60 | 41 -> 48 | 63 -> 59 | 47 -> 35 | 64 -> 64: no ties any more | 60, has no row |

  The switched-on link with other pads in front (relink.py --pad): 0: 0x5F4A0 differs; 16: 0x2AEA0 0x5C380 0x5F4A0 0xBA6A0; 32: 0x5C380 0x5F4A0 0x66C40 0xB4B10;
  48: 0x5C380 0x5F4A0 0x66C40. Nothing but ties, so no function is lost for a real reason. What the headers do change is the number *inside* the file: the right number in front needs all
  files in front complete. In eventrecords.cpp no pad fits all three functions at once (with headers and barrier 0x5F4A0 at 53-56, 0x5FD30 at 33-45); with the headers alone, their
  derived constants folded, pads 53 and 54 do. So the numbers inside the file still differ from the game's, which the file's own constants may settle.
- **Where the hybrid link stops.** The linker puts native contributions of .text$yc in front of LTCG's, so as long as one start-up function is carried over, ours cannot lie at
  the game's addresses. The table in the data blob keeps the game's pointers for those that are ours.

## q7x: the big tables (2026-12-26)

Rows 379, 382-384, 414-424, 497, 498 and 588. The long tables come from the XBE (`tools/gentables.py`, `--check`), the short ones are written out. Per file numbers: report q7x.

**What the counts were.** "One table of 869 / 712 / 578 dwords" is a run of 5 to 11 tables by event, track, vehicle or place, one behind the other in the file of the functions that search
them. Two of the big ones are no game data:

- Row 588 ("2,015"): 0x3A8088-0x3A8304 are `D3D8.h`'s `D3DCONST` arrays (`extern const __declspec(selectany)`: D3DDIRTYFROMRENDERSTATE, D3DSIMPLERENDERSTATEENCODE, ..). The same bytes are in
  d3d8.lib and, as every XDK library was built with that header, even in libc.lib. The D3D section reads them (0x35539D, 0x355684). Behind them stand text literals and vtables. The row's own
  run ends at 0x3A8084; the dword there is 0, a constant or padding.
- Row 542 ("891"): mostly UPnP request texts (`M-SEARCH * HTTP/1.1`, `POST ..`), also in xonline.lib. No reader was found in the game. Not done.

**Rules**

1. An aggregate with initialisers is static data only up to its first element that is not a constant expression. Everything behind that is stored by the start-up function, constants too. The path tables
   0x419A20, 0x419B90, 0x41A360 have their first store at +4, +0x10, +4, the first `count`: the count came from a function (`PathLength(array)` in include/assets/uipaths.h), not from `sizeof`.
2. A table of objects whose constructor gets literals becomes static data. To stay in .bss with start-up code its elements must be computed from named constants (0x5A8D18: `WRECK_WAVE(step)`), and
   the constants stand in the run where they are declared, between the tables.
3. LTCG drops a start-up function when nothing reads the table: the harness driver has to read it.
4. A reader that declares a table without `const`, or with another type, keeps its declaration: define the table const and add `#pragma comment(linker, "/alternatename:?old@@3PAHA=?new@@3QBHB")`.
5. `hdrconsts.py file` stops counting at the first gap and compares path addresses as numbers. A table still missing in the middle hides everything behind it.
6. header_profiles.csv names files by their position at the time it was made. After splits and merges use the `src` column of link_order.csv (rows 416-425 and 495-499 were off).
7. A constant in front of allmaths.h's (0x39D750 = 2.2369363) has to stand in front of the include lines; ownwrite.py puts it behind the first one.

`tools/dropdef.py SRC names.. --apply` takes the old definitions out of core/gamedata.cpp, vecdata.cpp and the like.

## q8x: render and frontend/render (2026-12-26)

17 files of the two folders have their include lines and, where the row has some, their own constants. Rules, each with the case that shows it:

1. **The row of a file comes from `link_order.csv`**, never from the `src` column of header_profiles.csv until that is made again (row 75 is render/createshape, not skids).
2. **Named constants can change code that has numbers.** In 0x2DF00 (eatrax) names for the texture coordinates gave 103 differing rows, the numbers 0: `literal cN` in the spec leaves
   the number in the code. In 0xF9CE0 (frontend/render/boxsprite) one name (c1) cost 135 rows.
3. **A guarded function static with a plain number in its initialiser needs an inline function around it**: a named `const float` for the number adds a dword to the file's run (eatrax: 3.618, 5.1595917).
4. **A vector of which one component is a number and the other is computed is static data** (0x4A3560 / 0x4A3568: (0, 0.625), (0.625, 0)). Its start-up function stores one float, and the
   object is no part of the .bss order. Its address is the store's, rounded down to 8 (CVec2) or 16 (CVec4).
5. **Read the compiler's own numbers instead of guessing hidden objects.** Compiled without /GL the start-up functions of the .CRT$XCU sections carry the same numbers (`_$E58` for
   `$S58`), so the real .bss bucket of each is known. In render/arrowbox every one takes two; ownconsts.py counted a third for functions with a stack frame and asked for 18 + 10 hidden numbers
   that do not exist. Without the extra ones the order is the game's (`hidden iN -1` in the spec takes the third one back).
6. **A start-up function that builds a vector on the stack and copies it** (`and esp, -8`, `movss [esp]`, `mov eax, [esp]`) has a named local in the inline function or constructor:
   `CVec2 r; r.x = ..; r.y = ..; return r;`. `return CVec2(..)`, a constructor's initialiser list and a plain `CVec2[2]` store in place (0x2B5180, 0x2B4EA0; include/render/texrect.h).
7. **`a / c` and `b / c` with vectors give one reciprocal per component** and `movaps; mulss [mem]` with the reciprocal in the register (0x2647B0); a product with an `inv` vector loads the memory
   operand first. The rectangle there comes from a function that returns the struct, not from a constructor (38 differing rows against 5).
8. **Plain (non-const) floats** show as loads from .data and from its zero tail in the start-up code (0x3EBDA4 on: 12, 15, 18, then 0x4A1D74 on: 0, 0, 0): the numbers of the arrows in the pad picture.
9. A run that is a table (render/createshape: 121 dwords = the four particle shapes) is written as the table. Its gaps of one dword in front of arrays are the 8-byte alignment, not constants;
   `hdrconsts.py file` stops counting at the first of them, so compare the addresses in the map.

## q9x: hud (2026-12-26)

All 22 files of src/hud (rows 98-119) have their include lines and own constants. Rules, each with the case that shows it:

1. **A start-up function that stores one plain number is an expression over the file's own constants**, folded by the linker, never `= 0.0625f` (that gets no start-up function). The game's order of the
   constants gives the factors: in strikeout (row 112) 0.0625 = 2 / 32, 3.76991 = krTwoPi * 0.6, 0.525 = 0.7 * 0.75, 0.231 = 0.33 * 0.7, and 1.5, 0.25, 0.75 are copies (`= krPlateGrowTime`). The products are
   guesses with the right bits. For a whole number `(float)knX` also does it (hudsigns: 80).
2. **Two places with one value need one form in a function.** One of them named and the other a number, or two names for one value, moves loads and keeps constants in registers: 0x51C70 (60 rows), 0x58AD0
   (56), 0x5A3F0 (2). `literal cN` and, for the optional constants of the headers, `number krName` in the spec leave the numbers in the code.
3. **String pointers `const char *const kX = ".."` stand in the constant run too, in order** (hudsigns). Used as arguments they turned the operands of one address round (0x4DD00: `[esi+edx+8]`); the
   literals in the code give 0. Eleven names together did it; changing them one group at a time did not help.
4. **`static const float` names that only one function uses are in the image as well.** A table of the file that comes last in the game's run must stand in front of them (g_strikeAwardDefs in strikeout). Turning
   them into numbers loses 0x54D90 and 0x56300, so the 21 dwords stay behind the run.
5. **Names are chosen by `min(bucket(name), bucket($S<n>))`**, so one narrow `$S` in the middle leaves little room for all names behind it. Where nothing fits, the number of hidden objects is the thing to change
   first (hud/hudscore: 24 + 12 leaves three buckets per name, ownconsts.py's first proposal 24 + 10 hardly one). `build/agent_q9x/hid.py ROW` listed the room of every pair.
6. **The driver needs the real body of a function that a start-up function calls**, or the call takes other registers (hud/buttonprompt, MakeUVRect 0x4D990). `hdrconsts.py file` then still says 18 of 19: the two addresses
   it compares are the call's target and the pushed object, both of our build.
7. **A comment with the address of a partly computed vector names the vector, not the first store** (kBottomBarPosition 0x4A2580, kBoostUV 0x54F680), else `xcuvals.py --check` reports wrong values.

## q11x: vehicle, gamemodes, traffic, world, ai (2026-12-26)

Per row: build/reports/q11x.txt. The row of a file comes from config/xcu/link_order.csv; the `src` column of header_profiles.csv is older than the splits. New rules:

1. **An array filled at start-up is one array with `StartValue(x)` elements.** On every element: krBoostDrain (row 35). Static up to number n and stored by code from n on: one `StartValue` at element n is enough
   (krHornTimes 0x41A440, row 517: 25 floats, the four in front in .data, 21 stores from 0x41A450).
2. **A square needs the named constant twice**: `c6 * c6` keeps its start-up function, `1.2f * 1.2f` folds (row 376). 75625 = 275 * 275 (row 515), 0.09 = 0.3 * 0.3 and 1440000 = 1200 * 1200 (row 366).
3. **An expression over another derived constant does not fold** behind the barrier (`0.75f + krOther` gives an addss); write the number times `krUnitScale` (row 483: 0.765625 = `49.0f / 64.0f * krUnitScale`).
4. **id, bool and int tables stand in the constant run too**, as `extern const` in the block, with or without a reader in the file (surfaces 0x110000 region, row 371; seven CgsIDs, row 491; the rank table 0x3A29EC
   of ai/aigaps, whose only reader 0x1734C0 is in ai/aiplanner).
5. **A constant can stand in front of the first header**: 2.23694 is the first of row 365, so its line is above `allmaths.h`.
6. **A second `ownwrite.py --apply` maps names by index**: after a wrong first spec start again from the text before it. Own constants that equal optional HUD constants (40, 1.5, 0.1) can shift the count (row 517).
7. **Split before naming.** A row without a file of its own takes its constants out of the neighbour's run. filesplit.py leaves helpers and `#undef` lines where they cannot work for the other half (0x1A4710: `TF`);
   the harness of the new file copies the old one's, and `filemerge.py --move` between two big harnesses fails on the drivers. 0x109EA0 moved into vehicle/collidingbody with a small driver scored 114: LengthSq 0x38BC0
   goes in line there, at every -inlT from 56 to 64.

## q14x: the last render files (2026-12-26)

Rows 63, 64, 66, 72, 77, 79, 82, 97, 328, 331, 333. Per row: report q14x. New rules:

1. **`extern const` can be needed for a match.** krTextEdgeSize 0x572528 (row 333): as an internal `const float` DrawTextSpriteCb 0xF8B90 scores 18 in 15 of 17 spellings (`dims * (k, k)` starts from the other
   factor; two were worse), with `extern const` on the definition it matches unchanged. Try this before any code form when a constant replaces an `extern float`.
2. **The .bss order of a file gives the hidden numbers without a search.** Row 97: a part's numbers come first, then its colour vector. A start-up function with a stack frame takes no third number (i65-i70).
3. **Which constants are names in the code**: 0x4B4D0 loads two from the file's own run (they must be names) and six from elsewhere (they must be numbers). 0x4D310 needs at least 12 different named constants
   among its uses (10 or 11 names: score 11).
4. **`x - 3.0f` over a member of a vector constant is not folded**, a sum with a named literal is (61.0, row 97).
5. **Differences between colours**: 0.14999998 and 0.3 / 0.19 / 0.19 at 0x409100 are `1.0f - 0.85f` and the difference of two other colours of the row. The last digits show such a value.
6. **Three files share four start-up values** (49/64, 1/64, 49/64, 65/64; rows 64, 66, 483): include/world/skytexture.h. In row 66 a constant of the file itself stands between the third and the fourth in .bss, so
   the fourth name needs a lower bucket; the names of environment.cpp (74 and 74) cannot be the game's.
7. **Shader declarations are part of the run** (row 77: 17 `const DWORD` arrays between 0.75 and the texture sizes), so they belong in the file, not in a data file.

## q13x: audio, app, game, race, fx, profile, physics, score, debug, camera (2026-12-26)

57 files; per file: report q13x. New rules:

1. **A run holds more than floats.** A pair of dwords that no function reads as a float is often a CgsID (8 bytes, on an 8-byte boundary: `ownwrite.py` spec line `cN id kName`), a longer stretch a table
   (`cN move NAME`; from a data file `cN move kNew=g_old < src/core/gamedata.cpp`, then `dropdef.py`). Rows 395 (11 CgsIDs), 388, 401 (sounds), 481 (g_fxSteamKinds, g_fxSurfaceKinds: 524 of 587 dwords), 495.
2. **A data table some code must not see through** stays a non-const `extern` for its readers: the file defines `extern const T kNew[]` and names the old symbol with
   `#pragma comment(linker, "/alternatename:?old@@3PA..A=?kNew@@3QB..B")`; the harness driver's own copy of the old name still wins (0x1824C0, 0x1935F0 keep matching). Not yet tested in a whole-program link.
3. **A lost match is often in an inline helper of the function, not in its own body.** 0x12A210 (0 -> 25, two XMM registers exchanged) came from `* krPartHalf` in TriangleAngles; none of the six names in the
   function itself mattered. 0x164830 (0 -> 9): krFlowEntryTime for 1.5f. The constant stays in the file, the place keeps the number.
4. **Two vectors give the hidden numbers**: 0x5C380's file (row 120) needs 4 compiler numbers between its second and third start-up value; they are the two colours at 0x3FFA60 as `const CVec4F` objects, declared at
   that place. As an SVec4Init array the order is wrong.
5. **A zero-initialised "data" table can be start-up code**: 0x60DFE0 {pool, spread, rise}[4] is `SFxGlassKind t[4] = {{0, k8, k8}, ..}` without a constructor: one named float constant
   among the members is enough for VC 7.1 to fill the whole table at start-up. It stood in zerodata.cpp.
6. **`hdrconsts.py file`: "first N of M equal" stops at an alignment pad** (one zero dword in front of a CgsID or a vector); read the "in order, with gaps" line. It also calls string-pointer tables wrong (rows 7, 8,
   121, 481): it compares the addresses.
7. **An `#define OWN_x` must stand above every include** after a merge (0x17A720: 164 -> 0; the other file's headers had already chosen the macro form of g_textBank).
8. `filesplit.py` did not know `struct __declspec(align(16)) X {`: it left the type in the old file. Fixed; race/flowrecord split at once.

## q10x: frontend/flow, screens, online and the files directly in frontend (2026-12-26)

Rows 122-128 and the rest of frontend up to 272; per file: report q10x. New rules:

1. **The results and leaderboard panels are built from the layout constants**: y 95 = `krListTop + 10.0f`, height 305 = `(krListBottom - krListTop) - 20.0f` (rows 197, 237, 242, 252: this is why these files
   read krListTop / krListBottom), width 430 = `krMenuPageRightEdge - krBoardX`. Other widths are sums of the file's own columns: 180 = 40 + 140 (row 242), 520 = 40+200+5+50+5+200+20 (197), 355 = 40+150+5+140+20 (252).
2. **Usual derivations of front-end numbers**: 48, 112, 224, 272, 336, 368, 544 = `krTilePixels * n`; 256 = `krTilePixels * 16`; 496 = `512.0f - krTilePixels`; 280 = `krTilePixels * 17.5f`; 18 = `krTilePixels + 2`;
   179.2 = `krTitleBarPixels * 2.8f`; 0.35 and 0.2333 = krFadeLevel and krFadeLevel * (2/3); 384 = krListWidth.
3. **A table can start one entry late in our source.** If its first entry is a layout constant or part of a text, the game indexes it `[n - 1]` and the number in front is another constant: kTextIdsA (row 204, 600.0f in
   front), g_eaMonthDays (118 = the 'v' of a text in front), both with one entry too many before.
4. **A text between two own constants** must be the real one, as a raw spec line `cN extern const wchar_t kText[] = L"---";` (L"--" and L"---" differ in the run). The same for the ellipsis of row 241.
5. **Scroll bar positions** are `kListAnchor.x + kListSize.x + 8.0f`, anchor first: with `const CVec2` operands this gives the game's `movss [size]; addss [anchor]`.
6. If a name in the code costs a match, keep the number there (`literal cN` in the spec): rows 252 and others.
7. **A row can have an array of vectors between two headers** (row 124: g_feIconUVs 0x5576B0 in front of randomfloat.h, its size table behind frametime.h). `CVec2(..)` in the array's braces is folded into .data; through an
   inline function that assigns the two members the array stays in .bss with a start-up function. Its shape against the game's is not proven.
8. **`filemerge.py` cannot undo a `filesplit.py` cut** while the `*_src.cpp` harness files of the cut exist (the driver includes the source twice: "too many include files"). `filemerge.py --move` works if both files declare the
   shared array with the same bounds.

## q16x: cg1, net, online, track, core, input and the collection files of core (2026-12-26)

Rows 1, 20, 21, 53-57, 274-278, 339-362 and 521-587; per file: report q16x. New rules:

1. **`tools/movedef.py FROM TO name .. --try`** takes a table or variable out of a collection file (core/gamedata.cpp, zerodata.cpp, another folder's end block) and puts it into the file that owns it: in the
   place of the `extern` line there, or in front of the first function. Second definitions in the harness become declarations (harnessrepair.py), every file whose harness has the source is built, and all is put
   back if one function stops matching. What it refuses: vectors with values (`CVec2`, `CVec4` have constructors in the headers), `const` tables whose values the compiler must not see, names several case files define.
   Two checks it does not make: (a) a harness HEADER that brings in the source (harness/app/line3d_real.h, harness/cg1/render2d/render2d006_real.h) is a host it does not see, so run the whole progress.py after the
   moves (g_2dScratch and g_2dTexture had to go back: some 40 drivers define them beside batch2d.cpp); (b) the initialiser is now read with the owner's type: `char m_cfg[0x40]` turned the floats of
   g_engineLayerCfg into bytes (400.0 -> 0) and every function still matched. `python tools/xcuvals.py --check FOLDER` for each folder that got something finds it (g_fxSparkDefs too).
2. **A constant that other files read as `g_k<address>` is this file's own constant if the address lies in its run**: move the definition here with movedef.py, then `cN move g_k..` in the spec puts it in its place in
   the block (0x3A69B8-0x3A69D0 pad.cpp, 0x3A7950 online/buddycompare, 0x3A7F38 audio/soundbanklist, 0x39A34C net/redteamcount). The name stays; the readers do not change. The definitions had been at the end of whatever file needed them first.
3. **An array of `CVec2(1.0f, 2.0f)` calls with nothing but numbers is static data**, without a start-up function and without a change of the .bss order: g_meterUV0 / g_meterUV1 (0x409590) went home from vecdata.cpp that way.
   One named constant among the numbers makes start-up code of it (q13x, rule 5).
4. **CTexRect** (include/render/texrect.h) has a constructor for each form of the start-up code: four numbers (0x2B4910), two corners divided by the texture's size (0x5727F8, 0x5727E0, 0x572838), a picture's place and
   size. Each has two named corners (`CVec2 a(..), b(..); uv0 = a; uv1 = b;`). Without them the members are filled in place, and with `const CVec2 &` parameters copied to `a` and `b` a fifth and sixth instruction differ.
5. **A vector table written as one array of floats can be two rectangles**: g_feBarUV[12] (0x57284C) was the last three numbers of one, the first word of something else, and the next one; its index 3 (123.72) and 11
   (22.352) belong to nobody. Start-up values that make no sense beside their neighbours are the sign.
6. **New names in a file can turn the operands of a sum far away** (0xFAE00: `edge.x + corner.x`, load of the corner first). `(edge.x + zero) + corner.x` with a local `float zero = 0.0f` gives the first operand a number
   of its own and puts it right without an instruction; fourteen other forms did not.
7. **`ownwrite.py --from OLDTEXT` writes over later edits of the functions.** With go.py's `pre_ROW.cpp` make the hand edits before the first run, or again after it.
8. **Do not try to split sprites.cpp by rows** (555-564): its `#pragma optimize("y", off)` lines stand under an `#ifdef` that covers several rows. wstring.cpp and unicode.cpp (526-531, 533), and rows
   578, 579 and 585 of the audio engine lose a match or a declaration when they are cut (report q16x).

## q15x: the remaining widget files, score/combo (2026-12-26)

Rows 281-284 288-291 293 296 303 304 312 316 319 320 323 326 327 are complete (start-up functions, .bss order and const run all equal).

1. **`extern const` rescues vectors too**: 0xBEC10 117 -> 0 with `extern const CVec2` on the definition (q14x's rule for floats).
2. **A last share is `1.0f` minus the others.** The bits tell: 0x3E4CCCCC is `1.0f - 0.4f - 0.4f`, not 0.2f (0x571B9C, third column of the goal list), 0x3DCCCCCB is `1.0f - 0.1f - 0.8f`, not 0.1f
   (0x571BD8). A constant one or two units off a round number is a difference.
3. **The start-up code gives a sum's operand order**: `movss [256]; addss [own]` for 0x571AE8 is written `own + kSize.x`. For `movaps xmm; addss [mem]` write `(rows + first)` (0x56FD68).
4. **A plain number stored at start-up comes from named constants** (`1.0f / krFlashTime`). Written as a number it becomes a static constant and folds into its readers (C_vt_003AB4C8: 35 and 148 rows).
5. **An array that several start-up functions write is several objects** (0x4065A0, 0x406C90). A float[5] with only its last two elements computed is one array, static up to there (0x419188, 0x41919C).
   Give its comment the address of element 0, not of the first store: xcuvals.py reads the first address.
6. **Four floats filled by a function with a stack frame are a CTexRect** (0x56FD98, 0x56FDB0, 0x56FE08); with the real objects FadeTo 0xB9D10 lost its last 2 rows.
7. **Two own constants squeezed against a header constant narrow the header's name**: krTileGridSizeY (bucket 126..145) for krScrollSpanY, krBodyPosY (86..91) for krBodyTop. krMenuBodyTop (80) fitted
   the file at hand and broke two others: check at least ten finished files.
8. **Before ownwrite.py**: delete the source's `core/consts/` include lines and its definitions of texts the spec writes (constants between two headers are dropped without a message otherwise); a candidate
   name that a header has shows as "no fit".
9. **Zero dwords between small tables are unused first entries.** g_comboRepeatMsg starts at 0x3A4AEC with 4 zero bytes (kinds 0 and 1), g_slamMsgOwn at 0x3A4B14 (slam kind 0); byte tables are aligned to 4 only.
10. **More than 100 compile errors after `filemerge.py --move` can be one lost macro** (row 496: `RAWF`, moved as an empty #define / #undef pair). `--keep`, compile, read the first line.
11. **After a split of a shared source, look at its include headers** (`render2d006_real.h` brings in batch2d.cpp, whose 0x1C58A0 and 0x1C5F40 are in moviesprite.cpp now): two functions of C_vt_003AB4D0 and
    one of widgets/recordlist differed until the harness had the second file.

## q18x: the files that were left (2026-12-26)

`hdrconsts.py file` over all 519 files (build/agent_q18x/aud.py; table in docs/research/batches/q18x.md), then the ones that were not equal.

1. **A list, not a constructor, for a struct that is filled at start-up.** `SFxSpeedRamp g = { krA, krB, krC, krD }` with named constants is start-up code (0x2C7510, 0x2C7560, 0x2C75B0);
   the same struct with an inline constructor becomes plain data. One named constant among the members is enough (q13x, rule 5).
2. **A variable in the sum keeps it.** `const float kLoop = 3.0f; .. = kLoop - 2.0f` is folded in 18 forms; the game loads 3 and subtracts the plain `float` 0x3EC22C: `kLoop - g_fade` (0x2BC0D0). If the
   operand's address is in .data, it is a variable of the file. The same for a table: g_streamGroupDefs has 180 entries, and the last 30 are made at start-up because their volumes are the variables 0x3EC244 and 0x3EC248.
3. **`x * 0.25f * 0.5f` is folded to `x * 0.125f`; `0.5f * (x * 0.25f)`, `(x * 0.25f) / 2.0f` and a cast in between are not** (0x570D40).
4. **Named padding is code**: `unsigned char flag, pad[3]` in a struct filled at start-up writes the three bytes too. Leave the padding to the compiler.
5. **Two corners as a local array**: `CVec2 c[2] = { CVec2(..), CVec2(..) }` in an inline constructor gives every element of a table the same two stack slots; two named locals change places after the
   first element (0x269CC0, 187 of 187 instructions).
6. **A header constant named only in a folded initialiser still enters the run**: `255.0f / krTwoPi` brought krTwoPi into row 359, whose run does not have it; `255.0f / (2.0f * krPi)` does not.
7. **The size of a table can hide the next constant**: 0x3A4BB8 behind the 30 events of g_scoreEvents is 1.0f, not event 31. And a second name can be the inside of a table (g_tailgateMessage = g_comboEventMsg + 6).
8. **2^32 stands in front of the maths constants** in the files of rows 541 to 545 (cg1/timer, cg1/online), not behind them; 0x3A6A18 and 0x3A7850 were counted to the file before.
9. **movedef.py must also build FROM.** It tested the new owner and its hosts only; six files lost their own copy of a table that way (14 MATCHes in three of them, three no longer linked; found by the next runs). It builds FROM now when that file has functions.
   The remedy is a copy with the real values in FROM's driver.
10. Tool: `hdrconsts.py file` masks addresses in start-up code, compares strings by text, picks the run with the most equal dwords and prints an "in order, with gaps" line. A zero that is only there for alignment
    in front of an 8-aligned table (CgsID) is not a difference: the linker makes it from the file's position.

## q21x: the old names are out, the last rows (2026-12-26)

core/hconst.h, core/hconst/ and core/consts/oldnames.h are gone: every file with a row has its include lines itself (`tools/oldnames_out.py --check` says 0), and
tools/hdrlink.py forces nothing in front of a file any more; it only passes `-DB3_HEADER_CONSTS`. A new source file needs its lines from `hdrconsts.py include`.

1. **The compiler's own numbers can be read** (q8x rule 5 as a tool): `python tools/initnums.py ROW` compiles the file without /GL at /Od, takes the number of every `_$E<n>` start-up function
   and compares its bucket with the least one the game's .bss order allows (`!!` = this number cannot be the game's, so something with a number is missing in front). Rows that are equal
   (316, 286, 300, 372, 393, 481) have no `!!`. Row 378 needed +6 and got it from three `const CVec4F` axes in front (2 each, though LTCG runs their constructors itself).
2. **A vector of plain numbers takes two compiler numbers and leaves no start-up function**: that is where most "hidden objects" of tools/ownconsts.py are.
3. **vec4.h must not bring krUnitScale into a file whose row does not have it.** Thirteen files of cg1/ got a 1.0 behind the maths constants from the inline CVec4::Normalise, and their own
   constants then stood one place too late (rows 565, 567, 580). vec4.h now takes a plain 1.0f when mathconsts.h is there and unitscale.h is not.
4. **A table that is too long can hold the constants behind it**: g_engineSoundIds (0x39BBF8) had 43 entries, the last four were kEngineSoundId and the six mix levels, which stood there twice (row 388).
5. **"In front of layout.h" can be the header's own optional constant**: 85.0 at 0x396218 is krListTop (row 292); it only had to be named in the file.
6. **An object of another file is made const everywhere at once**: `tools/crossname.py` (list `old new owner.cpp`) takes the second definitions out of src/, makes the readers' declarations
   `extern const`, renames the uses and gives the harness files the constant with a value LTCG does not know. A driver that includes the owner's source must only declare it.
7. `filemerge.py --try` tries only the harness files as they are. Two `*.r2d6.cpp` that include the same real source stop all three ways; with `--keep --mode 1` and one of them deleted flarevertices.cpp
   went into render_004.cpp at once, and the row was equal (20 of 20, 70 of 70).

## q22x: the last rows (66, 96, 370, 471, 472, 513, 519, 567)

1. **A split needs the game's link order in the harness.** The file cut off stands in front of the rest in the game, and LTCG's ties (which of two equal blocks comes first, which register) follow
   the object order. `// HARNESS-ORDER: link-first` in a harness file (`<old>.<new>_src.cpp`) links its object in front of the source under test (tools/harness.py `link_order`). Rows 370 and 519 were
   refused by `filesplit.py --try` (0x112E70, 0x1A9930) and hold with it.
2. **A tie can also hang on the headers of the other object**: 0x112E70 (entitytable.cpp) matches when contactimpulse.cpp includes game/b3game.h or gamemodes/onlinemodeglobals.h and differs without them,
   though contactimpulse.cpp uses nothing of either.
3. **filesplit.py can leave an annotation behind its function** ("symbol not found" for 0x1ACE00) and a helper in the wrong half (EntityMgr_InitBuffers, called only through a header, 0x1A9930).
   Look at both before blaming the compiler.
4. **`x * krUnitScale` in an aggregate makes everything behind it start-up code.** g_streakDefs (0x4182A0, 24 records) stands in .data up to record 0 +0x78 and is filled by 0x25EE20 from there on. A
   CVec2(1.0f, 1.0f) at that place does not do it: the compiler folds such a constructor. The byte stores of the colours say they are `unsigned char [4]`, not one dword.
5. **An unused 8 bytes at the top of a start-up function's frame is the rest of a result struct**: in 0x2647B0 the game reads the first corner back from the rectangle (`r.uv0`), so the whole rectangle
   has a place on the stack. About 70 forms with separate corners gave the right code with 0x1C instead of 0x24. The sums had to be written per component: CVec2::operator+ gives one of the two
   the other operand order, whatever is swapped.
6. **An address behind which many files read the same float is no object of theirs**: equal literals get the address of the one named constant with that value (2.5 at 0x3A2D50, 0.65 at 0x3A2D54,
   0.75 at 0x3A55F8). The readers have a literal; the constant belongs to the row whose run holds the address.
7. **Vertex shader microcode says its own length**: the first word holds 0x2078 and the number of instructions above it (0x3F7B18: 0x00062078 = 6, so 1 + 6 * 4 words). The table is not const in the game (.data).
8. **Row 315 is not "about 18 numbers missing"** (q21x): no single shift of the compiler numbers fits the .bss order from i54 on; at least 17 places with missing numbers would be needed
   (142 numbers by the end). The missing-number model does not explain this file, so do not look for one hidden block there.

## Repeat it

```sh
python tools/initnums.py 378                          # the compiler numbers of a row's start-up functions against the game's .bss order (q21x)
python tools/crossname.py LIST.txt                    # one const name for an object that other files read under an old one (--apply)
python tools/filerows.py                              # functions -> rows, summary (9 s); --rows 126 200, --funcs 0x64230 0x6FC90 for the evidence
python tools/filerows.py --write                      # row_functions.csv, link_order.csv, file_moves.csv, file_sort.csv
python tools/filesplit.py --plan high                 # splits of the plan (dry run; --apply)
python tools/filemerge.py --plan high --try           # merges of the plan, each kept only with 0 lost
python tools/hdrconsts.py table                       # XBE -> config/xcu/header_profiles.csv (3 s)
python tools/hdrconsts.py check                       # all files (3 minutes); `check 94 285` two segments (1 s)
python tools/hdrconsts.py include src/hud/laptimer.cpp # the include lines of a file
python tools/hdrconsts.py file src/hud/laptimer.cpp    # the file with its headers: harness and XBE (15 s; src/ untouched)
```
