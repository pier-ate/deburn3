Batch p239_game report

va         | size  | status         | attempts | note
0x0005EC40 | 0x457 | NONMATCHING    | 7  | PickEventCar (src/game/eventrecords.cpp). Frame 0x2F0 vs game 0x300 (game keeps name/prefix/joined buffers apart), loop index/hi in EBP/EBX in game, other homes rotated. Structure otherwise decoded. Convention: __stdcall SCarId (EDX:EAX) f(picks=EAX, stage=ECX, request, slot) ret 8.
0x0005F0A0 | 0x3DB | NONMATCHING    | 4  | SetupSingleRace (real code now; driver stand-in removed). Same instruction sequence; only register homes of stage/picks/loop index rotated (game EDI/ESI/EBP, picks+index spilled around colour loop).
0x00026D30 | 0x423 | not-attempted  | 0  | budget. Decoded outline below.
0x0002A720 | 0x451 | not-attempted  | 0  | budget (needs SNetSlot/ProfileAdd types; Func_2A720 already declared in modec.h and called by gamemodes_013 as bool).

REGRESSION (needs coordinator attention): 0x0005F4A0 SetupMultiRace was MATCH before; now differs only in the hi/lo load order of data->track in the inlined track lookup.
Cause bounded: with PickEventCar's body replaced by a stub, SetupMultiRace MATCHes again (SetupSingleRace also stubbed). Not caused by: FindTrackIndexInList inline budget (forceinline tried), noinline on PickEventCar, real vs stand-in CgsIDFromString. Annotation on 0x5F4A0 changed to NONMATCHING; progress.py will show it as 4/11 (Start, IsTeamEvent, FindEvent, SetupTracker).
Suggest: permuter on PickEventCar, or revert PickEventCar to the stub if the 0x5F4A0 match matters more.

New matching rules / observations
- Two inlined copies of CIdList::Contains in one function can differ: the game calls Contains out of line (EAX=this, ret 8) in the first loop and open-codes the same scan in a later loop (InVehicleList-style helper vs real call).
- CgsID returned in EDX:EAX but stored lo-then-hi by the caller = the callee returns an 8-byte struct (SCarId), not __int64 (which stores hi first).
- Callee-pop (`ret 8`) free function with EAX/ECX register args: declare __stdcall (not a member with this=null-checked).
- Concatenated name buffers: CgsIDToString(a, buf); CgsIDToString(b, buf+4); CgsIDFromString(buf) needs char[32].
- 0x244BB1 is _strnicmp (harness/assets/crtstr.h calls it strncmp; its stand-in is named strncmp). Driver defines _strnicmp stand-in separately.

0x26D30 outline (C_vt_003A9D50::Func_26D30, shared slot 2 of 0x3A9048/0x3A9770/0x3A9FB8; likely belongs to CModeSlots):
 Func_27700(); switch (m_40) { case 2: (laid out first) music setup: g_sfxMixFlagsB |= 4; g_musicPlayer.m_fade = g_sfxScaleD; g_musicFlag_40FBAE = true; old = g_musicPlayer.m_mode; if (old != 5) { m_mode = 5; switch(old-1){4: if (m_state != 13) {a=b=false;} } ; if (m_state != 1) { if (a) {Func_155330(); if (m_mode==3) goto L;} if (b) { if (IsIdle() || !IsReady()) {Restart(); restarted=true;} if (m_d0) m_state=0xB; else {Func_153230(); m_state=0;} } L: if (m_mode==4) { Func_1552E0(); if (!restarted && (!g_sfxAltMixer || m_566 || !IsReady())) Restart(); m_state=0; } } } m_48 = -1.0f; if (!V46()) for racers: if (f1350 < 0) f1350 = 4.5f; local players loop: if (racerPool[i].(+0x1398 stride 0x27E0)==3) { g_playerFlows[i].Notify(0x12,0); byte(+0x2825)=1 } else all=false; if (all) {m_40=3; if(!g_752D33) {g_session->slot7(); Func_61FC0(&g_frontEndRequest); inlined g_menuFlow SetState(0x94413EA3518C496C,0)}} else if (g_race.feLocalPlayer==-1 && !g_752D33) { scan 2 pads: if (g_raceViewReset[i] && g_input.ButtonAPressed()) g_race.fe2E1E4=i } ; case 1: SetModeOol(4); m_48=-1; if (m_05) { SetState(0x94413E497BA7576B,0); if (g_entityClockFlag) {g_entityMgr clock Update; flag=false} g_752D30=true; m_05=false; if (V46()) {V07(); racers f1350 fix} } else if (V46() && g_worldTime > racerPool[0].(+0x1350)) m_40=2; } tail: for racers: CB3Score::Update (racer+0x10D0).
 The jump table 0x27154 (5 entries) has mode4 -> 26DB0, the others -> 26DB9.

0x2A720 outline: Func_FCE80(0); CSnapSession slots; PackPeer(g_block73B8A0); two vcalls (slots 57/58) on g_session->+0x1B8; per-player copy of 0x38 bytes into player+0xB88 with flag bits at +0xB78; CRacerEndBlock::Func_198250(true, g_racers); then profile/ApplyProfile/ProfileAdd/RefreshMenuLists when it succeeds.

Split corrections: none.

Merge items (headers)
- None edited in include/. src/game/eventrecords.cpp defines SStageRec / SCarPick (TODO(header): CEventRequest +0x118 stage table; SEventEntry +0x00 = SCarPick[6]) locally; extern g_mode4D4BD8 (0x4D4BD8) is declared locally and in src/audio/audio_004.cpp.
- New non-static functions: PickEventCar (0x5EC40, src/game/eventrecords.cpp). SetupSingleRace now defined in src (was declared only).
- Harness: harness/game/eventrecords.drv.cpp (PickEventCar call, Contains/_strnicmp/g_vehicleList/g_feRandom, g_mode4D4BD8 storage, removed SetupSingleRace stand-in), new harness/game/eventrecords.cgsid.cpp (CgsIDToString copy + crtstr.h helpers), new harness/game/eventrecords.sprintf.nogl.cpp. Backups of the pre-edit src/driver are not kept (src was only appended to).

symbols.csv proposals
0x0005EC40,PickEventCar,func,stdcall picks=eax stage=ecx request+slot=stack ret 8 (returns EDX:EAX SCarId),guess,src/game/eventrecords.cpp,random car for a slot of an event
0x0005F0A0,SetupSingleRace,func,stdcall request=ebx stage=stack ret 4,guess,src/game/eventrecords.cpp,single event set-up
0x004D4BD8,g_mode4D4BD8,data,CGameMode,guess,src/audio/audio_004.cpp,rules object of the single-race set-up case 1
0x00244BB1,_strnicmp,func,cdecl,guess,libcmt,called by 0x5EC40 (crtstr.h labels it strncmp)

Context pack corrections
- 0x5EC40/0x5F0A0 were listed as taking (ecx,eax) with unknown types; the pack did not say the picks array is the FindEvent result (SEventEntry starts with 6 records of stride 0x98).
- Pack labels 0x244BB1 __strnicmp but harness/assets/crtstr.h stands it in as strncmp.
- Pack function sizes for 0x5F0A0 (0x3F8 vs 0x3DB) and 0x26D30 (0x438 vs 0x423) differ from the disassembly extents (already noted in pack).
