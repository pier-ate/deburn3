Report p3_gm (src/gamemodes/gamemodes_007.cpp, harness/gamemodes/gamemodes_007.drv.cpp). TU now 33/36 matching in the harness (was 23/24); 12 assigned.

va | size | status | attempts | note
0x00025C50 | 0x65 | MATCH | 2 | C_vt_003A99A8::OnV29 (slot 29); arg2 of 0x125100 is *(car+0x204)+0x10 (pointer value), not an address
0x00027A60 | 0x66 | MATCH | 1 | SModeSlot::Check, real body replaces the driver stand-in
0x00025F40 | 0x69 | MATCH | 1 | C_vt_003A99A8::OnV33 (slot 33)
0x000249D0 | 0x6c | MATCH | 1 | C_vt_003A9048::OnV26 (slot 26, stack arg unused, ret 4)
0x00026C20 | 0x73 | NONMATCHING | 8 | C_vt_003A9170::Func_26C20; only g_session lands in EAX instead of EDX before the OnQuit vcall (vtable then EDX instead of EAX); tried local mode ptr, ModeIface, volatile local, CSessionView cast, typed owner local, session local (best, 5 diff lines)
0x00025A30 | 0x7e | MATCH | 2 | C_vt_003A99A8::OnV23 (slot 23, ret 8); needed Func_273F0 stand-in with this=ECX via shift trick
0x00025FD0 | 0x7f | MATCH | 1 | C_vt_003A9170::V01 (slot 1)
0x000279C0 | 0x97 | NONMATCHING | 3 | SModeSlot::Release; body identical, the original has one dead push edi/pop edi pair (all jump offsets +1); tried racer-pointer vs player-index locals, hoisted car pointer
0x00027920 | 0x9c | MATCH | 8 | SModeSlot::Activate; needed Notify through a (CStateMachine*) cast inside each arm of if/else (two calls) so the vcall + merged tail match; stand-in CHudPlayer::SetState needs this=EDI, state=EAX
0x00024E30 | 0xa8 | MATCH | 2 | C_vt_003A9D50::OnV26 (slot 26, ret 4); declare int count before int best
0x000277E0 | 0xb2 | MATCH | 3 | C_vt_003A9048::V03 (slot 3, shared with 9170/93E8/9650); slot 66 is read as bool via CModeIface66; pad ptr must be computed before the g_752D33 test
0x00025970 | 0x99 (batch said 0xb4) | MATCH | 2 | C_vt_003A99A8::OnV25 (slot 25, ret 0x10); jump table 6 cases (kind 1..6)
Counts: 10 MATCH, 2 NONMATCHING, 0 not-compiling, of 12 assigned. 0x278B0 (OnRaceEvent, not assigned) still differs as before (this=EDI/b=ESI rotation, and slot 65 is tested as bool: test al,al).

New matching rules
- A virtual slot the base declares void but the game uses as bool (slot 66 -> test al,al): add a view class deriving CModeIface with the extra dummy slots and a bool slot (CModeIface66 in modes007.h). A pointer-to-member cast ((this->*v66)()) gets devirtualised to a direct call; the __thiscall keyword is rejected (C4234).
- Notify/vcall on a g_playerFlows[player] element with a variable index: ((CStateMachine *)&g_playerFlows[player])->Notify(...) written in each if/else arm gives the original's push 9 / push 0xb diamond with one shared vcall; a ternary argument gives setcc/lea, a local flow pointer different scheduling.
- A stand-in whose this is never read (CPad::Button19Press) makes the caller drop the register; read this first (g_sink = g_sink2 << (int)this) to pin ECX, which also stops a spill of the pad pointer in the caller.
- Stand-in with this=EDI and arg=EAX (CHudPlayer::SetState): use the arg only before the first opaque call, then use this fields >=2 times after it, with inline __asm xor esi, esi before the first call. Using the arg after the call puts it in EDI and this in ESI.
- Stand-in with arg in EDI and this/id on the stack (CStateMachine::SetState 0x146E0): give a later local (int t) more uses than arg; inline asm xor esi flipped the whole convention.
- Callee with two zero constants in ESI/EDI (0x10DCA0): declare them as the leading params, with the stack params pinned (CONV_STACK), and use each twice after an opaque call.
- A dead push edi/pop edi pair in the original prologue (Release 0x279C0) was not reproducible with local/pointer rewrites.

Split corrections
- 0x25970 is 0x99 bytes (ends 0x25A09); the 0x25A0C jump table follows. The batch size 0xb4 includes the table (6 dwords = 0x18) plus padding.

