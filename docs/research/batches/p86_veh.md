p86_veh report

va | size | status | attempts | note
0x00111680 | 0xc3 | MATCH | 6 | RestartDriver (src/vehicle/surfaces.cpp); slot-compaction; stand-in UnlinkSlot 0x111BD0 (EDX=table, EDI=index) needs a decoy ESI local to put index in EDI
0x00113890 | 0xcc | NONMATCHING | 8 | HandleCrashedPair (stdcall, ret 8, pinned in driver); game loads the two hull ptrs (+8) after objA+0x70 is formed and spills objA; ours loads them first. CMatrix operator* out of line needs #pragma inline_depth(0) in src; the copy of the product to a local must be 4 __m128 row copies (operator= would be a call)
0x00114E60 | 0xce | MATCH | 2 | BuildNearLists(CProximityTable*), table=ESI; cache g_raceState.numRacers in a local (else reloaded per iteration)
0x00119C90 | 0xc8 | MATCH | 4 | CVehicle::Func_119C90 (this=EAX)
0x001203A0 | 0xcf | MATCH | 4 | CVehicle::Func_1203A0 (this=EBX); strcmp(name,"LIT")==0 with constant gives the inline repe cmpsb (memcmp(...,9) gave different operand order)
0x0018C6F0 | 0xd1 | NONMATCHING | 8 | C_vt_003B11A0::Slot7; voice-claim loops (3 IVs, this in EBX, al=1 hoisted) - same family as 0x18C3D0; permuter candidate

Counts: 4 MATCH / 6 attempted / 6 assigned.

New matching rules
- strcmp(buf, "CONST") == 0 with a literal gives `mov ecx,len+1; xor eax,eax; repe cmpsb` inline; memcmp(buf,"CONST",9) gives the same sequence but with mov ecx/lea esi/mov edi in a different order (0x1203A0).
- Stand-in with EDX=this-like first param and EDI second (0x111BD0): first statement `g_fsink(0,(int)table)` via address-taken __fastcall puts table in EDX; a decoy int local with MORE post-call uses than the index takes ESI so index lands in EDI (use count beats order; equal counts give ESI to the param).
- Two same-valued post-call uses of one param get merged (index+index) -> use distinct sinks (g_t2 = index; g_t3 = index).
- Stand-in with floats in XMM0/XMM1 + one stack float and `this`=EAX (0x109190): use a and b together with no call between (g_f = a + b; g_g = a * b), CONV_STACK(c); uses before and after an opaque call put b on the stack.
- Header-inline operators called out of line (CMatrix::operator*) under #pragma inline_depth(0) also turn CMatrix/CVec4 operator= into calls: write row copies with __m128 casts.
- Counted loop over an array in a leaf: a bound read from a global (g_raceState.numRacers) is reloaded each iteration when the loop stores through an unknown pointer; the game caches it in a local.
- CarAt<T>() style helper templates become calls under inline_depth(0); use raw casts in such regions.

Split corrections: none.

Merge items (header owners)
- include/vehicle/surfaces.h: ADDED UnlinkSlot (0x111BD0), CCollisionPair, HandleCrashedPair, Func_114730, Func_113960, ScoreTakedownEvent decl (CRaceProgress fwd decl), CProxObject, CProximityTable, BuildNearLists.
- include/vehicle/vehiclesim.h: ADDED CVehicle::Func_119C90, Func_1203A0, Func_109190(float,float,float); extern float g_hevyTuning[3] (0x41A4EC). The existing CVehicle member order is unchanged.
- src/vehicle/surfaces.cpp now includes world/trafficnet.h, traffic/trafficcar.h, app/racetask.h, vehicle/vehiclesim.h.
- harness: surfaces.drv.cpp gained stand-ins UnlinkSlot, Func_1084E0 (own copy; the one in harness/vehicle/C_vt_003B1108.standins.cpp is not linked here), ScoreTakedownEvent, Func_114730, Func_113960, globals g_trafficDrivers, g_fe_5A3759. playercarrumble: new stand-ins in playercarrumble.standins.cpp (IsShowingReplay, Play, CgsIDToTrimmedString, Func_109190) and new harness/vehicle/playercarrumble.strncmp.nogl.cpp; drv gained g_race, g_session, g_sfx, g_hevyTuning. vehiclemodel.drv.cpp: removed its Slot7 placeholder (now real).
- ScoreTakedownEvent (0x197A20) is declared in surfaces.h and also in harness/score/score.drv.cpp (same signature).

Proposed symbols.csv rows
0x00111BD0,UnlinkSlot,function,custom(edx=table;edi=index),low,p86_veh,CEntityTable slot unlink (callee of RestartDriver); not decompiled
0x00114730,Func_114730,function,custom(eax=world;esi=slot),low,p86_veh,callee of 0x113890; not decompiled
0x00113960,Func_113960,function,stdcall ret8 aligned,low,p86_veh,callee of 0x113890; not decompiled
0x00109190,Func_109190,function,custom(this=eax;xmm0;xmm1;stack ret4),medium,p86_veh,CVehicle 3-float tuning setter
0x0041A4EC,g_hevyTuning,data,float[3],medium,p86_veh,heavy-car tuning triple (c,b,a) read by 0x1203A0
(0x111680 RestartDriver, 0x113890 HandleCrashedPair, 0x114E60 BuildNearLists, 0x119C90 Func_119C90, 0x1203A0 Func_1203A0, 0x18C6F0 Slot7 may already be named; add if absent)

Context pack gaps
- 0x113890/0x114E60: `this`/param types unknown in pack (world struct, entity-table view); had to read callers (0x111cd0, 0x110af0) by hand.
- 0x119C90: pack did not say the session mode object slot 16 returns a value (CModeIface::Slot16 is void); a local interface was needed.
- Pack listed Func_1084E0's stand-in in a harness file not linked into the surfaces TU.
- 0x111680 callee 0x111bd0 shown as "same TU, not yet decompiled" with only EDX/EDI; fine, but no hint that the stand-in needs a decoy local.
