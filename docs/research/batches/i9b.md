i9b (Opus): rendering and effects, by reading (after i7b). STATUS: done (stopped at the turn limit).

3 new harness MATCHes, 0 lost. Two of them are also new in the link; the third (0x393C0) already matched there.

va | size | status (harness old -> new; link old -> new) | attempts (builds) | note
0x35A80 CStreak::Update      | - | MATCH 4 -> 0; link 4 -> 0, gained | ~40 | BEHAVIOUR BUG: Dir()[2] was d.y, the game stores d.z (rule 2)
0x49FD0 BoostFlameSide2      | - | MATCH 6 -> 0; link 8 -> matches, gained | ~12 | one flame tunable read as a struct member (rule 3)
0x393C0 CLightVolume::SetType| - | MATCH 12 -> 0; link MATCH before and after | ~30 | harness only: the driver now escapes g_currentView. Source unchanged apart from notes
0x2EF90 InitBlurEffects      | - | NONMATCHING 37 -> 22; link 39 -> 34 | ~420 | the font table is nine plain variables, not an array of structs (rule 1)
0x459C0 BlurSetup            | - | NONMATCHING 122 -> 114; link 114 unchanged | ~15 | harness only: driver escape. The harness now gives the link's score
0x3C8A0 graphics Construct   | - | NONMATCHING 1 (link 1) | ~320 | one SIB base/index row; every other spelling of the copy helpers is 1 or worse
0xF59B0                      | - | NONMATCHING 31 | ~175 | f6/f7 climbers; masked score never below 25
0x2F650 RenderLoadingFrame   | - | NONMATCHING 74 | ~30 | no gain
0x461C0                      | - | NONMATCHING 59 | 13 | no gain
0x4D310 MessagesUpdate       | - | NONMATCHING 16 | ~50 | two stack slots (low / base) swapped; names, order, helpers do not move them.
                                  The 280 s m1.py climber is NOT evidence: all 2371 of its builds failed to compile
0x17CBB0, 0x367C0, 0x453F0, 0x40820, 0xF9850, 0x183140, 0x17FB10, 0x17F360, 0x33130, 0x4A470, 0x32020, 0x31AB0,
0x17C170, 0x34130, 0x184BE0, 0x17FFF0, 0x17E8A0, 0xF6DC0 | - | unchanged | 1-17 each | only the member-read sweep (p3.py), no gain

Read only, no form of my own built: 0xF9CE0. Baseline build only: 0x365D0, 0x33740, 0xF5D50, 0xF31E0 (last two: one member-read form each at most).
NOT ATTEMPTED beyond the audits, although assigned: the full reads of 0x41EC0, 0xF31E0, 0xF2010 (only its source) and 0x453F0, and the work on
0x4B4D0, 0x48C00, 0x4A470, 0xF5D50, 0x365D0. 0x4AE40 is not lost.

LINK EVIDENCE (tools/relink.py on build/ltcgfull_i7; no null relink was run)
 i9b1 (radialblur, render_007): gained 0x35A80, lost 0.
 i9b2 (+ render_009, render_022, C_vt_003AB368): gained 0x35A80, 0x49FD0, 0x4AE40, lost 0.
 i9b3 = control, C_vt_003AB368 WITHOUT the 0x49FD0 edit: gained 0x4AE40 only, 0x49FD0 stays at 8. So 0x49FD0 is this batch's gain, and
 0x4AE40 (and the moves of 0x4B4D0 333 -> 243, 0x48C00 436 -> 462) come from the snapshot being older than the branch, not from this batch.
 i9b2 was linked with a member cast of g_currentView in render_009 / render_022 that has since been taken out again; those two files' code is
 now what the snapshot era had, so their link status is the snapshot's (0x393C0 MATCH, 0x459C0 114). That exact final tree was not relinked.

RULES
1. VC moves the load of a PLAIN global (scalar) over stores through pointers and to other globals (up to where its register is free), but it
   leaves the load of an array element or a struct member where the source has it, even when nothing escapes. Loads the game does early / late
   that no statement order reaches = check whether the "table" is really separate variables.
   Evidence: 0x2EF90, 0x3E7B98..0x3E7BB8 (three fonts: font, dictionary, size): all four early loads of the game appear at once.
