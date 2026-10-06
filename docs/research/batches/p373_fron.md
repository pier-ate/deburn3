Batch p373_fron report
va | size | status | attempts | note
0xC2FC0 | 0x298 | NONMATCHING | 5 | C_vt_003AB4B8::CreateEntry. Same call order/instructions; stack slots of CVec2/CVec4 locals differ, game keeps zero in XMM7 and 1.0 reused, text-box params written via this+slot*24 with font/a/b through a separate (slot*3+6) view, padding global (0x406E10/14) read straight into XMM0/XMM2. Signature changed to (unsigned char slot, char car) (bytes loaded at [ebp+8]/[ebp+0xc]).
0x95190 | 0x29c | NONMATCHING | 4 | LobbyGameInfoCb (new free function, cdecl, no direct callers). Game has no frame; ours becomes an and-esp provider because the shared ONL_ALIGNED_CALLEE stand-ins give >= 4 W callees (alignscan says game fn is not aligned). Body shape otherwise written from disasm.
0xA0BF0 | 0x2a2 | NONMATCHING | 8 | UpdateSelectPlayerPageMode (this=EDI). ~149/185 lines now identical; left: ESI load of g_promptButtons[7].first hoisted above the IsGameOwner branch, final lea edx,[eax-1]/add ecx,edx register choice.
0x9EA20 | 0x2e5 | not-attempted | 0 | COnlineScreen3ABF34::Open (tool-call budget used up)

New matching rules
- (0xA0BF0) A widget's inline "activate" with a pointer local: write the load of the other widget's field as the RHS of the LAST store (`w.Raw<void*>(0x10) = g_widgetMgr.m_w49D0.Raw<void*>(0xC);`) and the cursor address inline as the 0xC store; declaring them as locals first swaps ECX/EAX.
- (0xA0BF0) `unsigned short pos = At<u16>(4); if (pos) { At<u16>(4) = pos - 1; ...}` gives xor eax,eax/mov ax,[..]/dec eax/mov [..],ax; `At<u16>(4)--` gives dec word [mem]. A ternary in strncpy's source arg folds the branch away; use if/else with two strncpy calls to get push 0x10 before the branch.
- (0xA0BF0) Stand-ins taking `this` in EAX must not read members after the clobber call, else LTCG keeps `this` in ESI (mov esi,edi before call).
- Function 0x95190: alignscan "-" (not aligned) but callees are ALIGNED mode; shared online_standins ONL_ALIGNED_CALLEE adds W callees and makes our version a provider. Needs a private set of stand-ins with fewer W callees.

Split corrections: none.

Merge items (header owners)
- include/frontend/C_vt_003AB4B8.h: CreateEntry(int,int) changed to CreateEntry(unsigned char slot, char car) (only caller 0xC2DF0 Slot0 passes chars; harness stand-in removed from drv).
- include/frontend/online/screens_C_vt_003ABF94.h: m_pad04 split into m_hostName[0x20] @+0x14, m_34 @+0x34, m_userId @+0x54, m_sessionId @+0x58 (size check unchanged); added LobbyGameInfoCb decl.
- include/frontend/online/screens_C_vt_003ABF34.h: added UpdateSelectPlayerPageMode, RebuildList (0xA3460, this=EAX), Func_9FE30 (this=EAX); COnlinePlayerInput got m_28 (up), m_34 (down), m_58, m_88 (pads inserted, size 0x188 unchanged).
- New harness files: harness/frontend/online/C_vt_003ABF94.cb.cpp, C_vt_003ABF94.strncpy.nogl.cpp, C_vt_003ABF34.strncpy.nogl.cpp; appended stand-ins to C_vt_003ABF34.stubs.cpp (RebuildList, Func_9FE30, Func_141400, g_localPlayerKey, g_fe_55494A); driver edits in C_vt_003AB4B8.drv.cpp (FormatInt, SetupTextBox stand-ins, globals), C_vt_003ABF94.drv.cpp (PIN_FUNC), C_vt_003ABF34.drv.cpp (call).
- Externs declared locally in src/frontend/widgets/C_vt_003AB4B8.cpp: g_fe_570394 (0x570394 float, badge anchor), g_fe_406E10 / g_fe_406E14 (0x406E10/14, frame padding 6.0).
- TU progress after: AB4B8 1/6, ABF94 18/24, ABF34 24/35 (no regressions).

Proposed config/symbols.csv rows
0x00095190,LobbyGameInfoCb,function,cdecl,medium,p373_fron,lobby callback (ok;name;unused;sessionId;userId;flagB;flags;screen); no direct callers
0x000A0BF0,COnlineScreen3ABF34::UpdateSelectPlayerPageMode,function,thiscall_edi,medium,p373_fron,player list pad navigation
0x000A3460,COnlineScreen3ABF34::RebuildList,function,custom_eax,low,p373_fron,not decompiled
0x0009FE30,COnlineScreen3ABF34::Func_9FE30,function,custom_eax,low,p373_fron,not decompiled
0x00570394,g_fe_570394,data,float,low,p373_fron,badge anchor Y base (0xC2FC0)
0x00406E10,g_fe_406E10,data,float,low,p373_fron,badge frame padding X (6.0)
0x00406E14,g_fe_406E14,data,float,low,p373_fron,badge frame padding Y (6.0)

Context pack issues
- tryfn output prints each function's diff block BEFORE its label line is ambiguous (block follows the previous label); had to locate blocks by content.
- The mangled name in `// FUNCTION:` for functions with repeated parameter types needs back-references (0 for repeated), found only via the map file.
- ctxpack listed 0x95190 callers as none and gave no name; 0xA0BF0's class was given as CB3OnlineLobbyPage but the real class is COnlineScreen3ABF34.
