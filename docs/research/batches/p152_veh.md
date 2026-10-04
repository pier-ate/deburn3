p152_veh report

va | size | status | attempts | note
0x00104890 | 0x109 | NONMATCHING | 8 | src/vehicle/vehicle_001.cpp Func_104890(CSlotEase*): branch structure identical; only XMM numbering differs (game: timer XMM1 / zero XMM0, ours swapped; ease paths swapped roles). Tried 0<x compare, !(x<=0), local copies of timer/cur/zero, separate quotient local. Permuter candidate.
0x00111230 | 0x10f | NONMATCHING | 8 | src/vehicle/surfaces.cpp CEntityTable::InitRacerSlot(CRacer*, int) (this=EAX, ret 8). 4 diff lines: game pushes the NormaliseLook arg after the 3rd movaps store of m_70, ours before the 1st. Needed CONV_STACK on both args, local CMatrix assignment, s->obj reloaded after the 0x11F890 call.
0x00114610 | 0x119 | MATCH | 1 | src/vehicle/surfaces.cpp CanSlotsInteract(const CEntitySlot *a=EDI, const CEntitySlot *b=ESI), plain function (not inline).
0x0018C820 | 0x112 | NONMATCHING | 6 | C_vt_003B11A0::Slot4. Only difference: game addresses g_playerFlows as g_race+0x28980 ([ecx+0x4cfb24] first, lea after null test); ours adds the base first. Needs g_playerFlows modelled as a CRaceObj member. Aligned frame + dead slot local reproduced with `CLocalSlotView *volatile slot` (if/else arms).
0x0018C940 | 0x126 | NONMATCHING (code disabled with #if 0) | 8 | Func_18C940(self, pointToPoint) __stdcall. 10 diff lines when enabled: ECX=node set before EDX=seg for FindFreeRoadNode calls (ours EDX first); loop start kept in the pointToPoint arg slot [esp+0x24] instead of own [esp+0x14] local; `found` modelled as volatile bool local (game keeps a real zeroed byte [esp+0x13] read only when the call returns false). Disabled because a real caller of FindFreeRoadNode makes 0x18E2A0 (IsRacerIdFree) stop matching (EBX id re-homed on stack); driver keeps the Func_18C940 stand-in.

Progress (per-TU harness): vehicle_001 6/10 (unchanged matching set), surfaces 14/17 (was 13), vehiclemodel 18/27 (was 18/25; no regression).

New matching rules
- A byte/dword dead local whose store survives in the game (e.g. `mov [esp+0xc],eax` never read) is reproduced by declaring it `T *volatile`; with arms written as if/else (one store per arm). It also brought the `and esp,-16` frame of Slot4 0x18C820.
- Same for a zeroed byte local that the game reads only on one path (0x18C940 `found`): `volatile bool`.
- A `sub esp,8` in a function that calls an `and esp` callee can be plain locals, not a pad: check locals before adding ALIGN_NEED to the callee stand-in (ALIGN_NEED on the 0x18E3E0 stand-in made FindFreeRoadNode aligned and re-homed IsRacerIdFree's id).
- Adding a second real caller of a NONMATCHING callee can change the callee's other callees (FindFreeRoadNode -> IsRacerIdFree): re-run the whole TU.
- Param-through-self: casting `self` at each use (`#define P ((CRoadPos*)self)`) instead of one local view pointer made the param reloads match (0x18C940).

Split corrections: none.

Merge items (header owners)
- include/vehicle/entitytable.h: added CEntityTable::InitRacerSlot(CRacer*, int) (0x111230, this=EAX, ret 8).
- include/vehicle/surfaces.h: added bool CanSlotsInteract(const CEntitySlot*, const CEntitySlot*) (0x114610, a=EDI, b=ESI).
- Only additions. src/vehicle/vehiclemodel.cpp now includes cg1/statemachine.h, ai/airoad.h, game/input.h; src/vehicle/surfaces.cpp includes vehicle/vtcar.h, vehicle/playercar.h, render/water.h.
- harness/vehicle/vehiclemodel.drv.cpp: removed the C_vt_003B11A0::Slot4 stand-in (real now), added C_vt_003B1204::Func_1709F0 stand-in and g_752D33 (check no other harness defines them when it includes vehiclemodel.cpp: only this driver does).
- harness/vehicle/surfaces.drv.cpp: added NormaliseLook and CPlayerCar::Func_11F890 stand-ins, HarnessEntry7/8. harness/vehicle/vehicle_001.drv.cpp: Func_104890 call + g_frameTime definition.

Proposed symbols.csv rows
0x00104890,Func_104890,function,custom(eax=slot),medium,p152_veh,eases a slot record (out/cur/a/dur/b/timer/on) towards or away from its target with smoothstep
0x00111230,CEntityTable::InitRacerSlot,function,thiscall(this=eax; racer,index stack ret 8),medium,p152_veh,binds pool object of a racer (kind 0/1/2 pools at +0x1CB80/+0x26120/+0x2CCA0) to its entity slot
0x00114610,CanSlotsInteract,function,custom(edi=a esi=b),high,p152_veh,whether two entity slots may interact
0x0018C820,C_vt_003B11A0::Slot4,function,thiscall,high,p152_veh,virtual slot 4 restart
0x0018C940,Func_18C940,function,stdcall(self,pointToPoint),medium,p152_veh,walks road chain to its end then FindFreeRoadNode search with wrap
0x0018E3E0,Func_18E3E0,function,stdcall(self),low,p152_veh,aligned 0x104-byte frame; reads node flags at +0x18C4/+0x18C8; not decompiled

Context pack issues
- 0x111230 pack listed no named callee for the vtable slot-6 call; CPlayerCar::SetInput (slot 6) fits.
- Pack's "stand-in harness/vehicle/vehiclemodel.drv.cpp:106" for FindFreeRoadNode was a PIN_FUNC, not a stand-in; the real body is in src.
- The pack gave no hint that 0x18C940's `sub esp,8` is locals (not a pad) nor that g_playerFlows is a g_race member for 0x18C820.
- tryfn.py prints each function's diff BEFORE its status line (confusing with several functions).
