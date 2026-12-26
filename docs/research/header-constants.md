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
  others), 64 rows have no name, and 44 files of ours have no row (boottask, fs_001, savedevice, math_001 ..: merged or split otherwise than the game).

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
| hud/hud_004 | 90 | 3 -> 3 | 17 of 17 | same | dword 47 of 57 (a 27 of its own) |
| hud/hud_006 | 93 | 2 -> 2 | 17 of 17 | same | 47 of 59 (.9) |
| hud/hud_007 | 94 | 3 -> 3 | 17 of 17 | same | 45 of 64 (56 40 ..: optional constants of screen.h; our source has literals) |
| hud/hud_009 | 96 | 16 -> 16 | 17 of 17 | same | 19 of 58 (.4) |
| frontend/widgets/C_vt_003AB568 | 285 | 5 -> 5 | 43 of 43 | same | 66 of 68 (8 26) |

The same five in the place of their objects in ltcgfull_i30 (`relink.py`): 29 of their 29 functions match. In the rest of the program 0x5F4A0 was lost and 0xF31E0
gained against a relink without any change; both are known ties of LTCG's symbol numbers. That link had no barrier (rule 5), so it measured the new
symbols, not the start-up code. **Not measured:** a link with the barrier, and one with all files. Ties are to be expected there; `relink.py --pad` is the remedy.

**The switch** (built by q1x: `B3_HEADER_CONSTS=1`, tools/hdrlink.py; numbers in section "q1x"). Nothing in src/ changes at first. For each file with a row the link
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
| 4 | Old names out: core/hconst names in 318 source and 5 harness files replaced by the new ones, include lines written into the files, core/hconst and oldnames.h deleted | mechanical, a script in tools/ | one | 1 |
| 5 | `g_k<address>` references that lie in a file's own run read the file's constant | after 3, per folder | with 3 | |

Batch 3, own constants / start-up functions left (files with a row; 266 of the 589 rows need nothing):

| folder | files | constants | start-up functions |
|---|---|---|---|
| assets (11 files; one table of 869), cg1/audio (2; one table of 2,015) | 13 | 4,910 | 4 |
| frontend/widgets | 49 | 763 | 395 |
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
  switch on include/core/vec4.h takes krUnitScale. Of the files without it five are ours: four of them do not include vec4.h, and render2d_006, which does, has six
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
  function per file with layout.h reads: 221 start-up functions and 25 others read D3D's. In ours the start-up function of the last such file (frontend/render/render_001) comes before
  LazySetPointParams, and all read that file's constant: 196 of the 202 header start-up functions whose bytes still differ. With the switch off ours is D3D's too.
  A fact about the order of the walk that `config/ltcgfull_root_order.txt` could carry; not tried.
- **Files without a row**: cheats, C_vt_003ABFB4, C_vt_003AC084, C_vt_003ABECC, C_vt_003ABDFC, online_005, widgets_004 and widgets_005 still bring the 22 derived constants of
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

## Repeat it

```sh
python tools/filerows.py                              # functions -> rows, summary (9 s); --rows 126 200, --funcs 0x64230 0x6FC90 for the evidence
python tools/filerows.py --write                      # row_functions.csv, link_order.csv, file_moves.csv, file_sort.csv
python tools/filesplit.py --plan high                 # splits of the plan (dry run; --apply)
python tools/filemerge.py --plan high --try           # merges of the plan, each kept only with 0 lost
python tools/hdrconsts.py table                       # XBE -> config/xcu/header_profiles.csv (3 s)
python tools/hdrconsts.py check                       # all files (3 minutes); `check 94 285` two segments (1 s)
python tools/hdrconsts.py include src/hud/hud_007.cpp # the include lines of a file
python tools/hdrconsts.py file src/hud/hud_007.cpp    # the file with its headers: harness and XBE (15 s; src/ untouched)
```
