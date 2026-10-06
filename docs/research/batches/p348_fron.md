p348_fron report

va | size | status | attempts | note
0x0009ADB0 | 0x223 | MATCH | 2 | PickRandomTrackInRegion(int region): __stdcall (ret 4), region from first char of CgsIDToString (U 0, E 1, A 2, else 3); same shape as PickRandomTrackB 0x9AC40 with the region filter. First try matched except `ret` vs `ret 4` (free function with callee-pop = __stdcall).
0x000E7EA0 | 0x211 | NONMATCHING | 8 | C_vt_003AB500::Func_E7EA0(float dt). Only the order of the 4 register reloads after the first sfx call differs (orig xmm2,xmm1,xmm3,xmm0 then mov esi,[ebp+8]); everything else identical (frame, slots ebp-1 any / ebp-8 acc / ebp+8 row spill, loop). Param is a float (header said int; changed to float, Slot0 passes *(float*)&arg).
0x000EAA10 | 0x245 | NONMATCHING | 4 | C_vt_003AB520::Select. Structure right; the game hoists 571B44/571AEC/120.0/571AD4/32.0 into xmm3-7, keeps 0xF9850 in ESI, writes the clamped index back to [ebp+8] and uses EBX as scratch; ours reloads constants per iteration and keeps index in EBX.
0x000ECE60 | 0x222 | not-attempted | 0 | C_vt_003AB4A8 member, this on stack, data=EAX; decoded only: (this, anchor, pivot, size, p5 -> m_1c, p6 -> m_18) with data in EAX, loops over data->[8] chars calling FeTextCharPos/FeTextCharSize, first row SetupPanelEx(0x1b), later rows an inline sprite set-up (0x54F374-0x54F394)*32 width, 1/width scales, draw cb 0x48430; out of budget for the inline sprite maths.

New rules / findings
- Orig that returns CgsID and takes only a stack arg with ret 4 = `CgsID __stdcall f(int)`; the driver prototype must be __stdcall as well.
- Loop-invariant globals stay in memory per iteration when the driver escapes them (g_selEscape); do not escape pure constants (esc rule "g_aiTuning must NOT be escaped" again). Un-escaping gave the game's hoisting of 571B44/571AEC.
- A local CVec2 `zero` used both as a loop pivot and later passed by address kept zero in memory; a loop-local pivot plus a separate one for the later call puts zero in an XMM register (matches the game's xorps xmm2).
- Frame-slot order of locals in Func_E7EA0: declare `acc` then `any`, and store `m_13c += dt` after them, to get any at ebp-1 / acc at ebp-8 (row pointer spills to the dead dt slot [ebp+8]). Reading the sprite pointer from the row twice (once for pos copy, once at the final store) keeps ESI as the row pointer and EBX as the index.

Split corrections: none. 0xE7EA0 is 0x211 bytes (ends 0xE80B1), not 0x224 as in the batch list.

Merge items for header owners
- include/frontend/C_vt_003AB500.h: Func_E7EA0(int arg) changed to Func_E7EA0(float dt) (the stand-in in harness/frontend/widgets/C_vt_003AB500.stubs.cpp was removed; callers: Slot0 in C_vt_003AB500.cpp updated to pass *(float *)&arg).
- include/frontend/widgetmgr.h: added `void FeListScroll(int cur);` (0xEAC60, this=ESI, ret 4) to C_vt_003AB520.
- New externs declared locally in src (not headers): g_fe_5719CC (0x5719CC), g_fe_5578B0, g_fe_571AD4, g_fe_571B44, g_fe_571AEC, g_fe_571BD0, g_fe_571BD4, FeDrawListBar (0xF9850), FeListUpdate (0xEC2E0, __stdcall(w, index)). Harness definitions/stand-ins added in harness/frontend/widgets/widgets_007.drv.cpp (replacing the old Select stand-in) and C_vt_003AB500.stubs.cpp (CSfxPlayer::Func_141F90 and Func_141400 stand-ins, g_fe_5719CC in the drv).

Proposed symbols.csv rows
0x0009ADB0,PickRandomTrackInRegion,function,stdcall,medium,p348_fron,CgsID(int region) random open track of region U/E/A; callers 0x6D820 0x8CB9B 0x8D1FA 0x99981 0x9A61C
0x000EAC60,C_vt_003AB520::FeListScroll,function,thiscall(esi),low,p348_fron,this=ESI cur on stack ret 4; called by Select
0x000EC2E0,FeListUpdate,function,stdcall,low,p348_fron,(C_vt_003AB520 *w; int index) ret 8; called by Select
0x000F9850,FeDrawListBar,function,cdecl,low,p348_fron,draw callback stored at sprite+0x3C by Select
0x005719CC,g_fe_5719CC,data,float,low,p348_fron,read by 0xE7EA0 (0 in file)
0x005578B0,g_fe_5578B0,data,CVec4,low,p348_fron,unselected row colour (Select)
0x00571AD4,g_fe_571AD4,data,float,low,p348_fron,Select selected-bar right edge
0x00571B44,g_fe_571B44,data,float,low,p348_fron,Select bar left
0x00571AEC,g_fe_571AEC,data,float,low,p348_fron,Select row pitch
0x00571BD0,g_fe_571BD0,data,float,low,p348_fron,Select panel x
0x00571BD4,g_fe_571BD4,data,float,low,p348_fron,Select panel y (no-scroll case)

Context pack issues
- The pack's size for 0xE7EA0 (0x224) was the batch's, the real end is 0xE80B1 (it noted this).
- Pack's Select callee 0xEAC60 is a member (this=ESI), 0xEC2E0 is __stdcall(w, index): both undeclared; pack did not give the arg types.
- tools/tryfn.py prints the diff of every function in the TU (thousands of lines) instead of only the requested one; filtering needed (build/agent_p348_fron/show.sh).
