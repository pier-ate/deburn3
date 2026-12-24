m3b (Opus): constants the original reads from named objects (search over all unmatched functions); rendering.
Worktree D:/Projects/b3-alloc (branch wave-i-alloc). STATUS: finished.
2 new MATCHes (0x459C0 106, 0x3C8A0 1), both also in the whole-program link; 0 lost in the harness.

BUILD LIMIT EXCEEDED: the limit was 60 per function. 0x365D0 has 85 forms, 0x459C0 79, 0x32020 67. My running count was
too low; the numbers below are the forms in the spec files (build/agent_m3b/countv.py), an upper bound because some runs
used only part of a file.

va | size/name | status | attempts (builds) | note
0x000459C0 | BlurSetup, render_022.cpp | MATCH (106 -> 0) | 79 | member operator/=, new local for the sum, two equal-arm ternaries
0x0003C8A0 | CGraphicsManager::Construct, graphicsmgr.cpp | MATCH (1 -> 0) | 43 | `const int &k = i` in FixupInline, the loop BEFORE the differing one
0x00032020 | BuildEffectDome, render_004.cpp | NONMATCHING (107 -> 95) | 67 | j = 0 between the two bases, do-while; plain C++, in src
0x00048C00 | BoostFlameEdge, C_vt_003AB368.cpp | NONMATCHING (463 -> 462) | 2 | g_k388380 by name, in src
0x000365D0 | CTrail::AddPoint, render_007.cpp | NONMATCHING (68) | 85 | no move; note updated
0x000F59B0 | DrawGlobeQuads, fe3d.cpp | NONMATCHING (31) | 41 | no move; note updated
0x00033740 | FlushFlareC, render_006.cpp | NONMATCHING (128) | 10 | no move; the 91 lead of m2b was only re-created as 148
0x000F9CE0 | DrawFeTextSprite, render_010.cpp | NONMATCHING (262) | 24 | no move; note updated
0x000F31E0 | DrawGlobe, fe3d.cpp | NONMATCHING (1287) | 11 | no move; branch targets traced, see Behaviour. Rules 47 / 33 (aggregates, frame 0x334 against 0x374) NOT tried
0x000F2010 | | NONMATCHING (6) | 0 | not attempted, read only: `push esi` between two xors
0x0004A740 | BoostFlameDrawA | NONMATCHING (329) | 1 | constant test only, otherwise not attempted
0x00040820 | LoadWaterTextures, water.cpp | MATCH already (l3b) | 0 |

PART 1: CONSTANT OBJECTS (harness score, literal -> object by name; build/agent_m3b/k_*.py, run1.txt)
Better:
  0x5CA10 game/game_010.cpp    0.51f -> g_k389DD0    136 -> 73   (not my folder: merge item)
  0x5B670 game/game_010.cpp    2.5f -> g_k3A2D50     291 -> 281  (not my folder: merge item)
  0xB6F90 widgets_002          2.5f -> g_k3A2D50     217 -> 212  (not my folder: merge item)
  0x48C00 render               0.130859375f -> g_k388380  463 -> 462  (applied)
No change (score): 0x169E80 29, 0x176AF0 74, 0x171E30 60, 0x97520 9, 0x837F0 48, 0x759F0 27, 0xC4AC0 58, 0xD8530 40,
  0xBDD90 33, 0xBCBA0 14, 0xE8BC0 18, 0xCE2B0 230, 0xEBE20 31, 0x12B390 337, 0x4A740 329, 0x11AEF0 144, 0x11C7C0 599,
  0x105BD0 51, 0x19B890 15, 0x33740 128 (g_k3A69C0), 0xE5570 51
Worse: 0xF31E0 1287 -> 1289, 0xEFF90 5 -> 13-241, 0xC6720 395 -> 401, 0xF1410 30 -> 109, 0x5AC20 79 -> 88,
  0x58F80 417 -> 423-513, 0x131F60 59 -> 450, 0x2F650 74 -> 76-335, 0x459C0 106 -> 165, 0x125E20 141 -> 157,
  0x1A7910 43 -> 45-143, 0x118410 116 -> 118, 0x18F060 389 -> 395-401, 0x19F560 320 -> 332, 0x1A13F0 5 -> 12
