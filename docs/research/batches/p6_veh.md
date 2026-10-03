Report p6_veh: 9 MATCH / 12 attempted / 12 assigned (harness MATCH = per-function evidence only)

va | size | status | attempts | note
0x0010FB50 | 0x1b | MATCH | 1 | CEntitySlot::IsPlainCar (types 2,0,1,4), header inline, out-of-line copy this=EAX; driver uses #pragma inline_depth(0)
0x00110AD0 | 0x1b | MATCH | 1 | qsort comparator, descending: if (*b > *a) return -1; return 1 (address-taken, PIN_FUNC)
0x0010FC30 | 0x1f | MATCH | 1 | CEntitySlot::CanCollide(other) = g_collideTable[Category()][other->Category()] (ret 4, this=ECX)
0x00106EF0 | 0x21 | MATCH | 1 | CVtCar::ResetTarget
0x0010FB20 | 0x23 | MATCH | 1 | CEntitySlot::IsCar header inline (existing), out-of-line copy this=EAX
0x00109E10 | 0x25 | MATCH | 1 | CVtCar::Arm(char, int unused) ret 8
0x00109D20 | 0xed | NONMATCHING | 6 | CollectSurfaces; m_matrix kept in EAX + lea esi,[eax+0x30] in the original; ours add esi / g_contactLock store one slot earlier
0x00109CE0 | 0x33 | NONMATCHING | 5 | callback; original does movzx eax,[eax+4]; and eax,0xff; cmp eax,imm; ours cmp al,imm (byte compare)
0x0010FB70 | 0x44 | MATCH | 1 | CEntitySlot::GetShape (this=EDX)
0x0010A440 | 0x4c | MATCH | 1 | SetCarMatrix(const CMatrix *m /*EAX*/, CVtCar *car /*EDX*/)
0x00111620 | 0x52 | MATCH | 3 | CEntityTable::AddCrashedCar (this=ESI, car=ECX); needed stand-ins that clobber (g_clob) and LinkSlot using table first
0x00109E40 | 0x5b | NONMATCHING | 7 | CVtCar::Reset; same instructions, scheduling of memset setup (mov edi,esi early) and pops differs

(Matched 9: 10FB50, 110AD0, 10FC30, 106EF0, 10FB20, 109E10, 10FB70, 10A440, 111620 = 9. Total attempted 12.)

New matching rules
- A class with a vptr and 16-aligned members (CVec4/CMatrix) gets its vptr padded to 16 by VC, shifting every offset by +0x10. For a view of such an object declare the methods non-virtual, keep m_vtable as a void* at +0 and pin the methods with PIN_METHOD in the driver (Arm ret 8 with an unused 2nd param kept by the pin).
- Stand-in for a callee with first param in ECX that is a plain pointer: use it as a shift count (g_s = 1 << (int)item) so it is homed in ECX; same trick for a member stand-in's this (CWorldStream::WalkB this=ECX, slot=ESI used 2x after a call, no PIN needed; PIN_METHOD would put slot on the stack).
- Stand-in with two scratch params in the order the original needs (table=EAX, index=ECX): use the first one first (g_s = (int)table; g_clob(index)); touching index in an address expression first swapped them.
- CWorldStream::WalkB in the game: pushes are (b=this-like context, a=callback, fn=position), i.e. the 2nd/3rd params in worldstream.h named (fn, a) are really (position, callback); call as WalkB(slot, &pos, callback, ctx).

Split corrections
- 0x109D20 .. 0x109E0D is one function (start list cuts it at 0x109D50): remove 0x109D50 from config/function_starts_vtable_agent.csv (the harness window ended at 0x109d50 only because of this; the target still compared the full body here).

Merge items for header owners
- include/vehicle/entitytable.h (additions only, done): CEntitySlot::IsPlainCar(), GetShape(), Category(), CanCollide(); extern bool g_collideTable[7][7] (0x39AE50, .rdata in the game; declared non-const); CEntityTable::AddCrashedCar(struct CCrashCar *). Name the padding field CEntitySlot+0x08 (pointer = car body + 0xE80).
- New headers include/vehicle/surfaces.h (CCrashCar view, InitCrashSlot 0x114270 EAX, LinkSlot 0x111AC0 table=EAX index=ECX, CompareFloatsDescending) and include/vehicle/vtcar.h (CVtCar view, CollectSurfaceCallback, AddContactTri 0x10A8E0 item=ECX car=ESI, SetCarMatrix).
- include/world/worldstream.h: WalkB's param names fn/a are swapped relative to the game's use (see rule above); src/world/worldstream.cpp WalkMesh(m_A0, fn, a, b) matches positionally so left alone.
- Files created: src/vehicle/surfaces.cpp, src/vehicle/C_vt_003B1108.cpp, harness/vehicle/surfaces.drv.cpp, harness/vehicle/C_vt_003B1108.{drv,standins}.cpp.

Proposed config/symbols.csv rows
0x0010FB20,CEntitySlot::IsCar,func,"this=eax",matched,p6_veh,"types 2,0,1,4,6,7"
0x0010FB50,CEntitySlot::IsPlainCar,func,"this=eax",matched,p6_veh,"types 2,0,1,4"
0x0010FB70,CEntitySlot::GetShape,func,"this=edx",matched,p6_veh,"type 3: body+0x1060 or 0; cars: obj+0x208"
0x0010FC30,CEntitySlot::CanCollide,func,"this=ecx stack other ret 4",matched,p6_veh,"g_collideTable[Category][Category]"
0x00110AD0,CompareFloatsDescending,func,"cdecl stack",matched,p6_veh,"qsort comparator"
0x00111620,CEntityTable::AddCrashedCar,func,"this=esi car=ecx",matched,p6_veh,"appends type-3 slot"
0x00106EF0,CVtCar::ResetTarget,func,"this=ecx",matched,p6_veh,"vtable 3B1108 slot 1"
0x00109E10,CVtCar::Arm,func,"this=ecx stack char,int ret 8",matched,p6_veh,"vtable 3B1108/3B1120 slot 2"
0x00109E40,CVtCar::Reset,func,"this=ecx",nonmatching,p6_veh,"vtable 3B1120 slot 3"
0x00109D20,CVtCar::CollectSurfaces,func,"this=edi",nonmatching,p6_veh,"walks world mesh around the car"
0x00109CE0,CollectSurfaceCallback,func,"cdecl stack item,car",nonmatching,p6_veh,"WalkB callback; skips surface types 0x20,0x22,0x23,0x24"
0x0010A440,SetCarMatrix,func,"m=eax car=edx",matched,p6_veh,"copies matrix to +0x204 target and +0x70, NormaliseLook"
0x0010A8E0,AddContactTri,func,"item=ecx car=esi",none,p6_veh,"adds a triangle to the contact list at car+0x200 (not decompiled)"
0x00114270,InitCrashSlot,func,"slot=eax",none,p6_veh,"not decompiled"
0x00111AC0,LinkSlot,func,"table=eax index=ecx",none,p6_veh,"not decompiled"

Context pack gaps
- Pack gave no hint that 0x10FB20 (IsCar) is an existing header inline needing HEADER_INLINE + inline_depth(0) in the driver.
- Pack listed 0x10FBC0 (CEntity::Category) as "not decompiled, no stand-in" though symbols.csv has it as matched in research/phase1/harness/flags/flags_switch.cpp (not in src).
- 0x10A8E0 callee: pack showed regs[ecx esi] but not that ECX is the caller's own param (item) forwarded.
