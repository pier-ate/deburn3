m8s (Opus): AI, audio, world, traffic, game modes, race, assets
STATUS: complete. 5 new MATCH, 0 lost in the harness and in one relink.

va | before -> after | builds | note
0x122830 | 12 -> MATCH, src | ~53 | m5s's zero + BLOCK_BORDER, plus the wheel loop with TWO walked pointers (health, wheel) in a guarded do-while, slot and source indexed
0x166C90 | 10 -> MATCH, src | ~95 (OVER the limit of 60) | id passed plainly (no FlowCopy), key index read back ONCE through volatile after the call that wrote it: ctx keeps ESI
0x167150 | 27 -> MATCH, src | ~70 (OVER the limit of 60) | three members read volatile into locals in the game's load order, then `start ? start : start` turns the last register
0x122500 | 11 -> MATCH, src | ~50 | game's store order, three BLOCK_BORDERs, three constants as volatile reads of g_k.. objects
0x1A6A30 | 6 -> MATCH, src | ~47 | byte offset in a local, BLOCK_BORDER, events + offset; type read a second time (volatile) for the mask, mask before c0
0x26C20 | NONMATCHING 7 | 36 | 7-35
0x2A720 | NONMATCHING 21; scratch 19 | ~98 (OVER the limit of 60) | the annotation says 65 forms, which was the count when it was written
0x25CC0 | NONMATCHING 18 | 28 | integer zero / one / ternary / aggregate / bordered copies of the kind: 18-25
0x178630 | NONMATCHING 14 | 17 | 14-69
0x13FA60 | NONMATCHING 2; other 2 | ~55 | rotation understood, see note
0x149B30 | NONMATCHING 6 | 23 | 0x122830's loop form 58-161
0x2B690 | NONMATCHING 18; scratch 7 | 31 | volatile reload + BLOCK_BORDER in front of the compare; left: the store of value two rows early
0x175190 | NONMATCHING 17; scratch 8 (was 9) | 25 | only the loop-head pad in front of the outer loop is left
0x1A4710 | NONMATCHING 5; scratch 1 (known) | 11 | [k + ids] row holds
0x1A13F0 | NONMATCHING 5 | 9 | 5-71
0x19D400 | NONMATCHING 26 | 29 | hand-unrolled loop 154-160
0x156AB0 | NONMATCHING 45 | 12 | 45-183
Rows read, nothing built: 0x145F60 0x16AAC0 0x149DB0 0x1A3470 0x1A20F0
Not attempted: 0x146530 0x125E20 0x16D420 0x16C4B0 0x171E30 0x176290 0x19F560 0x175B10 0x176AF0 0x178E10 0x169540 0x16EC70 0x13FE10
  0x13DE10 0x1A7910 0x107950
  (so most of task 2, "not attempted lately", is still open; 0x176290 and 0x19F560 of task 1 too)
Harness against link (fullscore, i17): 0x19F560 scores better in the link (320 / 309); its harness may be worth a look first.
Not applied: every scratch form that did not reach 0 (in the notes only).

NEW RULES (each seen once unless said)
R1 Load order first, register second: volatile reads into locals in the game's order, then `v ? v : v` on the last value turns the
   remaining scratch register. Neither half is enough alone (0x167150 27 -> 0).
R2 An index a callee writes through &idx and that is used several times: read it back ONCE through volatile into a local. An ESI/EDI
   exchange of the parameters goes away (0x166C90 10 -> 0). A by-value copy helper can hide the real cause: take it out first.
R3 Loop pre-header order: pointers walked in the source (guarded do-while) are set up first, in source order; the compiler's own induction
   variables follow. Pick WHICH pointers to walk (0x122830: exactly two of four, 6 -> 0). Did not carry over to 0x149B30.
R4 Store block with hoisted constants: game's store order, _mm_setzero_ps + BLOCK_BORDER, constants as volatile reads of g_k objects at the points
   where the game loads them, first and last iteration of an unrolled loop written out (0x122500 11 -> 0).
R5 `mov r,[slot]; .. add p,r` against `add p,[slot]` or a different register: offset in a local, BLOCK_BORDER, then a PLAIN `base + offset`
   (0x1A6A30 9 -> 0; a volatile base load there costs 9). One-use loads fold back into the add without the border.
R6 (scratch only) BLOCK_BORDER between a volatile reload and the compare keeps `mov r,[slot]; cmp r,eax` (0x2B690 18 -> 7).

MERGE ITEMS
- include/core/rdataconst.h (shared): one added declaration, `extern const float g_k3B174C;` (60000.0f, 0x3B174C). In the game it is an LTCG pool
  literal; the name is ours, following g_k3B172C.
- g_k3B174C prints as unresolved (g_k3B174C__opaque) in relink m8s1: the constant is newer than the i17 snapshot, whose stand-in object lacks it. The
  next full ltcgfull should generate it; I have not run one. The harness masks the address, so check the value there.
- PC port: not built by me. If it does not generate g_k constants from the header, it needs g_k3B174C.

BEHAVIOUR: no differences from the game found in the functions worked on.

CHECKS
- cmpall over 1,708 functions against my start: no LOST rows. Gains that are not mine: 0x1CC130 0x1B6E10 0x1B58E0, 0x1C340 189 -> 23.
- relink m8s1 against build/ltcgfull_i17 (the rules file calls i16 old): 4063 -> 4068, gained exactly my five, lost 0. 1 of 2 relinks used. Run
  before the last comment-only edits.
- branchmap --slack 0 --matches: 5 checked, 0 rows. argroles --all: 5 functions, 12 sites, no crossed arguments. constset: none. datacheck: no row
  for the five. annbind: no hits.
- fieldcheck skips MATCHes (0 functions checked), so it says nothing about the five.
- switchcheck: no row for the five. It reports CASES for 0x1BDE00 BuddyStateCallback (cg1/online/online_007.cpp, a MATCH, case 1 against 2): not mine,
  not looked into, but it looks like a wrong case label; its owner should check.

FILES CHANGED
src/traffic/C_vt_003B1188.cpp (also removed the unused helper ZeroVec3), src/race/race_001.cpp, src/race/race_003.cpp, src/world/trafficmodels.cpp,
include/core/rdataconst.h, harness/traffic/C_vt_003B1188.consts.nogl.cpp
Notes only: src/gamemodes/gamemodes_007.cpp, src/gamemodes/gamemodes_013.cpp, src/ai/ai_016.cpp, src/audio/C_vt_003AD188.cpp, src/audio/audio_014.cpp,
src/world/worldstream.cpp, src/assets/assets_003.cpp
