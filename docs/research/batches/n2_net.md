Report n2_net: 12/12 MATCH (harness evidence only), 12 attempted, 12 assigned.

va | size | status | attempts | note
0x000FFC50 | 0x21 | MATCH | 2 | returns SRec16 by value from a member at +0xD0 (hidden slot EAX, this ECX); a free fn(out, obj) copy did not match
0x001010F0 | 0x23 | MATCH | 2 | ushort; `if ((short)now==-1) now=0; ... if (d==0xffff) return 0; return d;` (not the "d = 0" form)
0x000FE5C0 | 0x24 | MATCH | 4 | `for (int n = m_numPlayers, i = 0; i < n; i++)` with m_players[i]; pointer-walk forms gave this=EAX or wrong add order
0x00102B50 | 0x24 | MATCH | 1 | plain fn, stack param, no direct callers (address-taken in driver)
0x00103F50 | 0x28 | MATCH | 3 | `void __fastcall PushRec(c, d, CNetRecQueue *q, int a, int b)`: c=ECX, d=EDX, q custom ESI, a/b CONV_STACK; callee 0x103150 stand-in needs CONV_STACK on every stack param
0x000FFD20 | 0x2b | MATCH | 2 | bool(obj, ushort); `if (mine > stamp) return true; return false;` gives seta (plain `return mine>stamp` gives sbb/neg)
0x00103F80 | 0x2b | MATCH | 1 | PostMsg08(CNetMsgHeader*) same shape as CNetMsgCarEvent::Post
0x00102C70 | 0x2f | MATCH | 1 | PostMsg0A, reliable=1
0x00104370 | 0x3f | MATCH | 1 | PostSnapshotMsg(m, snap): memcpy 0x60 to +0x10 then header post (type 0x12)
0x000FE4D0 | 0x44 | MATCH | 2 | CNetSession::Func_FE4D0(bool full), this=EAX; needs stand-in 0x1B8750 with `g_sink=(int)this` BEFORE g_fp()
0x00102470 | 0x46 | MATCH | 3 | virtual slot 1 of a local class CNetPlayerVt; real net_021 included as callee; 0x1B7380 stand-in needs a loop so `this` takes EDI
0x001027C0 | 0x47 | MATCH | 2 | CNetPlayer::Func_1027C0 (ECX); `if (*cnt <= 0) {zeros; return;} (*cnt)--;`

TU results: src/net/C_vt_003AC6E8.cpp 10/10 (new), src/net/net_014.cpp 6/8 (was 4/6; the 2 NONMATCHING are pre-existing). Run the C_vt TU with the extra stand-in file on the command line:
  python tools/harness.py src/net/C_vt_003AC6E8.cpp harness/net/C_vt_003AC6E8.drv.cpp harness/net/C_vt_003AC6E8.comms.cpp --flags "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL" --show
(progress.py links harness/net/C_vt_003AC6E8.*.cpp automatically.)

New matching rules
- A struct returned by value from a member function = this ECX, hidden result slot EAX (and the callee leaves EAX alone): reproduces `mov edx,eax; copy ecx->edx`.
- A free function taking (reg ECX, reg EDX, custom-reg `this`, stack...) = __fastcall free function with `this` as a 3rd parameter used before and after a call (arrives in ESI, ret N covers only the stack params).
- `return a > b` in a bool function can emit sbb/neg; `if (a > b) return true; return false;` emits cmp/seta.
- `for (int n = m_count, i = 0; i < n; i++) if (arr[i]) ...` keeps this in ECX and test/jle before `add ecx,8` (unlike pointer-walk loops).

Split corrections: none.

Merge items (header owner: include/net/netsession_min.h, only additions)
- CNetSession: Func_FE4D0(bool) 0x0FE4D0, Func_FE5C0() 0x0FE5C0, Func_1B8750() 0x1B8750.
- CNetPlayer: Func_1027C0() 0x1027C0, Func_1B7380() 0x1B7380.
- Local-only in src/net/C_vt_003AC6E8.cpp: g_netClockBase (0x5A3760, a dword; onlinefe.h calls it g_fe_5A375A+0x6 bool), g_fe_5A375A extern bool.
- Placeholder structs SRec16/SObjD0/CNetRecQueue/CNetPlayerVt are local to the .cpp.

Proposed symbols.csv rows
0x000FFC50,GetRecD0,function,thiscall-custom(this=ECX;ret slot=EAX),medium,n2_net,returns 16 bytes at obj+0xD0
0x000FFD20,IsStampNewer,function,custom(eax=obj;cx=stamp),medium,n2_net,wrapped 16-bit stamp compare vs obj+0x26
0x001010F0,NetClockSinceBase,function,custom(none),medium,n2_net,g_netClock - 0x5A3760 as 16-bit
0x00102B50,ClearPlayerFlag4B0,function,cdecl,medium,n2_net,no direct callers
0x00103F50,PushRec,function,fastcall-custom(ecx;edx;esi=queue;stack a b;ret8),medium,n2_net,append 0x16-byte record to queue
0x00103F80,PostMsg08,function,custom(eax=msg),high,n2_net,
0x00102C70,PostMsg0A,function,custom(eax=msg),high,n2_net,
0x00104370,PostSnapshotMsg,function,custom(eax=msg;edx=snapshot),high,n2_net,
0x000FE4D0,CNetSession::Func_FE4D0,function,custom(this=EAX;stack bool;ret4),medium,n2_net,drop all players
0x000FE5C0,CNetSession::Func_FE5C0,function,thiscall,medium,n2_net,set player byte +0x4D79=3
0x001027C0,CNetPlayer::Func_1027C0,function,thiscall,medium,n2_net,clears two 6-byte tables at +0x4D8D/+0x4D93
0x00102470,CNetPlayerVt::Reset,function,thiscall(virtual slot 1),high,n2_net,vtable 0x3AC6E8

Context pack gaps
- 0x103f50: pack listed `ret 0x8` + regs[ecx edx esi] but not that a __fastcall free function is the fitting declaration.
- 0x102470 callee 0x1b7380: convprobe says regs[edx edi] only; EDI=this had to be found by trial (needs a loop in the stand-in).
- A real-callee stand-in file (harness/net/<tu>.comms.cpp) must be passed on the harness command line; the pack's `run:` line did not list it (it does not exist when the pack is generated).
- netsession_min.h CNetSession drags in CLobbyClient vtable stubs; drivers must not define g_netSession unless they include lobby_vstubs.h.
