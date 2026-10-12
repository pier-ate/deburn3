p566_promote report: 7 drafts assigned; 5 now harness-visible NONMATCHING ("differs"), 2 kept under B3_MVP (0x10DD20, 0xBE250). None MATCH. Whole tree 2596/4245 before and after (every TU rebuilt with --force).

va       | draft                 | outcome | runs
0x1935F0 | ScoreUpdate           | PROMOTED, "differs". Guard removed, annotation now ?ScoreUpdate@@. score.drv.cpp: HARNESS-LINK /FORCE:UNRESOLVED + HarnessEntryScoreUpdate calling it. | 1
0x10DD20 | CSlotCar::Func_10DD20 | KEPT under B3_MVP. Visible (stand-in removed, /FORCE:UNRESOLVED) it differs and costs matched caller Func_10DCA0 0x10DCA0 (13/21 -> 12/21): the real body gets this=ECX, one arg in EAX, three pushed; game has this=EBX, zeroA=EAX, slot=ECX, table/zeroB pushed (ret 8). Also CONV_STACK(table,zeroB): no change. Source guard, stand-in and annotation note restored. | 2
0x0F9CE0 | DrawFeTextSprite      | PROMOTED, "differs". Guard removed. Stand-in removed from frontend/render/render_010.drv.cpp and from the two TUs that include the src (C_vt_003AB498.render010.cpp, C_vt_003AB5A8.render010.cpp); /FORCE:UNRESOLVED added to the three drivers. | 1
0x1871E0 | CCoronaFx::Func_1871E0| PROMOTED, "differs" (annotation Func_1871E0). The B3_MVP block now closes before the 0x1871E0 section (0x185360, 0x187E40 stay MVP). Driver stand-in removed (pin kept), /FORCE:UNRESOLVED appended to its HARNESS-LINK. | 1
0x0BE250 | Func_BE250            | KEPT under B3_MVP. Visible it differs and costs matched FeVehicleIndexInClass 0xBCA70 (23/29 -> 22/29): the game keeps the CIdList (0x4D2000) pointer in EBX across the CountOfClass (0x1574A0) loop; ours re-pushes it. The real body's CountOfClass/GetNthOfClass/IsEnabled/Contains calls change the callee stand-in conventions. Tried 1 run; fully restored (pages.cpp and C_vt_003AC03C stand-ins back). | 1
0x126520 | Func_126520           | PROMOTED, "differs". Both guards removed (the earlier one only held the tuning constants/decls it uses); driver got HarnessEntryP566. | 2 (first run: kPartBangVolume undeclared, then entry name clash)
0x060570 | Func_60570            | PROMOTED, "differs". Guard removed; annotation Func_60570. No driver change (already HARNESS-LINK /FORCE:UNRESOLVED, called from Func_63050). | 1

TU counts (before = after):
 score/score 49/73, score_001..008 unchanged (score_007 1/3), boostbar 2/4
 vehicle/crashprops 13/21; physics/corona 13/54; traffic/C_vt_003B1188 14/28; frontend/loadscreen 35/44
 frontend/widgets/C_vt_003AB4E0 23/29; screens/C_vt_003AC03C 4/5; frontend/render/render_010 1/2
 widgets/C_vt_003AB498 2/5; widgets/C_vt_003AB5A8 14/30
 others re-run: gamemodes_007 64/76, gamemodes_013 61/75, ai_003 3/11, ai_016 45/82, playercarrumble 24/58, carstats 10/18, surfaces 15/36, net/C_vt_003AC6E8 34/58, trafficmodels 31/66, world_001 0/2, physics_002 15/58. No errors, none dropped.

Files changed (full list):
 src/score/score.cpp
 harness/score/score.drv.cpp
 src/vehicle/crashprops.cpp (net: annotation note of 0x10DD20 only)
 harness/vehicle/crashprops.drv.cpp (net unchanged)
 src/frontend/render/render_010.cpp
 harness/frontend/render/render_010.drv.cpp
 harness/frontend/widgets/C_vt_003AB498.render010.cpp
 harness/frontend/widgets/C_vt_003AB498.drv.cpp
 harness/frontend/widgets/C_vt_003AB5A8.render010.cpp
 harness/frontend/widgets/C_vt_003AB5A8.drv.cpp
 src/physics/corona.cpp
 harness/physics/corona.drv.cpp
 src/frontend/widgets/C_vt_003AB4E0.cpp (net: annotation note of 0xBE250 only)
 harness/frontend/widgets/C_vt_003AB4E0.pages.cpp (net unchanged)
 harness/frontend/screens/C_vt_003AC03C.drv.cpp (net unchanged)
 src/traffic/C_vt_003B1188.cpp
 harness/traffic/C_vt_003B1188.drv.cpp
 src/frontend/loadscreen.cpp
 (scratch: build/agent_p566/)

New rules:
 - Promoting a draft that other harnesses compile in via #include of its src (render_010.cpp in two C_vt_003AB* render010.cpp files) needs the stand-in removed in each and /FORCE:UNRESOLVED in their drivers.
 - A draft's real body calling CIdList methods whose stand-ins set their convention changes a matched neighbour's register allocation (0xBE250 -> 0xBCA70).
 - A real draft body does not inherit the stand-in's recipe convention (this=EBX): 0x10DD20 gets this=ECX.
 - progress --show prints a function's diff lines BEFORE its "differs" header line.
Symbols.csv rows: none. Merge items: none. Split corrections: none.
Pack gaps: no pack existed for this task; progress.py takes a single filter; commands >1s auto-background in this environment, so poll output files.
