p567_promote report: 7 drafts assigned (6 files), all 7 now harness-visible NONMATCHING ("differs"), none kept under B3_MVP, none MATCH. Each took 1-2 runs.

va       | draft                  | outcome | runs
0x0F7C20 | FeTextDrawA            | PROMOTED, "differs". Both B3_MVP guards removed (FeLerp helper now unguarded too); stand-in removed from render_004.drv.cpp, extern declarations added there for the pin array; HARNESS-LINK /FORCE:UNRESOLVED. | 1
0x0F6DC0 | FeTextDrawB            | PROMOTED, "differs". Same change. (0x0F67B0 MeasureFeText diff now shows `mov ecx,0xf7c20` vs ours: the pin array, already a diff.) | 1
0x07CF30 | C_vt_003ABEF4::Slot0   | PROMOTED, "differs" (annotation ?Slot0@C_vt_003ABEF4@@). Guard removed (it also covered FeProfileShowKeyboard and four includes); stand-in removed; /FORCE:UNRESOLVED. Other drivers (screenmgr, screens_016) keep their own stand-ins: they do not include this src. | 1
0x0BEC10 | C_vt_003AB578::Open    | PROMOTED, "differs" (annotation ?Open@C_vt_003AB578@@). Guard removed; first run said "symbol not found" (nothing referenced Open, COMDAT dropped): HarnessEntry now calls g_w578.Open(slot != 0). /FORCE:UNRESOLVED. | 2
0x113960 | Func_113960            | PROMOTED, "differs" (annotation ?Func_113960@@). The B3_MVP block (0x1121F0 and its externs) now closes before the 0x113960 section (its includes collisionhull.h/sfxplayer.h repeated outside). Aligned-frame stand-in removed from surfaces.drv.cpp (PIN_FUNC kept). Callers' diffs: the call to 0x113960 now shows `call ext 0x113960` against a stand-in-shaped line in already-differing functions; TU count unchanged. | 1
0x0D5180 | C_vt_003AB5D0::Slot0   | PROMOTED, "differs". Guard removed; stand-in removed; /FORCE:UNRESOLVED. | 1
0x074C60 | C_vt_003AC0D8::Slot0   | PROMOTED, "differs" (first comparison ever). Guard removed; stand-in removed; /FORCE:UNRESOLVED (the driver already called s->Slot0()). | 1

TU counts (before = after, every TU rebuilt with --force):
 frontend/render/render_004 0/6 ; render/render_004 4/5 (cached, not affected)
 frontend/screens/screens_017 6/8 ; frontend/widgets/C_vt_003AB578 5/7 ; vehicle/surfaces 15/36
 frontend/widgets/C_vt_003AB5D0 6/12 ; frontend/screens/C_vt_003AC0D8 1/4 ; net/C_vt_003AC6E8 34/58
 No errors, none dropped by my edits. Whole tree 2596 -> 2595: not mine. score/score.cpp went 49 -> 48 (DRIFT 0x197BE0 "annotated as matching, harness says differs") after another agent's uncommitted edits to src/score/score.cpp, harness/score/score.drv.cpp, include/score/scoreprogress.h (esc58 area). gamemodes_007 64/76, gamemodes_013 61/75, net_013 3/7 rebuilt, unchanged.

Files changed (full list):
 src/frontend/render/render_004.cpp
 harness/frontend/render/render_004.drv.cpp
 src/frontend/screens/screens_017.cpp
 harness/frontend/screens/screens_017.drv.cpp
 src/frontend/widgets/C_vt_003AB578.cpp
 harness/frontend/widgets/C_vt_003AB578.drv.cpp
 src/vehicle/surfaces.cpp
 harness/vehicle/surfaces.drv.cpp
 src/frontend/widgets/C_vt_003AB5D0.cpp
 harness/frontend/widgets/C_vt_003AB5D0.drv.cpp
 src/frontend/screens/C_vt_003AC0D8.cpp
 harness/frontend/screens/C_vt_003AC0D8.drv.cpp

New rules:
 - A promoted non-vtable member nobody in the driver calls ("symbol not found" in harness.py): add a call to it in HarnessEntry (COMDAT dropped); virtual Slot0s and free functions with a pin array reference are found without one.
 - A B3_MVP block holding several drafts: close it before the draft being promoted and repeat the includes the draft needs after the #endif.
Symbols.csv rows: none. Merge items: none. Split corrections: none.
Pack gaps: no pack; progress.py has no --show (use tools/harness.py <src> <drv> [extras] --flags "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL" and grep the per-function lines).
