p277_vehi report

va         | size  | status         | attempts | note
0x0011F890 | 0x374 | NONMATCHING    | 6        | CVehicle::Func_11F890 in playercarrumble.cpp. Frame size 0x108, convention (this=EDI, ret 8), callee set all agree. Differs only in scheduling: game stores 0x141C..0x1524 in order, then six zero vectors, the zero local and m_c0 before computing &g_worldStreams[m_217]; ours hoists that index above the stores and puts the 0x1430/0x1440 copies first.
0x00114270 | 0x395 | NONMATCHING    | 5        | InitCrashSlot in surfaces.cpp (transform AABB of slot->m_box by slot->model, hand-asm min/max copies SlotMin/SlotMax). Differs: stack slots of the six product temporaries and lo/hi register roles (game xmm0=lo [box], xmm1=hi).
0x0018EA50 | 0x3b4 | not-attempted  | 0        | out of tool-call budget.
0x00114910 | 0x3f1 | NONMATCHING    | 1        | CEntityTable::Func_114910 in surfaces.cpp. Layout, 4x unrolled free-record scan, calls all match; differs: callee-saved homes (game this=EBP other=EDI old=EBX), `a` pushed raw to BreakerAddTracked (ours setne), one fewer reload of other->obj.

Counts: matched 0 / attempted 3 / assigned 4.

New matching rules
- A hand-asm Vec4Min/Vec4Max (spill pa/pb to [esp+8]/[esp+0xC], mov esi,pa / edi,pb, minps, result via [esp+0x10] and four dword copies) is in 0x114270 too; collisionhull.h cannot be included into surfaces.cpp (redefines CCollisionPair), so SlotMin/SlotMax copies were added there.
- 0x114270: temporaries as call arguments (SlotMin(cx*hi, cx*lo)) lose the CSE of the six column products (worse); `const CVec4&` for lo/hi reloads them each time; `__m128 lo/hi` locals are closest.
- 0x114910 contains inlined CTrafficCar::Reset (0x1A0940) + the FreeRoute tail (0x1A3A80) + ClearSlotBit; written as a static __forceinline copy of ResetCarFields.
- Test of a stack int param as a byte: `(char)c` gives `mov al,[esp+N]; test al,al` without changing the declaration.

Split corrections: none. 

Merge items (headers)
- include/vehicle/vehiclesim.h and include/vehicle/playercar.h both declare Func_11F890 (CVehicle and CPlayerCar); the real body is CVehicle::Func_11F890 (this=EDI). The surfaces driver still has a CPlayerCar::Func_11F890 stand-in.
- No header edits made. CEntitySlot::pad08 (+0x08) is the local bounding box pointer (const CVec4 *box: [0]=min,[1]=max) and +0x04 `model`; used through a view struct CSlotBoundsView in surfaces.cpp.
- CRaceHost (src/vehicle/surfaces.cpp) got slots 34..37 (Mode() = slot 36 +0x90, Kind() = slot 37 +0x94).
- Func_114910: params b and c (flags at [esp+0x24]/[esp+0x28]) are byte-tested in the game; `a` is probably bool. Declaration kept int; if retyped, update harness/net/C_vt_003AC6E8.drv.cpp:251/259 and harness/vehicle/surfaces.drv.cpp PFN_114910.

Harness changes
- harness/vehicle/playercarrumble.standins.cpp: old CVehicle::Func_11F890 stand-in under #if 0; added CWorldStream::QueryB (0x19D360, this=ECX, slot=ESI, ret 8) and Orthonormalise (0xFF270, ESI) stand-ins. driver: g_5A8070, HarnessEntry44 (calls Func_11F890).
- harness/vehicle/surfaces.drv.cpp: InitCrashSlot stand-in removed, HarnessEntry16 added; Func_114910 stand-in removed; added stand-ins InitCrashRecord (0x120BA0), Func_10E580, BreakerAddTracked, CTrafficCar::Unlink, CTrafficRoute::Clear, CTrafficDriver::Remove, CTrafficWorld::ReleaseCar and globals g_trafficFrozen, g_trafficWorld, g_64ACE8.
- progress.py: surfaces 15/26 (was 15/24), playercarrumble 20/39 (was 20/38): no regressions seen.

Proposed symbols.csv rows (only addresses not already present; check before merging)
0x00114270,InitCrashSlot,function,custom(eax=slot),medium,p277_vehi,transforms the slot's local box by its model matrix into the x/z rectangle at +0x10/+0x20
0x00114910,CEntityTable::Func_114910,function,thiscall ret 0x18,medium,p277_vehi,moves an entity slot onto a free crashed-car record (pool at +0x33780), releases the old traffic car
0x00120BA0,InitCrashRecord,function,custom(eax=car) stdcall ret 8,low,p277_vehi,sets a crash record up from the replaced car (traffic_001.cpp, not decompiled)

Context pack gaps
- Pack gave no pseudo-C for the pack's functions' file names (build/decomp/vehicle/<tu>.c needed a grep).
- tryfn prints diffs before the status line of the function they belong to, and "symbol not found" if the FUNCTION annotation has no mangled name and the driver doesn't call it; the pack should say to add the mangled name.
- Pack listed 0x120BA0 without decl/class; Func_11F890's pseudo-C param was `char` (a) and a pointer (b) not shown in the pack.
