p57_hot report
va | size | status | attempts | note
0x00086B50 | 0x10f | MATCH | 4 | C_vt_003ABEEC::Func_86B50(int player): this on stack (CONV_STACK_THIS), player arrives in EAX (unused by body except as Poll's player arg), switch(Poll(player,true)) with case 5 written before case 4 gives the game's block order (an if/else-if put case 4 first).
0x00081140 | 0x14a | NONMATCHING | ~8 | C_vt_003AC03C::Slot0: body/instructions identical; only the frame differs. Slot0 MATCHes when Func_81320 loses its pad, and Func_81320 (previously MATCH) matches only when Slot0 gets a provider frame (ALIGN_NEED in Play stand-in). alignscan says the game's Slot0 is MIXED (calls to 0x81320 are 'm', pad=no) while 0x81320 is ALIGNED via Show. Harness kept in the config where no previously matching function regresses (Play stand-in has ALIGN_NEED).
0x00078160 | 0x15b | MATCH | 3 | C_vt_003ABFEC::Func_78160 now returns bool (mov al,1). Needed: MenuAccept stand-in with this=ESI (use `this` twice after the opaque call), escape &g_textBank (otherwise the text-bank load is hoisted above the g_netSession byte store), g_netSession byte at +0x9A55 accessed via cast.
0x000B31D0 | 0x152 | NONMATCHING | 1 | COnlineScreen3ABE34::Slot0 (batch said 0x170; real end 0xB3322): switch (m_110) 0..6 laid out in jump-table order; callees in order. Game saves EBX and pads (push ecx) because its PollUserState call has this=EBX; our PollUserState (0xB3A80, itself NONMATCHING) has this=EDI. Fixing that callee's homes should fix this.
0x00164080 | 0x17e | not-attempted | 0 | out of budget (70-call). Decoded logic: CFlowRecord::Func_164080(CFlowCar*) finds first entry i (0..m_numEntries) with !entry[i].m_keep(+0x69 of entry, = +0x349 base) and i != m_cur; if none and numEntries==30 recycles slot m_1034 (advance if equal to m_cur; RemoveChild if node+0x10 set else unlink list link +0x14; clear +0x14,+0x18,+0x1c,+0x20; entry+0x64 = m_1034); else uses slot m_1034 for a new one; fills entry: +0x40 car, +0x0..0xC from car->+0x204 (+0x30 vec3) and car->+0x1cc float, +0x34=self, +0x10/+0x24=0, list link inserted into record+8 head, floats +0x48,+0x4c,+0x50,+0x54,+0x60 = 0, +0x44=0, bytes +0x68..6A=0; if car == record+0x1000 then m_cur = entry+0x64 and record+0x1044 = car->m_driver(+0x13F4)->+0x18D0; finally if i == m_numEntries: numEntries<30 -> ++numEntries, m_1034 = (m_1034+1)%30.

New matching rules
- A virtual Slot0 whose callee is aligned from another caller (Show) can flip the callee's pad with the Slot0 call edge: ALIGN_NEED on a stand-in called only from Slot0 turns Slot0 into a provider; no setting found that satisfies both (0x81140/0x81320).
- An unused scratch parameter still occupies EAX: `push eax` before a call whose arg is the caller's constant means the target has an (unused) EAX param (0x86B50 player).
- Escape &g_textBank in the driver when the original reloads it after char/bool stores to a raw-storage global.
- switch with explicit case order (5 then 4) reproduces a `sub 4; je / dec; jne` check where the first compare is for the later-laid-out case.

Split corrections
- 0xB31D0 size is 0x152 (ends 0xB3322, jump table at 0xB3324), not 0x170.

Merge items (include/ additions only)
- include/frontend/screenmgr.h: C_vt_003ABEEC::Func_86B50(int player) added; C_vt_003ABFEC::Func_78160 changed void -> bool (only harness stand-in, updated).
- include/frontend/C_vt_003AB4E0.h: C_vt_003AB4E0::BeginStepForward() (0xBDFF0, this=EAX) added.
- include/frontend/online/screens_C_vt_003ABE34.h: Func_B34F0 (0xB34F0 this on stack ret 4), Func_B3C40 (0xB3C40 this ESI), Func_B4350 (0xB4350 this EDI) added.
- Harness: C_vt_003ABE34.drv.cpp: Slot0 stand-in removed; stand-ins added for B34F0/B3C40/B4350.

symbols.csv rows
0x00086B50,C_vt_003ABEEC::Func_86B50,function,stdcall(this stack; player=EAX),medium,p57_hot,exit prompt result handler
0x00081140,C_vt_003AC03C::Slot0,function,thiscall,medium,p57_hot,virtual slot 0 phase 5 lobby list input
0x00078160,C_vt_003ABFEC::Func_78160,function,custom(this=EAX),medium,p57_hot,returns true; phase 5 menu input
0x000B31D0,COnlineScreen3ABE34::Slot0,function,thiscall,medium,p57_hot,virtual slot 0 dispatch on m_110
0x000B34F0,COnlineScreen3ABE34::Func_B34F0,function,stdcall(this stack),low,p57_hot,not decompiled
0x000B3C40,COnlineScreen3ABE34::Func_B3C40,function,custom(this=ESI),low,p57_hot,not decompiled
0x000B4350,COnlineScreen3ABE34::Func_B4350,function,custom(this=EDI),low,p57_hot,not decompiled
0x000BDFF0,C_vt_003AB4E0::BeginStepForward,function,custom(this=EAX),low,p57_hot,forward counterpart of BeginStepBack (0xBE030)

Context pack gaps
- 0x86B50's EAX param ("maybe[eax]") was not turned into a param; the player/EAX meaning had to be inferred from the Poll call.
- Pack listed the 0xB31D0 size as 0x170 (real 0x152).
- Pack gave no hint that ESI in 0x78160's MenuAccept call is CInput `this` (stand-in needed this=ESI).
