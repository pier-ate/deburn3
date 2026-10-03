Report p1_trf (traffic TUs 380 traffic_001 and 382 C_vt_003B1188)

va | size | status | attempts | note
0x00125380 | 0x38 | MATCH | 3 | CCarView::Func_125380(int flags /*ECX*/, float b, int unused) this=EAX; the FIRST stack arg is forwarded to 0x125100, the second is dead (CONV_STACK(unused) keeps ret 8); `flags & 0x80` gives jns
0x001213c0 | 0x3d | MATCH | 2 | ResetForces(CCarView*) car=EDX; tail-calls 0x104840; the callee stand-in must NOT be pinned (memset(p,0,0x60) in the stand-in puts car in EDX and avoids the xor ecx,ecx dummy)
0x00121bc0 | 0x40 | MATCH | 4 | CMatrix MakeMatrix(fwd, pos, up): hidden slot on the stack, up=ECX forwarded; CONV_STACK_ASM(fwd) forces fwd to the stack. Callee 0x11A720 stand-in = LookAt(CMatrix *out (stack), fwd=EAX, up=ECX)
0x00122090 | 0x52 | MATCH | 1 | CBodyView::AddTorqueAt(point=EDX, force on stack) this=EAX: Vec4Sub, Vec4Cross, Vec4Add
0x00125ac0 | 0x63 | MATCH | 1 | CCarView::Func_125AC0 this=EDI
0x00121b50 | 0x68 | NONMATCHING | 8 | gearbox select; x in XMM2 reproduced by two dummy leading float params (a,b,x,y); this lands in EDX not ECX, y loaded to a register before divss (orig: divss xmm2,[esp+4]), loop rotation
0x00120ec0 | 0x6c | MATCH | 4 | CopySnapshot(const CCarSnapshot *src, CCarSnapshot *dst): src declared FIRST gets ECX, dst EAX; memcpy for the trailing 9 dwords gives rep movsd
0x00125a50 | 0x70 | MATCH | 2 | DetachPart (carparts.h decl) uses CarDamage()->m_partState; stand-in Func_14FC30 needs `g_s = (int)this << type` (this=EAX, type=ECX)
0x00120800 | 0x7d | NONMATCHING | 8 | frame (ebp, and esp,-16, sub 0x2c) reproduced with a CVec4 `down` local + temporary CVec3 argument; the 12-byte temporary lands at esp+0xc instead of esp+0x28
0x00125cf0 | 0x80 | NONMATCHING | 8+ | body shape right; orig widens the two byte fields with `xor eax,eax; mov al,[x]; and eax,0xff; jl`, we emit movzx + test (about 36 differing lines)
0x00121c00 | 0x8b | NONMATCHING | 8 | MakeBasis: orig has the hidden return slot in EBX, ours on the stack; cross products had to be open-coded (macro) under #pragma inline_depth(0) so only Normalise stays out of line
0x00121400 | 0x9e | MATCH | 1 | CCarView::ReleaseTowed this=EAX: `CVec4 v = m_vel; v *= f; SetVelocity(v)`
Totals: 8 MATCH / 12 attempted / 12 assigned. progress.py traffic: C_vt_003B1188 5/7 (includes the already-listed targets), traffic_001 3/5; traffic_003/004/005 and world/trafficmodels unchanged (2/2, 2/4, 0/3, 18/25).

New matching rules
- Float param in XMM2 (0x121B50): add two dummy leading float params (a, b, x, y); the dead ones are dropped and x takes XMM2.
- By-value matrix return with the slot on the stack and a register arg forwarded: stand-in callee takes (CMatrix *out) with CONV_STACK(out); use `out` several times after opaque calls so it lands in EBX; the stand-in's register for each param follows first-use order, but only if `out` does not claim EAX (a single `*out = r` takes EAX).
- Forwarded stack arg is the first one, the dead one is last: pin the dead one with CONV_STACK (0x125380).
- A dead CVec4 local in HarnessEntry does NOT propagate `and esp,-16` to a callee; a CVec4 local (or a CVec4 + temporary pair) inside the function itself does (0x120800). A callee stand-in holding an aligned local does not align its caller either.
- Unpinned stand-in with `memset(p,0,0x60)` reproduces `rep stosd` and the EDX car convention without PIN_FUNC (0x104840); the pinned fastcall form made the caller emit `xor ecx,ecx`.
- `#pragma inline_depth(0)` stops ALL inlining including __forceinline statics; open-code header helpers as macros/intrinsics there.

Split corrections: none.

