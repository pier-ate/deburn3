Report p401_fron

va        | size  | status        | attempts | note
0x000C5670 | 0x3ab | NONMATCHING   | 4 | C_vt_003AB480::Release. Structure matches everywhere; only prologue order (game loads m_layer before the +0x68 flag; ours flag first) and ECX/EDX swap in the inlined root-node unlink + this reload at the end differ. Permuter candidate.
0x000C4690 | 0x426 | NONMATCHING   | 1 | C_vt_003AB480::BuildRow (new name, this=EAX, 4 stack args, ret 0x10). First draft from disasm; compiles, call order agrees, many register/scheduling diffs (index/this homes, constants load order, CVec2 locals, UV copy).
0x000636D0 | 0x398 | NONMATCHING   | 2 | CFeObject::Func_636D0. Prologue/EBP frame matches after CVec2 scale local; fade-state switch codegen differs (dt/constants XMM homes, `xor cl,cl` placement).
0x000F8B90 | 0x5db | not-attempted | 0 | out of budget (see split correction: real extent 0xF8B90-0xF916B).

Files touched: src/frontend/widgets/C_vt_003AB480.cpp, include/frontend/C_vt_003AB480.h (added BuildRow decl),
 harness/frontend/widgets/C_vt_003AB480.drv.cpp (real Release now called; FE_REAL_FREEROOT/FE_FONTTEXT; globals),
 harness/frontend/widgets/C_vt_003AB480.callees.cpp (new: SetPromptText, HudDrawBar, Draw2DImage stand-ins),
 src/frontend/loadscreen.cpp (Func_636D0 + externs), harness/frontend/loadscreen.drv.cpp (Call636D0),
 harness/frontend/loadscreen.tick.cpp (new: globals, raw-storage g_widgetMgr/g_menuFlow, ActivePadsConnected/Slot0/SetState stand-ins).
progress: C_vt_003AB480 3/6 (Slot0, FeSplitTitleText, FeFormatByteText still MATCH; Init was already NONMATCHING), loadscreen 35/41 (unchanged, no regression).

New rules / findings
- 0x5705xx .data floats referenced from C_vt_003AB480 are TU-local statics (dynamic initialisers in XCU entries 9549-9554): 0x570600=120.0 (0x3a1a00), 0x5705f8=0x570600*0.5 (row step), 0x570604=220.0, 0x5705b8=0x570604, 0x570638=0x5705b8, 0x5705cc=0x570638+80.0. Found by `python tools/xbedata.py --xcu 0 20000 | grep "\[0x5705f8\]"`.
- Release of C_vt_003AB480: byte +0x68 selects out-of-line CFeTexDict::Free (whole-block form) vs inlined FreeInline (per-item form); FreeInline on g_feTexDict plus plain Free matches both shapes in one function.
- CgsID args: `CgsID id = 0x<hi><lo>ui64` (two stack dwords, lo pushed last), as in the 0x63A56 SetState(menu, 0) call.

Split corrections
- 0xF8B90: ctxpack says real extent 0xF8B90-0xF916B (0x5db bytes), start list cuts it at 0xF8F30 (false start inside; task listed 0x39f). Add to config/function_starts_vtable_agent.csv: remove 0xF8F30 start / fix size of 0xF8B90.
- 0x636D0: batch lists 0x3ac bytes, disassembly ends at 0x63A68 (jump table follows at 0x63A68-0x63A7B, next function 0x63A80).

Merge items (header owners)
- include/frontend/C_vt_003AB480.h: added `void BuildRow(int index, const unsigned short *caption, const unsigned short *value, bool wide);` (0xC4690). Field +0x68 is still in m_64[4] (unnamed flag byte).
- CFeObject (include/gamemodes/modec.h) still lacks the fields Func_636D0 uses (+0x1D8 widget list head, +0x1DC timer, +0x1E0 alpha, +0x1E4 state, +0x1E8/+0x1EC, +0x19FD/+0x19FF flags, +0x1F0 screen); accessed by raw offset. CFeObject::Reset decl (modec.h:23) is the wrong view for 0x63670: use CFeFade::Reset (EAX).
- src/frontend/loadscreen.cpp now has extern decls for g_screenWidth/Height, g_safeArea*, g_fe_4D4244, g_fe_4D537C, g_fe_559F8C, g_input, g_fe_557854, g_fe_557868 (no shared header declares them without clashing with hud/hudwidget.h's CFont).

Proposed symbols.csv rows
0x00557854,g_fe_557854,data,,guess,p401_fron,fade-out ramp scale (0x636D0)
0x00557868,g_fe_557868,data,,guess,p401_fron,fade-in ramp scale (0x636D0)
0x00559F8C,g_fe_559F8C,data,,guess,p401_fron,compared with g_feObject+0x1F0 screen pointer (0x636D0)
0x000C4690,C_vt_003AB480::BuildRow,func,member,guess,p401_fron,this=EAX; 4 stack args; ret 0x10
0x000636D0,CFeObject::Func_636D0,func,thiscall,guess,p401_fron,per-frame front-end fade/widget tick; this=ESI

Context pack gaps
- Pack did not tell that 0x5705xx are TU-local dynamic-initialised statics with values (had to scan XCU).
- Pack lacked decls/types for g_netEventSink slot 0 signature, g_app flag name (CAppState::paused), g_screenWidth etc. clash with hudwidget.h (had to extern locally).
- tryfn prints a column diff whose '!!' marks are misleading when instruction counts differ; build/agent_p401_fron/cmp.py (difflib on the two columns) was far more readable.
