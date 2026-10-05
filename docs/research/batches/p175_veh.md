Batch p175_veh report

va | size | status | attempts | note
0x00109040 | 0x14a | NONMATCHING | 8 | Mat3Mul. Instruction stream near-identical (named CVec4 products pz,py,px then add(add(px,py),pz)); b loaded into EAX with extra push edi, float temp/result slots 0xC/0x10 vs 8/0xC. Tried: loop, unrolled _mm_load1, shared float t, operator* in one expression, named CVec4 products (best, kept). Old stand-in in harness/vehicle/C_vt_003B1108.standins.cpp removed (real body in src now); harness/traffic stand-in untouched.
0x00114D10 | 0x14c | NONMATCHING | 6 | Func_114D10(CEntityTable *mgr, int index) __stdcall. Layout and instructions identical except game re-reads slot->type (mov al,[edi]) after the racer-index check with movsx eax (ours movsx ecx, keeps AL), so branches 4 bytes shorter. Tried: type local, IsCar() inline, != 1 else order (layout fixed by it), switch (jump table, worse).
0x00106720 | 0x172 | NONMATCHING | 8 | Func_106720 collision impulse (car=EAX, n=ECX, point/vel/e/out on stack, __stdcall ret 0x10). Inertia product matches (locals x,y,z + _mm_load1_ps(&x)); remaining: 1.0 const/e preloaded in other XMM regs, abs temp in its own slot instead of dot slot 0xC, early loads ordered differently. Note 0x108080's fix (copy operands into locals first) not tried here.
0x00110280 | 0x19c | MATCH | 4 | Func_110280(CVehicleBank *) __stdcall, bank reset (CB3World::Construct caller)
0x00108080 | 0x1b1 | MATCH | 3 | Func_108080(const COrientedBox*, const CVec4 *p) returns CVec4: box far-corner vertex

Counts: matched 2 / attempted 5 / assigned 5. TU progress: C_vt_003B1108 11/21 (was 10/18), surfaces 15/19 (was 14/17+... no regressions).

New matching rules
- Copy the box/matrix operand rows into named CVec4 locals (`a0.v = box->m_axis[0].v;` ...) before computing dots: the game loads all vectors up front; using them from memory in place gave different XMM allocation (0x108080).
- Per-element IV base: in a strided loop where the callee takes the element pointer in ESI and the body stores a field, write `CVehicle *v = (CVehicle*)&arr[i]; Func(v); ((char*)v)[0x215] = 4;` so the IV is the element base (esi) not the field address (0x110280 third group).
- Inlined ResetNetState-like body in loops A/B vs out-of-line call in the first loop: hand-write the inlined copies; the stand-in for the out-of-line callee must clobber (g_clob) after using `this` once, or the caller keeps the pointer in EAX/ECX instead of ESI/EDI.
- Countdown loop `for (int n = 6; n; n--)` with `int *cull = &g[1][0]; tuning` pointers declared cull-first and `cull[-6]` stores reproduces `dec edx` + pointer IVs (0x110280 tail).
- Stand-ins that are textually similar get ICF-folded ("addresses map inconsistently"): give Func_122500 / ResetRumbleSlot different globals.
- 0x114D10: reversing the else-if so `else if (type != 1) reset; else {...}` puts the plain reset on the fall-through (matches layout).

Split corrections: none.

Merge items (headers)
- none (no shared header changed). New local-to-src types: CImpulseBody, COrientedBox (C_vt_003B1108.cpp), CRaceHost/CSessionHostView/CSlotCarState/CVehicleBank (surfaces.cpp) are src-private views; promote to include/vehicle if other TUs need them.
- src/vehicle/surfaces.cpp now includes <string.h>/<stddef.h> (conditionally) and vehicle/netsnapshot.h (g_session).
- harness changes: surfaces.drv.cpp gained definitions g_session, g_vehicleTuning[6], g_cullTotals, g_netStampLead8, g_netClockFlag and stand-ins SetCarMatrix, CVehicle::ResetNetState, Func_122500, ResetRumbleSlot, Func_1068A0, CVehicleTuning::SetDefaults; C_vt_003B1108.drv.cpp calls Func_106720, Func_108080; the Mat3Mul stand-in was removed from C_vt_003B1108.standins.cpp.

Proposed config/symbols.csv rows
0x00109040,Mat3Mul,function,stdcall,likely,p175_veh,CMat3 return slot EAX a=EDX b stack ret 4; NONMATCHING
0x00114D10,Func_114D10,function,stdcall,likely,p175_veh,(CEntityTable*mgr,int racerIndex) release/reset cars of a racer via session host vcalls 19/20/33
0x00106720,Func_106720,function,stdcall,likely,p175_veh,collision impulse along n: car=EAX n=ECX; point vel e out on stack ret 0x10
0x00110280,Func_110280,function,stdcall,likely,p175_veh,resets the vehicle bank (primary cars, groups A/B, extras, rumble slots, tuning defaults) ret 4
0x00108080,Func_108080,function,,likely,p175_veh,oriented box far-corner vertex: box=ECX p on stack return slot EAX
0x00479530,g_cullTotals,data,,likely,p175_veh,int[2][6] zeroed with the tuning defaults at 0x110403 (also named in src/debug/entitymgr.cpp)

Pack gaps
- The pack's convention line for 0x108080 said "ret (caller-pop)" but did not say hidden return slot in EAX is a CVec4 return; had to infer from caller (lea eax result).
- tryfn prints each function's diff BEFORE its header line (header follows the lines); easy to misread.
- Pack lacked the fact that ResetNetState 0x117730 duplicates the inlined group-A loop body (found by reading src/vehicle/playercarrumble.cpp).
- g_cullTotals at 0x479530/0x479548 was not in the pack's globals (found by grep of src/debug/entitymgr.cpp).
