# Wave 3: game / world / profile / net / online / camera / vehicle (W3G)

Assignment `W3G_game_world_net` in `config/waves/wave3.json` (28 TUs). Work was cut off once by
an API session limit and resumed. The TUs were done in priority order: small and self-contained
functions first, large SSE or unresolved-callee functions last. Several TUs were not started.

## Result

`python tools/progress.py` after the work: 642 / 825 attempted (the baseline run at the start
was 309 / 396, but other wave-3 agents were landing work at the same time). No previously
matching function in any file was lost.
- The before/after diff first flagged `cg1/fs/savedevice`, `online/lobbyservices` and `online_007`.
- Re-running them on their own gives the same or better counts (savedevice 10/12, with
  0x1B4CF0 matching; online_007 12/12).
- So those flags were concurrent-build noise. None of the headers they include was touched.

| TU | Result | Notes |
|---|---|---|
| game/savegame | **12/14** | CSaveGame (0x420C88): three 0xEA00 save slots, checksum and XCalculateSignature; save-flow entry points |
| game/eventrecords | **4/5** (+6 large not attempted) | CEventRequest::Start, IsTeamEvent, FindEvent, SetupTracker. The mode handlers 0x5EC40-0x5FD30 (0.5-1.1 KB each) are stand-ins |
| hud/stylisedtext2d | not started | 2D draw-list builders, 16 KB of SSE. 0x5AA60 has 34 callers and is the same sprite-setup family as render/panelsprite/004 |
| world/worldstream | **15/18** | streamed-block pool and streamers. Not attempted: 0x19CF20, 0x19D100, 0x19D400, 0x19D7F0 (SSE), 0x19D870, 0x19D990 |
| world/eventdata | **3/3** (+2 not attempted) | CB3GameData::Shutdown/Configure/IsIdle. 0x18B250 (2.5 KB) and 0x18BC90 remain |
| profile/profile | **8/9** (of 48) | small accessors only. 0x1AF30 and 0x1AF40 (FloorF) are header-inline copies |
| profile/records | **6/6** (of 19) | leaderboard walkers, including MergeRecords 0x1F6F0 |
| frontend/render/panelsprite | **1/1** (of 3) | a front-end sprite set-up, not net code |
| frontend/render/panelexsprite | **1/1** (of 2) | same |
| frontend/render/barsprite | 0/1 (of 2) | 3 diff lines: load order |
| camera/camerashake | **3/3** (of 5) | the player flow's I04 blend object |
| world_010/002/004/009/008, trackbloom, world/vehiclefire, render/medalpilesprite, netsession, online/*, audio/engineemitter/008, C_vt_003A9384, vehicle/trackdebugdraw/008/009 | not started | |

Totals: **53 functions matched out of 61 attempted.**

## NONMATCHING functions

| Function | What differs |
|---|---|
| 0x18440 `CSaveGame::Load` | `mov ecx,0x127` and `add esi,0xe390` swapped before the profile copy (2 lines, 6 shapes tried) |
| 0x18510 `CSaveGame::Validate` | the shared `return 2` sits after the third test, and the one-pass loop walks a record pointer by 0x49C (about 15 shapes tried) |
| 0x5EA00 `CRaceSetup::ApplyCars` | in the online branch the game loads the car and colour in each arm (this build selects pointers); the team loops swap EAX/ECX/EDX |
| 0x19C740 `CWorldStream::Start`, 0x19CD10 `Update` | allocation in the release/acquire loops, and the constant 1 kept in EBX |
| 0x19D360 `CWorldStream::QueryB` | slot arrives in ESI without being saved; the mesh stand-in (this=EDI) is not reproduced |
| 0x1D490 `UpdateGoals` | the IsGoalDone stand-in (leaf, record=EDX kept live, goal=EDI) is not reproduced; the body is the same |
| 0xFB810 `CFeSpriteSetup::SetupBar` | g_barHeight is loaded before `this` |

## Matching rules learned

1. **The head of `savegame.cpp` (0x182E0) is a header inline.** It is `CurrentStateId(sm)`, which
   returns `m_current ? m_current->m_id : 0x6D6123044330FCCF`.
   - StartLoad and StartDelete inline it. Only then does the id comparison load into registers
     (`mov ecx,[eax+8]; cmp ecx,imm`).
   - The same idiom is very likely the fix for memorymanager.cpp's NONMATCHING 0x18B30
     (`SwitchSaveFlow`).
   - The state-machine `SetState` is also inlined, as a header inline (`ChangeState`, identical
     to series.h's `FlowSetState`), at 0x18810/0x189C0/0x18AC0/0x5E8C0.
2. **A local inline helper reproduces a loop's private register set.** Save's 8-character name
   copy matched only as `static inline CopyName(dst, src, n)`. The same loop written inline gave a
   different allocation and loop alignment.
3. **A sum of four dwords per step is VC's 4× unrolling of a plain loop.** 0x185C0 is
   `for (i < 0x3A04) sum += p[i];`. A hand-unrolled quad sum gives `[ecx-8]..[ecx+4]` with
   different registers.
4. **`memcmp(...) == 0` becomes `repe cmpsd`.** The game's `repe cmpsb; sbb; sbb` comes from
   `int d = memcmp(); if (d != 0) return false; return true;`.
5. **`memset(bools, 1, 3)` gives `mov eax,0x01010101` with a word store and a byte store.**
   A dead store before it is kept (0x18650).
6. **`kb = 4; for (3 blocks) kb += (size+1023)/1024;` reproduces the game's reassociated
   sum** (0x18650). A single expression does not.
7. **Store order of independent globals is a source-order permutation.**
   - Brute-forcing all 24 orders of 4 stores found the match (0x18910).
   - Address-taken globals keep their stores ahead of `this` loads. Taking their address in the
     driver fixed 0x5E8C0 (recipe 7).
8. **Branchless `p->state == 2 ? p : 0` keeps the null test after the dereference.**
   `if (p->state == 2 && p)` drops it. This is the worldstream ReadyB idiom
   (`(*p != 2) - 1 & p` in Ghidra).
9. **`x * 1.6f * scale` is folded unless the product is a separate statement.**
   `f = x * 1.6f; c = f * scale;` keeps both multiplies. A `do { } while` keeps a 5-iteration
   loop that a `for` fully unrolls (0x19C640).
10. **Scratch-register order for two pointer parameters when EAX is busy:** the first declared got
    EDX and the second ECX (0x19C640 `UnpackLight(p, light)`, 0x1BC90 `MarkGoals(record, mask)`).
    Swap the declaration order when they come out reversed.
11. **A switch whose middle arms `break` to a shared `return false`** reproduces the game's
    push-before-dispatch prologue (0x19CC60, 0x19CBB0). Returning from each arm does not.
12. **`switch (x) { case 1: return true; default: return false; }`** gives
    `dec eax; je; xor al,al`. `return x == 1` gives `neg/sbb/inc` (0x18BF50).
13. **CgsID passed by value as a two-word struct.** CCarSlots::Set (0x62DE0) pushes `colour, hi, lo`
    loaded as separate 32-bit values (EAX/ECX/EDX). An `__int64` loads them as an EDX:EAX pair.
    `SCarId { lo, hi }` matched the team-crash loop.
14. **Stand-ins need distinct bodies (ICF).** Two shift-to-ECX stand-ins with identical bodies
    folded, giving "addresses map inconsistently".

## Proposed config/symbols.csv rows

```
0x000182E0,CurrentStateId,func,"sm=EAX ret EDX:EAX; header inline",matched,src/game/savegame.cpp,
0x00018300,CSaveGame::Save,func,"this stack slot=EAX ret 0x10",matched,src/game/savegame.cpp,
0x00018440,CSaveGame::Load,func,"this stack slot=EAX ret 4",likely,src/game/savegame.cpp,NONMATCHING
0x00018510,CSaveGame::Validate,func,"this=ECX slot=EAX",likely,src/game/savegame.cpp,NONMATCHING
0x000185C0,CSaveGame::Checksum,func,"this=ECX slot=EAX",matched,src/game/savegame.cpp,
0x000185F0,CSaveGame::VerifySignature,func,"this=ECX slot=EAX ret AL",matched,src/game/savegame.cpp,
0x00018650,CSaveJob::Init,func,this=ESI,matched,src/game/savegame.cpp,
0x00018700,StartLoad,func,,matched,src/game/savegame.cpp,
0x00018790,StartDelete,func,,matched,src/game/savegame.cpp,
0x00018810,StopSaveFlow,func,,matched,src/game/savegame.cpp,
0x00018880,CSaveJob::Start,func,"this=EDX name=ECX resetProfile=EAX slot=EDI",matched,src/game/savegame.cpp,
0x00018910,LoadGame,func,"slot=ESI out on stack ret 4",matched,src/game/savegame.cpp,
0x000189C0,ResetSaveFlows,func,,matched,src/game/savegame.cpp,
0x00018AC0,CheckSaveFlow,func,,matched,src/game/savegame.cpp,
0x00420C88,g_saveGame,data,,likely,src/game/savegame.cpp,"3 x 0xEA00 save slots at +0x1C"
0x0044D680,g_progress,data,,likely,src/game/savegame.cpp,"0xE330 bytes; SRecords (profile/records.h)"
0x004AE1A0,g_options,data,,likely,src/game/savegame.cpp,"= g_game+0x7000, 0x40 bytes"
0x0005E8C0,CEventRequest::Start,func,this=EAX,matched,src/game/eventrecords.cpp,
0x0005EA00,CRaceSetup::ApplyCars,func,"this=EAX request stack ret 4",likely,src/game/eventrecords.cpp,NONMATCHING
0x0005EB90,IsTeamEvent,func,ret AL,matched,src/game/eventrecords.cpp,
0x0005EBE0,FindEvent,func,key=ESI,matched,src/game/eventrecords.cpp,
0x0005FF80,SetupTracker,func,request=EDX,matched,src/game/eventrecords.cpp,"was CreateTracker"
0x00062DE0,CCarSlots::Set,func,"all on stack ret 0x14",guess,,
0x00463AF0,g_eventRequest,data,,likely,src/game/eventrecords.cpp,"flow.h g_fe_463AF0 is +0, netsnapshot g_gameMode +4"
0x00464018,g_carSlots,data,,guess,,
0x004D4290,g_tracker,data,,likely,src/game/eventrecords.cpp,"= g_game+0x2D0F0"
0x0019C640,UnpackLight,func,"p=EDX light=ECX",matched,src/world/worldstream.cpp,
0x0019C6E0,CWorldStream::Reset,func,this=EAX,matched,src/world/worldstream.cpp,
0x0019C740,CWorldStream::Start,func,"all on stack ret 0xC",likely,src/world/worldstream.cpp,NONMATCHING
0x0019CA30,CWorldStream::Stop,func,"this stack ret 4",matched,src/world/worldstream.cpp,
0x0019CB40,CWorldStream::QueueNext,func,this=ESI,matched,src/world/worldstream.cpp,
0x0019CBB0,CWorldStream::StepB,func,this=EBX,matched,src/world/worldstream.cpp,
0x0019CC60,CWorldStream::StepA,func,this=ESI,matched,src/world/worldstream.cpp,
0x0019CD10,CWorldStream::Update,func,"this stack ret 4",likely,src/world/worldstream.cpp,NONMATCHING
0x0019CEE0,CWorldStream::SectionOfB,func,"this=ECX slot=ESI",matched,src/world/worldstream.cpp,
0x0019D360,CWorldStream::QueryB,func,"this=ECX slot=ESI ret 8",likely,src/world/worldstream.cpp,NONMATCHING
0x0019D3B0,CWorldStream::WalkB,func,"this=ECX slot=ESI ret 0xC",matched,src/world/worldstream.cpp,
0x0019D710,CWorldStream::ForEachB,func,"this=EDI ret 8",matched,src/world/worldstream.cpp,
0x0019D760,FixupTable,func,"table=EDX count=EDI",matched,src/world/worldstream.cpp,
0x0019D7A0,SStreamBlock::Fixup,func,"this=ESI count=EDI; tail-jumps FixupTable",matched,src/world/worldstream.cpp,
0x0019DA70,CStreamPool::AcquireA,func,this=EDI,matched,src/world/worldstream.cpp,
0x0019DAD0,CStreamPool::ReleaseA,func,"this=ESI block=EDI",matched,src/world/worldstream.cpp,
0x0019DB30,CStreamPool::AcquireB,func,this=EDI,matched,src/world/worldstream.cpp,
0x0019DB90,CStreamPool::ReleaseB,func,"this=ESI block=EDI",matched,src/world/worldstream.cpp,
0x00739B60,g_streamPool,data,,likely,src/world/worldstream.cpp,"= 0x60EA00+0x12B160"
0x007397B4,g_streamIndex,data,,likely,src/world/worldstream.cpp,"= 0x60EA00+0x12ADB4"
0x007397C8,g_worldStreams,data,,likely,,"0x1CC-byte CWorldStream array (0x199646)"
0x00494EF8,g_streamOwner,data,,likely,src/world/worldstream.cpp,
0x0018BD60,CB3GameData::Shutdown,func,this=EAX,matched,src/world/eventdata.cpp,
0x0018BED0,CB3GameData::Configure,func,"this=EAX kind=ECX value=EDX flag stack ret 4",matched,src/world/eventdata.cpp,
0x0018BF50,CB3GameData::IsIdle,func,this=EAX,matched,src/world/eventdata.cpp,
0x0001BA90,SelectedTrackA,func,,matched,src/profile/profile.cpp,
0x0001BAB0,CarAOf,func,record=EAX,matched,src/profile/profile.cpp,
0x0001BB80,SelectedTrackB,func,,matched,src/profile/profile.cpp,
0x0001BBA0,CarBOf,func,record=EAX,matched,src/profile/profile.cpp,
0x0001BC90,MarkGoals,func,"record=ESI mask=EDX",matched,src/profile/profile.cpp,
0x0001BCC0,IsTrackOpen,func,"CgsID on stack ret 8",matched,src/profile/profile.cpp,
0x0001BD10,ProfileCar,func,,matched,src/profile/profile.cpp,
0x0001CE70,UpdateUnlockedCars,func,record=EDI,matched,src/profile/profile.cpp,
0x0001D490,UpdateGoals,func,record=EDX,likely,src/profile/profile.cpp,NONMATCHING
0x0001B5C0,ResetProfile,func,record=EBX,guess,,"returns AL=1"
0x0001BD50,SProfileRecord::Stamp,func,this=ESI,guess,,
0x0001BE60,ApplyProfile,func,record=EAX,guess,,
0x0001EB00,HasResultFor,func,"table=ECX player=EDX",matched,src/profile/records.cpp,
0x0001EE50,ResetRecords,func,records=ESI,matched,src/profile/records.cpp,
0x0001EF80,TrackRecords,func,"stdcall",matched,src/profile/records.cpp,
0x0001EFB0,EventRecords,func,"stdcall",matched,src/profile/records.cpp,
0x0001F680,ClearRecordPlayers,func,records=EAX,matched,src/profile/records.cpp,
0x0001F6F0,MergeRecords,func,"stdcall (saved, live)",matched,src/profile/records.cpp,
0x000FA780,CFeSpriteSetup::SetupPanel,func,"this stack size=ECX pivot=EDX anchor=ESI ret 4",matched,src/frontend/render/panelsprite.cpp,
0x000FAD30,CFeSpriteSetup::SetupPanelEx,func,"as SetupPanel, ret 0xC",matched,src/frontend/render/panelexsprite.cpp,
0x000FB810,CFeSpriteSetup::SetupBar,func,"width=XMM1 pivot=ECX anchor=EDX ret 0x10",likely,src/frontend/render/barsprite.cpp,NONMATCHING
0x0015B670,C_vt_003AA118::Reset,func,slot 0,matched,src/camera/camerashake.cpp,
0x0015B690,C_vt_003AA118::Start,func,"this=EAX mode=ECX a=EDX",matched,src/camera/camerashake.cpp,
0x0015B6D0,C_vt_003AA118::Begin,func,"slot 2 ret 4",matched,src/camera/camerashake.cpp,
```

## Split corrections

- **render/medalpilesprite, render/panelsprite, render/panelexsprite and render/barsprite (0xFA4E0-0xFBCE0) are front-end 2D sprite code, not
  networking.** Each pairs a set-up function with its draw callback (+0x3C), like
  render_010's `SetupText`/`DrawFeTextSprite`. They belong under `frontend/render`.
- **hud/stylisedtext2d belongs to the same family:** 0x5AA60 is a text sprite set-up with three draw
  callbacks (0x5AC20, 0x5B670, 0x5C380).
- **0x19D450 is not a function.** Ghidra split 0x19D400 (0x309 bytes) in the middle.
- **0x1AF30 and 0x1AF40 at the head of profile/profile are header-inline copies.** 0x1AF40 is
  `FloorF`. The worldstream range also holds a second object: 0x19D870 and 0x19D990 work on
  `CStreamPool`, which the split may want as its own TU.
- **The `camera/camerashake` and `C_vt_003A9384` objects are CPlayerFlow members** (the I04
  5-slot objects at +0x500/+0x520 and +0xAB0), not camera code.

## Merge items

1. Move `CurrentStateId` and `ChangeState` from `include/game/flowstate.h` into
   `cg1/statemachine.h`.
   - Drop `track/series.h`'s `FlowSetState`, which is the same function.
   - Re-try memorymanager.cpp 0x18B30 with `CurrentStateId(&g_saveFlow) == kStateSlaveSaving`.
2. `include/game/savegame.h` duplicates some existing names; each should become one symbol:

   | In savegame.h | Is the same as |
   |---|---|
   | `SProfileRecord` | `racestats.h`'s `CGoalSet` (`goalCounts` = `values`, +0x344) |
   | `g_goalSet` | the live profile record (0x44CFBC) |
   | `g_options` | `g_game+0x7000` (b3game.h's `padSwitch` at +0x702C lies inside it) |
   | `MergeProgress` | profile/records's `MergeRecords` (0x1F6F0) |
   | `SGameProgress` | `SRecords` |
3. `SCarId`: the car-slot code passes car ids as `{lo, hi}` structs. Decide whether CgsID
   should be such a struct in that API.
4. `camera/flowblend.h`'s `SFlowView` (+0x250, +0x2DC, +0xC20, +0xC44) and the I04 blend
   interface belong in `race/playerflow.h`'s `CPlayerFlow`.
5. `frontend/barsprites.h`'s `CFeSpriteSetup` methods are `CFeSpriteDef` members
   (`frontend/feicons.h`).
6. `world/eventdata.h` gained `m_560`, `m_file` (+0x578), `m_kind`, `m_580` and three methods.
   `g_pickupState` (0x73A164) is world-object data.
7. The status-table banks are used as `CLock`s by worldstream and pickups:

   | Records | User | Banks |
   |---|---|---|
   | r180/r4a0 | pool A | mode ≠ 2 / mode 2 |
   | r220/r5d0 | pool B | mode ≠ 2 / mode 2 |
   | r340/r800 | the environment's lock | |

   `TryAcquire` is called with the table's `mode` as the owner id.

## Friction

- Concurrent agents make the global baseline unreliable: files flicker between runs. Compare
  per-file, and re-run any file that "regressed" on its own.
- Harnesses that need `g_statusTable` without its vtable use the `/ALTERNATENAME` storage trick,
  the same one used for `g_menuFlow`.
- `tools/variants.py` writes `src/<dir>/_variant_N.cpp`. A concurrent `progress.py` can pick
  these files up.
