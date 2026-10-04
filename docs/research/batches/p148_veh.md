p148_veh report

va | size | status | attempts | note
0x001202A0 | 0xd7 (batch said 0xfc) | MATCH | 2 | CVehicle::Func_1202A0(int type) this=EAX type=ECX; switch with the whole `imp += c0 * f` written in each arm
0x0011FE90 | 0x10b | NONMATCHING | 7 | only `state != 3` differs: game cmp al,3/mov cl,1/jne/xor cl,cl, ours setne cl
0x00111750 | 0x100 | NONMATCHING | 5 | LTCG passes mgr on the stack (ret 0xc) where the game has mgr=ESI (ret 8); loop count in ESI instead of EDI
0x00111AC0 | 0x10a | MATCH | 4 | LinkSlot; three axis lists of SAxisEnd {float,ushort id,char isMin}, 0x990 each at +0xE5F0, count +0x1CB74
0x0018E710 | 0x103 | MATCH | 2 | UpdateSpeedSpread(CModelSpeedView*): 4-sample ring of |velocity|, spread = max-min

Matched 3 / attempted 5 / assigned 5. progress.py: surfaces 13/15 (was 12/13), playercarrumble 17/24, vehiclemodel 18/25, gamemodes_007 57/65; no regressions seen.

New rules
- A min/max tracker's XMM roles follow declaration order: `float hi = s[0]; float lo = hi;` gives hi=XMM0, lo=XMM1 (0x18E710); the reverse order swaps them.
- Switch arms that each end in the same inlined `v += c * f` (f through a by-reference float splat) must each contain the whole expression; hoisting a common prefix or the tail out of the switch changes the code (0x1202A0).
- Reassociation guard: write `f = f * K1; f = f * m; f = f * K2;` per arm (separate statements) to get the left-assoc mulss chain (0x1202A0 first attempt reordered it).
- LinkSlot: load floats into locals in order (xLo, xHi in one declaration) to get the game's load order; direct `table->slots[index].x0` addressing gives the (3i+9)*16 form.

Split corrections
- 0x1202A0 is 0xd7 bytes (ends 0x120377), not 0xfc; the jump table is at 0x120378 (9 dwords).

Merge items (include/ additions only)
- include/vehicle/vehiclesim.h: CVehicle::Func_1202A0(int) and CVehicle::Func_11F890(int,int) (this=EDI, ret 8; stand-in in harness/vehicle/playercarrumble.standins.cpp).
- include/vehicle/entitytable.h: CEntityTable::Func_114910(CEntitySlot*,int,int,int,int,int) (this=ECX, ret 0x18, not decompiled).
- include/vehicle/surfaces.h: CSlotPair, CPairFlowCar, CSlotRacer views and extern g_slotPairs[] (0x64AF64), g_flowCars[] (CPairFlowCar*, 0x731E90; flowrecord.h has the full CFlowCar, which this duplicates as a view).
- src/vehicle/surfaces.cpp: CEntitySlot::CanCollide definition now carries `inline` (tried for 0x111750; harmless, still MATCH; revert if wanted).
- harness: removed the CVehicle::Func_11FE90 stand-in (real now, still PIN_METHOD'd) and LinkSlot stand-in in surfaces.drv.cpp. Added stand-ins CEntityTable::ResetRacerSlot, C_vt_003B1188::Reset, CVehicle::Func_11F890 to playercarrumble.standins.cpp; g_carMgr to playercarrumble.drv.cpp. gamemodes_007.drv.cpp still stands in Func_111750 (unchanged; gamemodes_007 harness does not include surfaces.cpp).

Findings about 0x111750 (for the next attempt)
- 4th stack arg `zero` is really a bool read as a byte at [esp+0x14] after the 0x114910 call (callers push 0).
- 0x64AF64 is an array of 12-byte records {CRacer*; +5 byte; +6 byte}; table+0xE6C8C is a count (pool 3 count) and idx = count - (obj[0x2424] ? 2 : 1).
- 0x73BB8C = g_raceState.racerPool[0].progress.slot (signed char).
- 0x114910 is CEntityTable::?(other slot, racerPool[0].slot, racer slot, 0, 1, 1) ret 0x18, also called from 0x112E70 and 0x1015E0.
- Candidate fix to try: the game's declaration order of the register params may differ (mgr last-declared); not tried because it needs the gamemodes stand-in and modes007.h changed.

Proposed config/symbols.csv rows
0x001202A0,CVehicle::Func_1202A0,func,this=eax type=ecx,medium,p148_veh,adds speed-scaled drag (surface type 12..20) to impulse sum
0x0011FE90,CVehicle::Func_11FE90,func,this=ecx,medium,p148_veh,virtual slot 3; NONMATCHING setne
0x00111750,Func_111750,func,racer=ebx mgr=esi stack other zero ret 8,medium,p148_veh,NONMATCHING; returns the other car object
0x0018E710,UpdateSpeedSpread,func,this=eax,medium,p148_veh,4-sample ring of velocity length and max-min spread
0x00114910,CEntityTable::Func_114910,func,this=ecx 6 stack args ret 0x18,low,p148_veh,not decompiled
0x0064AF64,g_slotPairs,data,,low,p148_veh,12-byte records {racer ptr; +5,+6 bytes}

Context pack gaps
- 0x1202A0/0x18E710: pack said size 0xfc for the former (actual 0xd7); classes of `this` were not named (guessed CVehicle).
- 0x111750 pack did not say that [esp+0x14] after the call is a stack param (4th arg), nor that CanCollide expands inline there.
- LinkSlot pack gave no struct for the +0xE5F0 lists; had to derive from UnlinkSlot's view (SLinkEntry.b is really a char flag at +6).
