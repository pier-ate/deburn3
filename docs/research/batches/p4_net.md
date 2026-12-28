Report p4_net (Sonnet 5.5): 12 assigned, 8 MATCH (incl. 0xFF550), 4 NONMATCHING, 0 not-compiling.
Progress (tools/progress.py net/): net_014 6/8 -> 9/12; C_vt_003AC6E8 18/19 -> 23/27. 0xFF550 MatrixToQuatAxis also MATCH (1 attempt after fix), not in the table below because the table lists it last: 0x000FF550 | 0xfc | MATCH | 3 | out=EAX, m=ECX; compare m[] elements directly (no cached a,b,c locals) to get comiss-from-memory.
No previously matching function regressed.

va | size | status | attempts | note
0x000FE3A0 | 0x68 | MATCH | 2 | HandleModeStamp(int unused, CNetMsgHeader*, CNetSession*) cdecl; calls g_session+0x1B8 mode object vslot 49 with (unsigned short stamp, ack). The ushort first param of the vcall (slot declared (unsigned short,int)) is what produces `xor edx,edx; mov dx,[ebp+0xc]`.
0x000FE320 | 0x7f | MATCH | 1 | HandleModeValue(CNetMsgHeader*, int unused, CNetSession*) cdecl; vslot 50 with (player->id, value). `int value;` is left uninitialised when flags&1 is clear; the byte at msg+0x10 is written into its low byte only; flags &= ~1.
0x000FE410 | 0xb9 | MATCH | 2 | CNetSession::Func_FE410 (this=EAX): clears clock/lobby state, players' m_gotHello, slot-13 call on the CXNetLink at +0x92A8, 8x CNetPlayer::Func_100440 over the pointer array at +0x307E0, ResetSlots. Ring loop must be `int n=8; do { (*ring)->F(); ring++; } while(--n);`.
0x000FE5F0 | 0xf7 | NONMATCHING | 8 | LeaveOnlineSession(int unused, CNetSession*). All bytes agree except the last branch: original stores +0x91B8=0, +0x30DCC=0, lea ecx, the two g_fe bool stores, THEN loads the vtable; mine hoists the vtable load above the bool stores. Tried: forceinline helper, local lobby ptr at top/mid/end, cast pointer, blk local.
0x00101700 | 0xb2 | MATCH | 2 | SMatPair::operator=(const SMatPair&) (this=dst in EAX, src in ECX, returns this). It is the compiler-generated-style out-of-line copy (11 movaps + 2 byte moves); a free CopyMatPair(dst,src){*dst=*src;} is folded into the implicit operator= as a `jmp`, so the target must be the operator= itself (explicit definition member-wise a=o.a;b=o.b;z[i]=o.z[i];m_b0;m_b1).
0x00102730 | 0x8c | NONMATCHING | 10 | AllPeersReady(CNetPlayer*) __stdcall (ret 4). Logic right. Original keeps p in EBP, count in EAX, local id in ESI, has no re-test of the loop index after the first loop (so `goto found`/return-false shape), result byte in a stack slot ([esp+0x14]) and the count loaded at function entry. Mine allocates p to EBX. Tried: break+retest, goto-found loops, hoisted count, volatile result.
0x000FFC80 | 0x93 | MATCH | 1 | CVehicle::SetVelocity(const CVec4&) (v=EAX, this=ESI). Uses CVec4::Dot inline; the `dir` pointer must be created in the else block only (hoisted lea otherwise). Fields +0xB0 (3 floats), +0xBC m_speed, +0xC0 CVec4 dir accessed by raw offset (header only has m_speed/m_matrix).
0x00100B00 | 0xa9 | NONMATCHING | 10 | SSampleRing::Add(now=EAX, last=EDX; this=ECX): wrapped 16-bit stamp difference pushed into a ring (+0x5E8, count g_sampleRingSize = *0x3EBDB4 = 30), running sum in +0x5E0 (memory accumulate), index +0x5E4. Body matches; only `this` arrives on the stack (ret 4) in mine instead of ECX (member form), or `now` arrives on the stack (free-function forms). Tried member/free, int/ushort params, casts vs &0xffff, early use of this.
0x001042A0 | 0xc4 | NONMATCHING | 8 | PickMaskSlot(char *msg, const uchar *a, const uchar *b, int idx) __stdcall ret 0x10: only two instructions differ (`mov bl,al; and bl,[esi]` orig vs `mov bl,[esi]; and bl,al`). The trailing racer scan (racers[j]+0x1920 == 2) is dead code that the compiler keeps in the original; reproduced as-is.
0x00103860 | 0xeb | MATCH | 4 | ResetBoundsAndMsg(CNetMsgHeader *m) (m=EAX): initialises four CVec4 bounds globals (0x5A38E0/0x5A3910 = -127+margin, 0x5A3940/0x5A3920 = 127-margin; margin CVec4 at 0x40A210 = 0.01 x3), g_420C18 -1 -> 0, then m->Reset(). Store order requires `v.z = v.y = v.x = k` (chained assignment evaluates right-to-left, so this stores x first).
0x00101FA0 | 0xf7 | MATCH | 4 | CNetPlayer::Func_101FA0(unsigned *out) (this=ESI, ret 4): next send stamp. Needs a __forceinline FreeSlotOf(session) (n cached, `i` counter, pointer walk, `return i` / `return -1`) and a __forceinline copy of NetClockSinceBase's exact body; `want = slot; if (slot==5) want = freeIdx;`.

