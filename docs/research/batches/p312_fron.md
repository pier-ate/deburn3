Batch p312_fron report
va | size | status | attempts | note
0x000649E0 | 0x1ea | NONMATCHING | 7 | C_vt_003AC15C::OnMessage (flow_003.cpp). Everything matches except block layout: game keeps the shared FlowRequestState(this) tail right after the NOTIFY arm (ENTER's !g_fe_463CE5 jumps back to it); we merge into the last copy (end of ENTER arm). Tried: case order swap, goto label in NOTIFY copy, trailing call after switch (this->ESI), if-chain vs switch. Prologue (and esp,-8 via 3 realign16 stand-ins with ALIGN_NEED) matches.
0x000AC9A0 | 0x1ea | MATCH | 1 | COnlineScreen3AC0F0::Func_AC9A0 (sibling of Func_AC760)
0x000A2DC0 | 0x1f1 | MATCH | 4 | COnlineScreen3ABF34::Func_A2DC0 (confirm text entry, state 2 chat / state 5 buddy message)
0x000A1250 | 0x1fc | MATCH | 2 | COnlineScreen3ABF34::Func_A1250 (task called it CB3OnlineLobbyPage::UpdateBuddyBanningMode; the TU's class is COnlineScreen3ABF34, name is a placeholder)
progress.py: flow_003 2/3, C_vt_003AC0F0 10/12 (was 9/11), C_vt_003ABF34 24/33 (was 22/31 incl. 2 new matches +0 regress... counts include my 2 new).

New rules
- Copy of the same stack buffer: `BC490(out)` writing into the SAME 200-byte text buffer (game overlaps it); a separate `char buddyName[16]` local gives a different frame (0x15c/0xdc vs 0x14c). Declare chat[0x80] and text[200] at function top (not in disjoint scopes, which overlap them) to get the game's non-overlapping layout.
- A name at this+0x50 used twice around calls: write `&At<char>(0x50)` at each use; a named `const char *name` local keeps it in EDI (lea edi) instead of the game's `add esi,0x50`.
- States whose OnMessage dispatches a 3-way mode with `dec eax; je; dec eax; je; default` = switch with cases 2, 1, default (layout: default, 2, 1).
- Helper at 0x64BD0/0x655A0/0x65BF0: stack-arg `__stdcall` (ret 4) that realign16; stand-ins need CONV_STACK(s) AND ALIGN_NEED() (3 W callees make the caller an `and esp,-8` provider).

Split corrections: none.

Merge items (header owners)
- include/frontend/online/screens_C_vt_003ABF34.h: added decls COnlineScreen3ABF34::Func_A1250 (0xA1250) and Func_A2DC0 (0xA2DC0).
- Missing globals declared locally in src (extern in the .cpp): g_fe_463CE8, g_fe_463CE9, g_fe_464015, g_fe_4A1D44, g_profileCopyB (dup of awarddebug.cpp/profile_001.cpp decl), g_raceSetupPlayer (dup of eventrecords.cpp). Header owners may promote them (CFrontEndRequest bytes 0x70/0x71, 0x39d; g_hudMaxPools+4).
- C_vt_003AC15C (menuflow.h) has m_data[0x18] padding; src uses a local view struct CFlowAwardView (+0x18 mode, +0x1C/20/24 step counters, +0x28, +0x2C, +0x2D, +0x2E).
- src/frontend/online/C_vt_003AC0F0.cpp now includes screens_C_vt_003ABF34.h and screens_C_vt_003ABF94.h; src/frontend/online/C_vt_003ABF34.cpp now includes sfxplayer.h, textbank.h, buddyclient.h, onlinefe.h, screens_C_vt_003ABF94.h, screens_C_vt_003ABE14.h, wstring.h. Other harnesses compiling these two src files as callees may need stand-ins for BuddyApiNamedRequest/BuddyRosterSetMark/BuddyApiSendText/BuddyF0Callback/LobbyPromptCb0/OnlineShowPrompt/BuddyTranslateError/g_buddyClient/Func_BC490/SendChat (only if they link the new functions; the new functions are only referenced by their own drivers).

Harness changes
- harness/frontend/online/C_vt_003AC0F0.drv.cpp: removed Func_AC9A0 stand-in; added BuddyApiNamedRequest, BuddyRosterSetMark, BuddyF0Callback, LobbyPromptCb0 stand-ins, g_fe_5A3759/g_fe_5A375A.
- harness/frontend/online/C_vt_003ABF34.drv.cpp: added buddy-library stand-ins, g_buddyClient storage, BuddyTranslateError, Func_BC490, SendChat, calls of Func_A1250/Func_A2DC0 in the aligned callers/HarnessEntry.
- new harness/frontend/online/C_vt_003ABF34.unicode.cpp (real UnicodeToUtf8 via #include, Utf8ToUnicode renamed out of the way).
- harness/frontend/flow/flow_003.drv.cpp: globals, ApplyProfile/CEventRequest::Start/FlowStepA/B/C stand-ins, g_state260 + OnMessage call.

Proposed symbols.csv rows
0x000649E0,C_vt_003AC15C::OnMessage,func,"thiscall virtual ret 0x10",likely,src/frontend/flow/flow_003.cpp,"race-award flow state +0x260; NONMATCHING layout only"
0x00064BD0,FlowStepA,func,"stdcall(state) ret 4",stub,src/frontend/flow/flow_003.cpp,"switch on state+0x1C (20 cases), realign16; placeholder name"
0x000655A0,FlowStepB,func,"stdcall(state) ret 4",stub,src/frontend/flow/flow_003.cpp,"switch on state+0x20 (12 cases), realign16; placeholder name"
0x00065BF0,FlowStepC,func,"stdcall(state) ret 4",stub,src/frontend/flow/flow_003.cpp,"switch on state+0x24 (9 cases), realign16; placeholder name"
0x000AC9A0,COnlineScreen3AC0F0::Func_AC9A0,func,"this=EAX",matched,src/frontend/online/C_vt_003AC0F0.cpp,"state 5 prompt poll: sends named request"
0x000A1250,COnlineScreen3ABF34::Func_A1250,func,"this=EAX",matched,src/frontend/online/C_vt_003ABF34.cpp,"state 5 prompt poll: sends named request for name at +0x50"
0x000A2DC0,COnlineScreen3ABF34::Func_A2DC0,func,"this=EAX",matched,src/frontend/online/C_vt_003ABF34.cpp,"text entry confirmed: lobby chat (state 2) / buddy message (state 5)"
0x00463CE8,g_fe_463CE8,data,,likely,src/frontend/flow/flow_003.cpp,"bool flag (g_frontEndRequest+0x70)"
0x00463CE9,g_fe_463CE9,data,,likely,src/frontend/flow/flow_003.cpp,"bool flag (g_frontEndRequest+0x71)"
0x00464015,g_fe_464015,data,,likely,src/frontend/flow/flow_003.cpp,"bool 'award entered' flag"
0x004A1D44,g_fe_4A1D44,data,,likely,src/frontend/flow/flow_003.cpp,"bool flag next to g_hudMaxPools"

Context pack gaps
- Pack named class CB3OnlineLobbyPage for 0xA1250 but the repo's class is COnlineScreen3ABF34 (no UpdateBuddyBanningMode exists); also named 0x9FC20 UpdateKeyboard while the repo calls it ShowRows.
- 0x649E0 was labelled with no class; it is C_vt_003AC15C::OnMessage (virtual slot 0), params (msg, a, b, c) per repo naming; b=[ebp+0x10].
- Callees 0x64BD0/0x655A0/0x65BF0 shown as "ecx(fwd)" but take the object as a plain stack arg (ret 4, ECX unused): __stdcall free functions.
- loadscreen.h grep for "m_70" matched an unrelated struct (0x463CE8 is not a CFrontEndRequest member).
- tryfn prints every function's diff in the TU; pipe through a section extractor for the target.
