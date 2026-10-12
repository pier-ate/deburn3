p568_promote report: 7 drafts assigned. 5 now harness-visible NONMATCHING ("differs"), 2 kept B3_MVP (cost recorded). None MATCH. One run each except Func_D2020 (1 run + 1 restore rebuild).

va       | draft                  | outcome | runs
0x0EFF90 | C_vt_003AB4C8::Slot0   | PROMOTED, "differs" (annotation ?Slot0@C_vt_003AB4C8@@). The B3_MVP guard now wraps only SetItem 0xEF600 and its bool forwarder (stays MVP, p564); the includes, externs, FeShade and C4C8PlaceValue moved outside it. Stand-in removed, /FORCE:UNRESOLVED added. | 1
0x127340 | PartBoxFit             | PROMOTED, "differs". Block closed before it and reopened after it (Func_12E4D0 and its includes stay B3_MVP, p557). Stand-in removed from physics_002.standins.cpp. | 1
0x064BD0 | FlowStepA              | PROMOTED, "differs". Whole block unguarded (its helper FlowStartMovie, includes, g_feMovieFadeB). Stand-in removed from flow_003.drv.cpp, /FORCE:UNRESOLVED added. No other harness includes flow_003.cpp. | 1
0x0D2020 | C_vt_003AB538::Func_D2020 | KEPT B3_MVP. Retest: harness-visible gives 5/13 -> 2/13; Func_D1660 shows `call ext 0xd2020` against our `push eax` (this/pos on the stack where the game has ECX/EAX), FormatThreeNumbers 0xD2A90 (`call ext 0xd2a90` vs `movaps xmm0,[esp+0x6c]`) and FormatTwoNumbers 0xD2B90 (`call ext 0xd2b90` vs `mov [edx+0x48],esi`) differ. Guard and stand-in restored; back to 5/13. | 1
0x0F1410 | C_vt_003AB558::Slot0   | PROMOTED, "differs" (annotation ?Slot0@C_vt_003AB558@@). Whole B3_MVP block unguarded (it also holds the 8-arg Setup overload, now a visible definition). Stand-in removed, /FORCE:UNRESOLVED added. | 1
0x0FAE00 | DrawFePanelEx          | KEPT B3_MVP (blocked by fan-out, nothing tried). 22 drivers #include src/net/net_004.cpp next to their own DrawFePanelEx stand-in (only its address is taken); a visible body redefines it in every one of them. Needs `#ifndef B3_NET004_DRAWFEPANELEX_STANDIN` around the draft plus that define before the include in each includer (the net_005 DrawFeBar precedent), and /FORCE:UNRESOLVED in harness/net/net_004.drv.cpp. Includers: harness/frontend/online/{C_vt_003ABE04.activate,C_vt_003ABE34.enter,C_vt_003ABE54.help,C_vt_003ABE74.join,C_vt_003ABE7C.enter,C_vt_003ABECC.drv,C_vt_003ABF34.a01f0,C_vt_003ABFAC.activate,C_vt_003AC0C0.stubs,C_vt_003AC0F0.menu,online_004.a8330,xblserver.activate}.cpp, harness/frontend/widgets/{C_vt_003AB498.setup,C_vt_003AB508.drv,C_vt_003AB540.drv,C_vt_003AB5A0.drv,C_vt_003AB5A8.drv,widgets_007.drv,widgets_009.drv,widgets_010.drv}.cpp, harness/online/online_003.drv.cpp (plus net_002/net_005/dc3e0/AB560 stand-ins, which may include it indirectly). Comment added in src. | 0
0x1084E0 | Func_1084E0            | PROMOTED, "differs" (annotation ?Func_1084E0@@). Guard removed (CSatBox and the axis table too). Stand-in removed from C_vt_003B1108.standins.cpp; first run LNK1120 (1 unresolved), fixed with /FORCE:UNRESOLVED appended to the existing HARNESS-LINK line of C_vt_003B1108.drv.cpp. surfaces.drv.cpp keeps its own Func_1084E0 stand-in (it does not include this src). | 2

TU counts (before -> after, all rebuilt with --force):
 frontend/widgets/C_vt_003AB4C8  7/12 -> 7/12
 physics/physics_002             15/58 -> 15/58
 frontend/flow/flow_003          2/7 -> 2/7
 frontend/widgets/C_vt_003AB538  5/13 -> 5/13 (after the restore; 2/13 while Func_D2020 was visible)
 frontend/widgets/C_vt_003AB558  4/8 -> 4/8
 net/net_004                     1/2 (src comment only; not rebuilt, no code change)
 vehicle/C_vt_003B1108           16/31 -> 16/31
 Other harnesses that include these src files (rebuilt): vehicle/playercarrumble 24/58 (earlier reports 24/57, attempted count grew; matched same), traffic/C_vt_003B1188 14/28 (p535: 14/28), audio/audio_015 20/48 (callees file only mentions physics_002, no change).
 No errors, none dropped. Whole-tree baseline 2596 matched at the start.

Files changed (full list):
 src/frontend/widgets/C_vt_003AB4C8.cpp
 harness/frontend/widgets/C_vt_003AB4C8.drv.cpp
 src/physics/physics_002.cpp
 harness/physics/physics_002.standins.cpp
 src/frontend/flow/flow_003.cpp
 harness/frontend/flow/flow_003.drv.cpp
 src/frontend/widgets/C_vt_003AB538.cpp   (comment + guard restored; net no code change)
 harness/frontend/widgets/C_vt_003AB538.drv.cpp   (stand-in restored, comment only differs)
 src/frontend/widgets/C_vt_003AB558.cpp
 harness/frontend/widgets/C_vt_003AB558.drv.cpp
 src/net/net_004.cpp   (comment only)
 src/vehicle/C_vt_003B1108.cpp
 harness/vehicle/C_vt_003B1108.standins.cpp
 harness/vehicle/C_vt_003B1108.drv.cpp
 (src/score/score.cpp shows modified in git status: another agent's file, not touched.)

New rules:
 - A B3_MVP block holding two drafts where only one is blocked: move the `#ifdef` down to the blocked one and leave includes, externs and static helpers outside (they are harmless unused); a helper the promoted draft needs must not sit inside the guard (4C8: C4C8PlaceValue after SetItem).
 - progress.py has no per-function output; read the status from build/progress.json (`grep -o '"0x000f1410": "[^"]*"'`).
 - A draft in a file that 20+ drivers #include cannot be promoted by editing the TU's own driver: add an `#ifndef B3_<TU>_<FUNC>_STANDIN` guard in src and the define in every includer (see DrawFePanelEx).
Symbols.csv rows: none. Merge items: none. Split corrections: none.
Pack gaps: no pack was used (task file only). Shell note: every Bash call was moved to the background after 1 s in this session; poll the output file.
