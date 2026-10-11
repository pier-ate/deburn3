p457_flow report

va | size | status | attempts | note
0x0006CC60 | 0x417 | MATCH | 8 | C_vt_003AC154::OnMessage (src/frontend/flow/C_vt_003AC154.cpp, new; driver harness/frontend/flow/C_vt_003AC154.drv.cpp, new)
0x0006D4C0 | 0x4DC | NONMATCHING | 5 | C_vt_003AC1E4::OnMessage in flow_019.cpp; frame/dispatch/calls read the same, 259 diff lines are mostly offset shift; c==2 Show not merged into c==0, GetGameParams push/mov order, or-with-1 scheduling
0x00067EB0 | 0x747 | NONMATCHING | 3 | C_vt_003AC11C::OnMessage in flow_007.cpp; game frame is and esp,-16 with this saved in a slot; ours and esp,-8 (CONV_ALIGN16_OBJ gives -16 but breaks 0x67E50's MATCH)

All three bodies are real, behaviour-complete drafts from the disassembly (not stubs): the MVP link can use them.

Files changed
- src/frontend/flow/C_vt_003AC154.cpp (new)
- harness/frontend/flow/C_vt_003AC154.drv.cpp (new)
- src/frontend/flow/flow_019.cpp (includes, PickRandomTrack decls, OnMessage 0x6D4C0)
- harness/frontend/flow/flow_019.drv.cpp (stand-ins for 0x6D4C0 callees, g_state590 call)
- harness/frontend/flow/flow_019.stricmp.nogl.cpp (new, _stricmp stand-in)
- src/frontend/flow/flow_007.cpp (includes, StartStep helper, OnMessage 0x67EB0)
- harness/frontend/flow/flow_007.drv.cpp (stand-ins for 0x67EB0 callees, g_state290 call)
- include/frontend/online/screens_eatos.h (added COnlineScreen3AC02C::Func_8E8D0 and the EaFormShow/EaDobShow __stdcall declarations)

New matching rules
- 0x6CC60: a pointer-IV strcpy loop between two arrays picks the IV from the pointer DECLARED first: declare `const char *p = src;` before `char *dst = ...` and write `do { ch = *p; *dst = ch; p++; dst++; } while (ch != 0);` to get the game's `mov dl,[eax]; mov [esi+eax],dl; inc eax` with esi = dst - src. Declaring dst first made the destination the IV.
- 0x6CC60: identical case bodies written twice (`case 1: m_f4=3; break; case 2: m_f4=3; break;`) count their constants twice: the 3 stayed in EDX (`mov edx,3`) only with the separate case bodies.
- 0x6CC60: constant-string strcpy into a field (`strcpy(m_country, "ja")`) compiles to `mov ax,[lit]; mov [edx],ax; mov al,[lit+2]` (loads from the pooled literal), as in the game.
- 0x6CC60: the stand-ins for callees reached through an aligned `and esp,-8` frame need W4A_NEEDS_ALIGNED() after the `g_sink = this` use (before it, this moved from EAX to ECX); EBX-this stand-ins use the x/y locals pattern of SendEnteredText.
- 0x67EB0: CONV_ALIGN16_OBJ() inside a flow OnMessage changed the stand-in SetState convention for the sibling 0x67E50 (id pushes became movs, MATCH lost). Keep CONV_ALIGN_NEED there.

Split corrections
- none. Sizes: 0x6CC60 ends at 0x6D077 (0x417, not 0x498); 0x6D4C0 ends at 0x6D99C (0x4DC, not 0x4F4); 0x67EB0 ends at 0x685F7 (0x747, not 0x768). The tails up to the tu_split ends are jump tables (0x6D078..0x6D0FF; 0x6D99C..0x6D9B7; 0x685F8..0x68617).

Merge items for header owners
- include/frontend/online/screens_eatos.h: added `void COnlineScreen3AC02C::Func_8E8D0();` (0x8E8D0, this EAX; undecompiled, body is a trap in the MVP link) and `bool __stdcall EaFormShow(COnlineScreen3AC02C *, bool); bool __stdcall EaDobShow(COnlineScreen3ABF3C *);`. harness/frontend/online/eatos.drv.cpp already declares the two free functions identically.
- 0x8E8D0 (COnlineScreen3AC02C::Func_8E8D0) still needs a body: it is msg 5 / b==0x1B / m_f4==0 of the account flow (form-validate action). Not written in this batch.
- OpenClassMenu7B970, PickRandomTrackB, PickRandomTrackInRegion and g_feMovieFadeB (0x56B0F4) are declared locally in the src files (no shared header exists); a header owner could move them.

Proposed config/symbols.csv rows (addresses already named in the file are omitted; check before adding)
0x0008E8D0,COnlineScreen3AC02C::Func_8E8D0,function,thiscall-eax,low,p457_flow,form-validate action of the account flow (0x6CC60 msg5 b=0x1B state 0)
0x0056B0F4,g_feMovieFadeB,data,,medium,p457_flow,float runtime-set 510/29.97 read by 0x67EB0 StartStep

Pack gaps / corrections
- Pack listed 0x8E8D0 as "?" with no decl and 0x55A330/0x565001/0x565002/0x55CB82.. as no-decl; they are fields inside g_screenMgr screens (m_s0F98+8, g_fe_564900[0x701/0x702], m_s37E4+0xE..); ctxpack could map "?" data inside g_screenMgr to member+offset.
- EaFormShow/EaDobShow had no header declaration; PickRandomTrackB/InRegion likewise.
- The tail of the 0x6CC60 TU range (0x6D078..) is jump-table data, so "size" in the batch task overstates the function.
- tryfn for 0x6D4C0 and 0x67EB0 lists every function of the TU (NONMATCHING neighbours 0x6D100/0x6D9C0/0x6DAC0/0x6DD70/0x6DE50 were already differing; 0x6D360, 0x6DE20, 0x6E060 and 0x67E50 still MATCH).
