Report n2_fx: 11/12 MATCH (harness evidence only), 1 NONMATCHING

va | size | status | attempts | note
0x0017DCF0 | 0x2b | MATCH | 1 | CBreakerState::AddAward(slot=EAX, kind on stack, this=ECX, ret 4); no CONV_STACK needed
0x0017C0F0 | 0x33 | MATCH | 1 | NetPlayersFlag4D9A(CNetSession* in ESI)
0x0017C130 | 0x33 | MATCH | 1 | NetPlayersFlag4D9B
0x0017E0C0 | 0x33 | MATCH | 3 | BreakerRefresh(state=EDI); stand-in for 0x17DF50 must clobber EDX (call g_opaque) and take state=EAX, car=ECX via two separate volatile stores
0x0017DCA0 | 0x4b | MATCH | 2 | BreakerScale(a=EAX, mode=ECX, b=EDX): needs a switch with case labels written 4, 2, -2 (an if-chain on -2 first gives the wrong block order)
0x0017C0A0 | 0x50 | MATCH | 1 | FormatStrUnit: two 0x40-byte structs {UTF16 buf[30]; const UTF16 *ptr;}, WStrFormat(dst,fmt,str?:buf,unit?:buf,0,0); real WStrFormat via #include of string_001.cpp
0x0017DC40 | 0x52 | MATCH | 3 | BreakerKind(unsigned char a=AL, unsigned char b=CL, state=EDX); write the flag-true branch first as `if (state->m_4fa) {...}` (pseudo-C order gives the wrong layout)
0x0017DBE0 | 0x57 | NONMATCHING | 9 | AwardTotal: everything matches except the layout order of the three addss blocks (original 3,2,1 / compiler 1,2,3); tried switch case orders (5), default label, if-chain, for-loop (unrolled x4), unsigned/int n
0x0017AB50 | 0x59 | MATCH | 1 | FxListAdd(list=EAX, v=EDI), called twice with v kept across an opaque call
0x0017BB60 | 0x60 | MATCH | 2 | CFxSlot::Expire; callee 0x17ADD0 stand-in: this=ECX preserved (`g_sink <<= (int)this`), clobbers EDX via `__asm xor edx,edx`, returns record in EAX
0x0017DAB0 | 0x67 | MATCH | 3 | BreakerHit(player=EBX, car=EDI, state=ESI); cache count in a local `int n` and use a `for` with the work inside the found branch
0x0017AE50 | 0x6b | MATCH | 1 | CFxSlot::NextEntry (ring of 16 entries of 16 bytes; `% 16` gives the and 0x8000000f idiom)

New matching rules
- Stand-in args pinned to specific registers: store each arg to its own volatile global (`g_s1 = (int)state; g_s2 = car;`); `g_s = (int)a + b` swaps registers.
- A callee that preserves ECX but clobbers EDX: `g_sink <<= (int)this; __asm xor edx, edx` in the stand-in (this stays in ECX).
- Switch-vs-if layouts: a `dec eax / je` chain is a switch; block layout order could not be steered by case-label order (AwardTotal, 0x17DBE0).
- crashbreakerwidget.h drags in cg1/twod.h which breaks the harness compile; use include/fx/fxtypes.h instead.

Split corrections: none. (FormatStrUnit 0x17C0A0 is before the 0x17C0F0 start of C_vt_003B122C and correctly in fx_001.)

Merge items (additions only)
- NEW include/fx/fxtypes.h (defines CBreakerState fully, CFxList, CFxSlot, CFxRecord, extern g_breakerState, g_fxMsgTable). crashbreakerwidget.h forward-declares CBreakerState and CrashBreakersLeft (0x17E030); compatible, but a header owner may want to include fxtypes.h there.
- New files: src/fx/fx_001.cpp, src/fx/C_vt_003B122C.cpp, harness/fx/fx_001.drv.cpp, harness/fx/fx_001.wstring.cpp, harness/fx/C_vt_003B122C.drv.cpp.
- Callers 0x112170 and 0xFDBA0/0x198390 can use CBreakerState::AwardTotal/AddAward/BreakerKind/BreakerScale/BreakerHit.

Proposed symbols.csv rows
0x0017C0F0,NetPlayersFlag4D9A,function,custom(esi=CNetSession*),medium,n2_fx,sets m_players[i]+0x4D9A=1 and +0x4DA0=5
0x0017C130,NetPlayersFlag4D9B,function,custom(esi=CNetSession*),medium,n2_fx,sets m_players[i]+0x4D9B=1 and +0x4DA0=5
0x0017DAB0,BreakerHit,function,custom(ebx=player edi=car esi=state),medium,n2_fx,marks a tracked car hit and floors its time at 0.1
0x0017DBE0,CBreakerState::AwardTotal,function,custom(ecx=this eax=slot),medium,n2_fx,sums 5000/10000/20000 per award kind
0x0017DC40,BreakerKind,function,custom(al cl edx=state),medium,n2_fx,maps two flag bytes to a kind 4/5/6/9
0x0017DCA0,BreakerScale,function,custom(eax ecx edx),medium,n2_fx,(a+b) times 0.5/2/4 by mode; g_breakerState+0xC overrides
0x0017DCF0,CBreakerState::AddAward,function,custom(ecx=this eax=slot)+stack ret 4,medium,n2_fx,appends award kind (max 5) per slot
0x0017E0C0,BreakerRefresh,function,custom(edi=state),medium,n2_fx,recomputes m_ids via 0x17DF50 for 0x42 cars
0x0017AB50,FxListAdd,function,custom(eax=list edi=v),medium,n2_fx,adds distinct value to a 0x40-entry list at +0x230
0x0017AE50,CFxSlot::NextEntry,function,thiscall(ecx),medium,n2_fx,16-entry ring read
0x0017BB60,CFxSlot::Expire,function,thiscall(ecx),medium,n2_fx,after 2.0s emits a record via 0x17ADD0
0x0017ADD0,CFxSlot::NewRecord,function,custom(ecx preserved; returns eax),low,n2_fx,stand-in only; allocates a 0x10-byte record
0x0017DF50,BreakerId,function,custom(eax=state ecx=car),low,n2_fx,stand-in only; clobbers eax ecx edx

Context pack gaps
- Pack listed crashbreakerwidget.h as relevant but including it breaks the harness build (twod.h D3DDevice_SetPalette conflict).
- Pack gave no struct for 0x739C60 or the fx list/slot objects; I defined them from offsets.
- tu_split has FormatStrUnit's TU (fx_001) range but the pack's "decl" column did not warn that the header (scoremessage.h) matches argument order as written.