New matching rules
- Chained assignment `a.z = a.y = a.x = k` stores x first; `a.x = a.y = a.z = k` stores z first (address-mapping "inconsistent" error with lanes in descending order = this).
- A free function that is `*dst = *src` of a struct is folded into the implicit operator= (`jmp ext`): when the original has an out-of-line struct copy, define SMatPair::operator= explicitly and let the target BE the operator= (symbol ??4SMatPair@@QAEAAU0@ABU0@@Z).
- Calling a mode-object vslot with an extra-narrow first argument: declare the slot as a member-function pointer typedef taking `unsigned short` to get `xor edx,edx; mov dx,[mem]` (vs movzx). Member-function pointers from the vtable via a union with void* avoid __thiscall (C4234 in this compiler).
- Inlined "first empty slot" helper = `static __forceinline int F(s){ int n=s->m_numPlayers; int i=0; if(0<n){ CNetPlayer **pp=s->m_players; do{ if(*pp==0) return i; i++; pp++; }while(i<n);} return -1; }` gives n in ECX, i in EAX, pointer in EDX.
- Stand-in CStateMachine::SetState arg in EDI: copy the real SetState body (harness/ai/ai_001.statemachine.cpp shape); a trivial stand-in gives arg in EAX.
- variants.py replaces from the FUNCTION line up to the NEXT `// FUNCTION:`: any extern/static helper that sits between two annotated functions is swallowed; put helpers above the annotation line of the function they serve.
- Non-LTCG CRT callee 0x2425D0 (cdecl, one pointer arg): stand-in needs CONV_STACK(p) or the compiler passes it in EAX.

Split corrections
- None needed. Note 0x100440 (CNetPlayer reset, this=ESI) is called from 0xFE410 with the player pointer taken from the array at session+0x307E0 (8 entries): that array is probably a second per-player pointer table; 0x100440 sits in TU C_vt_003AC6E8 (not assigned here, unmatched).

Merge items for header owners (all additive; applied locally)
- include/net/netsession_min.h: CNetPlayer::Func_100440() (0x100440, this=ESI), CNetPlayer::Func_101FA0(unsigned *out) (0x101FA0, this=ESI, ret 4), CNetSession::Func_FE410() (0xFE410, this=EAX). Missing fields (accessed by raw offset in src): CNetSession +0x30D98 float, +0x30DE0/+0x30DE8 int (-1), +0x30DE4 float (-1.0f), +0x30DEC byte, +0x9A54 byte, +0x30DCC byte, +0x91B8 pointer (freed on leave), +0x307E0 CNetPlayer*[8], CBuddyClient embedded at +0x984C, CXNetLink at +0x92A8. CNetPlayer: +0x0C = CNetSession* back pointer, +0x4D79 signed char burst counter, +0x6EA short interval, +0x6EC int last stamp, +0x6F8 CNetMsgHeader flags, +0x5E0..: SSampleRing (avg, idx, int ring[30]).
- include/app/racetask.h: CB3StageLogic V49/V50 are called with two stack args (callee-pop ret 8): V49(unsigned short stamp, int playerId), V50(int playerId, int value). They are declared no-arg there.
- include/vehicle/vehiclesim.h CVehicle lacks m_vel (+0xB0 float[3]) and m_dir (+0xC0 CVec4).
- include/game/racers.h: racers[] pointers deref at +0x1920 for `kind`, but CRacer::kind is declared at 0x850 (the pointers point at the full car object, 0x10D0 ahead of CRacer); src uses raw +0x1920.
- Unnamed callee 0x2425D0 (cdecl, 1 pointer arg; non-LTCG CRT, releases the +0x91B8 block): declared locally as Crt_2425D0 in src/net/net_014.cpp; needs a real name/decl.

