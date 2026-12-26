p7x (Opus, 2026-12-26): the game's header constants, work list item 2 of final-link.md "p2x"
No functions were assigned, so there is no table of functions. Everything is written up in docs/research/header-constants.md.

RESULT
- The headers are written: include/core/consts/, 28 files. Nothing in src/ includes them yet.
- config/xcu/header_profiles.csv: 589 rows in link order, one per file of the game: which headers, in which order, its const
  run, its segment of the start-up table, how much is its own, our source file. 91 different lists.
- tools/hdrconsts.py: table (XBE -> csv), check (all files against the XBE), include (a file's include lines), file (a source
  file with its headers in front: harness and XBE).
- 22 header pieces can be told apart. One order fits nearly all files; the exceptions are in the csv.
- All 13,958 start-up functions are accounted for: 13,160 from headers, 797 of single files, g_game's constructor.
- Of the const block, 110,716 bytes come from headers and 48,796 from single files.

CHECKED (python tools/hdrconsts.py check, one scratch module per file, last run after the last edit of headers and tool: exit 0)
  start-up functions of header constants, code and order     13,156 of 13,156
  files with the game's .bss order of the header constants      524 of 524
  files without own start-up code: every .bss offset            379 of 393 (14 have own objects between the constants)
  const runs: header constants in the game's order              580 of 580
  const runs without own constants: every dword                 273 of 273
  vector groups at the file's place in .data                    528 of 531 (segments 351, 400, 506 differ by one group)
  The scratch modules hold the headers only. What each file adds itself was counted, not reproduced.

THE SWITCH, MEASURED ON FIVE FILES (hud_004, 006, 007, 009, frontend/widgets/C_vt_003AB568; scratch copies, src/ untouched)
- Harness: 29 MATCH before, 29 after, with and without a barrier object in front. With it all header start-up functions
  (17 or 43 a file) have the game's code, order and .bss order.
- Relink of ltcgfull_i30 with the five in place: their 29 functions match. Against a relink without changes: 0x5F4A0 lost,
  0xF31E0 gained, both known ties. (Both relinks also miss ten functions of online_007 / online_008 that the snapshot's own
  list has. I did not look into it; the likely reason is that p4x renamed buddy functions after the snapshot.)
- That relink had 76 start-up functions as before: without a barrier LTCG folds the new ones. See merge item 1.

NOT DONE
- No whole-program link with the barrier and none with all files: the limit of two relinks was used up.
- Rows 0-8 (in front of and including g_game's file) are not in the check; their derived constants are plain data.
- No progress.py run: no file that src/ or a harness includes was changed.
- What several constants are for is unknown; the names are ours. Names of derived constants must not be changed without the check.

NEW RULES (ltcg-matching.md "p7x", RULES.md)
- What a const float in a header leaves behind, by form; the cast in `(float)kn` matters.
- `(w / t) / h` keeps two divisions, `w / t / h` becomes one.
- LTCG folds derived constants unless an earlier start-up function calls native code or atexit.
- Constant vectors with constructors take two numbers each: the "11 hidden initialisers" of bss-order.md (8 in front of H1, 3 behind H2).

CORRECTIONS IN OTHER DOCS: bss-order.md (the 11 hidden ones, the name intervals), xcu-segmentation.md (H2 is 2952 and 3708 frames
in seconds, H4 is two headers), final-link.md (item 2), README.md.

SPLIT CORRECTIONS: 56 const runs belong to files without start-up code, so the list of 527 segments is not complete. Rows with an
empty `segment` in the csv from row 9 on, first ones 0x386748, 0x386C58, 0x386C70, 0x386D8C, 0x3878B8, 0x387CF0. No name proposed.

MERGE ITEMS
1. src/game/gameobj.cpp: g_game needs its destructor. The game registers atexit(0x2CC1F0), which calls CFeStreamBuffer::Release
   (0x1C9600) for the member at g_game + 0x2D0CC. For example `~SRaceObjInit()` with that call. Until then the header constants
   leave no start-up code in our link.
2. tools/ltcgfull.py, relink.py, finallink.py: the forced include per file (header-constants.md "The switch").
3. CLAUDE.md, command list:
   python tools/hdrconsts.py table | check [segment ..] | include src/x.cpp | file src/x.cpp ..   # (p7x) header constants of the
   game's files: XBE -> config/xcu/header_profiles.csv; include/core/consts against the XBE (3 min for all); one source file with
   its headers in the harness and against the XBE, first difference (15 s, src/ untouched)
4. config/tu_split.csv: names for the 64 rows without one; 39 names whose file src/ does not have; 44 files of ours without a row.

SYMBOLS
0x002CC1F0,CB3Game_AtExit,func,cdecl,likely,p7x,atexit function of g_game: CFeStreamBuffer::Release 0x1C9600 on g_game+0x2D0CC

PLAN OF BATCHES (sizes per folder: header-constants.md "Batches")
1. One agent, first: merge items 1 and 2; then one whole-program link with the switch on for the 486 files that have a row, against
   the same link with it off; then the ties (relink.py --pad).
2. One agent, at the same time as 1: merge item 4.
3. In parallel, one agent per line of the folder table, nobody else in the folder: the files' own constants (12,199) and start-up
   functions (797). Per file `python tools/hdrconsts.py file src/..` until both lines say all, MATCHes kept. Start with
   frontend/widgets (49 files, 763 / 395), render (45, 551 / 136), hud (22, 466 / 71): most start-up functions. The large numbers in
   assets, cg1/audio, physics and score are single tables; tools/gentables.py writes those.
   63 files have own constants between two headers' constants: they need the include lines in the source, not the forced include.
4. One agent, after 1: the placeholder names of core/hconst out of 318 source and 5 harness files, by a script; include lines into
   the files; core/hconst and oldnames.h deleted.
5. With 3: g_k<address> references that lie in a file's own run read the file's own constant.

FILES: docs/research/header-constants.md, include/core/consts/*, config/xcu/header_profiles.csv, tools/hdrconsts.py;
edited docs/README.md, docs/RULES.md, docs/research/{bss-order,xcu-segmentation,final-link,ltcg-matching}.md. No commits.
Scratch: build/agent_p7x/ (not needed any more).
