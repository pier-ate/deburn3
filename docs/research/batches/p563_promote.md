p563_promote report: 7 drafts assigned; 7 now harness-visible NONMATCHING ("differs"); none MATCH; none left under B3_MVP. No TU count dropped; whole tree 2596/4245 before and after.

va       | draft                          | outcome | runs
0x109EA0 | CVtCar::Func_109EA0            | PROMOTED, "differs" (?Func_109EA0@CVtCar@@). #ifdef B3_MVP block (CPlayerCar::Func_11BE50 .. Func_118E60) split: ends before the round-51 includes, reopens before Func_118E60 (stays MVP). Stand-in removed from playercarrumble.standins.cpp. | 1
0x11AEF0 | CVehicle::Func_11AEF0          | PROMOTED, "differs". Guard removed (block held only this draft and its helper structs). Stand-in removed. | 1
0x1239C0 | CVehicle::Func_1239C0          | PROMOTED, "differs". Guard removed; CONV_STACK_THIS() added (the old stand-in's this-on-stack ret 4 convention); MvpTransformFull helper moved out of the earlier MVP block (after its #endif). Stand-in removed. | 1 (+1 fix of the helper)
0x0E5B90 | FeFindRowSprite                | PROMOTED, "differs". Guard removed (RowText/RowCount helpers and externs now always built); CONV_STACK on w/bit/mode (index=EAX, ret 0xC as the old stub). Stub removed from C_vt_003AB500.stubs.cpp. | 1
0x0B9620 | C_vt_003AB4F0::Open            | PROMOTED, "differs". Guard removed; core/conv.h included; CONV_STACK_THIS + CONV_STACK(mode). Driver calls g_widget.Open(); /FORCE:UNRESOLVED. | 2 (first run: missing conv.h include)
0x066490 | C_vt_003AC1B8::OnMessage       | PROMOTED, "differs". Guard removed; driver's empty OnMessage stub removed; /FORCE:UNRESOLVED. | 1
0x066C40 | C_vt_003AC13C::OnMessage       | PROMOTED, "differs". Guard removed; driver got C_vt_003AC13C g_state1A8 + an OnMessage call (without it: "symbol not found"); /FORCE:UNRESOLVED. 0x66C00 stays MATCH. | 2

TU counts (before = after, all re-run with --force after the last edit):
 vehicle/playercarrumble        24/58 = 24/58
 widgets/C_vt_003AB500          25/61 = 25/61
 widgets/C_vt_003AB4F0           2/8  =  2/8
 flow/C_vt_003AC1B8              0/2  =  0/2
 flow/flow_004                   1/2  =  1/2
 Other harnesses that compile these srcs or define the same stand-ins (checked by grep of harness/ for the names and for the src file): traffic/C_vt_003B1188 14/28 (re-run, same), vehicle/vehicle_001 8/19, flow/menuflow 3/3, vehicle/C_vt_003B1108 16/31 (its own Func_109EA0 stand-in lives in a TU that does not compile playercarrumble.cpp; re-run, no error). online TUs define their own C_vt_003AB4F0::Open stand-ins but do not compile its src: untouched.

Files changed (full list):
 src/vehicle/playercarrumble.cpp
 harness/vehicle/playercarrumble.standins.cpp (three stand-ins removed)
 harness/vehicle/playercarrumble.drv.cpp (HARNESS-LINK: /FORCE:UNRESOLVED)
 src/frontend/widgets/C_vt_003AB500.cpp
 harness/frontend/widgets/C_vt_003AB500.stubs.cpp (FeFindRowSprite stub removed)
 src/frontend/widgets/C_vt_003AB4F0.cpp
 harness/frontend/widgets/C_vt_003AB4F0.drv.cpp (Open call, /FORCE:UNRESOLVED)
 src/frontend/flow/C_vt_003AC1B8.cpp
 harness/frontend/flow/C_vt_003AC1B8.drv.cpp (stub removed, /FORCE:UNRESOLVED)
 src/frontend/flow/flow_004.cpp
 harness/frontend/flow/flow_004.drv.cpp (instance + call, /FORCE:UNRESOLVED)

New rules:
 - A draft that is a virtual slot of a class the driver never instantiates shows "symbol not found" after promotion: add a global instance and call OnMessage through a base pointer in HarnessEntry (flow_004).
 - A draft's helpers that a still-MVP-guarded block defined (MvpTransformFull) must be moved out of the block when a visible draft uses them.
 - CONV_STACK(...) needs core/conv.h included in the src file (C_vt_003AB4F0.cpp did not).

Proposed symbols.csv rows: none. Merge items: none. Split corrections: none.
Context-pack gaps: no pack existed; the other-TU check (grep of harness/ for the draft names and src file) found no TU that compiles these src files besides each own driver.
