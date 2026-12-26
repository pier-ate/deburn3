q1x: header constants, batch 1 (the switch)                    tree D:/Projects/b3-q1 (detached at b1b4262de), no commits
================================================================================================================
Findings: docs/research/header-constants.md "q1x" (my tree). Lists per file for batches 2, 3 and 5: q1x_left.txt beside this file.

va         | size  | result   | attempts | note
0x18CBC0   | 0x460 | MATCH   | 6        | stays as it is; plain form not found (see leads)
0x15790, all of gameobj, feloadtask, audioengine, C_vt_003AB4D0, vehiclemodel, boottask, discerror, audio_015, audio_020, entitymgr,
loadscreen, C_vt_003ABFD4: 427 of 427 MATCH in the harness with the destructor (0 lost).

1. The barrier: done, for good (not under the define)
   include/app/feloadtask.h: CFeStreamBuffer has its fields, constructor and destructor (0x15790 stores what the constructor sets,
   0x18CBC0 has one as a local). src/game/gameobj.cpp: SRaceObjInit has a destructor that destroys that member (+0x2D0CC). CB3Game itself
   has none, because 82 harness files define g_game: so no other file sees a difference.
   Census of atexit, all 13,958 start-up functions: one call, entry 0 (0x257580, pushes 0x2CC1F0); the CRT's atexit 0x24334D has no other
   caller. So no other object of ours lacks a destructor and none has one too many.

