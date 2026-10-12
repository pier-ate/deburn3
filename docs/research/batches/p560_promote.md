p560_promote report: 7 drafts, all 7 now harness-visible NONMATCHING ("differs"), none MATCH; no TU count dropped. Each TU re-run with --force after its last edit.

va       | draft                         | outcome | runs
0x0CA8F0 | C_vt_003AB4C0::Slot0          | PROMOTED, "differs" (annotation ?Slot0@C_vt_003AB4C0@@). Driver stand-in removed; driver defines g_feScreenPhase, g_fe_557A60, g_fe_570814, g_752D80. | 1
0x0F2570 | DrawFeFlagBox                 | PROMOTED, "differs". Driver stand-in removed; driver got "// HARNESS-LINK: /FORCE:UNRESOLVED" (Set2DTexture and data unresolved). | 1
0x08C920 | C_vt_003ABF1C::Start          | PROMOTED, "differs" (?Start@C_vt_003ABF1C@@). Driver calls g_screen.Start(count) + /FORCE:UNRESOLVED. Slot1 stays under B3_MVP (driver has its own stand-in). | 1
0x061FC0 | Func_61FC0                    | PROMOTED, "differs" (?Func_61FC0@@). loadscreen driver calls it (declared locally, __stdcall). widgets_007 (also includes loadscreen.cpp) unchanged 3/17. | 1
0x06BC40 | C_vt_003AC120::OnMessage      | PROMOTED, "differs" (?OnMessage@C_vt_003AC120@@). flow_018 driver: instance g_state4B8 + call, /FORCE:UNRESOLVED. | 1
0x0D0890 | C_vt_003AB538::Func_D0890     | PROMOTED, "differs" (?Func_D0890@C_vt_003AB538@@). Stand-in removed from driver; body got CONV_STACK on mode/text/sel/wide (same as the stand-in); /FORCE:UNRESOLVED added. Func_D0860 stays "differs" as before. | 1
0x0F7710 | BuildFeTextStrip              | PROMOTED, "differs". CONV_STACK(tail) added (spr=EAX, tail on stack, per convprobe); driver CallStrip (noinline) like CallRects. FeLerp/FeTextDrawA stay under B3_MVP. | 1

TU counts (before = after):
 frontend/widgets/C_vt_003AB4C0 6/13 = 6/13
 frontend/render/render_001     1/5  = 1/5
 frontend/screens/C_vt_003ABF1C 6/7  = 6/7
 frontend/loadscreen            35/44 = 35/44
 frontend/widgets/widgets_007   3/17 = 3/17
 frontend/flow/flow_018         8/11 = 8/11
 frontend/widgets/C_vt_003AB538 5/13 = 5/13
 frontend/render/render_004     0/6  = 0/6 (render/render_004 4/5 = 4/5)

Files changed:
 src/frontend/widgets/C_vt_003AB4C0.cpp, harness/frontend/widgets/C_vt_003AB4C0.drv.cpp
 src/frontend/render/render_001.cpp, harness/frontend/render/render_001.drv.cpp
 src/frontend/screens/C_vt_003ABF1C.cpp, harness/frontend/screens/C_vt_003ABF1C.drv.cpp
 src/frontend/loadscreen.cpp, harness/frontend/loadscreen.drv.cpp
 src/frontend/flow/flow_018.cpp, harness/frontend/flow/flow_018.drv.cpp
 src/frontend/widgets/C_vt_003AB538.cpp, harness/frontend/widgets/C_vt_003AB538.drv.cpp
 src/frontend/render/render_004.cpp, harness/frontend/render/render_004.drv.cpp

New rules:
 - With "// HARNESS-LINK: /FORCE:UNRESOLVED" on line 1 of a driver, a draft with many callees/globals promotes with no new stand-ins: just remove the old stand-in of the draft, add a caller, and give the body the CONV_STACK lines the stand-in had.
 - Moving `#ifdef B3_MVP` boundary: promote only the draft and keep later MVP-only neighbours (FeLerp/FeTextDrawA, Slot1) under the ifdef when the driver has stand-ins for them.

Merge items: none. Split corrections: none. symbols.csv rows: none.
