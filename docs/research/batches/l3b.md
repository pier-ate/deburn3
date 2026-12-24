l3b (Opus): rendering and effects. Worktree D:/Projects/b3-alloc.
STATUS: finished. 3 new MATCHes, 1 smaller drop, 0 lost.

va | result | builds | note
0x40820 LoadWaterTextures | MATCH 6 -> 0 | 22 | volatile read of desc.Width (3), then an equal-arm ternary on the texture pointer (0).
  Harness only: the swizzle code is off in ltcgfull (WATER_SWIZZLE), so it stays 418 in the link.
0xF6DC0 FeTextDrawB | MATCH 2 -> 0 | 37 | volatile read of size.x at the top and of scale.x in the glow loop (own product helper)
0x31AB0 DrawPart | MATCH 21 -> 0 | 9 | equal-arm ternary on a float expression: r = part ? one / d : one / d
0x4A470 BoostFlameSide3 | NONMATCHING 109 -> 106 | ~55 (over the 40 cap) | store order only, no special form
0x17C170 CEnvSlot::Update | NONMATCHING 73 (3 reachable, not landed) | ~58 (over the cap) | last row not found: `test ecx,ecx`
  against our `cmp ecx,eax`. Plain for / while loops, ternaries on num / cur, tests through bool, | & - + << , int64: all 3;
  two-part tests 82-130; ternary on the entry test 195; without CONV_EXPOSE, no-op redefinitions of i 225
0x183140 | NONMATCHING 6 | 18 | rule 27 tried: 22; block orders 20-71, products 6-8
0x453F0 | NONMATCHING 2 | 19 | volatile reads, ternaries, integer and reference forms
0x41480 | NONMATCHING 9 | 12 | ternaries 53-95
0x17FB10 | NONMATCHING 6 | 10 | 6-14
0x17F360 | NONMATCHING 8 | 11 | 8-390
0x461C0 | NONMATCHING 59 | 28 | volatile store of `left` right after `right` gives the game's prologue, but 128
0x34130 | NONMATCHING 42 | 23 | 42-355
0x488A0 | NONMATCHING 62 | 21 | ternaries 62, volatile 73-217
0x2F650 | NONMATCHING 74 | 12 | 74-902
0x33740 | NONMATCHING 128 | 11 | 128-200
0x33130 | NONMATCHING 19 | 8 | 19-99
0x2EF90 | NONMATCHING 22 | 8 | 22-43 (the old 37 was a stale harness build, not a gain)
0x4D310 | NONMATCHING 16 | 11 | 16-146
0xF59B0 | NONMATCHING 31 | 12 | 31-183
0x367C0 | NONMATCHING 12 | 7 | all 12
0x184BE0 | NONMATCHING 38 | 17 | 38-205
0x459C0 | NONMATCHING 114 | 11 | equal-arm ternaries 112, not kept (special form without a match)
0x32020 | NONMATCHING 107 | 20 | 107-222; k assigned after the join by a volatile store gives the game's single store and 2.0f in XMM6, 162
0x4B4D0 | NONMATCHING 161 | 26 | 139 with a volatile store of pip.x, not kept for the same reason. Form in its source note:
  build/agent_l3b/u2.py label s2
Diff read only, no build: 0x17E8A0 (8), 0x4A740 (329), 0xF9CE0 (262), 0x365D0 (68).
Not attempted: 0x41EC0, 0x48C00.

RULES
1. Rule 24 (ternary with equal arms, the condition a pointer already dereferenced) also works on an XMM register with a
   float expression (0x31AB0 21 -> 0). Tried on ~15 other functions it was neutral or worse.
2. When one volatile read puts a commuted product right but turns another row round, add a second lever for that row:
   another volatile read (0xF6DC0) or an equal-arm ternary (0x40820).
3. A CVec2 product helper needs a named result (CVec2 r; r.x = ..; r.y = ..; return r;). The constructor return: 32-38.
4. Rule 27 (volatile store instead of CONV_EXPOSE) gave no gain on the two functions in my folders that have one.

CONV_EXPOSE on a local, unmatched per the FUNCTION notes, other folders (address | score | line). Not edited.
0x16D420 | 640 | ai/ai_014.cpp:631 (d)
0x178630 | not scored | ai/ai_016.cpp:3064 (shares a CONV_STACK line)
0x13FE10 | 39 | audio/C_vt_003AD188.cpp:841 (vol)
0x142990 | 0 | audio/audio_014.cpp:243 (params)
0x142CD0 | 0 | audio/audio_014.cpp:359 (params)
0x145F60 | 32 | audio/audio_014.cpp:755 (found, CONV_EXPOSE_BYTE)
0x759F0 | 43 | frontend/screens/screens_008.cpp:199 (score)
0xBCBA0 | 14 | frontend/widgets/C_vt_003AB4E0.cpp:1079 (id)
0xE4E10 | 0 | frontend/widgets/C_vt_003AB500.cpp:2513 (flag)
0xB53F0 | 37 | frontend/widgets/widgets_001.cpp:80 (side)
0xB6F90 | 282 | frontend/widgets/widgets_002.cpp:771 (ctx)
0xEBE20 | 31 | frontend/widgets/widgets_007.cpp:781 (owner)
0x5F0A0 | 58 | game/eventrecords.cpp:474 (colour)
0x58F80 | 496 | hud/hud_013.cpp:288 (r)
0x1987A0 | 26 | score/score.cpp:2064 (points)
0x11AEF0 | 144 | vehicle/playercarrumble.cpp:3202 (surf)
0x1A3470 | 52 | world/trafficmodels.cpp:2459 (path)
The three at 0 already match in the harness. Best leads: 0xBCBA0, 0x1987A0, 0xEBE20, 0x145F60.

CHECKS
- tuscore --cmp per changed TU against baselines taken before the edits: water 1 gained, render_004 1 gained,
  radialblur 1 gained, C_vt_003AB368 0 gained and 1 better; 0 lost in all four, so 0x4AE40 still matches. The baselines
  cover only the changed TUs; no full progress run. Progress total 3937 / 4254.
- One relink (of two allowed), build/relink/l3b on ltcgfull_i13 with the four files: 4001 -> 4003, gained 0x31AB0 and
  0xF6DC0, 0 lost.
- branchmap --slack 0 on the four functions: 0 rows. switchcheck, constset, annbind: 0 rows. argroles lists only call
  sites it can pair (3), so it says little about these functions.
- After these checks only comments changed (the notes of 0x459C0, 0x32020, 0x4B4D0). Those three TUs
  were rebuilt afterwards: scores unchanged (0x459C0 shows 122 -> 114 only because its baseline build was stale).
Behaviour differences found: none.

Harness and link disagree (i13): 0xF5D50 130 in the harness, 0 in the link: repair the harness, not the source.
  0x461C0 59 / 162, 0x17E8A0 8 / 18, 0xF31E0 1368 / 1391, 0x33740 128 / 126.

Code changed: src/render/water.cpp, src/render/radialblur.cpp, src/render/C_vt_003AB368.cpp,
  src/frontend/render/render_004.cpp. Notes only: src/render/render_022.cpp, src/render/render_004.cpp.
No header, harness, symbols.csv or split changes; no merge items. Nothing needs an #if for the PC port: the volatile reads
  and equal-arm ternaries are plain C++ with the same values.
