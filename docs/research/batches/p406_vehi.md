p406_vehi report. surfaces TU: 15/29 before and after (no regression; 0x112170 stays MATCH).

va | size | status | attempts | note
0x00114F30 | 0x1ff | NONMATCHING | 6 | CSlotContact::Func_114F30 (this=EAX, two CONV_STACK params, ret 8). Everything matches except the stack slots of the float locals: game dot=esp+0x1c, len=0x18 (t copy shares dot's slot), ours dot/t=0x14. Tried per-block locals, top-level locals in both orders, &dot with no t, t at top. Good permuter candidate.
0x00111CD0 | 0x494 | NONMATCHING (body under #if 0) | 4 | CSlotContact::Func_111CD0. Full body written (kind classification, handler dispatch, debris spawn for both cars, breaker call, Func_10E690). Enabling it regresses CCarView::Func_112170 (EBX player param lost: R11 from the CVec4 dir local), so it is disabled. Also the game keeps sa/sb in EDI/EBX and the type bytes in DL/CL; ours caches types in BL and spills sa. Stand-ins and entry saved in build/agent_p406_vehi/surfaces.p406.cpp.disabled and surfaces.p406.entry.txt (re-add both to harness/vehicle/ to retry).
0x00110AF0 | 0x631 | not-attempted | 0 | budget (large; qsort of CompareFloatsDescending, jump table). Note the pack says 0x644 bytes, the disassembly ends at 0x111121.
0x00112E70 | 0x76d | not-attempted | 0 | budget (large aligned frame, x87 fabs, 15 callees)

New matching rules
- Under inline_depth(0) a __forceinline helper is NOT inlined (a header inline written as a helper stays a call); to get "this one inlined, others out of line" (0x114F30: Dot and a scaled subtraction inlined, Length/Normalise/operator-/*=/IsNearZero called) write the intrinsics out in the body.
- Unary CVec4::operator- is the out-of-line 0x11570 (eax=result slot, this pushed): `d = -v`, not a subtraction (0x114F30: `d.v = (-car->m_vel).v`).
- Adding a second caller of a matched callee that passes a stack CVec4-holding frame can regress it through R11 (0x111CD0 vs 0x112170/BreakerHit).
- A stand-in whose ESI param must stay ESI needs two or more load/store uses after the opaque call and no arithmetic on it (Func_10E690 stand-in: convprobe SAME).

Split corrections: none.

Merge items (shared headers, additions only)
- include/vehicle/surfaces.h: CSlotContact::Func_114F30(CVec4*,CVec4*) and Func_111CD0(void*) member declarations; Func_1121F0(CSlotContact*) __stdcall declaration.
- include/fx/fxtypes.h: CBreakerState::Func_17DD20(char *car, float a, float b, char *other).
- src/vehicle/surfaces.cpp now includes physics/carphyscallees.h and game/raceobj.h.
- harness/vehicle/surfaces.drv.cpp: HarnessEntry30 (0x114F30 call).

Proposed symbols.csv rows
0x00114F30,CSlotContact::BounceContactVelocities,function,member-eax-stack8,medium,p406_vehi,bounces each car's contact velocity off its surface normal (+0x170); callers 0x113960
0x00111CD0,CSlotContact::ResolvePair,function,member-eax-stack4,medium,p406_vehi,classifies a slot pair, calls the pair handler then spawns debris/breaker effects

Pack gaps: 0x111CD0's callees 0x12FA40 (SpawnDebrisPiece, declared only in physics_001.cpp), 0x17DD20, 0x112E70 and 0x1121F0 had no stand-in in the surfaces harness; the pack listed 0x112E70's stand-in as surfaces.drv.cpp:249, which is actually SegmentSegmentDistance. harness.py --only does not filter the printed diff blocks (tryfn.py output is the full TU).
