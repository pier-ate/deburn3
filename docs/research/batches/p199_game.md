Batch p199_game report

va         | size  | status      | attempts | note
0x0005DD40 | 0x28f | NONMATCHING | 8 | DrawFadeQuads (placeholder name). Shape right (and esp,-16 frame, ret 0x24, dir=EAX span=ECX, base = first stack param) but frame 0x94 vs 0xA4: the game keeps the loop Lerp result in its own slot [esp+0xA0] and schedules the det loads differently. src/game/game_010.cpp; driver entry HarnessEntryFade.
0x00017450 | 0x2e9 | NONMATCHING | 8 | CRaceStage::StartRace. 2 differing lines: first loop's pointer increments swapped (add edx,8 / add eax,0x27E0). Loops 2 and 3, call set-up and tail match.
0x0005F4A0 | 0x2f3 | MATCH       | 3 | SetupMultiRace (batch said 0x304; the disassembly ends at 0x5f793)
0x0005F7B0 | 0x353 | NONMATCHING | 8 | SetupTeamRace (batch said 0x364; ends 0x5fb03). Only EBP/EDI swapped for the track-id local (game lo=EBP, hi=EDI). Good permuter candidate.

Counts: 1 matched / 4 attempted / 4 assigned. TU progress: eventrecords 4 -> 5/9, gameobj 43/49 (+1 new NONMATCHING), game_010 0/3 (+1 new NONMATCHING). No previously matching function regressed (progress.py game_010, gameobj, eventrecords re-run).

New matching rules / findings
- Setup builders (0x5F4A0/0x5F7B0): the tail is `g_trackList.ids[FindTrackIndexInList(data->track)]` then strcat. 1P keeps the track reloaded in the tail (natural). 2P needs a local `CgsID track` assigned together with data->track in every arm plus `default: track = data->track;` to get the forwarded register form (20 diff lines -> only an EDI/EBP swap).
- Min() (core/maths.h, MMX) matches in 0x5F4A0 case 2. In 0x5F7B0 case 0 uses the plain `if (n > 4) n = 4` clamp and only case 1 uses Min(n, 4).
- CWorldEnv::Configure stand-in: copy the real switch body into the harness; a CONV_STACK stand-in did not reproduce the register convention.
- 0x17450 `this` has CRaceSetup layout: +0x08 track, +0x10 cars, +0x70 event, +0x78 colours, +0xA8 numA, +0xAC numB, +0xB0 numOpponents, +0xB4 trackPath, +0x1B8 mode, +0x1BC owner, +0x1C0 reset. The three car loops fill racerPool[] (stride 0x27E0), g_entityMgr+0x130790 = g_raceState.aiDrivers (0x2470) and g_entityMgr+0x13BDC0 = 0x74A7C0 (0x1AB0); slot fields: byte +0x69, CgsID +0x1970, category +0x1980. FindCarIndex is inlined there (called out of line in 0x5F4A0). Passing the colour as `const int &` into a __forceinline helper reproduces the late byte load (by value hoists it).
- Stand-in for 0x1AACB0 (mgr=EAX, ecx, edx, one stack arg, ret 4): declare `void __stdcall F(mgr, a, b, c)` with CONV_STACK(c) and separate volatile stores of mgr, a, b before the opaque call (a sum picked ECX/EAX swapped). Call-site load order follows the declaration order: to load ecx=+0xB0 before edx=+0xAC, declare (mgr, +0xAC, +0xB0, +0xA8).
- StartRace must be pinned (PIN_METHOD) in the driver: otherwise LTCG moves `this` to EAX (original ECX).
- 0x5DD40: the game's Lerp copy has no address spill (asm names a and b directly: `mov esi,[ebp+0xc]; mov edi,0x3ffb40`). A local HAND-ASM `LerpDirect` (asm referencing the reference params) reproduces it; core/vec4.h's Lerp spills (HUD copies). Consider adding it to vec4.h.
- 0x5DD40 params: declaring (dir, span, base, ...) put base in ECX and dir on the stack; declaring base first (base, dir, span, ...) gives dir=EAX, span=ECX and base as the first stack param like the game (R3: the first-declared of three scratch candidates is the one that leaves). The driver must call it from a noinline helper holding a written CVec4 (R11) for the two-register limit.

Split corrections
- None. 0x5F4A0 ends at 0x5F793 and 0x5F7B0 at 0x5FB03 (the batch sizes included alignment padding).

