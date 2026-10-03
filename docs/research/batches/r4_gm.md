r4_gm report (6 functions assigned; 6 harness MATCH; none left unattempted)

va         | size | status | attempts | note
0x00023BB0 | 0x19 | MATCH | 1 | MinF out-of-line copy (HEADER_INLINE marker in C_vt_003AAE48.cpp; driver calls it under inline_depth(0), cdecl, from ClampTop)
0x00028F10 | 0xbd | MATCH | 2 | C_vt_003AA240::OnSlot29(CRacer*) (vtable slot 29). Max (0x11510) is called out of line: needs #pragma inline_depth(0) (placed BEFORE the // FUNCTION line, otherwise harness derives symbol "inline_depth") and raw casts instead of inline accessors
0x000296C0 | 0xbf | MATCH | 3 | C_vt_003AA240::OnV23(CRacer*,CRacer*) (slot 23). Needs the callee 0x29DF0 (CModeCOnline::Func_29DF0) pinned thiscall in the harness
0x0002A060 | 0xd5 | MATCH | 8 | CModeCOnline::Func_2A060(bool request /*AL*/, bool finish /*stack*/), this=ESI
0x0002AC30 | 0xdb | MATCH | 6 | CModeCOnline::Func_2AC30(), this=ESI
0x0002B4C0 | 0xf9 | MATCH | 5 | int __stdcall Func_2B4C0(float key, int id)

gamemodes_013: 56/60 (was 51/55); remaining 4 are earlier NONMATCHING (OnV20 x2, ReceiveSnapshot, V52). C_vt_003AAE48: 7/8 (was 6/7). gamemodes TUs otherwise unchanged.

New matching rules
- A callee the game calls out of line although it is a header inline asm helper (Max 0x11510, MMX asm): wrap the function in #pragma inline_depth(0) and write field accesses as raw casts (inline accessor helpers would also be outlined). Put the pragma above the // FUNCTION line.
- 0x2AC30: nesting `if (m_40 > best) take; else if (m_40 == best && id < cur) take;` (duplicated take body) changed register assignment (best->EDI, count->EBP) versus the single || condition. Same logic, different allocator priorities.
- 0x2A060: two adjacent byte stores to globals (g_752D80 then a g_race byte) were emitted in a fixed order that ignored source order, symbol name, definition order and declaration order. What fixed it: chained assignment `g_752D80 = RaceFlag2E1EC() = false;` (RaceFlag2E1EC is a byte at g_race+0x2E1EC accessed through a cast), plus &g_race in the harness escape list.
- 0x296C0 shape: `if (a == pool0) { if (!a->finished && b->finished) {...} } if (!a->finished && b->finished) {...}` reproduces the jne-to-end threading; an early return duplicates the tail.
- A free function with stack args and `ret 8` (0x2B4C0) was declared __stdcall (plain cdecl gives `ret`).
- A global the original loads late (0x73B938, 0x2AC30) is hoisted above preceding stores unless its address escapes in the harness (added to harness_escape2).
- Inlined FindSlot with the null test (0x2B4C0) vs without (0x2AC30 derefs a possible null: `xor eax,eax; mov cl,[eax+0x4C]`): write the check only where the original has it.

Split corrections: none.

Merge items (all additive, already applied)
- include/gamemodes/gamemode.h: CModeCOnline gained non-virtual Func_29DF0(CRacer*,CRacer*) [0x29DF0, this=ECX, ret 8, slot 23 base, not decompiled], Func_2A060(bool,bool), Func_2AC30(); C_vt_003AA240 gained non-virtual OnSlot29(CRacer*) and OnV23(CRacer*,CRacer*). MERGE: give CGameMode::V23 / V29 these signatures.
- include/gamemodes/modec.h: externs g_73B8AC (float), g_73B938 (int), g_4D538C (declared but unused now; the source uses RaceFlag2E1EC() accessor), g_race_4D0767, g_race_4D13B7, g_40FC80; int __stdcall Func_2B4C0(float,int). MERGE: 0x4D538C is CRaceObj +0x2E1EC (member bool), 0x4D0767/0x4D13B7 are g_race+0x295C7/+0x2A217; 0x73B8AC/0x73B938 are CRacer(pool[0]) +0x16DC/+0x1768 fields; 0x4D53B4 is g_race.state (already a member).
- The 0x2A060 read of the pad record at 0x4AE764+active*0x188 (short) is a raw cast over g_race.input.pads[0]+0x40 (CPad +0x40 inside menu repeat state; field not named).
- harness/gamemodes/gamemodes_013.drv.cpp: added IsShowingReplay stand-in, Func_29DF0 stand-in (pinned), qsort stand-in (PIN_FUNC), &g_race and &g_73B938 to escape lists; harness/gamemodes/C_vt_003AAE48.drv.cpp: ClampTop caller for MinF.
- Possible cleanup: the harness's g_race2E1EC was renamed g_4D538C in header/driver (unused leftover decl in modec.h is harmless).

Proposed symbols.csv rows (addresses not already present)
0x00028F10,C_vt_003AA240::OnSlot29,func,"thiscall; racer on stack ret 4",matched,gamemodes_013,"slot 29 of 0x3AA240: first-retire handling; calls Max out of line"
0x000296C0,C_vt_003AA240::OnV23,func,"thiscall; racers a,b on stack ret 8",matched,gamemodes_013,"slot 23 of 0x3AA240: finished-racer boost/score handling then base 0x29DF0"
0x0002A060,CModeCOnline::Func_2A060,func,"this=esi a=al b=stack ret 4",matched,gamemodes_013,"online leave handshake driven by m_50 and g_race+0x2E1EC"
0x0002AC30,CModeCOnline::Func_2AC30,func,"this=esi",matched,gamemodes_013,"clears lobby slots, picks slot 0 player (best value, lowest id), stops the race clock"
0x0002B4C0,Func_2B4C0,func,"stdcall float,int ret 8",matched,gamemodes_013,"place of (key,id) among lobby players sorted by CompareRankEntriesF; 7 if absent"
0x0073B8AC,g_73B8AC,data,,guess,gamemodes_013,"float: racerPool[0]+0x16DC local score key used by 0x2B4C0"
0x0073B938,g_73B938,data,,guess,gamemodes_013,"int: racerPool[0]+0x1768 compared in 0x2AC30"
0x004D538C,g_race+0x2E1EC,data,,guess,gamemodes_013,"bool race flag tested and cleared by 0x2A060"
0x0040FC80,g_40FC80,data,,guess,gamemodes_013,"bool set by 0x2A060 when CanRestart is false"
(0x00023BB0 MinF is already in symbols.csv.)
