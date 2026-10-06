Batch p365_fron report

va | size | status | attempts | note
0x000AEE30 | 0x215 (pack said 0x254) | NONMATCHING | 8 | COnlineScreen3AC094::Func_AEE30: switch (15 cases) and all case bodies match the original structure; remaining diff = register roles (this=ECX/index=EAX vs game this=EAX/index=ECX) once the IntToWStr stand-in has its real convention (value=ECX), plus bank-first load order in cases 9/11.
0x0007BE00 | 0x255 | NONMATCHING | 8 | C_vt_003ABEE4::Activate: bodies and conversions match; schedule differs (game loads this into EBX after the Reset block and interleaves Setup arg pushes/lea among the item stores) and EBX reuse at the SetHelp/Func_7CB90 tail.
0x000F68E0 | 0x255 | NONMATCHING | 6 | CFeSprite::SetText: vector maths/ftol2/stores match; stack layout differs (pos lands in a register, text on the stack; pinning more params moves text to the stack, ret 0x24 vs 0x20).
0x000F6B40 | 0x271 | not-attempted | 0 | budget ran out (big glyph-quad loop with CVec4 ops, EBP frame, cdecl (sprite*, ctx*) called only by 0xF6DC0).

New matching rules
- A static helper (even __forceinline) is NOT inlined under #pragma inline_depth(0); use a macro when one function needs WStrCpy out of line (inline_depth(0)) but a shared tail inlined (0xAEE30).
- A stand-in's own convention changes the caller's this/index register roles: IntToWStr stand-in with value=EDX gave this=EAX/index=ECX like the game, with value=ECX (the real convention) it flips; ECX-valued first-use stand-in via `x << value` made the stand-in take value on the stack.
- Menu items stored through named members (m_items[i].text/enabled/highlight) vs a view pointer: the view pointer makes the compiler cache the base and put the constant 0 in a callee-saved register (xor ebx,ebx); named members of `this` keep immediate byte stores (0x7BE00).
- bool byte stores and the textbank reload: g_textBank must be in the driver's escape array or the compiler hoists its load above the byte stores.

Split corrections
- 0xAEE30 ends at 0xAF045 (size 0x215), next function starts after the jump table 0xAF048-0xAF083 (the table is part of the function).

Merge items for header owners
- include/frontend/screenmgr.h: C_vt_003ABEE4: replaced `private: char m_data[0x848]` by m_pad08[0x800], int m_808, CFeListPos m_list (+0x80C), CMenuItem m_items[7] (+0x810), char m_pad848[8]; Activate now returns bool; CheckSize_C_vt_003ABEE4 == 0x850 added.
- include/frontend/online/screens_C_vt_003AC094.h: m_pad04 split into ints m_04..m_40 (+0x04..+0x43), m_pad44[0x60c-0x44]; Func_AEE30 now returns bool (0xAEE30 returns mov al,1).
- harness/frontend/flow/C_vt_003AC178.drv.cpp: Activate stand-in updated to return bool.
- harness/frontend/online/C_vt_003AC094.drv.cpp: Func_AEE30 stand-in removed (real body in src now); new stand-ins in harness/frontend/online/C_vt_003AC094.callees.cpp.
- New: harness/frontend/render/render_004.ftol2.nogl.cpp, render_004.drv.cpp extended (SetText call + draw callback stand-ins).
- src/frontend/online/C_vt_003AC094.cpp: UpdateList (0xAF380, already NONMATCHING) now calls the real Func_AEE30 in the TU; its diff vs the game is unchanged in kind.

Proposed symbols.csv rows
0x0039ED70,g_optionTextIds,data,,medium,p365_fron,.rdata 36 text ids indexed by option value (Func_AEE30 case 9; 0x524 0x525 0x526 0x527 0x522 ...)
0x000F6DC0,FeTextDrawB,func,cdecl,low,p365_fron,text sprite draw callback (address taken in CFeSprite::SetText for flags&0x10==0); calls 0xF6B40
0x000F7C20,FeTextDrawA,func,cdecl,low,p365_fron,text sprite draw callback (address taken in CFeSprite::SetText for flags&0x10)
0x00394570,g_dashDash,data,,medium,p365_fron,L"--" (placeholder text of Func_AEE30)

Pack errors / missing
- Pack listed Func_AEE30 size 0x254 but it is 0x215 and ends before its jump table.
- Pack's Activate callee list lacked FormatBankText etc. none needed; but pack did not say CMenuItem/CFeListPos live in screenmgr.h/felist.h (found by grep).
- Pack did not flag that SS_D4700 in screen_standins.h defines SsSinkFast, which collides with a driver-local SsSinkFast.
- For 0xF68E0 the pack's convention line (regs[eax ecx] stack ret 0x20) does not say `this` is on the stack ([ebp+8]); the arg offsets show it.
