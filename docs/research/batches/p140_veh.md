p140_veh report

va | size | status | attempts | note
0x0010D9E0 | 0xd8 | MATCH | 2 | Func_10D9E0 (crashprops.cpp): __stdcall(box=EAX, edge=EDX?, ...) ; declared (box, edge, quadrant, pt) so first-written out lands in EDX; dead CVec4 local gives the and esp,-16 frame; separate if/else stores per arm (a ternary merges them)
0x00106290 | 0xda | NONMATCHING | 5 | CPlayerCar::Func_106290 (this=EAX); only difference: `this` home (ours ESI + copy to EDI for the 0x11F890 call, game EDI throughout; 0x1204C0 clobbers EDI in the game)
0x00111140 | 0xe4 | MATCH | 1 | ReleasePools (surfaces.cpp); six pools by byte offset (pool3/pool4 ranges overlap, so no arrays)
0x001049A0 | 0xec | NONMATCHING | 5 | CVehicle::Func_1049A0; only constant register allocation (FLT_MAX/-1 in XMM0/XMM1 up front vs game XMM1 then reload, zero byte reg ECX vs EDX). Store order fixed by modelling 0x478934.. as one object (CSlotTables) -> permuter candidate
0x00104D30 | 0xf0 | MATCH | 3 | CPlayerCar::Func_104D30 (slot 9, pinned in driver); this lands in EDI once the 0x105340 stand-in has a decoy local with more post-call uses
0x00111BD0 | 0xfb | NONMATCHING | 7 | UnlinkSlot: body identical except index in ESI / loop counter in EDI swapped (game: base ESI, index EDI) and a spilled second strided pointer [esp+0xc]. Body is under #if 0 in src (the real one makes RestartDriver 0x111680 differ in the harness); driver keeps the UnlinkSlot stand-in.

Counts: 3 MATCH / 6 attempted / 6 assigned.

New matching rules
- A virtual call-through loop over pools with stride constants: write a byte-offset accessor (`Obj(base, stride, i)`) on a view struct holding only the counts; arrays of CPoolObjectN<size> overlapped (0x33780+0x40*0x2430 > 0xC4380) and would not even compile.
- Stores to a set of related globals (0x478934..0x478A1C) were sunk below the racer-slot loads when they were separate globals; modelling them as ONE struct object (even if only a view) kept the original store order.
- A callee that needs `this` in EDI (stand-in) makes the caller's `this` take EDI too, but only when the stand-in's `this` has FEWER post-call uses than a decoy local (0x105340 stand-in; 0x104D30 matched after that). It did not carry over to 0x106290 (this arrives in EAX there).
- Stand-in with args (EAX, EDX) where the 2nd must be EDX: first statement `g_fsink(0,(int)car)` via address-taken __fastcall; and read the first arg (copy to a global) BEFORE that call, or it becomes callee-saved (ESI) (SetCarMatrix 0x10A440 stand-in).
- Identical-shaped stand-ins (`g_s <<= this; g_clob(1)`) for two functions make LTCG fold them ("addresses map inconsistently"): use distinct globals/constants.
- Two exprs: `bool r = a == 2 && F();` gives `xor cl,cl / mov cl,1` (cl kept), the if-form that sets a default false first gives a callee-saved BL.

Split corrections: none.

Merge items (header owners)
- include/vehicle/crashprops.h: ADDED Func_10D9E0 decl.
- include/vehicle/surfaces.h: ADDED `struct CPoolTableView; void ReleasePools(CPoolTableView*)`.
- include/vehicle/playercar.h (class CPlayerCar, additive non-virtual members): Func_104D30, Func_105150, Func_105340, static Func_104E20, Func_106290, Func_11F890 (bool, this=EDI, ret 8), Func_1204C0(float). NOTE src/vehicle/vehiclemodel.cpp:487 declares a local `CPlayerCarRumble::Func_11F890(int,int)` returning void: whoever decompiles 0x11F890 (playercarrumble.cpp) should unify with the CPlayerCar bool version.
- NEW header include/vehicle/slottables.h (CSlotRecord, CSlotTables at 0x478934, extern g_slotTables).
- harness/vehicle/surfaces.drv.cpp: while editing, a slicing mistake deleted stand-ins Func_1084E0, ScoreTakedownEvent, Func_114730, Func_113960 (+PIN_FUNCs); I REWROTE them from the p86 notes and the sibling stand-in (bodies may differ in detail from p86's; HandleCrashedPair 0x113890 is NONMATCHING anyway; surfaces still 12/13). Worth a glance by whoever owns p86.
- harness/vehicle/vehicle_001.standins.cpp: added CPlayerCar::Func_11A8F0, IsShowingReplay, Func_105150/105340/104E20/11ECF0/11F890/1204C0, C_vt_003B1204::Func_1709F0, SetCarMatrix stand-ins and g_race/g_raceState definitions. harness/vehicle/vehicle_001.drv.cpp: g_slotTables, pins for Func_104D30/Func_1049A0.

Proposed symbols.csv rows
0x0010D9E0,Func_10D9E0,function,stdcall(eax=box;edx=edge;esi=quadrant;stack=pt) ret4,medium,p140_veh,locates a point in a two-corner box: quadrant 0-3 and edge zone 0-4 (thresholds 0.3/0.7)
0x00111140,ReleasePools,function,custom(eax=table),medium,p140_veh,calls vtable slot 1 of every object in the entity table's six pools
0x001049A0,CVehicle::Func_1049A0,function,thiscall ret4 (virtual slot 6),medium,p140_veh,resets racer-slot state at +0x1550..0x157C and the per-slot tables at 0x478934
0x00104D30,CPlayerCar::Func_104D30,function,thiscall (virtual slot 9; tail jmp 0x11ECF0),medium,p140_veh,per-frame throttle/brake update
0x00106290,CPlayerCar::Func_106290,function,custom(this=eax),medium,p140_veh,racer-driver reset then matrix/force clear (caller 0x105FAA)
0x00478934,g_slotTables,data,CSlotTables,low,p140_veh,per-racer-slot tables (value[7], rec[6]*0x1C, flagA, key 0xDEADF00D21520FF2, flagB)

Context pack gaps
- 0x111140's pack shows only "vcall slot 1"; the pool strides/counts had to be read from the disassembly (fine); the pool 3/4 byte ranges overlap.
- 0x111BD0: the pack shows `maybe[ecx]`; the pack had no hint that the RestartDriver caller match depends on the callee's EDX/EDI stand-in convention, so a real definition regresses the caller in the harness (documented in the src annotation).
- 0x1049A0/0x104D30: the pack's "Struct matches" did not know the +0x1550..+0x157C slot-state; all views are local.
- 0x106290 pack listed "callers: none direct", but 0x105FAA calls it (found with xbedis --callers).
