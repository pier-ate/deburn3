# Wave 3: gameplay TUs (traffic, AI, game modes, physics, score)

Results of wave 3's `W3H_gameplay` assignment, plus the wave-2 leftovers in the same areas.
Flags: `/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL`. Scratch helpers are in `build/agent_w3h/`
(`try.sh`, `realign.py`, `fullcmp.py`, `regcalls.py`).

**36 functions attempted, 27 match**. `progress.py` went from 374 to 639 matched across the tree
(all agents) (plus the 4 that were already matched in these files). The
session was interrupted once by an API limit. TUs listed as "not started" were not reached.

## Per-TU results

| TU | Matched | Notes |
|---|---|---|
| `traffic/traffic_005` | 0/3 | `ReactToRacers` 0x1A9170, `DodgeAhead` 0x1A9360, `DodgeBehind` 0x1A9600. All NONMATCHING: register allocation. The game calls `CVec4::Dot` out of line (0x13C60) in 0x1A9600 |
| `traffic/trafficvehicle` | 2/2 attempted | `CB3TrafficVehicle::Remove` 0x1A75A0 (recursive through the trailer), `ReleaseRoute` 0x1A8C30. Not started: 0x1A6B40, 0x1A7210, 0x1A7600, 0x1A7910, 0x1A8220, 0x1A8640 (7 KB) |
| `traffic/traffic_004` (leftover) | 1/4 | `TryLink` still matches. NONMATCHING: `Reset` 0x1A8C90 (store scheduling of three `-1.0f` stores), `UpdateLink` 0x1A8EE0 (one missing `test eax,eax`), `EnterLink` 0x1A9040 (the `CRandom::Int` step is scheduled differently, the same problem as screens_031 0x8D630) |
| `ai/aituning` (leftover) | 0/1 | `CAITuning::Init` 0x16AFD0. **Matches byte for byte once `RegisterFloat` is declared (name, group, var, cfg, min, max, count, flags)**: see merge item 1. All 73 fields are named from their ValueDB keys |
| `ai/ai_004` | 1/3 | `CAIBehaviour::TryAttack` 0x16A950 matches. `StartFlash` 0x16A830 differs only in the `pop edi`/`fstp` order; `UpdateFlash` 0x16A8C0 in a redundant `and edx,1` and immediate operands |
| `race/replaycamerastate` | 1/2 | `OnMessage` 0x168E50 matches. `PickNext` 0x168D60: one register (EAX vs EDX) |
| `race/introcamerastate` | 3/4 | `C_vt_003A9C3C::OnMessage` 0x168A40, `C_vt_003A9C3C::Begin` 0x168B80, `C_vt_003A9044::OnMessage` 0x168CF0 match. `C_vt_003AA0DC::OnMessage` 0x168BF0: the same one register as 0x168D60 |
| `ai/aibehaviourstart` | 0/1 | Unchanged (4 lines). `g_aiEventId` turned out to be a `CRandom`; renamed `g_aiRandom` |
| `gamemodes/saveflow` | 6/6 | The save-flow owner `C_vt_003AAE00::Init` 0x22660 and the five `g_saveFlow` states 0x226D0, 0x22790, 0x229E0, 0x22B30, 0x22D30 |
| `gamemodes/gamemode` | 6/6 attempted | `C_vt_003AAE28::Init` 0x22EF0, and status-table slots 1, 2, 3, 4, 6 (0x237D0, 0x23800, 0x23870, 0x239E0, 0x23B00). Not started: slot 0 0x22F60 (0x870 bytes of XPhysicalAlloc/record set-up). Skipped: slot 5 0x23AB0 (its signature conflicts with game/memorymanager.h, merge item 5) |
| `gamemodes/gamemodes_003` | – | not started (0x23CF0, 0x23DE0) |
| `physics/vehicledamage` | 1/1 attempted | `CarOwnerId` 0x127080. Not started: 0x1270D0, 0x127180 (debris spawning) |
| `physics/partdebugdraw` | – | not started |
| `physics/vehiclephysics` (leftover) | – | 0x132D10 and 0x134AC0 not started. They will need the inline `RegisterFloat` helper (below) |
| `track/neartrafficdebug`, `track/roaddebug` | – | not started |
| `score/boostbar` | 2/4 | `RegisterBoostBarTuning` 0x17A0F0, `UnregisterBoostBarTuning` 0x17A320 match. NONMATCHING: `CBoostBar::Reset` 0x17A3C0 (operand order of one multiply), `CBoostBar::Update` 0x17A480 (block layout) |
| `score/score_003` | 1/1 attempted | `CarNameText` 0x17A6B0. Not started: 0x17A720 |
| `score/score_006` | 1/1 attempted | `CScoreCombo::CurrentEvent` 0x19A030. Not started: 0x19A050 |
| `score/score_005`, `render/carshadow` | – | not started |
| `score/boostfx` (leftover) | – | not started |