Merge items for header owners (all additions)
- include/gamemodes/modes007.h: added class C_vt_003A99A8 : CModeSlots (OnV23/OnV25/OnV29/OnV33, Func_25CC0, Func_27500, m_4c/m_4d); CModeSlots::Func_273F0; C_vt_003A9048::V03 (virtual) and OnV26; C_vt_003A9170::V01 (virtual) and Func_26C20; C_vt_003A9D50::OnV26 and Func_24F10; CModeIface66/ModeIface66; externs g_64ACE8, g_463C78, g_752D81; Func_10DCA0, Func_61FC0 declarations. It now includes gamemodes/modec.h.
- include/audio/sound3d.h: CSlotCar::Func_125100(int, float, void *) (this=ESI, ret 0xC).
- NEW include/hud/hudplayer_min.h: minimal CHudPlayer/CHud for TUs that cannot include hud/hudwidget.h (include/cg1/twod.h declares "long __stdcall D3DDevice_SetPalette" which clashes with <D3D8.h> pulled in by savegame.h etc.). Merge item: fix twod.h (or the include order) and then drop the min header. Guarded by HUD_HUDWIDGET_H so it is inert next to the full header.
- include/gamemodes/gamemode.h: V66 should be virtual bool (the game tests AL), and slots 23/25/26/29 take arguments (V23(CRacer*,CRacer*) ret 8; V25 4 args ret 0x10; V26(CRacer*) ret 4; V29(CRacer*) ret 4); currently worked around with non-virtual members plus PIN_METHOD in the driver.
- include/frontend/online/screens_C_vt_003ABF34.h: g_onlineActivePlayer is a signed char array in the game (indexed [(char)i]) but declared as a scalar. COnlinePlayerInput at 0x4AE724 (stride 0x188) is a CPad (Button19Press is called with this=&g_onlinePlayers[idx]); a cast is used.
- include/gamemodes/modes007.h C_vt_003A9170 should derive CModeSlots (V01 calls ResetSlotsAndFlag, fields +0x4C..+0x53 used); currently static_cast through CGameMode and RawField.
- 0x4D0770 is g_playerFlows[1] (pack called it g_race+0x295D0 CInput).

Proposed config/symbols.csv rows
0x00025C50,C_vt_003A99A8::OnV29,function,thiscall(this=ECX; racer on stack; ret 4),medium,p3_gm,slot 29 of 0x3A99A8/0x3A9B18 (ICF); lifts boost and tags the player car
0x00025F40,C_vt_003A99A8::OnV33,function,thiscall(this=ECX; id on stack; ret 4),medium,p3_gm,slot 33 of 0x3A99A8
0x000249D0,C_vt_003A9048::OnV26,function,thiscall(this=ECX; unused racer on stack; ret 4),medium,p3_gm,slot 26 of 0x3A9048; retires local racers not yet out when under 300 s left
0x00026C20,C_vt_003A9170::Func_26C20,function,custom(this=ECX),medium,p3_gm,sets m_51 and leaves to the front end (g_menuFlow state 0x94413EA3518C496C); caller 0x675F5
0x00025A30,C_vt_003A99A8::OnV23,function,thiscall(this=ECX; a b on stack; ret 8),medium,p3_gm,slot 23 of 0x3A99A8/0x3A9B18 (ICF)
0x00025FD0,C_vt_003A9170::V01,function,thiscall(this=ECX),medium,p3_gm,slot 1 shared by 0x3A9170/0x3A93E8/0x3A9650/0x3A9C40 (ICF)
0x00024E30,C_vt_003A9D50::OnV26,function,thiscall(this=ECX; racer on stack; ret 4),medium,p3_gm,slot 26 of 0x3A9D50
0x000277E0,C_vt_003A9048::V03,function,thiscall(this=ECX),medium,p3_gm,slot 3 shared by 0x3A9048/0x3A9170/0x3A93E8/0x3A9650 (ICF); per-player Notify 7/8 from pad input
0x00025970,C_vt_003A99A8::OnV25,function,thiscall(this=ECX; 4 args on stack; ret 0x10),medium,p3_gm,slot 25 of 0x3A99A8/0x3A9B18 (ICF); switch kind 1..6 drains boost
0x00025CC0,C_vt_003A99A8::Func_25CC0,function,custom(this=ECX; racer=EAX; other on stack; ret 4),low,p3_gm,not decompiled
0x000273F0,CModeSlots::Func_273F0,function,thiscall(this=ECX; a b on stack; ret 8),low,p3_gm,slot 23 of 0x3A9770/0x3A9D50/0x3A9FB8; not decompiled
0x00027500,C_vt_003A99A8::Func_27500,function,thiscall(this=ECX; 4 args on stack; ret 0x10),low,p3_gm,slot 25 of 0x3A9770/0x3A9D50/0x3A9FB8; not decompiled
0x00024F10,C_vt_003A9D50::Func_24F10,function,custom(this=EAX; racer on stack; ret 4),low,p3_gm,not decompiled
0x0010DCA0,Func_10DCA0,function,custom(ESI=0 EDI=0; 3 stack args; ret 0xC),low,p3_gm,src/vehicle/crashprops.cpp
0x00125100,CSlotCar::Func_125100,function,custom(this=ESI; 3 stack args; ret 0xC),low,p3_gm,src/traffic/C_vt_003B1188.cpp
0x00061FC0,Func_61FC0,function,stdcall(1 stack arg; ret 4),low,p3_gm,src/frontend/loadscreen.cpp

Pack errors / gaps (for tools/ctxpack.py)
- 0x4D0770 (g_playerFlows[1]) was labelled g_race+0x295D0 CInput; g_playerFlows is at 0x4CFB20 with stride 0xC50.
- 0x25970 size: pack said 0x99 against the batch 0xb4 (0x99 is right).
- convprobe shows a stack slot at +0x14 for 0x10DCA0 that is not an argument (the two xor esi/edi zeros are register args).
- Missing from the pack: CgsID is unsigned __int64 (pushed hi then lo); 0x3A99A8 has no class; slot 66 bool is only visible from the asm; hudwidget.h cannot be included next to D3D8.h.
- tools/variants.py shares build/variants/<tu>/ output names between agents and leaves src/<dir>/_variant_*.cpp behind if it times out (a foreground call over 120 s); I deleted mine.
