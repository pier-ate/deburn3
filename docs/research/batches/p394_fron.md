p394_fron report
================
va | size | status | attempts | note
0x0008AC70 | 0x379 | MATCH | 4 | COnlineScreen3ABF84::Func_8AC70 (src/frontend/screens/C_vt_003ABF04.cpp). TU 13/20 (was 12/20), no regression.
0x0009A8D0 | 0x33F | NONMATCHING | 4 | structure and branches match. Diffs: SetItemOn passes the dword raw (bool param adds setne; needs an int overload of 0xF0CB0), case-2 lo/hi/sel schedule, g_feTextBoxParams store order + texture/text homes (same unsolved block as 0xA59A0/0xA5EE0).
0x0009BBA0 | 0x379 | NONMATCHING | 3 | structure matches. Diffs: game keeps 0 in EBX (cmp [mem],bl) and re-reads body style byte [ebp+0xc] where ours forwards constant 5 (ESI/DL temps); header stored through ESI vs direct.
0x000755E0 | 0x364 | NONMATCHING | 2 | C_vt_003ABFC4::Slot2 (screens_008.cpp). Compiles; frame 0x44 vs 0x34, template-copy schedule, wide-string copy loop differ. Table externs are placeholders.
Counts: matched 1 / attempted 4 / assigned 4. TUs after: screens_008 2/4, C_vt_003ABF04 13/20, C_vt_003ABECC 3/9 (no regressions).

New rules
- 0x8AC70: `(mask & K) == K` on a u64 member gives the game's `mov ecx,0; je; test ecx,ecx; jne` pattern; initialise the three bools to false first (`bool b=false; if (...) b=true;`) in the game's register order (askStart, askConfirm, then askBack) and the locals land in dl/bl/[esp+17].
- 0x8AC70: the confirm path is NOT OnlineScreenAccept(): the game stores g_fe_557A6C last (after phase). Write the six stores explicitly (68=1, flag, timer, phase=3, 6C=pad, PlayFeStartSound).
- 0x9BBA0: a counted loop with an inlined `IsLocked(i)` (randomunlock.h) must be do { } while (++i < 100) to stay rolled like the game; a for loop unrolls x4.
- 0x9BBA0/0x9A8D0: an inlined "disabled flag of a menu body" lookup returning the byte (`if (b->m_10 && mode>=0 && mode<=b->style) return m_10[mode]; return 0;`) gives the game's `mov al,[..]; jmp; xor al,al`; a bool-returning `&&` chain gives mov eax,1/xor eax,eax.
- 0x9A8D0: `if (--*sel < lo)` / `if (++*sel >= hi)` is the shape with the stored dec value and compare copy.
- Menu body layout of COnlineScreen3ABECC: SMenuHeader at +4 (shares the CFeListPos words), SMenuBody[4] at +8, +0x1C, +0x30, +0x44 (stride 0x14); m_maxDisabled/m_disabled are body0.style/body0.m_10.

Split corrections
- None. 0x9A8D0 is 0x33F bytes (ends 0x9AC0F); the 0x364 in the task includes the jump tables (0x9AC10-0x9AC33).

Merge items (header owners)
- include/frontend/online/screens_C_vt_003ABECC.h: ADDED Func_9AFE0() (this on stack, ret 4), Func_9B530() (same), Func_9BBA0() (this EAX) to COnlineScreen3ABECC. 0x9AFE0/0x9B530 are still undecompiled (driver stand-ins with CONV_STACK_THIS).
- Wanted: C_vt_003AB4C8::SetItemOn int overload (or change `bool on` to int) so 0x9A8D0 pushes the dword as is.
- Placeholder externs introduced in src (need real owners/definitions before ltcgfull): g_fe_393758 (0x393758 .rdata int table), SCellCb g_fe_46779C[8][5], UTF16 g_fe_467B86[8][5][35], CFeTextRecord g_feBoardRecords[9][5], g_feBoardRecordTemplate (template, 0x56D850; overlaps g_fe_56D870's first 0x20 bytes as declared in C_vt_003ABF04.cpp), g_feCaptionColour (0x557A00), 0x759F0 LayoutResultCells (declared __stdcall(C_vt_003ABFC4*), undecompiled).
- Functions 0x4052F0.. statics in C_vt_003ABECC.cpp: s_textPos(320,352) s_textPivot(.5,.5) s_panelSize(64,304) s_panelAnchor(512,96) at 0x4052F0/F8/300/308.

Proposed symbols.csv rows (only new addresses)
0x00099BA0,Func_9BBA0,function,eax-this,medium,p394_fron,COnlineScreen3ABECC::Func_9BBA0 rebuilds the four-column vehicle option menu (modes 2-4)
0x0009A8D0,Func_9A8D0,function,eax-this,medium,p394_fron,COnlineScreen3ABECC left/right value picker (columns by m_list.pos)
0x0009AFE0,Func_9AFE0,function,stdcall-this,low,p394_fron,COnlineScreen3ABECC page-0 option 0 handler (undecompiled)
0x0009B530,Func_9B530,function,stdcall-this,low,p394_fron,COnlineScreen3ABECC page-0 option 1 handler (undecompiled)
0x00393758,g_fe_393758,data,,medium,p394_fron,.rdata int table (first 0x2c5) used as body items by 0x9BBA0
0x0046779C,g_fe_46779C,data,,low,p394_fron,results board cell callback table 8 rows x 5 cells x 12 bytes
0x00467B86,g_fe_467B86,data,,low,p394_fron,results board cell text buffers 8x5x35 wchar
0x0056C850,g_feBoardRecords,data,,low,p394_fron,CFeTextRecord[9][5] results board records
0x0056D850,g_feBoardRecordTemplate,data,,medium,p394_fron,CFeTextRecord template (m_text at 0x56D898 gets the dst buffer)
(0x8AC70 and 0x755E0 already named by tu rows? 0x000755E0,Slot2_C_vt_003ABFC4 is the result-board add-row slot)

Context pack gaps
- Pack listed 0x9A8D0 as 0x364 bytes (real 0x33F; table follows).
- Pack did not say that 0x56D850 is the CFeTextRecord template (include/frontend/fetextrecord.h comment) or that 0x755E0's 0x15E/0x190/0x3C strides are text/record/callback tables of 5 columns.
- 0x9A8D0/0x9BBA0 needed ~12 stand-ins in harness/frontend/online/C_vt_003ABECC.drv.cpp: pack lists callee stand-in locations but not a ready include set; screen_standins.h cannot be mixed with fe_standins.h (both define globals), so stand-ins were copied.
- No table of the SMenuBody layout in the screen header: found by reading C_vt_003ABE84.cpp ShowMenu.
