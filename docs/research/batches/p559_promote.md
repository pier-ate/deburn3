p559_promote report: 7 drafts, all 7 now harness-visible NONMATCHING ("differs"), none MATCH; no TU count dropped.

va       | draft                     | outcome | runs
0x0717B0 | OpenCarShow               | PROMOTED, "differs". Promoted with ONE exception: the call FeSetScreenHeader(shade, owner) stays under #ifdef B3_MVP (MVP build unchanged, faithful). Visible, that second caller of FeSetScreenHeader 0x71F30 makes WStrFormat 0x1B2FF0 lose its EBX convention in the harness (all-stack, caller cleans) and costs FormatOneString 0x72290 its match (2/6 -> 1/6). Tried noinline on FeSetScreenHeader and PIN_FUNC in the driver: no change. Harness-visible body therefore lacks that one call. | 5
0x0BCBA0 | Func_BCBA0                | PROMOTED, "differs". Gated by HARNESS_STANDIN_BCBA0 (defined by the C_vt_003AC03C driver, which includes the src and keeps its own stand-in, as for BD180). Stand-in removed from C_vt_003AB4E0.pages.cpp; body got CONV_STACK(w): without it LTCG put w in EAX and 0xBD850/0xBE070/0xBE0D0 lost their match (23 -> 20); with it 23/29 again. | 2
0x0F8B90 | DrawTextSpriteCb          | PROMOTED, "differs" (with its helper BuildTextSpriteStrip 0xF86A0, also now visible, "differs"). Driver stand-in removed. | 1
0x082350 | CExtrasSlide::Show        | PROMOTED, "differs". screens_021 5/10 unchanged (0x818F0 C_vt_003ABEB4::Show still MATCH; the old note that it lost its match no longer applies with /FORCE:UNRESOLVED). Driver gets HarnessEntryExtras. | 1
0x0E4E10 | FeFindRowSource           | PROMOTED, "differs". Stand-in removed from C_vt_003AB500.stubs.cpp; body got CONV_STACK on its three params (same as the stand-in). | 1
0x0871D0 | C_vt_003AC06C::Slot0      | PROMOTED, "differs" (annotation ?Slot0@C_vt_003AC06C@@). Needed a global instance + volatile pointer in the driver so the virtual Slot0 is emitted (a direct call on the screenMgr member was inlined: "symbol not found"). | 2
0x0C9B00 | FeHelpLayoutLine          | PROMOTED, "differs". Stand-in removed from C_vt_003AB4C0.drv.cpp; body got CONV_STACK on its 5 params. Local SFont/SGlyph moved to file scope (the local class's Find made the annotation name "ambiguous"). | 3

TU counts (forced runs, before = after):
 frontend/screens/C_vt_003AC044 2/6 = 2/6 (OpenCarShow differs)
 frontend/screens/C_vt_003AC03C 4/5 = 4/5
 frontend/widgets/C_vt_003AB4E0 23/29 = 23/29
 frontend/render/render_005 1/4 = 1/4 (render/render_005 2/2 = 2/2)
 frontend/screens/screens_021 5/10 = 5/10
 frontend/widgets/C_vt_003AB500 25/61 = 25/61
 frontend/screens/C_vt_003AC06C 0/2 = 0/2
 frontend/widgets/C_vt_003AB4C0 6/13 = 6/13
(All eight re-run with --force at the end.)

Files changed:
 src/frontend/screens/C_vt_003AC044.cpp, harness/frontend/screens/C_vt_003AC044.drv.cpp
 src/frontend/widgets/C_vt_003AB4E0.cpp, harness/frontend/widgets/C_vt_003AB4E0.drv.cpp, harness/frontend/widgets/C_vt_003AB4E0.pages.cpp, harness/frontend/screens/C_vt_003AC03C.drv.cpp
 src/frontend/render/render_005.cpp, harness/frontend/render/render_005.drv.cpp
 src/frontend/screens/screens_021.cpp, harness/frontend/screens/screens_021.drv.cpp
 src/frontend/widgets/C_vt_003AB500.cpp, harness/frontend/widgets/C_vt_003AB500.drv.cpp, harness/frontend/widgets/C_vt_003AB500.stubs.cpp
 src/frontend/screens/C_vt_003AC06C.cpp, harness/frontend/screens/C_vt_003AC06C.drv.cpp
 src/frontend/widgets/C_vt_003AB4C0.cpp, harness/frontend/widgets/C_vt_003AB4C0.drv.cpp

New rules:
 - A promoted draft whose callee stand-in carried CONV_STACK/ALIGN_NEED needs the same CONV_STACK(param) lines in the real body, or LTCG moves the arg to a register and the callers lose their match (Func_BCBA0: 3 callers).
 - A virtual draft called directly on a screenMgr member is inlined and has no symbol: instantiate the class in the driver and call through a volatile pointer.
 - An extra caller of a function that calls WStrFormat (FeSetScreenHeader) can flip WStrFormat's inferred convention in the harness; keep that call under B3_MVP if the cost is a neighbour's match.
 - A local class inside a function adds its methods to the mangled names and makes a "FUNCTION: 0x.. Name" annotation ambiguous: define helper structs at file scope.
 - /FORCE:UNRESOLVED (drv line 1 "// HARNESS-LINK: /FORCE:UNRESOLVED") removes the need for callee stand-ins; for OpenCarShow nine stand-ins were added anyway first and the result was identical.

Merge items: none (no include/ changes). Split corrections: none. symbols.csv rows: none.
Leftovers: C_vt_003AC044.drv.cpp now has 9 extra stand-ins (GetVehicleClass, Refresh, Func_BFCB0, Func_BD5E0, FadeTo, Func_BA1C0, Open, CFeFade::Reset, g_fe_411BE4) plus HarnessEntryOpen; they could be dropped in favour of /FORCE:UNRESOLVED if the HARNESS-LINK line is added (I removed it while diagnosing the WStrFormat cost).
