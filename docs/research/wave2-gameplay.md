# Wave 2: gameplay TUs (physics, AI, traffic, race, score)

Results of wave 2's `W2E_gameplay` assignment. Flags: `/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL`.
**15 of 17 attempted functions match.** `python tools/progress.py` showed no regressions elsewhere.

## Per-TU results

| TU | Matched | What it is |
|---|---|---|
| `physics/vehicletuning` | 0/1 | `CVehicleTuning::SetDefaults` (0x132950). NONMATCHING: store scheduling only (see below) |
| `physics/physics_005` | 1/1 | `CVehicleStats::Unregister` (0x134DA0), 9 ValueDB unregistrations |
| `physics/vehiclephysics` | 1/4 | `CVehicleTuning::Unregister` (0x133EC0, 64 unregistrations). Not started: Register 0x132D10, copy-to-car 0x134710, `CVehicleStats::Register` 0x134AC0 |
| `ai/aibehaviourstart` | 0/1 | `CAIBehaviour::Start` (0x169490). NONMATCHING: XMM0/XMM2 swapped, everything else identical |
| `ai/aiplannerreset` | 1/1 | `CAIPlanner::Reset` (0x179760) |
| `race/waitcamerastate` | 1/1 | per-player flow state `OnMessage` (0x1682A0), a virtual I01 state |
| `ai/aigaps` | 2/2 | `CarGapAhead` (0x1717B0), `CAIDriver::IsCarFlag1550` (0x171880) |
| `score/boostfx` | 1/4 | `CBoostBar::GetFlame` (0x179F30). Not started: 0x1797F0 (boost effect update), 0x179C90/0x179FD0 (boost blur params; 4-register conventions) |
| `ai/aituning` | 0/1 | not started: 0x16AFD0, 5 KB of defaults plus 73 `RegisterFloat` calls (needs the RegisterFloat stand-in, below) |
| `traffic/traffic_004` | 1/4 | `CB3TrafficVehicle::TryLink` (0x1A8E80). Not started: 0x1A8C90, 0x1A8EE0, 0x1A9040 |
| `traffic/traffic_005` | 0/3 | not started (0x1A9170 gap scan, 0x1A9360, 0x1A9600) |
| `race/placement` | 2/2 | `CPlayerFlowPart::Reset` (0x166EB0), `CPlacement::GetMatrix` (0x166EE0) |
| `score/score_002` | 1/1 | `CBoostBar::TryStart` (0x17A5B0) |
| `score/score_001` | 1/1 | `CBoostBar::Add` (0x17A530) |
| `score/scoregate` | 1/1 | `CrossedGate` (0x19A9E0) |

No rows were "not a TU" or "header-inline copies". But see the split corrections below.

## What the code is

- **`CBoostBar`** (`include/score/boostbar.h`), 0x58 bytes at `CRacer+0x119C`:
  - fill, size, rate and multiplier, from the `Boost Bar` ValueDB globals at 0x3F72DC..0x3F7310;
  - flame strength at +0x14, set to 2.0 when a boost starts;
  - boost start and end times.
  - `Add` scales by the multiplier and by game-mode rules slot 43 (`GetBoostEarnScale`, returned on x87).
  - `TryStart` notifies the player's flow state machine (`Notify(0,0)`).
- **`CPlayerFlow`** (`include/race/playerflow.h`): the two 0xC50 per-player state-machine owners at `g_game+0x28980` (0x4CFB20).
  - A sub-object at +0x18 (`CPlayerFlowPart`).
  - An `__int64` flag word at +0xC20 (bits 0x4/0x8/0x10/0x20/0x400 are tested).
  - A quaternion at +0x270.
- **ValueDB** (`include/physics/valuedb.h`): `CValueRegistry` (vtable 0x3A9FA4), `CValueEntry`, `Find` (0x1AEF80) and the inline `UnregisterValue`.
- **Vehicle tuning** (`include/physics/vehicletuning.h`, `vehiclestats.h`):
  - six 0x1D0 records at 0x478A50, with every registered field named from its ValueDB key;
  - `CVehicleStats` (0xB0, the array at 0x479560) is the cfg/id/springs prefix;
  - the nine mass and suspension values appear twice, at +0x88 and +0xB8, with identical defaults (`CVehicleSprings`).
- **`UnpackQuat`** (0x117520): a 32-bit packed unit quaternion (18-bit sphere index, 10-bit w, 4 sign bits). The harness reconstruction is in `harness/race/placement.unpackquat.cpp`.
- **`SegmentHitsSphere`** (0x1B0500, cg1 math): returns 0, 1 or 2. Its stand-in is in `harness/score/scoregate.sphere.cpp`.