2. The switch: B3_HEADER_CONSTS=1, off by default (tools/hdrlink.py, hooks in ltcgfull.py and relink.py; json key header_consts).
   finallink.py --own-inits (new option): carries over only the start-up functions our objects do not produce; finaldata.py gets the
   addresses of the constants, which have no names in the map.
   With the switch on, vec4.h and input.h drop three named constants the game does not have there (kVec4One is the game's krUnitScale).

3. Whole-program links (B3_LTCGFULL_ROOT_ORDER=1; compile and link about 9 minutes each)
   off, tree as given            4,255 of 4,257   0x5C380 0x5F4A0 differ       start-up functions 76
   off, with the destructor      4,255            0x2AEA0 0x303D0 differ       5,643
   on, first run                 4,255            0x5C380 0x5F4A0 differ       13,081
   on, final tree                4,256            0x5F4A0 differs              13,081 (the game: 13,958)
   "off, with the destructor" is the new default baseline: the same count, two other ties.
   Start-up functions equal to the game's, in order: 12,486, among them all 12,228 of header constants (485 of 485 files; the .bss order is
   the game's in 485, every offset in 351). 516 of the game's are missing in files we have, 956 belong to files we do not have.
   595 of ours have no counterpart (files without a row).
   Const runs: 486; 132 equal to the last dword, 384 without a wrong dword.
   Table .CRT$XCU: 0xCC64 bytes (the game: 0xDA18).

   Ties, pads of 64 at which the function matches (tools/padscan.py; without -> with the headers and a barrier in front):
   0x5F0A0 62 -> 45   0x5F4A0 2 -> 4     0x5FD30 19 -> 13   0x5C380 22 -> 22   0xBA6A0 38 -> 48   0x2AEA0 42 -> 42
   0xF31E0 58 -> 60   0xB4B10 41 -> 48   0x303D0 63 -> 59   0x73CE0 64 -> 64   0x186030 64 -> 64  0x1B64E0 60 (no row: no headers)
   So the headers settle none of them by themselves; they only move the windows. In eventrecords.cpp no pad fits all three functions
   (0x5F4A0 53-56, 0x5FD30 33-45), neither as it is nor with headers and barrier; with the headers but folded constants 53 and 54 do.
   New, not on the list: 0x66C40 (flow_004) 47 -> 35.
   The "on" link again with 16, 32, 48 symbols in front (relink.py --pad): 0x2AEA0 0x5C380 0x5F4A0 0xBA6A0 | 0x5C380 0x5F4A0 0x66C40 0xB4B10 |
   0x5C380 0x5F4A0 0x66C40 differ. Only ties: no function is lost for a real reason. The "off" link was not repeated with other pads.

4. Final link (finallink.py as in p2x), before (off, whole start-up blob, --init-cut 0xA00) -> after (on, --own-inits)
   identical 1,759 -> 1,759   equal but for addresses 2,471 -> 2,472   different 17 -> 16   not emitted 10 -> 10
   equal functions with every data address the game's 1,735 -> 1,772, with some moved 404 -> 368
   start-up functions carried over: 13,958 less 0xA00 bytes -> 1,243 (229 more left out for lack of room)
   of our 12,486 start-up functions 12,249 have the game's bytes once their data is redirected (196 of the rest: the value 64, below)
   The "before" snapshot is the tree without the destructor. No SHA-1 claim: this is a measurement, the image does not run.

New rules (docs/research/ltcg-matching.md "q1x", one line in docs/RULES.md)
- A float value has one address in the program. The first function LTCG compiles that reads it decides (last file first, callees before
  callers): by name, that file's constant; as a literal, the pool. 13 small links. This answers p2x's open question about the 186 values.
- A named const float in a shared header that the game does not have there costs a dword and symbol numbers in every file.
- 64, 0.53125, -8 come from D3D's pool (0x35BF1C ..): the first reader was a library function.

Leads
- 0x18CBC0 with the class's destructor and Release as an inline member: 156, with the game's mixture of calls and expanded guards.
- 64: ours is decided by the start-up function of frontend/render/render_001, the game's by D3D::LazySetPointParams. Possibly one line in
  config/ltcgfull_root_order.txt; 25 game functions and 221 start-up functions read it.
- Batch 2: the eight files without a row that still bring core/hconst (cheats, C_vt_003ABFB4, C_vt_003AC084, C_vt_003ABECC, C_vt_003ABDFC,
  online_005, widgets_004, widgets_005) and render/shaderdata (213 start-up functions) are most of the 595.
- Which file reads a value first is evidence for the file split: 81 of the 186 values have no reader in the file that holds the constant.

Merge items
- CLAUDE.md, tools list: "python tools/hdrlink.py measure DIR [-v] | final DIR   # (q1x) header constants of a whole-program / final link against the
  XBE: start-up functions, .bss order, const runs, values read from another place; B3_HEADER_CONSTS=1 turns the constants on in ltcgfull.py
  (another baseline)" and "finallink.py --own-inits".
- finallink.py: my hunks are marked (q1x): the option, `plan` in FinalBlobs, the init_plan call after pass 1, one argument of
  finaldata.redirect. They sit beside p6x's: the longest piece keeps the name "xcu_init", so p6x's automatic cut works on it (not tried together).
- finaldata.py: one parameter `unnamed` and one loop in front of `wins.sort()`.
- config/symbols.csv:
0x002CC1F0,CB3Game_AtExit,func,cdecl,likely,p7x,atexit function of g_game: CFeStreamBuffer::Release 0x1C9600 on g_game+0x2D0CC

Behaviour
- g_game's destructor is registered with atexit in every build, also MVP and PC port: at exit Release runs on the loader's buffer, as in the game.
  Not tried in a running build.

Corrections to earlier notes
- header-constants.md "Still open" said that each file must read its own copy of a constant. Not so: one address per value (rule above).
- p2x: the three values at 0x35BF1C, 0x35BEE0, 0x35BF14 were missing from its count of 795.

Changed files (all in D:/Projects/b3-q1)
  src/game/gameobj.cpp, src/vehicle/vehiclemodel.cpp (comment only), include/app/feloadtask.h, include/core/vec4.h and include/game/input.h (only under
  B3_HEADER_CONSTS), harness/app/feloadtask.drv.cpp
  tools/hdrlink.py and tools/test_hdrlink.py (new), tools/ltcgfull.py, tools/relink.py, tools/finallink.py, tools/finaldata.py
  docs/RULES.md, docs/research/header-constants.md, final-link.md, ltcg-matching.md (docsplit.py was run: the index in it is regenerated)
Beside this report: q1x_left.txt (446 lines, per file), q1x_pool.py and q1x_pool2.py (the 13 small links; the docs name them build/agent_q1x/pool.py, pool2.py)

Checks
  progress.py --no-map on the 12 files that see the class: 427 of 427; again at the end gameobj 53/53, feloadtask 12/12, vehiclemodel 34/34, and
  game_002 10/10, ai_014 20/20 as users of the other two headers.
  annbind.py clean. gate.py q1x: 1 error, the changed lines of include/app/feloadtask.h (a shared header: needs --force-gate), 0 warnings.
  test_hdrlink.py 9, test_relink.py 15, test_annbind.py 11 tests pass.
Not done
  No progress.py over the whole tree. The final link "off" was made before the destructor, not again after it. finallink.py was not tried together with
  p6x's and p9x's later changes. No SHA-1, no running image, no PC build.
  (relink.py on the switched-on snapshot was tried both ways: --pad, and --replace with a scratch copy of hud_007.cpp: 0 gained, 0 lost; its
  "matched 4256 -> 4259" counts the copy's three functions a second time.)
Left for you: D:/Projects/b3-q1/build/ltcgfull_on (153 MB), the snapshot with the switch on; the others are deleted.
