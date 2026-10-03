p30_cam report
va | size | status | attempts | note
0x0015D090 | 0xDD | MATCH | 2 | CFlowTimer::Start; owner->m_states[10]->Enter(m_context) (the +0x2C8 slot), 64-bit flag clear via 1ui64<<i170 (_allshl)
0x0015D6C0 | 0x63 | MATCH | 4 | CFlowTimer::Elapsed; uninitialised-local default (see rule 1)
0x0015D730 | 0x83 | MATCH | 1 | CFlowTimer::Progress = (clock - f164) / f168 (new member)
0x0015BFF0 | 0x71 | MATCH | 2 | C_vt_003A9514::Init(player, arg) this=EAX player=ECX (needed raw offsets: no CMatrix member, see rule 2)
0x0015C070 | 0xB1 | NONMATCHING | 6 | Begin (slot 2); body shape matches but the game's frame is aligned (and esp,-16; sub esp,8) and it keeps `who` in DL; ours unaligned, uses EBX
0x0015BEF0 | 0x100 | NONMATCHING | 5 | Retarget: game convention this=ESI, slot=EAX, out=ECX (caller-pop); ours gets a stack slot param because the harness copy of CMatrix::GetQuat takes this in ESI

New rules
1. A float-returning switch with no default whose fall-out reads an uninitialised local (`float t; switch(mode){case 0: t=..; break; ...} return t - f;`) reproduces the game's `jne default` layout with the stack slot read ([esp]); `switch` with `return` in each case, or an if-chain, gives the wrong case order. The same shape also fixed the this=ECX (not EAX) convention without any pin (address-taking gave an x87 ST0 return, wrong).
2. A class with virtuals must not hold a CMatrix (16-aligned) member: the compiler moves every field up by 0x10. Keep the bytes as char[0x40] and cast (CMatrix &Mat()).
3. Under #pragma inline_depth(0) (needed to call the CMatrix operator* / GetQuat out of line) even tiny static inlines and CMatrix::operator= are not inlined: use a macro for row copies (a __forceinline helper still became a call) and cast raw offsets inline.
4. A member with all-register args and a custom this has no `ret N`; caller-pop (no ret) with this in ESI also arises for a free/static function (cam, slot, out order tried, same result).

Split corrections: none. (0x15BD10 is a function with a 16-aligned frame, this=EDI, out on stack, ret 4; 0x15C130 slot 4 calls 0x15BEF0.)

Merge items (include/)
- include/race/playerflow.h: added `float Progress();` (0x0015D730) to CFlowTimer. Also +0x180 (i180) is still padding; src uses a cast.
- NEW include/camera/players.h (placeholder class C_vt_003A9514: Init, Retarget (static), Setup decl).
- race_003 driver (harness/race/race_003.drv.cpp) defines stand-ins for CFlowTimer::Start/Elapsed; now that src/camera/C_vt_003AA0C4.cpp has the real ones, link them there instead if ltcgfull complains about duplicates.
- New harness files: harness/camera/C_vt_003AA0C4.drv.cpp, players.drv.cpp, players.app001.cpp (includes src/app/app_001.cpp for CQuatPos::ToMatrix).

symbols.csv rows
0x0015D090,CFlowTimer::Start,function,custom,medium,p30_cam,this+2 on stack ret 0xC; mode=EAX i170=ECX f168=XMM0
0x0015D6C0,CFlowTimer::Elapsed,function,thiscall,medium,p30_cam,this=ECX ret XMM0
0x0015D730,CFlowTimer::Progress,function,thiscall,medium,p30_cam,this=ECX ret XMM0
0x0015BFF0,C_vt_003A9514::Init,function,custom,medium,p30_cam,this=EAX player=ECX arg on stack ret 4
0x0015C070,C_vt_003A9514::Begin,function,thiscall,medium,p30_cam,vtable 0x3A9514 slot 2; calls 0x15BD10
0x0015BEF0,C_vt_003A9514::Retarget,function,custom,medium,p30_cam,this=ESI slot=EAX out=ECX caller-pop

Context pack gaps
- 0x15D090 pack listed this on the stack only implicitly (esp+4); Start's +0x2C8 slot is CPlayerFlow::m_states[10] (not named in the pack).
- Pack did not say that header-inline callees (GetQuat) get a convention in the harness that differs from the game's (this ESI vs EAX); a way to pin the out-of-line copy's convention would unblock 0x15BEF0 and likely 0x15C070.
- 0x15BEF0's "caller 0x15C130" passes its stack arg in ECX; the pack gave no hint that the class is the vt 0x3A9514 object.
