p90_veh report (0 MATCH of 6 attempted; 6 assigned)

va | size | status | attempts | note
0x00119F40 | 0xD2 | NONMATCHING | 5 | ResetRumbleSlot (playercarrumble.cpp). Only the +0x560 zero stores (game: lea ecx,[esi+0x560] + EAX zero after rep stosd; ours via ESI/EBX) and lea scheduling differ.
0x00109190 | 0xD5 | NONMATCHING | 7 | CVehicle::Func_109190 (C_vt_003B1108.cpp). Sibling of 0x121EB0: b store (+0x24) scheduled after c; game re-leas rt after the Mat3Transpose call and shares one Mat3Mul result slot.
0x0018DD20 | 0xD6 | NONMATCHING | 2 | C_vt_003B1204::Func_18DD20. One scheduling difference: +0x1978 store hoisted above the race-state test.
0x0018E2F0 | 0xE5 | NONMATCHING | 5 | FindFreeRoadNode (road-link walker, fastcall node/seg + self,flag,outSeg,outNode). Register allocation differs.
0x0018C2C0 | 0xE7 | NONMATCHING | 2 | C_vt_003B11C8::Slot0. Only the +0x1A22 masked-byte store position differs.
0x001205E0 | 0xEF | NONMATCHING | 7 | CCarEntity::ApplyImpulseCapped. Prologue/TorqueAt/checks match; block layout inverted (add vs ApplyImpulse last), temp slot +8 vs +0xC.

New rules / observations
- A free __fastcall function with no address-taken use gets ALL-stack params from LTCG in the harness (not ECX/EDX); PIN_FUNC restores declared fastcall (0x18E2F0).
- A parameter that the body assigns (node = nextNode) goes to the stack; keep params read-only and use locals to keep ECX/EDX register params.
- For a header-inline callee called out of line (ApplyImpulse) #pragma inline_depth(0) also out-lines Abs()/Vec4Add(); a static __forceinline asm helper was ALSO out-lined. Workaround that works: write the fld/fabs/fstp __asm directly in the function body on a local, and use _mm_add_ps directly.
- Pinned virtual caller issue: a non-pinned member real callee (Func_18DD20, Func_18D0E0) took `this` on the stack (ret 4) or EAX; PIN_METHOD in the driver restores this=ECX.
- Variants.py replaces everything up to the next // FUNCTION, so helper structs defined between functions vanish: define them before the target's annotation.

Split corrections: none.

Merge items (include/ additions only)
- include/vehicle/carentity.h: added CCarEntity::ApplyImpulseCapped(const CVec4&, const CVec4&) (0x1205E0).
- include/vehicle/vehiclemodel.h: added C_vt_003B11C8::Func_18D0E0() (0x18D0E0), FindFreeRoadNode(...) free fastcall declaration (0x18E2F0), comment on Slot0 (0x18C2C0).
- New externs declared locally in src (not headers): g_slotStateA/B/C (0x3FA5A4/0x3FA0E4/0x3F9DC4, stride 16), g_rumbleHead/g_rumblePoolA/B (0x5A3AA0/0x5A3AB0/0x5A52B0), Func_109270 (stdcall, this on stack).
- New harness file: harness/vehicle/playercarrumble.carentity.cpp (includes src/vehicle/vehicle_002.cpp as the real callees).
- IsRacerIdFree's `id` is really a CRoadSeg* (racer+0x18C4 holds the segment, +0x18C8 the node).

Proposed symbols.csv rows
0x00119F40,ResetRumbleSlot,function,custom(esi=slot),guess,p90_veh,resets one 0x780-byte slot record of the 0x20-entry array walked by 0x110280
0x00109190,CVehicle::Func_109190,function,member(eax;xmm0;xmm1;stack),guess,p90_veh,builds the inertia tensor R*I*R^T from diagonal a/b/c
0x0018E2F0,FindFreeRoadNode,function,fastcall(ecx;edx;stack4),guess,p90_veh,walks road links to a node free of other racers
0x001205E0,CCarEntity::ApplyImpulseCapped,function,member(eax;edi;stack),guess,p90_veh,impulse with angular part dropped when spin and torque agree in sign
0x005A3AA0,g_rumbleHead,data,,guess,p90_veh,3-dword list head {0,0x5A3AB0,0x5A52B0}
0x003FA5A4,g_slotStateA,data,,guess,p90_veh,stride-16 array indexed by model slot (local owner 0)
0x003FA0E4,g_slotStateB,data,,guess,p90_veh,stride-16 array indexed by model slot (local owner 2)
0x003F9DC4,g_slotStateC,data,,guess,p90_veh,stride-16 array indexed by model slot (other owners)

Context pack gaps
- 0x18E2F0 listing showed IsRacerIdFree's id as an int; the real arg is a CRoadSeg*.
- Pack gave no struct for the 0x119F40 slot record; callers at 0x110280 (stride 0x780, 0x20 entries) found via the caller snippet.
- Pack's "stand-in harness/world/trackbloom.drv.cpp:21" for CLoadQueue::Cancel is a driver-local stand-in, had to copy.