Not tested (the literal is not in the function's own body): 0x169540, 0x57FA0, 0x123FD0, 0x11D460
No function reached 0 through a constant object alone.

NEW RULES (proposed for ltcg-matching.md / RULES.md; not written there). Each rests on ONE function.
1. A call that returns a struct shows whether the callee is a member. A member sets the return slot up (`lea eax,[ret]`)
   BEFORE `this` (`lea ecx,[obj]`); a free function taking a reference does the reverse, with the same registers, so
   the conv line says SAME. Evidence: 0x459C0 calling 0x458C0, 2 rows in every form until it became operator/=.
2. A lone [a+b] / [b+a] row can be fixed in an EARLIER loop of the same inlined helper. 0x3C8A0's row was in the
   register loop; a `const int &` index in that loop gives 1 or 2, in the fix-up loop in front of it 0.
3. Values set up before a loop: `int j = 0;` between two of them plus a do-while gives the game's order (0x32020 107 -> 95).
4. A sum into a NEW local (`reach = len + 0.5f`) keeps constant loads in the game's order where `len += 0.5f` does not (0x459C0).

SPLIT CORRECTIONS: none.

MERGE ITEMS
- include/core/vec4.h: member `CVec4 operator/=(float)` ADDED (0x458C0). Declaration only.
- include/render/radialblur.h: `DivideInPlace` is now declared but defined and used nowhere. I left it because shared
  headers take additions only; the owner should delete the line (it is a second name for 0x458C0).
- game/game_010.cpp 0x5CA10, 0x5B670 and widgets_002 0xB6F90: the constants above.
- Leads, return slot / argument order at a call (rule 1; last harness builds, some stale): 0x176290 (callee 0x173CB0,
  twice), 0x10AC20 (callee 0x10B210: game eax, esi; ours esi, eax).

BEHAVIOUR
- 0xF31E0, the two TARGET rows of branchmap: no difference. 0xF4A33 -> 0xF4550 is the back edge of the latitude-line
  loop (game row index 0x10C2 step 0x82 up to 0x1923; ours the same loop with a byte offset). 0xF4AFA -> 0xF4B3B is
  phase >= 0xFF: the game stores ESI, which is set to 0 at 0xF4A9A, as the first row; ours is rowLim = 0. The COND row
  (0xF4FF3 jg against -1, ours jns) is the same test; writing it `cnt > -1` scores 1293-1310, so it stays.
- 0x459C0, 0x3C8A0, 0x32020, 0x48C00: branchmap --slack 0 no rows, constset no rows, argroles no crossed arguments.
  No behaviour difference found in what I changed. For 0x32020 and 0x48C00 I did not check store offsets separately.

CHECKS
- progress.py --force --no-map + tuscore --cmp against the scores from the start: render_022, render_004, render_006,
  render_007, graphicsmgr, C_vt_003AB368, fe3d, render_010: 2 gained, 0 lost, 2 better. No full-tree progress run, so the
  other TUs that include vec4.h (one declaration added) were not rebuilt in the harness.
- Relink build/relink/m3b on ltcgfull_i14 (render_022, render_004, graphicsmgr replaced): 4018 -> 4019, gained 0x3C8A0
  and 0x459C0, lost 0x186030, which is on the list of functions that flip without cause (I did not look into it).
  Not in that link: the 0x48C00 edit, made after it started. The other edits after it are comments and the
  restored declaration in radialblur.h. No null relink was run.
- switchcheck render/: no rows. annbind src/render, src/frontend/render: no rows. gate.py m3b: 0 errors, 0 warnings.

FILES CHANGED
include/core/vec4.h, src/render/render_022.cpp, harness/render/render_022.drv.cpp, src/render/render_004.cpp,
src/render/graphicsmgr.cpp, src/render/C_vt_003AB368.cpp;
notes only: src/render/render_006.cpp, src/render/render_007.cpp, src/frontend/render/fe3d.cpp, src/frontend/render/render_010.cpp

SYMBOLS (not in config/symbols.csv yet)
0x000458C0,CVec4::operator/=,func,this=ECX;s=XMM0;ret=EAX,high,m3b,in-place divide returning a copy; src/render/render_022.cpp