2. A stack-slot row right after a `pop` is offset by the pop: the game's [esp+0x34] after one pop is slot +0x38 before it. An "impossible
   reload of the same field" may be a DIFFERENT field. Evidence: 0x35A80, taken for a reload of d.y in six batches of notes; it is d.z.
3. The reverse of rule 1: reading one global as a struct member can fix a load order. FIRST check the link score. If the link already has the
   lower score with the plain global, the harness is wrong: escape the global in the driver and leave the source alone (0x393C0 12 -> 0,
   0x459C0 122 -> 114: member cast and driver escape give the same scores). Only if the link is off too is it a source change (0x49FD0).
   Controls run: declarations alone change nothing (7 forms x 3 functions); a plain pointer cast of g_currentView changes nothing (it folds).
   I first read 0x393C0 as "g_currentView is a struct member"; the link check disproved that this is needed.
   Sweep script: build/agent_i9b/p3.py with P_TU / P_VA (wraps every scalar global of a function one at a time, then all): 27 functions swept,
   1 real gain. Worth promoting to tools/ only with the link check built in.

BEHAVIOUR BUGS: 1. 0x35A80: the light trail's direction had y in its z component. (Needs a row in port/README.md if the port already showed it.)

UNSAFE FORMS: none added. The member read in 0x49FD0 is a cast of one float global to a one-float struct.

MERGE ITEMS
 - config/symbols.csv row 4560: g_fontSlots 0x3E7B98 should be g_globalFont (CFont *). Row to change, not to add.
 - src/render/graphicsmgr.cpp: `SResourceImage g_resourceImages[3]` (0x3E7B9C) is the same memory as radialblur's font globals
   ({dict0, size0, font1}, ..), so 0x3E7B9C.. has two names in the link. As plain variables 0x3C8A0 scores 2 instead of 1, so left alone.
 - harness/frontend/render/fe3d.drv.cpp: BeginDebugDraw / ResetAlphaBlend / Flush2D / Set2DTexture / HudEndBatch stand-ins are ICF-folded
   into one for 0xF31E0 (foldaudit); not repaired. The Present2D stand-in keeps a pointer the game's does not (ptrescape KEPT-BY-GAME).
 - Drivers of other owners that define g_currentView without escaping it (check each NONMATCHING reader's link score first): harness/app/*,
   debug/entitymgr.cars, fx/fx_002, game/gameobj.data.nogl, physics/corona, physics/physics_003, vehicle/vehiclemodel.draw, vehicle/vehicle_012,
   world/trafficmodels.render. (corona and fe3d near misses of mine: no gain from the member read.)
 - Rule 1 leads for other owners (build/reports/aggscan.tsv, 41 rows): 0x26C20 g_session, 0x2A720, 0x85F70, 0x5FD30, 0x759F0, 0x6D4C0, 0xC5B20,
   0x57FA0, 0x146530, 0x1C8510 Set2DScissor (i9p), 0x169540, 0xC6720 g_feFade, 0xDC3E0.

FILES CHANGED
 src/render/radialblur.cpp, src/render/render_007.cpp, src/render/render_009.cpp (notes only), src/render/C_vt_003AB368.cpp,
 harness/render/radialblur.init.cpp, harness/render/render_009.drv.cpp, harness/render/render_022.drv.cpp
 (src/render/render_022.cpp was edited and put back.)

CHECKS: tuscore --cmp 0 lost in radialblur, render_006 (its harness includes render_007.cpp), render_007, render_009, render_022, C_vt_003AB368.
 constset 0 rows for 0x2EF90, 0x35A80, 0x393C0, 0x49FD0, 0x459C0; switchcheck SAME for 0x393C0; argroles no rows; annbind clean.
 storec --sites printed 0 rows; for 0x35A80 it had also reported 0 functions checked, so that is not evidence there.

SYMBOL ROWS (new addresses)
0x003E7B9C,g_globalFontDict,data,,likely,src/render/radialblur.cpp,CTexDict* of font 0
0x003E7BA4,g_smallFont,data,,likely,src/render/radialblur.cpp,CFont*
0x003E7BA8,g_smallFontDict,data,,likely,src/render/radialblur.cpp,CTexDict* of font 1
0x003E7BB0,g_headFont,data,,likely,src/render/radialblur.cpp,CFont*
0x003E7BB4,g_headFontDict,data,,likely,src/render/radialblur.cpp,CTexDict* of font 2