"Not a TU" or header-inline rows in the assignment: none. But 0x23BB0 inside C_vt_003AAE48's range
is a header-inline copy (see the split corrections).

## Matching rules learned

1. **Switch block layout follows source case order.** The game's state handlers list their cases
   in odd orders (0x168A40: 0x11, 0x0F, 0x10, 0x14, 0x16, 0x0E; 0x229E0: 0x0B, 0x0A, 0x0C, 0x0E,
   0x0D, 1, 2). Writing the cases in the order their blocks appear matched every time. The outer
   `switch (msg)` keeps the ENTER, UPDATE, NOTIFY order and the compiler puts NOTIFY's blocks first.
2. **Duplicated case bodies, not shared labels, give a direct jump table.** 0x22790 has 19 table
   entries with 11 targets. `case 6: case 8:` and `case 9: case 0x12:` made VC build a byte-index
   table plus a dword table. Writing the identical bodies out twice gave the game's single dword
   table (VC tail-merges the copies afterwards).
3. **harness.py's MATCH can be partial for functions with jump tables.** `func_insns` stops at the
   first `ret` past the forward-branch reach and doesn't follow indirect jumps. 0x168A40 reported
   MATCH on 26 of 100 instructions. `build/agent_w3h/fullcmp.py <case-dir> <va> <symbol>` compares
   the whole extent (up to the next known start). It confirmed all switch functions here (only the
   jump-table bytes differ). Worth promoting to `tools/`.
4. **`if (d != -1.0f) m_end = m_start + d; else m_end = -1.0f;`**, reading `m_start` back from the
   member, gave 0x16A950's exact XMM allocation. A local `end` or the ternary didn't.
5. **"Defaults then register" functions write their defaults in registration order**, not field
   order: 0x16AFD0 matched once the 73 default stores followed the registration list. The ints
   were the one exception (field order).
6. **Bool flag extraction:** `bool scripted = (m_174 >> 2) & 1;` gives `xor ecx,ecx; mov cl,[x];
   shr cl,2; and ecx,0xffffff01`. The expression passed straight as an `int` argument gives
   `shr ecx,2; and ecx,1`. A bitfield gives neither.
7. **Header inlines the game expands that our headers don't have:** `CStateMachine::Notify`/
   `Update` (0x226D0, 0x22D30), `SetState`'s body (0x22660, 0x22EF0), `CLock::TryAcquire`
   (0x23870), `RegisterFloat` (0x17A0F0). Local inline copies in the TU match. See the merge items.
8. **Stand-in tricks used:**
   - to give a parameter ECX, use it as a shift count (`g_sink = x << (int)this`);
   - for EBX, declare two long-lived locals first, so they take ESI/EDI;
   - a base-class virtual called non-virtually must keep ECX intact when the real one does
     (0x18BD0, caller 0x23800);
   - XAPI stubs (`XPhysicalFree`) must be address-taken to keep the `__stdcall` push form.
9. **NaN-aware form for fall-through:** `if (!(Abs(v) <= eps)) A; else B;` gave 0x168D60's
   `comiss eps,abs; jae B` with A falling through.

## Proposed config/symbols.csv rows

