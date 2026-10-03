Batch p6_fe report
==================
va | size | status | attempts | note
0x000EDA50 | 0x25 | MATCH | 2 | C_vt_003AB590::Release; load block ptr before storing m_active=false
0x0007D880 | 0x27 | MATCH | 1 | C_vt_003ABEF4::Slot1 (virtual slot 1): ResetSaveFlows; ApplyProfile(g_profile); memcpy g_records->g_recordsShown (0x162 bytes)
0x000EDD80 | 0x39 | MATCH | 2 | C_vt_003AB550::Release; load [+0x30] first, store m_active, Free(a, layer+1), then [+0x34]
0x000EDA80 | 0x6e | NONMATCHING | 3 | C_vt_003AB550::Func_EDA80; only diff: orig loads unused 11th arg (float) into xmm6 at entry + dead push ecx/pop ecx; rest identical (incl. ret 0x2c, this=EDI, flags=EAX)
0x0007DEE0 | 0xb6 | NONMATCHING | 5 | FeProfileNameEntered (ESI=screen, g_screenMgr.m_s1810); only diff: orig has push ebx right after first cmp (before jne), ours pushes ebx only around the Func_D0890 call
0x000ED960 | 0xe7 | NONMATCHING | 8 | C_vt_003AB590::Slot0; frame/regs/call conventions match; diff: orig loads edi=[+0x1c], edx=[+0x18] for 2nd index (and computes x-2.0 before) - ours loads [+0x18] into edi

Matched 3 / attempted 6 / assigned 6.

New matching rules
- Hidden "out CVec2*" helpers (0x1C3380/0x1C34A0) are __stdcall free functions returning the out pointer: stack args callee-pop, index in EDI/EDX. A stand-in whose first use of an int param is a memory-operand cvtsi2ss puts it on the stack; first use as a store to a global keeps it in a register. To get EDX for the 2nd scratch param: busy ECX at entry (`g_x <<= g_y`) - works.
- Two temps passed as out buffers + a CVec2 pivot declared as the SAME local as the first out buffer (`CVec2 pivot, tmp2; f(&pivot); g(&tmp2); pivot.x=0; pivot.y=0`) gives the original 4-slot frame; a separate named pivot costs a fifth slot.
- Virtual-class stand-ins called directly (devirtualised) only keep this=ECX if the class has a live instance (dummy global) in the driver; otherwise LTCG customises this to ESI. Use `this` early (store to sink) so ECX is read first.
- this=EBX stand-in: two locals used 3+ times take ESI/EDI, `this` used only 2x gets EBX. Inline asm in a stand-in disables custom convention (this stays ECX/stack) - don't use `__asm xor` there.
- memcpy(&g_recordsShown, g_vehicleUnlocked, 0x162) with bool[0x43] source gives mov ecx,0x58; rep movsd; movsw.

Split corrections
- none. Note 0xEDAF0 (0x17d bytes, up to 0xEDC6D) lies inside tu 326 (0xED960-0xEDDC0) and is not assigned to anyone (AB550 member, text/sprite builder); also 0xEDC70..0xEDD7F unassigned in this TU.

Merge items (shared headers, additions only)
- include/frontend/widgetmgr.h: C_vt_003AB550 gained public Func_EDA80 and Func_EDAF0 (0xEDAF0, this on the stack, mode=AL, text=ECX, 5 stack args, ret 0x18, last param float a8); C_vt_003AB538 gained public Func_D0890 (this=EBX, flag=CL, 4 stack args, ret 0x10).
- New headers: include/frontend/fetextpos.h (FeTextCharPos 0x1C3380, FeTextCharSize 0x1C34A0), include/frontend/screens_017.h (FeProfileNameEntered 0x7DEE0).
- New harness stand-ins: harness/frontend/widgets/widgets_010.{drv,textpos}.cpp, harness/frontend/screens/screens_017.{drv,string}.cpp (string = include of screens_014.string.cpp).

Proposed symbols.csv rows
0x000ED960,C_vt_003AB590::Slot0,func,thiscall,likely,p6_fe,"update: re-places highlight under char index; NONMATCHING"
0x000EDA50,C_vt_003AB590::Release,func,thiscall,matched,src/frontend/widgets/widgets_010.cpp,
0x000EDA80,C_vt_003AB550::Func_EDA80,func,"this=edi flags=eax ret 0x2c",likely,p6_fe,"builds text + panel sprite"
0x000EDAF0,C_vt_003AB550::Func_EDAF0,func,"this=stack mode=al text=ecx ret 0x18",likely,p6_fe,"not decompiled"
0x000EDD80,C_vt_003AB550::Release,func,thiscall,matched,src/frontend/widgets/widgets_010.cpp,
0x0007D880,C_vt_003ABEF4::Slot1,func,thiscall,matched,src/frontend/screens/screens_017.cpp,
0x0007DEE0,FeProfileNameEntered,func,"screen=esi",likely,p6_fe,"called from 0x68870 with g_screenMgr+0x1810; NONMATCHING push ebx placement"
0x001C3380,FeTextCharPos,func,"stdcall text,out stack; index=edi; ret 8",likely,p6_fe,"render2d_005; returns out"
0x001C34A0,FeTextCharSize,func,"stdcall out=eax index=edx text stack; ret 4",likely,p6_fe,"render2d_005; returns out"
0x00553F44,g_widgetMgr_nameEntryPtr,data,,likely,p6_fe,"UTF16* at g_widgetMgr.m_w0F40+0x30D4"

Context pack gaps
- 0x7DEE0 listed as free function: it is C_vt_003ABEF4-related (0x55ABA0 = g_screenMgr+0x1810), pack gave no class.
- 0xEDA80's `this`=EDI object (0x554960 = g_widgetMgr+0x4A30 = C_vt_003AB550) and the 11-arg signature had to be derived by hand; callee 0xEDAF0 has no decl/TU function entry.
- Pack's stand-in suggestions for Release/Func_CDDD0 did not mention that variants.py only globs harness/<tu>.* (a stand-in named for another TU is not picked up; wrapper file needed).
