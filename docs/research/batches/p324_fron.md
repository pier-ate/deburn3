Batch p324_fron report

va         | size  | status      | attempts | note
0x000A7D50 | 0x1f1 | MATCH       | 1 | COnlineScreen3ABDF4::Func_A7D50 (text-entry confirm: chat / buddy send). Same shape as COnlineScreen3ABF34::Func_A2DC0.
0x00077BC0 | 0x1f2 | NONMATCHING | 8 | Func_77BC0: frame (and esp,-16 via a dead CVec4 local), EBX zero (kind=0 first), all calls/tables match; left: loads of g_feFlag_55927D/g_feTextureId/g_feHeapLayers scheduled late, textId/arg in swapped ESI/EDI.
0x000E44D0 | 0x1f3 | NONMATCHING | 6 | C_vt_003AB500::Func_E44D0: convention (this=ECX,index=EAX), frame, all calls and the inlined SetPromptText float code match; left: callee-saved homes (game: this copied to EDI, layer ESI reused as view ptr, item EDI, spr EBX, text spilled to stack).
0x000E6D40 | 0x216 | NONMATCHING | 5 | FeRowRefreshItem: all 7 reparent blocks and frame match; one store-order difference in the inlined AddChild (game stores node->parent first).

Counts: 1 matched / 4 attempted / 4 assigned.
progress.py: online_004 12/18 (was 11/17), C_vt_003AC014 1/2 (Slot0 still MATCH), C_vt_003AB500 22/47 (no regression).

New matching rules
- A callee stand-in for a real function that clobbers XMM (MeasurePromptText 0x5DFD0) must call g_fp(); a leaf-like stand-in made the caller hoist float constants before the call and changed every XMM/GPR choice downstream (0xE44D0).
- (0xE44D0) this=ECX/index=EAX in a member: make the first statement use `index` (`item = &m_items[index]`); with `m_layer` first the compiler gives this=EAX.
- (0x77BC0) a /GL function with `and esp,-16` and no visible 16-aligned local: a dead `CVec4 tint; tint = *(const CVec4*)g_x;` reproduces the frame (ALIGN_NEED in callee stand-ins and SS_R7B alone did not).
- (0x77BC0) a zero used as a constant in >=5 places (byte stores, push 0, and `int kind = 0` assigned only in the non-zero arms) lands in EBX at entry only if `int kind = 0;` is the FIRST statement of the function.
- CHudSprite::SetPromptText (0x5AA60) is inlined (type 1 constant folded, draw=PromptDrawA directly) into the front end 0xE44D0; a hand-written static __forceinline copy of game_010's body reproduces the float code exactly.

Split corrections
- none. Pack lists 0xEDDC0 as TU "widgets_011.cpp" but no src file exists for it (range per tu_split not checked further); declared in C_vt_003AC014.cpp as `void __stdcall Func_EDDC0(C_vt_003AB548 *w, int kind, int textId)` (this-less stdcall, ret 0xC; its first arg is a C_vt_003AB548*).

Merge items (header owners)
- include/frontend/widgetmgr.h: ADDED `void Func_BA1C0(float t);` to C_vt_003AB4F0 (0xBA1C0, this=ESI, stack float, ret 4; not decompiled).
- src/game/game_010.cpp owner: CPromptTextView, CUiFadeEntry, g_hudPromptTable (0x54FE20), g_uiFadeTable (0x49FAC8), MeasurePromptText and PromptDrawA declarations are duplicated in src/frontend/widgets/C_vt_003AB500.cpp; move them to a shared header.
- CHudSprite::SetPromptText is inlined at 0xE44D0 (and out of line at 0x5AA60): it is a header inline in the original.
- include/frontend/online/screens_online_004.h: Func_A7D50 was already declared; no change.
- harness/frontend/online/online_standins.h: new #ifdef ONL_A7D50 block (SendChat, BuddyApiSendText, BuddyErrorCallback, OnlineShowPrompt, Func_BC490); online_004.drv.cpp defines ONL_A7D50.
- harness/frontend/widgets/C_vt_003AB500.stubs.cpp: removed stand-ins for Func_E44D0 and FeRowRefreshItem (now real in src); added MeasurePromptText/PromptDrawA/g_hudPromptTable/g_uiFadeTable.
- harness/frontend/screens/C_vt_003AC014.drv.cpp: removed Func_77BC0 stand-in (now real); added stand-ins for Close, FadeTo, Func_BA1C0, Func_EDDC0, SetImage (real body), SS_SETTEXT, SS_ALLOC, SS_R7B; new file harness/frontend/screens/C_vt_003AC014.strncmp.nogl.cpp (strncmp, atol).
- Other TUs that #include these src files as callees (grep harness for src/frontend/widgets/C_vt_003AB500.cpp, src/frontend/screens/C_vt_003AC014.cpp, src/frontend/online/online_004.cpp) were not checked.

Proposed symbols.csv rows (only new addresses)
0x000BA1C0,C_vt_003AB4F0::Func_BA1C0,function,member(this=ESI;float on stack;ret 4),low,p324_fron,fade-rate setter called by 0x77BC0 with -1.0f
0x000EDDC0,Func_EDDC0,function,stdcall(w;kind;textId; ret 0xC),low,p324_fron,sets C_vt_003AB548 (g_widgetMgr+0x4AA0) detail from (kind 0..3, text id); called by 0x77BC0
0x0038FBFC,kTextIdsA,data,int[8],medium,p324_fron,text ids by number after non-CARS name in 0x77BC0 (entry 0 = 0x44160000)
0x0038FC1C,kTextIdsCars,data,int[13],medium,p324_fron,text ids by number after "CARS" in 0x77BC0

Pack issues
- Ghidra pseudo-C section is absent from the pack (only asm); the pack says 0x5DFD0's stand-in is in game_010.drv only; no stand-in listed for Func_E44D0/FeRowRefreshItem even though stubs.cpp had them (a duplicate-definition link error until removed): list "existing stand-in that the new real definition will duplicate".
- 0x77BC0's "callees" omitted g_feHeapLayers/g_feTextureId escape needs; Func_BA1C0 had no decl.
- Pack did not flag that E44D0 contains an inlined CHudSprite::SetPromptText (found via game_010.cpp).