```
0x0016AFD0,CAITuning::Init,func,"this=eax",guess,src/ai/aituning.cpp,"defaults + 73 ValueDB registrations; matches with RegisterFloat reordered"
0x0047A138,g_aiRandom,data,,likely,ai,"CRandom (was g_aiEventId); seeded by 0x169490"
0x003F7294,g_aiTuningGroups,data,,likely,src/ai/aituning.cpp,"const char *[10]"
0x003F72BC,g_aiTuningCfg,data,,likely,src/ai/aituning.cpp,
0x0016A830,CAIBehaviour::StartFlash,func,"this=esi mode=eax",guess,src/ai/ai_004.cpp,
0x0016A8C0,CAIBehaviour::UpdateFlash,func,"this=eax",guess,src/ai/ai_004.cpp,
0x0016A950,CAIBehaviour::TryAttack,func,"this=esi ret=al",matched,src/ai/ai_004.cpp,
0x0016A7D0,CAIBehaviour::UpdateGaps,func,"this=eax",likely,ai/aibehaviour,
0x003A2638,g_flashPatterns,data,,likely,ai_004,"u32[16]"
0x004A1E24,g_nextFlashPattern,data,,likely,ai_004,
0x00168D60,C_vt_003A964C::PickNext,func,"this=ecx flow=eax",guess,src/race/replaycamerastate.cpp,
0x00168E50,C_vt_003A964C::OnMessage,func,thiscall,matched,src/race/replaycamerastate.cpp,
0x00168A40,C_vt_003A9C3C::OnMessage,func,thiscall,matched,src/race/introcamerastate.cpp,
0x00168B80,C_vt_003A9C3C::Begin,func,"flow=eax",matched,src/race/introcamerastate.cpp,
0x00168BF0,C_vt_003AA0DC::OnMessage,func,thiscall,guess,src/race/introcamerastate.cpp,
0x00168CF0,C_vt_003A9044::OnMessage,func,thiscall,matched,src/race/introcamerastate.cpp,
0x00166F80,CFlowCamera::Start,func,"this=ebx",likely,race,
0x00167040,CFlowCamera::Update,func,"this=eax",likely,race,
0x00167CE0,CPlayerFlow::Func_167CE0,func,"this=esi what=stack ret 4",likely,race,
0x0047A132,g_replayCamera,data,,guess,,bool
0x0047A134,g_replayCameraBase,data,,guess,,
0x004D53B0,g_raceFrameTime,data,,likely,,"g_game+0x2E210"
0x00022660,C_vt_003AAE00::Init,func,thiscall,matched,src/gamemodes/saveflow.cpp,"g_saveFlowMaster"
0x000226D0,C_vt_003AAE44::OnMessage,func,thiscall,matched,src/gamemodes/saveflow.cpp,
0x00022790,C_vt_003AAE40::OnMessage,func,thiscall,matched,src/gamemodes/saveflow.cpp,
0x000229E0,C_vt_003AAE24::OnMessage,func,thiscall,matched,src/gamemodes/saveflow.cpp,
0x00022B30,C_vt_003AAE20::OnMessage,func,thiscall,matched,src/gamemodes/saveflow.cpp,
0x00022D30,C_vt_003AAE1C::OnMessage,func,thiscall,matched,src/gamemodes/saveflow.cpp,
0x0044CB14,g_saveSpaceNeeded,data,,guess,,"profile block"
0x00022EF0,C_vt_003AAE28::Init,func,thiscall,matched,src/gamemodes/gamemode.cpp,"g_saveFlow"
0x000237D0,C_vt_003AAE48::V01,func,thiscall,matched,src/gamemodes/gamemode.cpp,"frees the 3 physical buffers"
0x00023800,C_vt_003AAE48::Update,func,thiscall,matched,src/gamemodes/gamemode.cpp,
0x00023870,C_vt_003AAE48::TryLock,func,"thiscall ret 8",matched,src/gamemodes/gamemode.cpp,
0x000239E0,C_vt_003AAE48::SetDone,func,"thiscall ret 8",matched,src/gamemodes/gamemode.cpp,
0x00023AB0,C_vt_003AAE48::V05,func,"thiscall ret 8",guess,,"returns record 0xD's value"
0x00023B00,C_vt_003AAE48::GetValue,func,"thiscall ret 4",matched,src/gamemodes/gamemode.cpp,
0x003F9CC0,g_statusTable,data,,likely,,"C_vt_003AAE48"
0x00023BB0,MinF,func,cdecl,likely,gamemodes_002,"out-of-line copy of the core/maths.h inline"
0x00127080,CarOwnerId,func,"car=ecx ret=edx:eax",matched,src/physics/vehicledamage.cpp,
0x00647B70,g_trafficCarIds,data,,likely,,"CgsID per traffic index"
0x0017A0F0,RegisterBoostBarTuning,func,,matched,src/score/boostbar.cpp,
0x0017A320,UnregisterBoostBarTuning,func,,matched,src/score/boostbar.cpp,
0x0017A3C0,CBoostBar::Reset,func,"this=esi ret=al",guess,src/score/boostbar.cpp,
0x0017A480,CBoostBar::Update,func,"this=ecx racer=eax",guess,src/score/boostbar.cpp,
0x001797F0,CBoostBar::UpdateEffects,func,"this=ecx racer=eax",likely,score/boostfx,
0x0017A6B0,CarNameText,func,"car=ecx",matched,src/score/score_003.cpp,
0x003A08D0,g_trafficNameText,data,,likely,,"int[40] text ids"
0x0019A030,CScoreCombo::CurrentEvent,func,"this=eax",matched,src/score/score_006.cpp,
0x001A75A0,CB3TrafficVehicle::Remove,func,"this=ecx",matched,src/traffic/trafficvehicle.cpp,
0x001A8C30,CB3TrafficVehicle::ReleaseRoute,func,"this=esi",matched,src/traffic/trafficvehicle.cpp,
0x001A8C90,CB3TrafficVehicle::Reset,func,"this=edx",guess,src/traffic/traffic_004.cpp,
0x001A8EE0,CB3TrafficVehicle::UpdateLink,func,"this=eax",guess,src/traffic/traffic_004.cpp,
0x001A9040,CB3TrafficVehicle::EnterLink,func,"this=ecx link=eax dist=stack ret 4",guess,src/traffic/traffic_004.cpp,
0x001A9170,CB3TrafficVehicle::DoTrafficBehaviour,func,"this=eax ret 8",guess,src/traffic/traffic_005.cpp,
0x001A9360,CB3TrafficVehicle::ApplyNiceSameWayBehaviour,func,"this=ecx ret 0xC",guess,src/traffic/traffic_005.cpp,
0x001A9600,CB3TrafficVehicle::ApplyNiceOncomingBehaviour,func,"this=esi dist=xmm0 ret 8",guess,src/traffic/traffic_005.cpp,
0x0019FFA0,CTrafficRoute::GetFrame,func,"this=ecx ret 8",likely,world/trafficsystem,
0x001A06F0,CTrafficRoute::Unlink,func,"this=stack ret 4",likely,world/trafficsystem,
0x001A0600,CTrafficRoute::Clear,func,"this=eax",likely,world/trafficsystem,
0x001A03F0,CTrafficRoute::Place,func,"this=esi mode=eax ret 0xC",likely,world/trafficsystem,
0x001A09F0,CTrafficRoute::Attach,func,"this=ebx ret 0xC",likely,world/trafficsystem,
0x001A3970,CTrafficNet::ReleaseCar,func,"this=esi car=eax ret 4",likely,world/trafficsystem,
0x001A3A80,CTrafficNet::FreeRoute,func,"this=ecx route=eax",likely,world/trafficsystem,
0x006137E0,g_trafficNet,data,,likely,,"+4 = g_roadNodes"
0x00642C10,g_trafficFrames,data,,likely,,"0x50-byte frames per traffic car"
0x00647C34,g_trafficRacerDist,data,,likely,,"float[racer][254]"
0x00499D20,g_trafficHornCycle,data,,likely,,
0x00649B28,g_trafficRandom,data,,likely,,CRandom
0x00649B97,g_trafficFrozen,data,,guess,,
0x00649B98,g_trafficNoBlink,data,,guess,,
0x003A5EA4,g_trafficDodgeTime,data,,likely,,"float[6] by vehicle type"
```

