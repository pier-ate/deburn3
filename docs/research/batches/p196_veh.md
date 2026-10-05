Batch p196_veh report (5 assigned: 1 MATCH, 3 NONMATCHING, 1 not-attempted)

va | size | status | attempts | note
0x00114730 | 0x1d5 | NONMATCHING | 5 | Func_114730 (crash-effect slot allocator). Body shape and the 64-bit free-bit loop are alike (0x1DD vs 0x1D5 bytes) but our convention comes out world=EDX, slot on the stack; the game has world=EAX, slot=ESI. The stand-in for 0x11A020 (this=EAX, model=EDI, vec=EBX, cue on stack, ret 4, `and esp` frame) could not get EBX direct: with an aligned/CVec4 stand-in EBX is re-homed on the stack, without it the third callee-saved goes ESI/EDI only.
0x00104a90 | 0x1dd | NONMATCHING | 4 | CPlayerCar::Func_104A90(int) (virtual slot 0). Structure and every call match (inline_depth(0) region; IsNearZero/Normalise/operator=/operator*= out of line). Only: g_worldTime load placed after the first addss (game: right after the 0x1204C0 call), and our `Func_104840(0, this)` loads an unused ECX argument the game does not pass.
0x00119a10 | 0x1eb | MATCH | 2 | CCarStateBlock::operator= (new include/vehicle/carstate.h); implicit member-wise assignment written out; a wrapper `*dst = *src` got ICF-folded into a jmp to the compiler-generated operator=, so the explicit operator= is the annotated function.
0x00105150 | 0x1ed | NONMATCHING | 3 | CPlayerCar::Func_105150. Only XMM numbering: game keeps clamp's -1.0 in XMM3, zero/time in XMM2; ours -1.0 in XMM2, zero/time in XMM3. Branches/constants/stores identical. Permuter candidate. Replaced the stand-in in harness/vehicle/vehicle_001.standins.cpp with the real body; 0x104D30 still MATCHes.
0x00114f30 | 0x1ff | not-attempted | 0 | budget; contact-velocity correction (this=EAX pair, two CVec4* on stack, ret 8, aligned frame; calls out-of-line IsNearZero 0x3B060, Length 0x13C10, Normalise 0x11640, operator- 0x11570, operator*= 0x115C0). Needs inline_depth(0) region like 0x104A90.

Progress (tools/progress.py filter): surfaces 15/20 (was 15/19), vehicle_001 7/15 (was 7/13), playercarrumble 20/30 (was 19/29). No regressions.
Counts: matched 1 / attempted 4 / assigned 5.

New rules / observations
- A free-function wrapper around a class's implicit (member-wise) operator= is folded by ICF into `jmp <compiler operator=>`; the out-of-line copy at the original address IS the implicit operator=: define it explicitly (member-wise statements) and annotate with ??4Class@@QAEAAU0@ABU0@@Z. A struct holding CVec4 members (user-written CVec4::operator=) is copied member-wise (mov for scalars, movaps for vectors) not rep movsd.
- Under #pragma inline_depth(0) the CVec4(__m128) constructor is also out of line: use `CVec4 v; v.v = src.v;` to get the plain movaps the game has, and `v.v = _mm_add_ps(v.v, d.v)` for inline adds; CVec4 operator= / *= / Normalise / IsNearZero then stay calls. No stand-ins are needed for header inlines called out of line (the COMDAT copies come from the src TU itself).
- `for (k = 0; k < 16; k++)` over 0x780-stride records unrolled x4/x5 and changed the convention of its function; `do { } while (k < 16)` stays rolled (0x114730).

Split corrections: none.

Merge items (header additions only)
- include/vehicle/surfaces.h: appended struct CCrashObj (virtual v0/Release + Init decl, 0x780 bytes), CCrashSlot6, CCrashWorld, `extern int g_crashCueCount` (0x737680), `extern unsigned g_crashCues[]` (0x737690).
- include/vehicle/playercar.h: CPlayerCar::Func_104A90(int), Func_105BD0(), Func_11BE50(int) declared before Func_104CA0.
- NEW include/vehicle/carstate.h (CCarStateBlock, 0x190 bytes, operator=).
- src/vehicle/vehicle_001.cpp now includes audio/sound3d.h (g_slotCars) and ai/aituning.h; declares extern float g_5A39D8 (0x5A39D8) and g_5A3A20 (0x5A3A20), both .data 0.0f, defined in harness/vehicle/vehicle_001.standins.cpp (g_aiTuning defined there too, not escaped).
- harness: harness/vehicle/surfaces.drv.cpp lost its Func_114730 stand-in and now defines CCrashObj::Init (0x11A020 stand-in), g_crashCueCount, g_crashCues; harness/vehicle/vehicle_001.standins.cpp lost the Func_105150 stand-in and gained Func_105BD0 / Func_11BE50 stand-ins; vehicle_001.drv.cpp gained g_slotCars, PIN_METHOD for Func_104A90 and a call; playercarrumble.drv.cpp gained HarnessEntry10 (operator= call).

Proposed symbols.csv rows (addresses not already present; 0x114730 exists)
0x00104A90,CPlayerCar::Func_104A90,function,thiscall this=ecx stack[arg] ret 4 (virtual slot 0),low,p196_veh,per-frame slot-car update; NONMATCHING near-miss
0x00105150,CPlayerCar::Func_105150,function,this=ecx,low,p196_veh,steering/pedal follow of target speed; NONMATCHING XMM numbering
0x00105BD0,CPlayerCar::Func_105BD0,function,this=esi aligned frame,low,p196_veh,not decompiled
0x00119A10,CCarStateBlock::operator=,function,this=eax o=ecx,matched,p196_veh,member-wise copy of the 0x190-byte block at car+0x300
0x0011A020,CCrashObj::Init,function,this=eax model=edi vec=ebx cue stack ret 4,low,p196_veh,not decompiled; aligned frame
0x0011BE50,CPlayerCar::Func_11BE50,function,this=ecx arg stack ret 4,low,p196_veh,not decompiled
0x005A39D8,g_5A39D8,data,,low,p196_veh,float 0.0 in .data passed to Func_1204C0
0x005A3A20,g_5A3A20,data,,low,p196_veh,float 0.0 in .data (0 - x compared in 0x105150)
0x00737680,g_crashCueCount,data,,low,p196_veh,count of 4-byte cue handles at 0x737690
0x00737690,g_crashCues,data,,low,p196_veh,array of 4-byte cue handles (byte 3 = state)

Pack corrections / gaps
- 0x114730: convention listed as plain regs[eax esi] but alignment scan says plain/MIS calling 0x11A020 which realigns (provider); the ctxpack had no stand-in guidance for a callee (0x11A020) needing EDI+EBX direct params.
- 0x104A90: pack listed `CVehicle::Func_1204C0` etc. but not that the CVec4 header calls need an inline_depth(0) region in src (this one has to be in the function's source, not only the harness); 0x5A39D8 / 0x5A3A20 had no names.
- 0x119A10: pack gave no hint that it is an implicit operator= (12 movaps + scalar mov pattern = struct with CVec4 members).
- 0x114F30: callers/callees fine; not attempted.
