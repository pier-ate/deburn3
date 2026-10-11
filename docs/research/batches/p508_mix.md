Batch p508_mix report

va | size | status | attempts | note
0x000393C0 | 0x972 | NONMATCHING | 5 | CLightVolume::SetType. B3_MVP draft promoted to harness-visible source (ifdef removed, FUNCTION line added, driver stand-in removed, driver calls g_lightVolume.SetType(g_typeB)). Frame 0x98, jump-table order, case order and per-case code agree after restructuring; ~496 diff lines remain, from stack slots of the per-case CVec4 locals (game pc 0x10, vc 0x20, e 0x30, splat temp 0x5c; ours vc 0x20, pc 0x30, splat 0x4c, e 0x50), which also changes the shared SetPixelShaderConstant tail.
0x0018A170 | 0x9d7 | not-attempted | 0 | SFxCarRows::Func18A170. ~300 instructions of SSE maths with fsin/fcos and nested inlined CVec4 ops; budget spent on SetType. Structure notes left in the header comment of src/world/world_001.cpp. The MVP still calls it via corona.cpp:791 (declared in include/physics/corona.h:335, harness stand-in in harness/physics/corona.drv.cpp); no stub existed in src, so nothing to remove.

Counts (progress.py TU filter, before -> after, last action):
  render\render_009.cpp  5/7 -> 5/8 matched (no regression; SetBox, Reset/SetBlur/SetTrail, Setup still MATCH)
  world\world_001.cpp    0/1 -> 0/1

Files changed:
  src/render/render_009.cpp (SetType promoted; removed #ifdef B3_MVP / #endif around it; SLightTypeA struct, g_currentView extern now unconditional)
  harness/render/render_009.drv.cpp (SetType stand-in removed; g_currentView defined; SetType call added)
  harness/render/render_009.app001.cpp (new: includes src/app/app_001.cpp for CQuatPos::ToMatrix 0x13E50)
  src/world/world_001.cpp (comment only)

New matching rules:
  - A kind-switch whose cases each build their own CVec4 pixel constant and end in ONE shared call that takes a pointer (push ecx/edx/eax then jmp to the shared tail) = per-case block-local CVec4 plus a `const CVec4 *ps` assigned in each case, one call after the switch.
  - `CVec4 e = env * a; pc.x = e.x ...` (movaps via mulps then movss pairs) vs `CVec4 e = env; pc.x = e.x ...` (four integer moves through a temp): copy-construct form for plain copies.
  - A ternary choosing between two global loads for a call argument gives neg/sbb/and index math; the game's `je; mov; push; jmp; mov; push; call` is if/else with the call written in each arm (fixed the select in SetType).
  - Jump-table layout order gives the case-body order (7,1,3,10,6,4,8,9,2,default for SetType); check the table, the draft's order was by number.
  - Draft SetType had kinds 1 and 7 swapped in one place: kind 1 = PS +0x408 with the ool 0x3D=4 render state when flags&0x10; kind 7 = PS +0x40C (table 0x39D34 -> 0x394A8 for kind 1, 0x393E7 for kind 7).

Split corrections: none. SetType size is 0x972 (ends 0x39D32), the batch said 0x99C.

Merge items: none (no shared header changed).

symbols.csv rows: none.

Pack gaps: pack did not list the CVec4 operator*(float) splat temp or the jump-table targets; the 5 harness callees for the real SetType (g_currentView definition, ToMatrix via app001 include) had to be found by link errors.
