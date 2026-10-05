Batch p255_veh report (4 assigned, 0 MATCH, 4 NONMATCHING, all compile)

va        | size  | status       | attempts | note
0x00108240| 0x291 | NONMATCHING  | 7 | src/vehicle/C_vt_003B1108.cpp Func_108240(box=ECX, out6=EDX, res+in on stack, caller-pop, returns res). Prologue, row loads (xmm4-6, pos xmm3) and dots match. Left: -0.001/-2 and a third constant hoisted into registers (game keeps two), pos spill/dot store schedule.
0x00109270| 0x2eb | NONMATCHING  | 3 | C_vt_003B1108.cpp (bool __stdcall Func_109270(CRumbleSlot*), returns true = mov al,1). Body and store order match; the in-TU Mat3Mul (NONMATCHING, b in ECX, never clobbers XMM7) changes the XMM hoisting and call set-up.
0x0010F370| 0x2fb | NONMATCHING  | 3 | vehicle_005.cpp CPlayerCar::Func_10F370(int) (slot 0 of C_vt_003B1138, non-virtual placeholder + PIN_METHOD). Convention, call set-up and block structure match; compiler hoists the m_210 byte load above the first mode test (game re-reads it 3 times).
0x0011A020| 0x308 | NONMATCHING  | 2 | playercarrumble.cpp CCrashObj::Init, now bool (returns true). Convention (this=EAX, model=EDI, vec=EBX) matches after building the local matrix by row assignment; left: SetCarMatrix arg set-up order, MakeBox real callee in harness takes this on the stack, dead [buf]=-1 store dropped, lea order for the buffer pointers.

TU progress (progress.py filter): C_vt_003B1108 11/24 (unchanged), vehicle_005 6/13 (unchanged), playercarrumble 20/38 (unchanged), surfaces 15/24.

New matching rules
- A local CMatrix copy `CMatrix m = *model;` is a rep movsd (int copy) and drives the callee into the all-stack convention; `m.row[i] = model->row[i]` (movaps) restored this=EAX/model=EDI/vec=EBX (0x11A020).
- Stack-passed hidden return slots: a CVec4-returning free function got the slot in EAX; to get the game's `res` on the stack as the first stack arg, pass `CVec4 *res` + CONV_STACK(res) and return res (0x108240).
- Copy a CVec4 result with memcpy(res,&pos,16) = four int moves from the local (the game's tail), while `*res = pos` gives movaps.
- Rows kept in registers across a body: `const __m128 r0 = row.v` locals (not CVec4 copies, which become int copies).

Split corrections: none.

Merge items (shared headers, additions/pad-to-field edits only)
- include/vehicle/vehiclesim.h: added struct CBoxLimits and `CVec4 *Func_108240(const CBoxLimits*, float*, CVec4*, const CVec4*)` at the end.
- include/vehicle/playercar.h: CPlayerRacer: pad -> pad19A9 + `signed char m_19BC`; CPlayerInput: pad1A23[2] -> m_1A23, m_1A24; pad1A27 -> pad1A27[1] + `int m_1A28`; CCarFields: pad208 -> pad208[6], `bool m_20E`, pad20F, `char m_210` (offsets re-added, checked with offsetof typedefs in vehicle_005.cpp); added `void CPlayerCar::Func_10F370(int)`.
- include/vehicle/surfaces.h: CCrashObj::Init changed from void to bool (stand-in in harness/vehicle/surfaces.drv.cpp updated; Func_114730 in surfaces.cpp ignores the result).
- include/vehicle/collisionhull.h: added `void MakeBox(const struct CHullVec&, const struct CHullVec&)` to its CHull (assets/hull.h has a second, different `struct CHull`; unify these).
- include/vehicle/surfaces.h and collisionhull.h both define `struct CCollisionPair` differently; playercarrumble.cpp works around it with `#define CCollisionPair CCollisionPairSurf` around the surfaces.h include. Please unify.
- Func_109270 return type void -> bool in src C_vt_003B1108.cpp (now defined there), src playercarrumble.cpp decl, and harness/vehicle/playercarrumble.standins.cpp; the C_vt_003B1108 stand-in was removed (defined in src now). Other TUs declaring `void __stdcall Func_109270` (grep) need bool too: only the two above were found.

Files added: harness/vehicle/vehicle_005.slot0.cpp (stand-ins for 0x10F370's callees), harness/vehicle/playercarrumble.crashobj.cpp (driver entry HarnessEntry50, SetCarMatrix stand-in, includes src/assets/assets_002.cpp for MakeBox, defines g_axisNegY, g_64ACE8, g_worldTime, g_breakerRandScale). Drivers extended: C_vt_003B1108.drv.cpp (HarnessEntry4/5), vehicle_005.drv.cpp (PIN_METHOD Func_10F370).

Proposed symbols.csv rows
0x00108240,Func_108240,func,custom(ecx=box;edx=out6;stack res,in;cdecl),medium,p255_veh,box-vs-point push-out; fills 3 (lo;hi) pairs and returns the pushed centre
0x00109270,Func_109270,func,stdcall(ret 4),medium,p255_veh,resets the physical body part of a rumble/crash slot; returns true
0x0010F370,CPlayerCar::Func_10F370,func,thiscall(ret 4),medium,p255_veh,slot 0 of C_vt_003B1138: per-frame input/replay step
0x0011A020,CCrashObj::Init,func,custom(eax=this;edi=model;ebx=vec;stack cue),medium,p255_veh,returns true

Context pack issues
- ctxpack gave `CCrashObj::Init` as the map symbol; tryfn needs the mangled name in the FUNCTION line (?Init@CCrashObj@@QAE_N...).
- Pack did not say that surfaces.h and collisionhull.h clash (CCollisionPair) or that two different `struct CHull` exist.
- 0x108240 was shown without its hidden-return/3rd-arg semantics; the caller 0x1084E0 is not decompiled so it had to be inferred from the push order.
- tryfn.py prints the full diff of every function in the TU (only the status lines were advertised); filter by the address line.
