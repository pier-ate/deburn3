g1: false matches (wrong global / constant) and harness-only matches (worktree wave-i, nothing committed by g1). STATUS: finished.

A. DATA CHECK ROWS. Class 1 = real wrong value, 2 = same operation in another operand / store order, 3 = tool false alarm.
All rows below stay MATCH in the harness and in the link.

va | class | the game | ours before | fixed | behaviour effect
0x123000 | 1 | part break load 0x5A80C8 = 999.0 (initialiser 0x2BA780 from .rdata 0x3B1A24) | 36.0 | YES | A wreck lost parts early. 36 is
         |   |  |  |  | 0x5A80D0's value: a wrong row of an old memory dump. datacheck showed this one only as "WRONG?" (LOW).
0x123000 | 3 | settle spin 0x5A80B8 = 0.25 (initialiser 0x2BA7A0), read from .data | literal 0.25 | now `static float`, read from .data | none
0x109EA0 | 3 | 0x5A538C, 0x5A3A94 read from .data | literals, values right | now `static float` | none
0xB9180  | 1 | (x * 360) * pi/180 | (x * pi/180) * 360 | yes, forms below | last-bit rounding of the pulse angle
0x1A1E0  | 2 | width - 0x4D6B24 - 0x4D6B20 | other order | yes | none (int)
0x6BC40  | 2 | vehicle tally, region 0: loads 0x44D1DC, then 0x44D1E0 | other order | yes | none (int)
0x787C0, 0x871D0 | 2 | stores 0x557A60, then 0x557A5C | other order | yes, the pair turned in both arms (VC reverses a hoisted pair) | none
0x81BB0  | 2 | case 16 loads levels 2, 1, 3 | 1/3 exchanged | yes, `[3] + [2] + [1]` | none (int)
0x49FD0  | 2 | 0x54F488 + 0x54F40C | other order | yes (landed with m14r's commit 66244ef05) | none
0x459C0  | 2 | loads f11B8, then f11BC, at both sites (0x45C05, 0x45E8B) | other order | yes, `b` declared before `a` at both sites | none
0xA0BF0  | 2 | (extra row) loads 0x4A1D4C, then 0x5729A8 | other order | yes | none (int)
0x1B3190 | 3 | s_rwFileFunctions | same object. It is `static`, so the map does not list it and the tool names a neighbour + offset | - | none
0x48760, 0x4C390 | 3 | 0x54F46C | kRandScale, this TU's static copy (core/hconst/h1.h says so), same value | - | none
0x1121F0 | 3 | 0x754B88 / 0x754B8C | (extra row) function static s_swipeSpeedGap and its guard, not in the map | - | none
0x17EE00 | - | (extra row) gone after today's rebuilds, not looked at | - | -

0xB9180 forms: about 20 built. A product in two statements 30, volatile pi/180 0 but still the wrong order, inner parentheses
`((..) * 360.0f) * k` right order but the sum before it exchanged (6), the same + a volatile read of start[] = 0 with the right order.

datacheck now: no ORDER / FLOAT row on a MATCH of game code; WRONG rows left are the false alarms above (0x1B3190 0x48760 0x4C390 0x1121F0).
fieldcheck --abs --matches: only 0x48760, 0x4C390, 0x1121F0. The other LOW rows (222) were not read one by one.

B. HARNESS ONLY. Base build/ltcgfull_i18, two relinks (g1_1, g1_2), 11 changed TUs compiled fresh.
g1_2: 4108 -> 4112. Gained 0x5C380 0x8A730 0xA66A0 0x1C8870 0x1C8A60. Lost 0x303D0 (known flipper, score 8, two loads exchanged).

va | i18 -> g1_2 | cause | fix
0x8A730 | 80 -> 0 | RECIPE, not the source: i18 was linked with root_order 0; h16 - i17 all had B3_LTCGFULL_ROOT_ORDER=1 | set it again
0xA66A0 | 81 -> 0 | the same | the same
0x5C380 | 6 -> 0  | two reloads exchanged; its object is unchanged, so the recipe or the shifted symbols decide it. Not separated: may flip again | none
0x1C8870 | 2 -> 0 | the plain read of g_k3B16A4 was folded to a literal, the volatile one not: two addresses for one constant | both products volatile
0x1C8A60 | 17 -> 0 | caused by 0x1C8870's match (m10v): its 8-aligned CVec2 local made Update keep its calls aligned. Found by sublinks: shows only
         |         | with app/worldtime.cpp (aligned callers of Update) linked | the copy in a plain struct WITH a constructor (89 without one)
0x2AEA0 | 7 -> 2 | tie of two independent loads (source / target pointer of the memcpy); the lea's operands are a second tie | open
0x5F4A0 | 2 -> 2 | tie of the two words of data->track in a loop preheader (esc593, m1l) | open
0x2AEA0: 17 forms. A volatile read of the source pointer turns the lea (1 - 12), so nothing kept. 0x5F4A0: 4 forms, 18 - 39.
Both follow the number of symbols (tools/linkpad.py): choose the pad at the very end. No pad was tried here.

NEW RULES
a. A constant or tunable "dumped from the running game" is checked against its dynamic initialiser, not trusted.
   build/agent_g1/xcuvals.py does it for every plain `float name = value; // 0x<addr>` in src/ (runs the straight-line initialisers;
   247 definitions compared, a few seconds). It found 0x5A80C8's neighbours and the six merge items below. Worth moving to tools/.
b. Two like terms loaded in the wrong order, the product's order has no effect: exchange the DECLARATIONS of the two differences
   (0x459C0). All sites of the function at once: one alone scores 8, "addresses map inconsistently".
c. `x * A * k` with the constants exchanged: parentheses `((x) * A) * k` keep the order (0xB9180).
d. A match that puts a CVec2 local into a small function: score its CALLERS in the link too. If only the constructor matters, a plain
   struct with a __forceinline constructor does the same without the alignment (0x1C8870 / 0x1C8A60).
e. Full snapshots need B3_LTCGFULL_ROOT_ORDER=1; compare "root_order" in ltcgfull.json before reading a loss.

MERGE ITEMS
1. Next full link: B3_LTCGFULL_ROOT_ORDER=1.
2. WRONG VALUES in files other agents own (not changed; each read from the game's initialiser, none built):
   src/frontend/widgets/C_vt_003AB5A0.cpp:291  kRowWindow 0x570D04: 0.4f -> 0.100000024f (.rdata 0x3B22B0)       BEHAVIOUR: row fade 4 x too long
   src/frontend/widgets/C_vt_003AB5A0.cpp:292  kRowWindowInv 0x570CD4: 2.5 -> 1 / kRowWindow = 9.99999809f       BEHAVIOUR, same
   src/frontend/widgets/widgets_002.cpp (near 1120)  g_fe_56FB90: 0.0f -> 15.7079639f (0x2A1A60)                  BEHAVIOUR: no squash of the tally sprite
   src/frontend/widgets/widgets_002.cpp (near 1121)  g_fe_56FC3C: 0.0f -> 0.0350000001f (0x2A1A80)                BEHAVIOUR: no shadow offset
   src/frontend/widgets/C_vt_003AB4D0.cpp  kBarFadeLen 0x571658 0.100000024f, kIntroDiv 0x571590 0.525000036f, kIntroT8 0x5717AC and
     kIntroT9 0x57161C 0.924999952f (ours one step off in the last bit)
   src/audio/audio_022.cpp:20  s_pitchRange 0x5A8A40: 0.4f -> 0.400000036f (last bit)
   Score the TU after each. Whether the PC port sets these from the original image instead was not checked.
   Bare `float x;` definitions whose game value is not 0 (g_aiRiskScale 5.0 and about 40 others, build/agent_g1/xcuvals.txt, ZERO? rows) are
   generated placeholders; I did not check that every link recipe fills them.
Split corrections: none. New symbols.csv rows: none (the note of 0x5A80C8 corrected, also in docs/research/mvp-link.md).

CHECKS: tuscore --cmp on all 11 changed TUs: 0 lost. argroles, switchcheck, fieldcheck --matches on the 13 functions: 0 rows. annbind: 0 rows.

FILES CHANGED (code): src/app/worldtime.cpp, src/frontend/flow/flow_018.cpp, src/frontend/screens/{C_vt_003ABEFC,C_vt_003AC06C,screens_021}.cpp,
src/frontend/widgets/C_vt_003AB478.cpp, src/frontend/online/C_vt_003ABF34.cpp, src/render/{C_vt_003AB368,render_022}.cpp,
src/vehicle/playercarrumble.cpp (the four constants only; the rest of its diff is m15v's), src/cg1/render2d/movieplayer.cpp.
Notes: config/symbols.csv, docs/research/mvp-link.md. Scratch: build/agent_g1/, build/relink/g1_1, g1_2.
