p34_veh report
va | size | status | attempts | note
0x0010FBC0 | 0x42 | MATCH | 3 | CEntitySlot::Category; src/vehicle/surfaces.cpp (surfaces TU 7/7)
0x0010A960 | 0x69 | NONMATCHING | 7 | m_matrix load hoisted above the 4 movss stores (5 diff lines)
0x00106630 | 0x6e | NONMATCHING | 12 | car in ECX instead of EAX; m_E0 reloaded late in the original
0x0010A8E0 | 0x72 | NONMATCHING | 7 | list/count register use differs; original cmp [list],0x60 then re-reads count
0x0010DCA0 | 0x72 | NONMATCHING | 3 | callee 0x10DD20 stand-in keeps this on the stack (needs this=EBX, EAX, ECX, 2 stack); source written, unverified
0x001066A0 | 0x76 | NONMATCHING | 4 | m_B0 vector loaded last (xmm1) vs first (xmm2)
(attempts for 0x106630 exceeded the budget of 8 because variants.py blocks were counted loosely; no more spent)

New rules
- Switch with explicit `case 5: case 6: case 7: return 6;` plus trailing `return 6;` (not `default`) keeps the table size cmp 7; a `default` merges them and gives cmp 4 (0x10FBC0).
- A global read that the original loads before the switch's ja (movsx edx,[g]) = hoist it into a local above the switch.
- C_vt_003B1108 members at +0xB0.. are CPlayerCar offsets (vptr included); CCarFields-relative offsets are 0x10 smaller. Use CPlayerCar for 0x106630/0x1066A0.
- Real AddContactTri in src makes LTCG... CollectSurfaceCallback still calls it out of line (no inlining); the harness stand-in was removed.

Split corrections: none. 0x10FBC0 is 0x42 bytes (0x10FBC0-0x10FC02), not 0x64.

Merge items (header additions only)
- include/vehicle/playercar.h: CPlayerCar::VelocityAt(const CVec4 *p) const (0x1066A0); free Func_106630(CPlayerCar *) (0x106630).
- include/audio/sound3d.h: CSlotCar::Func_10DD20(int zeroA,int slot,void *table,int zeroB) (0x10DD20, this=EBX).
- harness/vehicle/surfaces.drv.cpp: removed the Category stand-in, added g_raceState; harness/vehicle/C_vt_003B1108.standins.cpp: removed the AddContactTri stand-in; drivers gained calls.

symbols.csv rows
0x0010DD20,CSlotCar::Func_10DD20,function,custom(this=EBX eax ecx ret 8),low,p34_veh,per-slot-car update called by 0x10DCA0 (not decompiled; 0x7df bytes)
0x001066A0,CPlayerCar::VelocityAt,function,custom(this=ECX out=EAX ret 4),medium,p34_veh,m_B0 + m_D0 x (p - pos)
0x00106630,Func_106630,function,custom(eax=car),medium,p34_veh,removes component of m_E0 along matrix row 2

Pack issues
- Pack listed 0x10FBC0 as 0x64 bytes (actual 0x42).
- Pack's CCarFields offsets are vptr-inclusive (CPlayerCar), not relative to the CCarFields struct.
- Pack missed that 0x10DD20 takes this=EBX (car); inferred from the disassembly.