## New rules (for ltcg-matching.md)

1. **Globals whose address is never taken don't alias pointer stores** in VC 7.1.
   - VC hoists their loads above `this->` stores, sinks their stores below them, and treats `this->` stores across them as dead.
   - In the game most "globals" are members of big objects (`g_game`, the world object 0x60EA00) or are otherwise address-taken, so they *do* alias.
   - Stand-in globals in drivers must be pinned (`T *volatile pin = &g;`) to reproduce this: 0x166EB0 (`g_race2E21E`), 0x179760 (`g_worldTime`), 0x169490.
   - The reverse also happens: `g_aiTuning` (0x47A140) must **not** be pinned.
2. **`QuatToMatrix` is a member function.** `q.ToMatrix()` (this = q in EDX, slot in EAX) makes callers set up `lea eax,[slot]` before `lea edx,[q]`; the free function gives the reverse order.
   - This fixes 0x166EE0 here and probably app/mathcopies's 0x13E50 NONMATCHING.
   - Copy the result with `CQuat q; q = UnpackQuat(..)` (assignment, not copy construction): the original has the redundant `movaps` copy.
3. **A virtual call on a global array element is devirtualised** unless it goes through a base reference: `static_cast<CStateMachine &>(g_flows[i]).Notify(0,0)` (0x17A5B0). A pointer local *doesn't* reproduce it; it moves the `lea`.
4. **`if (g.p && (m = g.p->q) != 0) m->V()`** (assignment inside the condition) gave `mov eax,[ecx]; call [eax+N]`. Two separate tests gave `mov eax,ecx; mov edx,[eax]` (0x17A530).
5. **The 64-bit global `g_aiEventId` (0x47A138) is stored high half first** (0x169490 and ai/aiarbitrator). A plain `__int64` assignment stores the low half first; two 32-bit stores, high first, reproduce it.
6. **`!(x < k)` vs `x >= k`:** the NaN-aware form picks `comiss k,x; ja else` (0x1717B0).
7. **Stand-in parameter order can decide register choice** when two pointer parameters are both used at entry. For `SegmentHitsSphere` the segment had to be declared first to get sphere=EAX, segment=ECX.
8. **Store scheduling of constant-initialiser functions:** VC groups stores that use the same constant (one load, several stores), so the asm store order isn't the source order (0x132950). Field order came closest.

## Proposed config/symbols.csv rows

```
0x0017A530,CBoostBar::Add,func,"this=esi amount=stack ret 4",matched,score_001,
0x0017A5B0,CBoostBar::TryStart,func,"this=esi car=eax ret=al",matched,score_002,
0x00179F30,CBoostBar::GetFlame,func,"this=ecx out=eax strong=stack ret 4",matched,score/boostfx,
0x0019A9E0,CrossedGate,func,"ref=eax seg=ecx ret=al",matched,score/scoregate,
0x001B0500,SegmentHitsSphere,func,"sphere=eax seg=ecx ret=eax",guess,cg1/intersection,"0 miss/1 cross/2 inside"
0x00166EB0,CPlayerFlowPart::Reset,func,"this=ecx",matched,race/placement,
0x00166EE0,CPlacement::GetMatrix,func,"this=eax slot=stack ret 4",matched,race/placement,
0x00117520,UnpackQuat,func,"slot=eax packed=edi",likely,vehicle/playercarphysics,
0x00013D10,CQuat::ToMatrix,func,"this=edx slot=eax",likely,app/mathcopies,"was QuatToMatrix"
0x001682A0,C_vt_003A9D4C::OnMessage,func,thiscall,matched,C_vt_003A9D4C,
0x001717B0,CarGapAhead,func,"a=eax b=ecx ret=xmm0",matched,ai/aigaps,
0x00171880,CAIDriver::IsCarFlag1550,func,"this=eax ret=al",matched,ai/aigaps,
0x00179760,CAIPlanner::Reset,func,"this=eax",matched,ai/aiplannerreset,
0x00176090,CAIPlanner::ResetLanes,func,"this=eax (preserved)",likely,ai/aiplanner,
0x00169490,CAIBehaviour::Start,func,"this=ecx owner=eax ret=al",guess,ai/aibehaviourstart,"near match"
0x00132950,CVehicleTuning::SetDefaults,func,"this=eax",guess,physics/vehicletuning,"scheduling differs"
0x00133EC0,CVehicleTuning::Unregister,func,"this=eax",matched,vehiclephysics,
0x00132D10,CVehicleTuning::Register,func,"this=eax car=ebx",likely,vehiclephysics,
0x00134AC0,CVehicleStats::Register,func,"this=eax id=stack",likely,vehiclephysics,
0x00134DA0,CVehicleStats::Unregister,func,"this=eax",matched,physics_005,
0x001A8E80,CB3TrafficVehicle::TryLink,func,"this=eax",matched,traffic_004,
0x001A0750,CTrafficRoute::FindLink,func,"this=eax stack5 ret 0x14",guess,traffic,
0x001AEF80,CValueRegistry::Find,func,"this=edi var=stack ret 4",likely,valuedb,
0x003F72DC,g_minBoostTime,data,,likely,boostbar,
0x003F72E0,g_minBoostRecoveryTime,data,,likely,boostbar,
0x003F72E4,g_boostBarSizes,data,,likely,boostbar,"float[4]"
0x003F72F4,g_boostEarningMult,data,,likely,boostbar,"float[4]"
0x003F7304,g_boostRate,data,,likely,boostbar,"float[4]"
0x00415CC0,s_flameColour,data,,likely,score/boostfx,"2 x CVec4"
0x004CFB20,g_playerFlows,data,,likely,race,"2 x 0xC50 (g_game+0x28980)"
0x0047A140,g_aiTuning,data,,likely,aituning,
0x0047A138,g_aiEventId,data,,likely,ai/aibehaviourstart,
0x00478A50,g_vehicleTuning,data,,likely,physics/vehicletuning,"6 x 0x1D0"
0x00479560,g_vehicleStats,data,,likely,physics_005,"0xB0 stride"
0x004A1E94,g_valueDB,data,,likely,valuedb,
```