## Split corrections

- **0x23BB0 is `MinF`'s out-of-line copy**, the head of gamemodes_002 (tu 34), not the tail of
  C_vt_003AAE48. `core/maths.h` said MinF had no known copy. Its callers are 0x16CCDC and 0x16D07C.
- **0x22EF0 is `g_saveFlow`'s Init** (vtable 0x3AAE28), the same code as gamemodes/saveflow's
  0x22660. It probably ends the save-flow TU (C_vt_003AADEC 0x22520 + gamemodes/saveflow); the
  status table (vtable 0x3AAE48) would start at 0x22F60.
- **traffic/trafficvehicle/004/005 are one class's methods** (`CB3TrafficVehicle`, the traffic vehicle) and call
  `world/trafficsystem.cpp` (tu 513) for the lane records.
- **race/introcamerastate / C_vt_003A964C** are per-player flow states (race/playerflow.h owners), not AI driving
  code. The same holds for wave 2's C_vt_003A9D4C.

## Merge items (headers I don't own)

1. **`include/core/valuedb.h` + `src/cg1/valuedb/valuedb.cpp`: declare
   `RegisterFloat(const char *name, const char *group, float *var, const char *cfg, float min,
   float max, unsigned char count, int flags)`.** The registers stay the same (flags EAX, group ECX,
   name EDX), but callers then load flags before name, as the game does. Verified in
   `build/agent_w3h/exp/`: valuedb stays 12/12, **rumbletuning 0x1F7C0 goes from NONMATCHING to
   MATCH (2/2)** and aituning 0x16AFD0 matches. The call sites in rumbletuning, aituning and
   valuedb's driver need their arguments reordered (`build/agent_w3h/exp/full.py` does it).
   - `RegisterFloat` is also inlined at 0x17A0F0 (boostbar), and rumbletuning/aituning inline a
     `RegisterInt`. Both are probably header inlines. The two local copies (rumbletuning,
     aituning) and boostbar's `RegisterFloats` should move into the header.
