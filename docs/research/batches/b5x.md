b5x: globals and tables without a definition in src/

RESULT
1480 objects defined in 189 src files; 248 harness files changed (their own definition is now `extern`).
progress.py over the real tree after applying: 0 lost, 0 gained.
Whole-program link in a scratch copy (not the real tree) with 1542 definitions: 4197 of 4257 (i23: 4192). Lost against
i23: 0x5C380 and 0x5FD30. Gained: 0x38200 0xBBB90 0xDDCF0 0x13E980 0x19D400 0x1A20F0 0x1A6070 (most are other agents' work).
initcheck on that link: 1426 objects hold the game's value (225 before), 335 stand-ins left (1159 before).

COUNTS PER CLASS (build/reports/undefdata.tsv, from ltcgfull_i23)
class                                before  defined
b zero at start                         611      527
s written by start-up code              407      355
c scalar / small struct with value      570      448
d table with values                     158       80
e pointer table                         150       70
f second name / part of another object  441        0   (names to correct, no second object)
g left on purpose                        14        0   (pool literals, config/data_native.csv)
n no address known                       51        0
a library / RenderWare / EA              80        0   (not ours)
The list was regenerated after the work as build/agent_b5x/after.tsv; it moves about 100 more rows into f and n.

NOT VERIFIED
- After the last link I changed how start-up values are written (28 rows initcheck called wrong; about 16 were real:
  0x4053B0, 0x405498, 0x409308-0x409338, 0x408A38, 0x5707A4, 0x5707A8, 0x5707BC, 0x570808, 0x54F3F8, 0x54F3FC, 0x384208). These corrections passed the harness
  but NOT a link or initcheck. The next full link should run `python tools/initcheck.py DIR --all`.
- 0x5C380: lost in all three of my links and in m44x's null relink, whose tree held no b5x definition. So not caused by
  a definition of mine. 0x8A730 and 0xA66A0 match in my last link. 0x5FD30 matched in m44x's relink and is lost in mine;
  k2x lists it as depending on the symbol count, but I did not trace it.
- The PC port was not built. portbuild.py's transform (tested on the text only) leaves 9 of the new definitions as port storage:
  g_thousandSep (game/gameobj.cpp) and 8 in gamemodes/gamemodes_013.cpp (g_playerOrder, g_3F9DD4, g_3F9DE4,
  g_3FA0F4, g_3FA104, g_3FA5B4, g_scratchLock, g_playerScore). These would split from the XBE's data: fix before a port build.
- Owners marked GUESS in the list (no proof from start-up code, writers or neighbours) are the file with the most stores / references.
- 0xCF2E0 (open) went 130 -> 140 in the harness of the scratch tree.

LINKS USED: 3 full whole-program links in build/agent_b5x/tree (none on ltcgfull_i23 itself), plus small links of 1 to 114 objects.

MERGE ITEMS
1. Seven owner files were skipped because others had them open (77 objects). When they are committed:
   python tools/defdata.py build/ltcgfull_i23 --skip-file build/agent_b5x/skip.txt --tu C_vt_003AB560 traffic_005 playercarrumble trafficmodels C_vt_003AD188 gamemodes_007 physics_002 --apply
   then progress.py. The scratch run had these files in and lost nothing.
2. Land tools/datadefs.py + tools/ltcgfull.py (block_unexported) together with the src changes.
3. Left for hand work (reasons printed by defdata.py): .nogl harness names 39, wrong const-ness or type 34, no one-line
   declaration 24, header vectors the harness names 23, owner unknown 17, two types 16, pointers to objects 16, vectors in
   harness files that include the source 15, HUD widgets with vtables about 25, score tables whose name lies in front (build/agent_b5x/skip.txt).
4. build/agent_b5x (1.2 GB, my scratch) can be deleted; keep skip.txt until item 1 is done.

NEW TOOLS: tools/undefdata.py, tools/defdata.py, tools/test_defdata.py (6 tests), config/undefdata_hints.csv,
include/core/startvalue.h, include/core/vec2init.h; tools/initcheck.py knows SVec2Init.

PROPOSED RULES LINES
- Define a global in its owner file, in the block at the end (tools/defdata.py); static CVec2 / CVec4 as SVecNInit behind a macro.
- Never tie data names with /alternatename: LTCG takes loads of the undefined name out of the memory order (0x103150).
PROPOSED CLAUDE.md COMMAND LINE
python tools/undefdata.py [LINKDIR]  # globals src/ uses but never defines, by class -> build/reports/undefdata.tsv; tools/defdata.py LINKDIR [--tu S] [--apply] writes them

No new config/symbols.csv rows. Section "b5x" is at the end of docs/research/final-link.md.