Merge items (headers; additions only)
- NEW include/traffic/carview.h (created by this batch): CCarView (provisional car view overlapping CPlayerCar/CVehicle/CCarEntity), CBodyView, CCarSnapshot, CGearbox, CWheelFlags, CCarDamageView, CVec3, decls (ResetForces, CopySnapshot, MakeMatrix, MakeBasis, LookAt(CMatrix*,fwd,up), CarMgrFind, CarMgrCall, Func_104840 redecl). It re-declares `class CPlayerCar;`, `Func_104840(int, CPlayerCar*)` (same mangling as vehicle/playercar.h) and `extern CCarMgr g_carMgr`; it must not be combined with hud/racestate.h (racestate.h defines `struct CPlayerCar`, playercar.h defines `class CPlayerCar`: two conflicting definitions of one name, a merge item for the vehicle header owners).
- include/gamemodes/carparts.h already declares DetachPart (0x125A50); it is now defined in src/traffic/C_vt_003B1188.cpp.
- 0x11A720 is declared in carview.h as `void LookAt(CMatrix *out, const CVec4 &fwd, const CVec4 &up)` (out on the stack, fwd=EAX, up=ECX, caller-pop).
- Definitions still needed in other TUs for an LTCG full link: CCarView::Func_106F20 (0x106F20, this=EAX), CarMgrFind (0x111340 stdcall, returns car), CarMgrCall (0x115130 stdcall), CCarView::Func_1270D0 (0x1270D0, this=ESI, a=EAX, 2 stack, ret 8, takes `const CVec3 &`), CCarView::Func_1253C0 (0x1253C0, this=ESI, 1 stack, ret 4; lies in the C_vt_003B1188 range, not yet decompiled), LookAt.

Proposed config/symbols.csv rows
0x00120800,CCarView::Func_120800,function,thiscall,low,p1_trf,virtual slot 8 of C_vt_003B1138/C_vt_003B1240; calls 1270D0 then 1253C0 then CarMgrCall; NONMATCHING
0x001213C0,ResetForces,function,custom(edx),medium,p1_trf,zeroes the five force accumulators +0xF0..+0x13F then tail-calls 0x104840
0x00121400,CCarView::ReleaseTowed,function,custom(eax),medium,p1_trf,drops the towed-car link at +0x2424 and bleeds speed
0x00121B50,CGearbox::Select,function,custom(ecx;xmm2;stack),low,p1_trf,picks the gear ratio value into +0x54; NONMATCHING
0x00120EC0,CopySnapshot,function,custom(eax=dst;ecx=src),medium,p1_trf,copies the 0x80-byte block at car+0x1360
0x00121BC0,MakeMatrix,function,cdecl+ecx,medium,p1_trf,CMatrix from LookAt(0x11A720) plus a position row
0x00121C00,MakeBasis,function,custom(eax;ecx;ebx slot),low,p1_trf,right/up/forward basis from two vectors; NONMATCHING
0x00122090,CBodyView::AddTorqueAt,function,custom(eax;edx;stack),medium,p1_trf,torque of a force at a point added to +0x80
0x00125380,CCarView::Func_125380,function,custom(eax;ecx;stack),medium,p1_trf,picks a matrix row pointer from flags and calls 0x125100
0x00125A50,DetachPart,function,custom(esi;stack),medium,p1_trf,part state 2 -> 3 then looks the part's car up (0x111340) and plays a sound
0x00125AC0,CCarView::Func_125AC0,function,custom(edi),medium,p1_trf,one-shot loop over the pending parts at damage+0x1024
0x00125CF0,CCarView::Func_125CF0,function,custom(esi;stack),low,p1_trf,true if the car or one of its wheels is within limit 0x20; NONMATCHING
0x0011A720,LookAt,function,custom(eax;ecx;stack out),medium,p1_trf,builds a matrix from forward/up into the stack-passed out pointer; not yet decompiled
0x00111340,CarMgrFind,function,stdcall,medium,p1_trf,g_carMgr lookup (mgr; car; index; flag) returns the other car
0x00115130,CarMgrCall,function,stdcall,low,p1_trf,g_carMgr call (mgr; car; 0; arg)
0x00106F20,CCarView::Func_106F20,function,custom(eax),low,p1_trf,called on the car CarMgrFind returned
0x001270D0,CCarView::Func_1270D0,function,custom(esi;eax;stack),low,p1_trf,a=EAX dir dist; physics_001 TU; this=ESI; ret 8
0x001253C0,CCarView::Func_1253C0,function,custom(esi;stack),low,p1_trf,ret 4; inside the C_vt_003B1188 range

Context pack gaps
- hud/racestate.h and vehicle/playercar.h define conflicting CPlayerCar types, so the natural includes (g_carMgr from racestate.h, Func_104840 from playercar.h) cannot be combined; the pack should flag this.
- tools/variants.py needs the tu as `traffic/traffic_001` (path under src/), and a variant block cannot start with a static helper.
- For 0x120800 the pack hint "aligned frame" gives no recipe when the only 16-aligned object is a local used as a call argument.
- 0x121B50's XMM2 parameter was unexplained by the pack; the dummy-float-params trick is now in the rules.
