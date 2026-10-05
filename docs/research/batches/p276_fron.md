p276_fron report
va | size | status | attempts | note
0x000E7A70 | 0x1d0 | NONMATCHING | 5 | C_vt_003AB500::Func_E7A70(float t,int index). Logic written from disasm (count-up amount clamp via Clamp(), "+n" text, FormatMoney for modes 2/6). Left: game keeps clamp x/diff in their own stack slots (frame 0x14 vs our 0x10), top value in EBP; ours ESI/EBP. The old harness stand-in for 0xE7A70 was removed (stubs.cpp), CSfxPlayer::Func_1421A0 stand-in added. TU still 20/45.
0x000AA2F0 | 0x1d8 | NONMATCHING | 3 | COnlineScreen3ABE74::ShowJoinProgress(int row). Game: this=ECX->ESI, row=EAX forwarded to SelectRow; ours keeps this on the stack and homes it in EBX (member and free-function forms, plain + aligned callers), so registers differ downstream. Call/arg set-up looks the same. TU 9/10 (no regressions).
0x000944B0 | 0x1d9 | NONMATCHING | ~10 | COnlineScreen3ABF94::PollUninvitePrompt (this on stack, ret 4 matches). Only left: game hoists `mov ecx,&g_widgetMgr.m_w0E70` above the jne after BuddyTranslateError (ready==false path gets its own mov ecx; jmp); ours loads it at each block head. `if (!entry) ready=false; else ready=Flag==1;` gave the right null-entry layout (70 -> 59 differing lines). Exceeded the 8 budget slightly by variants.py runs.
0x00094C00 | 0x1d0 (batch said 0x1e6; disasm ends 0x94dd0 + tail to 0x94DA8..) | NONMATCHING | 1 | COnlineScreen3ABF94::PollInvitePrompt2 (BlockEx mode 3, Cb5, strings 0x40/0x42). Body copy of PollBlockPrompt pattern; only the TU-wide `this`=EBX convention differs (same as 0x94690/0x94860/0x94A30).

Matched/attempted/assigned: 0/4/4.

New rules / findings
- ctxpack shows 0x94C00 size 0x1d0 while the batch says 0x1e6: the function has a tail jmp 0xCCC90 at 0x94DA3 and the last block ends 0x94DD0 (+ alignment); sizes fine.
- tryfn prints every function of the TU; each diff body is printed BEFORE its `0x... : differs` header line (read upward), easy to misread when several differ.
- Null-check shape: `bool ready; if (!entry) ready=false; else ready=f(entry)==1;` puts `xor bl,bl; jmp` after the test with jne to the call (0x944B0), while `if (entry) ... else` gives the inverse layout.
- Clamp()/Min/Max helpers in core/maths.h reproduce the MMX min/max sequence for 0xE7A70 (fabs via Abs(t) matches too).

Split corrections: none.

Merge items (header owners)
- include/cg1/wstring.h: added `extern UTF16 g_plusSign; // 0x003F7B08` (needs a data definition in the final link; harness defines it in harness/frontend/widgets/C_vt_003AB500.stubs.cpp).
- include/frontend/online/screens_C_vt_003ABF94.h: added PollUninvitePrompt() and PollInvitePrompt2().
- include/frontend/online/screens_C_vt_003ABE74.h: added ShowJoinProgress(int) and JoinText() accessor (+0x1574 pointer).
- src/frontend/online/C_vt_003ABE74.cpp now includes widgetmgr.h, feheap.h, feicons.h, screenmgr.h, onlinefe.h, screens_C_vt_003AC0C0.h, net/fesprites.h, core/textbank.h and defines statics s_join* (0x405930..0x40594C CVec2s, dynamic initialisers). New externs needing final-link definitions: g_fe_4A3050 (0x4A3050 CVec2 0,0), g_fe_56F024 (0x56F024 float).
- harness: new harness/frontend/online/C_vt_003ABE74.join.cpp (Alloc, SetupTextBox, net_004 include, globals); C_vt_003ABE74.drv.cpp got ONL_WSTRFORMAT/ONL_SETTEXT_CAD00/ONL_REL_AB5D8 + C_vt_003AB550::Release stand-in; C_vt_003ABF94.buddy.cpp got BuddyRosterFlag, BuddyApiUninvite, BuddyF8Callback stand-ins.

Proposed symbols.csv rows
0x000AA2F0,COnlineScreen3ABE74::ShowJoinProgress,code,thiscall,likely,p276_fron,"this=ECX row=EAX; state 7; builds the joining text box (0x72 string)"
0x000944B0,COnlineScreen3ABF94::PollUninvitePrompt,code,stdcall,likely,p276_fron,"this on stack ret 4; BuddyApiUninvite confirm prompt"
0x00094C00,COnlineScreen3ABF94::PollInvitePrompt2,code,custom,likely,p276_fron,"this=EBX; BlockEx mode 3"
0x000E7A70,C_vt_003AB500::Func_E7A70,code,custom,likely,p276_fron,"this=EAX t=XMM0 index stack ret 4; count-up text"
0x003F7B08,g_plusSign,data,,likely,p276_fron,"L""+"""
0x004A3050,g_fe_4A3050,data,,likely,p276_fron,"CVec2 (0,0) pivot"
0x0056F024,g_fe_56F024,data,,likely,p276_fron,"float text box height (dynamic init, 0)"
0x00405930,s_joinBoxPos,data,,likely,p276_fron,"CVec2(0,168)"
0x00405938,s_joinBoxPivot,data,,likely,p276_fron,"CVec2(0.5,0.5)"
0x00405940,s_joinPanelSize,data,,likely,p276_fron,"CVec2(64,112)"
0x00405948,s_joinPanelAnchor,data,,likely,p276_fron,"CVec2(513,113)"

Context pack gaps
- ctxpack gave no declaration for g_plusSign (0x3F7B08), 0x4A3050, 0x56F024 and the 0x405930 CVec2s; named them by hand.
- The pack didn't say that CFeWidget m_active is at +0xA (so 0x55490A/0x55496A/0x555FB2 are widget m_active bytes).
- Needed existing ONL_* macros (online_standins.h) and ABE54.help.cpp stand-ins; the pack listed stand-ins but not the macro switches.
