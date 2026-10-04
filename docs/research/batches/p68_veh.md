p68_veh report
va | size | status | attempts | note
0x00112170 | 0x7d | MATCH | 3 | CCarView::Func_112170(bool hit, CCarDamageView *damage, char *player): CONV_STACK(player); stand-ins BreakerHit (EBX/EDI/ESI) and Func_125AC0 (this=EDI: loop in the stand-in, loop var takes ESI) in surfaces.drv.cpp
0x0010FC50 | 0x8a | MATCH | 4 | free __stdcall CollideKind(other, self): other=stack (CONV_STACK), self=EDI. As a member (this first) it gave this=EBX/other=EDI (swapped); declaring (other, self) as __stdcall fixes it
0x0010E580 | 0x8c | MATCH | 3 | Func_10E580(int index /*EAX*/, ICrashSlotOwner *owner /*ECX, vcall slot 2*/, CRecordTable *table /*ESI*/); the rng step must use CRandom::Int() on table->m_rng and then (float)(unsigned)table->m_rng.a (open-coded a/b locals gave a different store/fild order); store i4 before f0
0x00119C00 | 0x90 | NONMATCHING | 6 | one instruction: loop lea [ecx+edx+0x4b2] vs ours [edx+ecx+0x4b2]; everything else identical (candidate for permuter)
0x0011A720 | 0x90 | MATCH | 1 | CMatrix LookAt(fwd, up) (scoreshadow.h decl; hidden return on the stack, returns EAX=out) with open-coded CROSS + #pragma inline_depth(0) so Normalise stays out of line
0x0011C720 | 0x9a | MATCH | 1 | CVehicle::Func_11C720() this=EAX

New rules
- A member that arrives with `this` in EDI and one stack arg: declare it as a free __stdcall (other, self) with CONV_STACK(other); the member form reverses EBX/EDI.
- A global int store that the original keeps before later loads of this->fields (not hoisted): put the global in the driver's harness_escape array (0x119C00 g_60EA24).
- The 0x10E580 rng step with the result read back from the member: use CRandom::Int() on a CRandom member and read `.a`.

Split corrections: none.

Merge items (header additions only)
- include/vehicle/entitytable.h: added decl `int __stdcall CollideKind(const CEntitySlot*, const CEntitySlot*)` and `extern int g_collideKind[7][7]` (0x39AE88).
- include/traffic/carview.h: CCarView::Func_112170 member decl.
- include/vehicle/crashprops.h: added #include core/random.h, ICrashSlotOwner, CFlowMark, CRecordTable, Func_10E580.
- include/vehicle/vehiclesim.h: CVehicle::Func_119C00, Func_11C720, Func_11FE90 decls.
- Note: harness/vehicle/surfaces.drv.cpp renamed its local CEntityTable `g_carMgr` to g_entityTable (clashes with carview.h's g_carMgr).
- Overlap: CCarView (carview.h) and CVehicle (vehiclesim.h) are the same object; 0xCC0/0xCC4/0x13B8/0x1580/0x4AC5 fields were reached by raw offsets.

symbols.csv rows
0x00112170,CCarView::Func_112170,function,thiscall-custom(ecx=this,al=hit),likely,p68_veh,clears 0x13B8 on car and towed car; BreakerHit if hit
0x0010FC50,CollideKind,function,stdcall(other stack; self=edi),likely,p68_veh,category-pair lookup in g_collideKind with player/opponent special case
0x0039AE88,g_collideKind,data,int[7][7],likely,p68_veh,.rdata
0x0010E580,Func_10E580,function,custom(eax=index,ecx=owner,esi=table),likely,p68_veh,reset slot + new flow mark with random flag
0x00119C00,CVehicle::Func_119C00,function,thiscall,likely,p68_veh,virtual slot 3 of C_vt_003B1160; leave crashed state
0x0011A720,LookAt,function,custom(eax=fwd,ecx=up; return slot on stack),likely,p68_veh,builds basis matrix
0x0011C720,CVehicle::Func_11C720,function,custom(eax=this),likely,p68_veh,copies speed/rpm/drive flags into def and part state

Pack notes
- 0x118E60 was described as (partState=EDI, sub=ESI) but 0x119C00 calls it with the reverse (EDI = this+0x3A80, ESI = [this+0xCC4]).
- LookAt 0x11A720 is declared twice (scoreshadow.h CMatrix-returning, carview.h void LookAt(CMatrix*,...)); the CMatrix-returning one matches the asm.
- Pack gave no type for g_64ACE8: it is the record table (rng at +0, 0x3C records from +0x130, flow marks +0x278).