Merge items (shared headers, additions only)
- include/game/eventrequest.h: added CEventRequest::NumOpponents() (+0x18) and WorldEnvValue() (+0x14C).
- Declared locally (no header yet): in src/game/eventrecords.cpp g_multiRules0..3 (0x4D4B40, 0x4D4B8C, 0x4D4C28, 0x4D4C9C) and g_teamRules0..3 (0x4D4E54, 0x4D4EA0, 0x4D4CF4, 0x4D4DFC) as CGameMode, and g_worldEnv (CWorldEnv at 0x734FC0, the same address as g_vehicleModelSet; world/worldenv.h should get `extern CWorldEnv g_worldEnv;`). In src/game/gameobj.cpp: g_worldEnv and `void __stdcall EntityMgr_StartRace(CEntityMgr *mgr, int numB, int numOpponents, int numA)` (0x1AACB0, not decompiled; belongs in debug/entitymgr.h; the real roles are mgr=EAX, numOpponents=ECX, numB=EDX, numA stack, ret 4). In src/game/game_010.cpp: g_colourWhite (CVec4 {1,1,1,1} at 0x3FFB40) and Draw2DPoly (same signature as frontend/feicons.h).
- include/app/racetask.h: CRaceStage has CRaceSetup's data layout (StartRace casts `this` to CRaceSetup); merge with game/eventrequest.h's CRaceSetup (which lacks the +0x1C0 reset bool).
- Harness: harness/game/gameobj.drv.cpp now defines g_entityMgr as 0x140000 bytes of storage (was an empty class) and calls StartRace through a volatile CRaceStage * (pinned); new files harness/game/gameobj.startrace.cpp and gameobj.strncpy.nogl.cpp; harness/game/eventrecords.drv.cpp dropped its SetupMultiRace/SetupTeamRace stand-ins and gained FindCarIndex, CWorldEnv::Configure, g_carIds, g_vehicleCategory, g_worldEnv and the 8 rules objects; harness/game/game_010.drv.cpp gained Draw2DPoly, g_colourWhite, HarnessEntryFade.

Proposed config/symbols.csv rows (check which addresses are already present; none of the first five were found by address)
0x0005F4A0,SetupMultiRace,function,custom(eax=request),medium,p199_game,multi-car race set-up (mode 1); fills g_crashSetup1P
0x0005F7B0,SetupTeamRace,function,custom(eax=request),medium,p199_game,two-player race set-up (mode 2 rule != 4); fills g_crashSetup2P
0x0005DD40,DrawFadeQuads,function,custom(eax=dir ecx=span; 8 stack args; cdecl),medium,p199_game,quads faded along an axis between two tinted colours; callers 0x5B63F 0x5BFCA 0x5C334
0x00017450,?StartRace@CRaceStage@@QAE_NXZ,function,thiscall(ecx=this),medium,p199_game,copies the set-up's cars into racer/AI/opponent slots then starts mode and owner
0x001AACB0,EntityMgr_StartRace,function,custom(eax=mgr ecx=numOpponents edx=numB; numA stack; ret 4),low,p199_game,not decompiled; clears entity slot lists for numA/numB/numOpponents cars
0x004D4B40,g_multiRules0,data,-,low,p199_game,CGameMode inside g_race; SetupMultiRace rule 0
0x004D4B8C,g_multiRules1,data,-,low,p199_game,CGameMode inside g_race; SetupMultiRace rule 1
0x004D4C28,g_multiRules2,data,-,low,p199_game,CGameMode inside g_race; SetupMultiRace rule 2
0x004D4C9C,g_multiRules3,data,-,low,p199_game,CGameMode inside g_race; SetupMultiRace rule 3
0x004D4E54,g_teamRules0,data,-,low,p199_game,CGameMode inside g_race; SetupTeamRace rule 0
0x004D4EA0,g_teamRules1,data,-,low,p199_game,CGameMode inside g_race; SetupTeamRace rule 1
0x004D4CF4,g_teamRules2,data,-,low,p199_game,CGameMode inside g_race; SetupTeamRace rule 2
0x004D4DFC,g_teamRules3,data,-,low,p199_game,CGameMode inside g_race; SetupTeamRace rule 3
0x00734FC0,g_worldEnv,data,-,medium,p199_game,CWorldEnv (same address as g_vehicleModelSet)
0x003FFB40,g_colourWhite,data,-,medium,p199_game,CVec4 {1 1 1 1}

Context pack gaps
- 0x17450: callee 0x1aacb0 listed with no decl/stand-in without saying it is an undecompiled entity-manager method; arrays at 0x740B00/0x74C130 are g_entityMgr+0x130790/+0x13BDC0 (entitymgr.h SEntityLayout c[5]/d[5]) and CRaceStage's data layout is CRaceSetup, none of which the pack said (found by reading eventrequest.h/entitymgr.h).
- 0x17450 field matching did not map +0xA8/+0xAC/+0xB0/+0xB4 to SRaceSetupData because the this type was CRaceStage.
- 0x5DD40: pack shows 8 stack args as bare offsets without types; 0x3FFB40 is a {1,1,1,1} CVec4 with no symbol; callee 0x1c7710 is Draw2DPoly (feicons.h), shown as "?".
- No stand-in shown for CWorldEnv::Configure or EntityMgr_SetTrack although "can be included" suggests one.