## Split corrections

- **`score/boostfx` (0x1797F0-0x17A0F0) is boost-bar code, not AI.** All four functions work on `CBoostBar` or the boost blur, and it sits directly before `boostbar.cpp` (0x17A0F0). It is probably one file with `boostbar`, `score_001` and `score_002` (0x17A530/0x17A5B0, also `CBoostBar` methods).
- **`physics/vehicletuning`** (`SetDefaults`) and **`physics_005`** (`CVehicleStats::Unregister`) are adjacent to `vehiclephysics` on both sides, and every function works on the same records. They are probably one vehicle-physics-tuning file.
- **`race/placement`** holds methods of two unrelated types (`CPlayerFlowPart`, `CPlacement`), so the boundary is suspect.

## Merge items (headers I couldn't edit)

- `include/game/b3game.h`:
  - add `CPlayerFlow players[2]` at +0x28980 (from `include/race/playerflow.h`);
  - add a `bool` at +0x2E21E (0x4D53BE, `g_race2E21E` in race/placement).
- `include/game/racers.h`, `CRaceProgress` (racer+0x10D0):
  - `float time` at +0x0C (racer+0x10DC);
  - `CBoostBar boostBar` at +0xCC (racer+0x119C);
  - `int playerIndex` at +0x1700 (racer+0x27D0).
  - These are accessor inlines in `boostbar.h` for now.
- `include/vehicle/carentity.h`, `CCarEntity`:
  - `char m_control` at +0x215 (1 = local human);
  - `CRacer *m_racer` at +0x13F4;
  - a `CMatrix` at +0x10 (at row +0x30, position +0x40);
  - `CVec4 m_velocity` at +0x18E0;
  - `bool` at +0x1550.
  - These are accessor inlines in `boostbar.h` and `ai/cargap.h` for now.
- `include/gamemodes/gamemode.h`: slot 43 `float GetBoostEarnScale()`. It's a 44-slot view class (`CBoostRules`) for now.
- `include/core/matrix.h`: replace `QuatToMatrix(q)` with `CQuat::ToMatrix()`, currently in `include/race/quat.h`.
- **ValueDB:** move `include/physics/valuedb.h` to `include/core/valuedb.h`.
- `g_worldTime` (0x60EA20) is declared in four headers, now including `include/ai/aiplanner.h`.

## Next steps / friction

- **RegisterFloat (0x1AEE20)** blocks `aituning` and the three vehiclephysics registrations.
  - Its convention: flags=EAX, group=ECX, name=EDX, six stack arguments, `ret 0x18`.
  - Write a matching stand-in (or decompile it) in a ValueDB TU first.
- Long "defaults" functions (0x132950, aituning, 0x1A8C90) are store-scheduling puzzles. VC groups by constant, and the original assignment order has to be guessed.
- `progress.py` takes several minutes. A per-TU `try` helper (`build/agent_w2e/try.sh`) that greps the `!!` lines was the main loop.
- A `try.sh` run whose output was cut by `head` hid compile errors once and looked like a match. Always check the `matched` line.