2. **`include/cg1/hddfile.h` changed under this wave** (`CFileDevice::OpenFile` now returns
   `CFile *`). That breaks `harness/cg1/valuedb/valuedb.drv.cpp` and `harness/input/rumbletuning.valuedb.cpp`
   (both still `IFile *`), so valuedb (12) and rumbletuning (1) no longer build. These are the only
   regressions in `progress.py`, and neither is in my area. I fixed my two copies (aituning,
   boostbar) but not those files.
3. `include/cg1/statemachine.h`: `Notify`, `Update` and probably `SetState` are inline in the game
   (rule 7). gamemodes/saveflow has local copies (`NotifyMenuFlowInline`, `UpdateSaveScreens`,
   SetState written out).
4. `include/game/memoryblock.h`:
   - make `CLock::TryAcquire` inline (C_vt_003AAE48 has `TryAcquireInline`);
   - the `NotifyMenuFlow` comment is backwards: a is on the stack and b in EDX.
5. `include/game/memorymanager.h`: slot 5 is `int V05(int type, int index)` (0x23AB0, ret 8). Slot 0
   is the set-up at 0x22F60 and slot 1 frees the buffers.
6. `include/core/maths.h`: add `ClampF(x, lo, hi)` (one asm block: `maxss` then `minss`, used by
   0x168D60; local copy in replaycamerastate.cpp). MinF's copy is 0x23BB0.
7. `include/game/b3game.h`: `float` at +0x2E210 (0x4D53B0, the race frame time).
8. `include/game/racers.h` / `include/vehicle/carentity.h`:
   - `CRacer +0x64` speed (float);
   - `+0x1650` target racer index, `+0x18FD` headlight-flash bool, `+0x2450` int (`ai/aibehaviour.h`'s `CAIOwner` view);
   - `CCarEntity +0x242A` traffic index (into `g_trafficCarIds` 0x647B70).
9. `include/world/trafficlight.h`: `CTrafficCar` is the record `traffic/trafficcar.h` calls
   `CTrafficRoute`. Fields:
   - +0x28 lateral offset;
   - +0x2C speed;
   - +0x40 owner index;
   - +0x48 countdown;
   - +0x49 own index;
   - +0x4B flags;
   - +0x4C lane.

   One type should replace both (`TrafficRoute()` casts for now).
10. `g_aiEventId` → `g_aiRandom` (`CRandom`) is done in `ai/aituning.h`. No other users.
11. gamemodes_002 declares `extern CStateMachine g_frontEndFlow` for 0x567170, which is
    `frontend/menuflow.h`'s `g_menuFlow`. gamemodes/saveflow now uses `g_menuFlow`, `g_saveFlowMaster`
    and `NotifyMenuFlow`, the names game/memorymanager.cpp already had.

## Friction

- An API limit interrupted the session, so most of the large functions were not reached:
  traffic/trafficvehicle's six, track/neartrafficdebug/002, physics/partdebugdraw, score_005/007, gamemodes_003, the 0x22F60
  set-up, vehiclephysics and score/boostfx.
- `harness.py` truncation on jump tables (rule 3) can report false MATCHes.
- `xbedis.py` reads only 0x1000 bytes, so it silently stops inside big functions.
  `build/agent_w3h/w3dis.py <va> <end>` disassembles a whole range.
- A shared header (hddfile.h) changing mid-wave broke unrelated harnesses (merge item 2).
