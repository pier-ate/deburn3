Batch p70_veh report

va | size | status | attempts | note
0x0011A810 | 0x9e | NONMATCHING | 5 | AcquireTuning (__stdcall bank, car). Regalloc: game i=ESI, car reloaded from stack (EDI/EBX), bank=EBP; ours i=ESI, bank=EBX. Register(0x132D10, record=EAX, car=EBX) stand-in never got car into EBX. PIN_FUNC + volatile car got ret 8 / stack params right.
0x001177B0 | 0xbf | NONMATCHING | 4 | CVehicle::InitRacerSlot(void*) ret 4. One store swap: game stores [+0x3A78]=0.0 before [+0x4ACC]=(int)m_217; everything else identical.
0x00108EF0 | 0xa0 | NONMATCHING | 6 | Func_108EF0. Body shape matches (operator*, 0x1084E0, TransformPoint/Direction out of line); only scheduling of the product copy and ECX/EDX loads differs, caused by the 0x1084E0 stand-in keeping c (ECX) on the stack.
0x00107FD0 | 0xac | NONMATCHING | 3 | Func_107FD0 (axis=ESI). Conventions match; game frame 0x10 shares slots between a0/b1/b0/a1 and the MinF/MaxF asm spill temps, ours allocates 0x20.
0x00108F90 | 0xae | MATCH | 2 | Mat3Transpose: three CVec4 copy-constructs (r0,r1,r2) then six lane stores. A CMat3 copy gave rep movsd.
0x0010ED30 | 0xbd | MATCH | 1 | Func_10ED30(CRecordTable*=ECX, CVehicle*=EDX); constant 1/17000.

Counts: 2 matched / 6 attempted / 6 assigned.

New rules
- A struct copy `CMat3 t = *m;` (48 bytes) is rep movsd; per-row `CVec4 r = m->row[i];` gives the int-move copies the game has (0x108F90).
- Under #pragma inline_depth(0), CVec4/CMatrix operator= also go out of line: hand-copy as __m128 (`*(__m128*)p = *(const __m128*)q`). To read a returned temporary through EAX use `&(const CVec4&)(call())` (a macro; a __forceinline helper is NOT inlined under inline_depth(0)).
- `float a0,b1,b0,a1` declaration order set the four out-slots of 0x107FD0 (+0,+4,+8,+C) correctly.
- Stand-in for a callee with EAX=ptr, ECX and EDX int args: ECX as shift count and the EDX arg to a pinned __fastcall sink did not keep ECX in a register when the value was also passed as fastcall first arg; open issue.

Split corrections: none.

Merge items (declarations added; none changed)
- include/vehicle/vehiclesim.h: CVehicle::InitRacerSlot(void*), CVehicle::Func_1049A0(void*) members; free decls AcquireTuning (__stdcall), RegisterTuning, CopyTuning, Func_107E90, Func_107FD0, Func_1084E0, Func_108EF0 appended before #endif.
- include/vehicle/crashprops.h: Func_10ED30 appended before #endif.
- src/vehicle/playercarrumble.cpp uses a local `extern char g_racers[]` (0x73A1D0); no global typed declaration exists (only a comment in game/racers.h). The harness defines `char g_racers[]` in playercarrumble.drv.cpp.
- Stand-ins added: harness/vehicle/playercarrumble.standins.cpp (RegisterTuning, CopyTuning, EntityMgr_ClearBuffers copy, CVehicle::Func_1049A0), harness/vehicle/C_vt_003B1108.standins.cpp (Func_107E90, Func_1084E0).

Proposed symbols.csv rows
0x0011A810,AcquireTuning,function,stdcall,likely,p70_veh,finds or registers the tuning record for a car (bank,car on stack; ret 8)
0x001177B0,CVehicle_InitRacerSlot,function,thiscall,likely,p70_veh,virtual slot 6 of C_vt_003B1160; ret 4
0x00108EF0,Func_108EF0,function,custom,likely,p70_veh,box test on M*A then transforms optional point/dir (eax=A esi=pt edi=dir; 5 stack args)
0x00107FD0,Func_107FD0,function,custom,likely,p70_veh,separating-axis test of two boxes on one axis (esi=axis; 3 stack args)
0x00107E90,Func_107E90,function,custom,likely,p70_veh,projects a box onto an axis (eax=box ecx=axis; 2 stack out ptrs)
0x001084E0,Func_1084E0,function,custom,likely,p70_veh,box-box test (eax,ecx,edx + 3 stack args)
0x00132D10,RegisterTuning,function,custom,likely,p70_veh,CVehicleTuning register from cfg (eax=record ebx=car)
0x00134710,CopyTuning,function,custom,likely,p70_veh,copies tuning values into the car's racer (eax=car ecx=record)
0x0010ED30,Func_10ED30,function,custom,likely,p70_veh,randomly starts a breaking-part target (ecx=record table edx=car)

Context pack errors
- 0x132D10 convprobe listed regs[eax ebx esi edi] and "noreturn?"; the real inputs are only EAX (record) and EBX (car): ESI/EDI are push/pop saves, and it does return.
- 0x108EF0's "ebx(fwd 0x1084e0)" is not a real input (ebx is saved and reused for bl); ECX for 0x1084E0 comes from [ebp+0x10].
- 0x11A810 is listed as having a callee 0x134710 with "keeps EAX" but the caller sets EAX=car/ECX=record: both are inputs.
- --dump did not print the named stand-in (printed the whole diff).