Proposed config/symbols.csv rows
0x000FE3A0,HandleModeStamp,func,"cdecl (unused,msg,session)",matched,net/net_014,"relays stamp to session-mode vslot 49"
0x000FE320,HandleModeValue,func,"cdecl (msg,unused,session)",matched,net/net_014,"relays byte value to session-mode vslot 50; clears flag bit 0"
0x000FE410,CNetSession::Func_FE410,func,"this=eax",matched,net/net_014,"clears clock/lobby state, resets 8 players and slots"
0x000FE5F0,LeaveOnlineSession,func,"cdecl (unused,session)",nonmatching,net/net_014,"destroys buddy client, aborts lobby request, three leave modes"
0x00101700,SMatPair::operator=,func,"this=eax src=ecx",matched,net/C_vt_003AC6E8,"0xC0-byte slot copy"
0x00102730,AllPeersReady,func,"stdcall ret 4 (CNetPlayer*)",nonmatching,net/C_vt_003AC6E8,"local + every other player acked state 3"
0x000FFC80,CVehicle::SetVelocity,func,"v=eax this=esi",matched,net/C_vt_003AC6E8,"stores velocity, length, direction"
0x00100B00,SSampleRing::Add,func,"this=ecx now=eax last=edx",nonmatching,net/C_vt_003AC6E8,"wrapped stamp difference ring + average"
0x001042A0,PickMaskSlot,func,"stdcall ret 0x10",nonmatching,net/C_vt_003AC6E8,"encodes first set bit slot into msg+0x2D"
0x00103860,ResetBoundsAndMsg,func,"msg=eax",matched,net/C_vt_003AC6E8,"resets 4 bounds vec4 globals and a message header"
0x00101FA0,CNetPlayer::Func_101FA0,func,"this=esi stack out ret 4",matched,net/C_vt_003AC6E8,"next send stamp"
0x000FF550,MatrixToQuatAxis,func,"out=eax m=ecx",matched,net/C_vt_003AC6E8,"largest-diagonal quaternion axis from 3x3 + NormaliseLength"
0x00100440,CNetPlayer::Func_100440,func,"this=esi",unmatched,net/C_vt_003AC6E8,"resets player record (called from FE410 over session+0x307E0[8])"
0x002425D0,Crt_2425D0,func,"cdecl 1 ptr arg",unmatched,crt,"non-LTCG; releases the block at session+0x91B8"
0x00420C18,g_420C18,data,int,low,net/C_vt_003AC6E8,"-1 -> 0 in 0x103860"
0x003EBDB4,g_sampleRingSize,data,int,medium,net/C_vt_003AC6E8,"30; ring length of SSampleRing"
0x0040A210,g_boundsMargin,data,CVec4,medium,net/C_vt_003AC6E8,"0.01 x3 margin"
0x005A38E0,g_boundsMin0,data,CVec4,low,net/C_vt_003AC6E8,"-127+margin"
0x005A3910,g_boundsMin1,data,CVec4,low,net/C_vt_003AC6E8,"-127+margin"
0x005A3920,g_boundsMax1,data,CVec4,low,net/C_vt_003AC6E8,"127-margin"
0x005A3940,g_boundsMax0,data,CVec4,low,net/C_vt_003AC6E8,"127-margin"
0x005A3760,g_netClockBase,data,int,medium,net/C_vt_003AC6E8,"lobby clock base"

Context pack corrections
- The pack labelled 0xFE410's address "0xfe410" (task says 0xFE410) fine; but the pack's convprobe called the original 0x2425D0 "?" without noting it is a non-LTCG CRT leaf needing an escape stand-in (done by hand).
- Pack listed the first arg at 0xFE3A0/0xFE320 as "stack[+8,+c]/[+4,+c]" without saying which is msg vs session; derived by hand (arg order differs between the two: (unused,msg,session) vs (msg,unused,session)).
- Pack did not list CB3StageLogic slots 49/50 signatures; no existing decl for g_session+0x1B8 vcalls.
- Pack gave `CVehicle` struct from assets/vehicledb.h for 0xFFC80 but the function belongs to vehicle/vehiclesim.h's CVehicle (the task header says so); field +0xB0/+0xC0 missing from both.
- 0x101700 pack hint "movaps CVec4 copies" did not hint it is an implicit/explicit operator= (the harness label came out as ??4SMatPair after the fix).
- Files touched: src/net/net_014.cpp, harness/net/net_014.drv.cpp, src/net/C_vt_003AC6E8.cpp, harness/net/C_vt_003AC6E8.drv.cpp, new harness/net/C_vt_003AC6E8.vec.cpp (includes src/gamemodes/gamemodes_016.cpp for the real NormaliseLength), include/net/netsession_min.h (3 declarations added).
