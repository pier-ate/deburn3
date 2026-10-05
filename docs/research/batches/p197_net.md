Batch p197_net  (TU src/net/C_vt_003AC6E8.cpp, harness/net/C_vt_003AC6E8.*)
TU progress.py C_vt_003AC6E8: 29/36 before -> 31/40 after (no regressions; +2 MATCH, +2 NONMATCHING).

va | size | status | attempts | note
0x00102fd0 | 0x17b | MATCH | 5 | BuildRotationBytes(a,b,c,out): SinCosVec2 stand-in must be a real leaf (Sin/Cos body, no PIN_FUNC) to get hidden slot in EAX + stack floats; single-angle sin/cos is SinCosVec (0x48680) expanded in place (static __forceinline copy); `CVec4 v; v = SinCosVec2(..)` gives the movaps copy through EAX
0x00101e10 | 0x181 | MATCH | 8 | bool __stdcall Func_101E10(CNetPlayer*) send-rate gate. Needed: cap = IsShowingReplay()?0x18:8 computed before the player count; `CFlowCar *car = g_flowCars[i]` read BEFORE the free-slot inline loop; `int numCars = g_numFlowCars` copy local (puts the bound in EBP, session spilled); `float perCar = ...; ceil(60.0f/perCar)` (local gives fld 60/fdiv st(1)); `unsigned short diff` + `(int)diff < minGap` (movzx form); clock test `(unsigned short)clk == 0xffff` (cmp dx,0xffff not -1)
0x00101c90 | 0x17b | NONMATCHING | 8 | CNetPlayer::Func_101C90() this=EAX. Only 2 diffs left: extra `movzx eax,ax` before Func_100BB0(now) (original passes raw AX; ushort param flips 100BB0's id/this regs) and `old` (+0x5dc) loaded to ECX instead of EAX + `mov cx,ax` for IsStampNewer
0x00101120 | 0x16a (batch said 0x184) | NONMATCHING | 3 | CNetPlayer::Func_101120(const SCarPoseMsg *msg) this=ESI msg=EDI. and-esp frame reproduced by a dead CVec4 local; remaining: original frame 0x3c vs ours 0x2c, original zero-in-EBX (stores 1 as imm, cmp [esi+0x6f4],ebx) vs ours one-in-EBX, case-2 flag test via AL. Jump table 0x10128C: cases 0,3,4,5 -> 0x10120A, 2 -> 0x10122B, 1/>5 -> exit
(0x102FD0 was already named BuildRotationBytes; declaration in src replaced by the definition)

New rules
- Stand-in for a callee that returns a CVec4 via hidden EAX slot with float args on the stack (SinCosVec2 0x486E0): do NOT pin it and do NOT call anything in it; write the real leaf (`r.x=Sin(a)..`). Any g_fp() call keeps the slot pointer live in ESI and pushes floats in regs.
- Stand-in for thiscall `id=EAX, this=ECX` (Func_101790): first statement `g_escape = e;` (register store, not `g_sink += e` which is a memory-operand first use -> stack), second `g_sink = 1 << (int)this;` (ECX shift count).
- A byte-ushort result passed on as `int` without movzx (0x101C90 -> 0x100BB0) is unsolved; the callee 0x1010F0 returns `mov ax,cx` (upper bits garbage).
- Hoisting `int n = g_numFlowCars;` before a loop that contains an inline helper moves the bound to EBP and spills the hoisted session pointer (R3b-style copy local fixing register homes; 0x101E10).

Split corrections
- 0x101120: function ends at 0x10128A (0x16A bytes), not 0x184; jump table 0x10128C..0x1012A3 follows (table, not code).

Merge items (include/net/netsession_min.h, additions only)
- CNetPlayer: void Func_101C90(); void Func_101120(const struct SCarPoseMsg *msg); void Func_100950(); void Func_101790(struct SRingEntry *e);
- New src-side types (src/net/C_vt_003AC6E8.cpp): SNetRaceRec (race record view at CNetPlayer+0x6F0: 0x1171,0x1172,0x11EE,0x16C4,0x179C,0x18F8,0x19C0 CMatrix,0x1A00/0x1A10 CVec4,0x1A20 SNetCarInput,0x1A94/5), SPoseTail, CPoseMatrixFull::UnpackFull (0x103FB0).
- src now #includes game/raceobj.h, race/flowrecord.h, app/racetask.h, <math.h>; declares extern float g_netAngleScale (0x5A3964, no owner/definition in src; defined only in the harness driver -> ltcgfull needs a definition; datadefs.py should assign it) and SeqDiff (net_009.cpp).
- harness additions: harness/net/C_vt_003AC6E8.ftol2.nogl.cpp (copy of harness/ai/ai_016.ftol2.nogl.cpp), stand-ins in harness/net/C_vt_003AC6E8.drv.cpp (SinCosVec2, SeqDiff real body, ceil, IsShowingReplay, g_race, g_flowCars/g_numFlowCars, g_session, Func_100950/101790/1019B0, UnpackFull, DealWithShuntsAndSlams). The old BuildRotationBytes stand-in was removed from the driver.

symbols.csv rows (not already present, to my knowledge)
0x00101C90,CNetPlayer::Func_101C90,func,custom(this=EAX),medium,p197_net,per-tick receive step: ring feed + 180-tick silence watchdog on race record
0x00101E10,Func_101E10,func,stdcall,high,p197_net,send-rate gate (bandwidth 10240 / players, 76 overhead) called from CNetPlayer::Func_1020A0
0x00101120,CNetPlayer::Func_101120,func,custom(this=ESI;msg=EDI),medium,p197_net,applies decoded car message to race record; switch on session mode ReplayType (slot 37)
0x00102FD0,BuildRotationBytes,func,custom(a=AL;b=CL;c=stack;out=ESI),high,p197_net,3 angle bytes -> rotation rows
0x005A3964,g_netAngleScale,data,float,medium,p197_net,radians per angle byte (set at run time)
0x00100950,CNetPlayer::Func_100950,func,custom(this=ESI),low,p197_net,called first by 0x101C90; not decompiled
0x00101790,CNetPlayer::Func_101790,func,custom(e=EAX;this=ECX),low,p197_net,applies a ring entry; calls 0x101120 with EDI=entry; not decompiled
0x001019B0,Func_1019B0,func,stdcall,low,p197_net,called by 0x101C90 with the player; not decompiled
0x00103FB0,CPoseMatrixFull::UnpackFull,func,custom(this=EAX;msg=EDI;5 stack),medium,p197_net,full car-message unpack: matrix, two CVec4, input block, tail, extra; ret 0x14

Context-pack gaps
- ctxpack said 0x101120 is 0x184 bytes; disasm ends 0x10128A (table follows).
- Callee 0x101790 "stand-in harness/vehicle/crashprops.drv.cpp:88" is a false match (by address-less name).
- ctxpack showed no struct for CNetPlayer+0x6F0 (m_race is an undefined CNetRaceState) and none for the 0x1A20 block; had to infer from the disassembly.
- The EDI arg of 0x101120 (forwarded to 0x103FB0) is listed only as "edi(fwd 0x103fb0)"; the pack didn't say it is the ring entry/message pointer from caller 0x101790.
