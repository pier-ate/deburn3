# Wave 4: game / world / net / online / camera (group W4F_game_world_net)

Worker session notes. Scratch files: `build/agent_w4s_game-world-net/`. A harness MATCH is per-function
evidence only; nothing here is claimed byte-identical.

## Results

| va | size | status | attempts | note |
|---|---|---|---|---|
| 0x00159060 | 476 | NONMATCHING | 7 | audio emitter placement (audio/engineemitter); voice homed in EBX, dead default stores removed |
| 0x0019FF80 | 26 | MATCH | 1 | CTrafficCar::UpdateFrame |
| 0x001A0940 | 164 | NONMATCHING | 6 | CTrafficCar::Reset; flags byte is load/and/store in BL, not one RMW |
| 0x001A06F0 | 86 | MATCH | 2 | CTrafficCar::Unlink (`this` on stack; reads `g_trafficNet->numLights`) |
| 0x001A30B0 | 87 | MATCH | 2 | CB3TrafficSystem::RandomLane (plain-int seed step, signed `>>16`) |
| 0x001A38F0 | 121 | NONMATCHING | 4 | PopPending; null case should be an in-line ret before the pushes |
| 0x001A3970 | 150 | NONMATCHING | 1 | ReleaseCar; 0x111680 stand-in cannot take car in EBX alone |
| 0x001A3A10 | 106 | NONMATCHING | 1 | same early-ret layout as PopPending |
| 0x001A3A80 | 85 | NONMATCHING | 2 | FreeRoute; depends on Reset's clobbers |
| 0x001A4150 | 69 | NONMATCHING | 9 | TestEdgeBit; AND DL,[mem] + NEG/SBB instead of TEST AL,DL / SETNE |
| 0x001A41A0 | 71 | MATCH | 1 | QueuePending |
| 0x001A41F0 | 99 | MATCH | 1 | QueueRemoved |
| 0x001A46B0 | 29 | MATCH | 1 | qsort comparator |
| 0x001A46D0 | 28 | MATCH | 1 | qsort comparator |
| 0x000FC300 | 84 | MATCH | 2 | CNetPlayer::PostTick (`unsigned short == 0xFFFF`) |
| 0x000FC360 | 101 | MATCH | 2 | CNetPlayer::TakeGrid (positive `if` form) |
| 0x000FC990 | 82 | MATCH | 2 | CNetSession::Func_FC990 |
| 0x000FCBF0 | 152 | MATCH | 2 | tick broadcast (player count copied to a local before the loop) |
| 0x000FCC90 | 106 | NONMATCHING | 3 | clock-window check; early-return layout, sbb/inc on AL |
| 0x000FCD00 | 84 | MATCH | 2 | IsLastRanked (`if (..) return true; return false;`) |
| 0x000FD400 | 134 | NONMATCHING | 4 | 32-bit wrap-aware clock difference; block layout |
| 0x000FD660 | 74 | MATCH | 2 | IsGameOwner |
| 0x000FD720 | 56 | MATCH | 2 | NotifyLobbyEvent (`CONV_STACK(session)`) |
| 0x000FD760 | 206 | MATCH | 1 | ParseLobbyAddress (open-coded copy loop, sscanf) |
| 0x000FDB40 | 88 | NONMATCHING | 5 | HandleHello; session in EAX vs ESI |
| 0x000FE230 | 131 | MATCH | 4 | HandleStamp (in-loop `return`, `!(i < n)`) |
| 0x000FE2C0 | 87 | MATCH | 1 | HandleBlocks (tail-calls the real net/netmsgpeers Receive) |
| 0x000FE520 | 99 | NONMATCHING | 1 | ResetSlots; identical instructions, loop pointer anchored at +0x16 vs +0x14 |
| 0x000FE590 | 47 | MATCH | 1 | CNetSession::FindSlot |
| 0x000FE6F0 | 102 | NONMATCHING | 4 | IsClockStable; float register roles |
| 0x000FE760 | 108 | MATCH | 2 | switch (block order = source case order) |
| 0x000FECE0 | 140 | MATCH | 3 | switch (labels up to 17 written explicitly) |
| 0x000FED70 | 60 | MATCH | 2 | switch (labels 1..20 written explicitly) |
| 0x00188880 | 97 | MATCH | 1 | CEnvironment::FixupPointers |
| 0x00189150 | 151 | NONMATCHING | 5 | SpawnSunFlare; colour copy is integer moves in the original |

Totals: 20 MATCH of 35 attempted. Everything else in the assigned TUs was not started.

## New matching rules

- **The jump-table range shows the explicit labels.** `cmp eax,N; ja; jmp [table]` with a base of 0 or 1 means labels
  down to 0/1 were written. VC drops labels equal to `default:`, but keeps separate `case 0: return X;` blocks with
  a trailing `return X;` and no `default`. 0xFECE0 and 0xFED70 matched only after every label in the range was
  written out (cases 0,1 and 15-17; cases 1..7, 9-11, 13-19).
- **Block order of switch returns = source order of the case labels** (0xFE760: 4, 5/6, 3, 2, 8, 9, 10, 7).
- **`unsigned short x; if (x == 0xFFFF)` gives `cmp dx,0xffff` (imm16)**; `short == -1` gives imm8. Use the unsigned
  form for 16-bit net clocks (this also decides `movzx` vs `and eax,0xffff`).
- **Bool results**: `return a == b;` gave `sub/neg/sbb/inc`; `if (a == b) return true; return false;` gave
  `cmp; sete al` (0xFD660, 0xFCD00).
- **Callbacks with stack arguments need an address-taken use in the driver** (volatile function-pointer table);
  otherwise the harness gives them register conventions (net/snapshothandlers).
- **A pointer parameter that is only passed on to an ESI-this callee gets ESI**; `CONV_STACK(p)` restores the
  original's stack parameter (0xFD720).
- **Bitfield flags do not reproduce `and byte ptr [m],imm`**; plain `m_flags &= ~8` does.
- **Stand-in for a `regs[eax edi]` callee**: params (pos, colour, stack, stack); read colour three times after
  opaque calls and keep a local across the calls (it takes ESI, colour gets EDI).
- A pinned member stand-in (`PIN_METHOD`) works for a thiscall callee with no stack args (0x1C8E20).
- Leaf member functions can still get ESI/EDI conventions (0xFE590: this=ESI, id=EDI matched as a plain member).
- Two stand-ins with identical bodies are folded by ICF and break the address mapping: give each its own global.

## Split corrections / identifications

- 0x1A3A80 / 0x1A3A10 are the free-route list of the traffic manager: `+0x3636C` heads a list of free CTrafficCar
  records linked through `behind` (+0x44); FreeRoute pushes, AdvanceRouteCursor pops.
- `g_trafficNet` (0x6137E0) is the big traffic manager object: `[0]` points to level data (`+0x38` = number of
  lights), the lights are at +0x117CC (= 0x624FAC), `g_trafficRandom` is its `+0x36348`.
- 0x159060 (audio/engineemitter) is positional-sound code, like the rest of 0x159060-0x159240.
- CNetPlayer (0x4DB0 bytes) holds message slots at +0xCD0 (tick, type 0xF) and +0xD2C (two grids); 0x1020A0
  (C_vt_003AC6E8) is a CNetPlayer method.
- 0xFE520 / 0xFE590 work on eight 0x50-byte lobby slots at session+0x30800 (count at +0x30A80).

## Merge items

1. `include/world/trafficlight.h` (owned): `CTrafficCar` now holds every field of the 0x50-byte record. It is the
   same record as `traffic/trafficcar.h`'s `CTrafficRoute`; merge there.
2. `traffic/trafficcar.h`'s `CTrafficNet` is a method-only view of `CB3TrafficSystem` in the new
   `include/world/trafficsystem.h`; one should replace the other.
3. `include/net/netsession.h` (owned) gained fields (`m_state0`, `m_clockStart`, `m_slots`, tick/grid messages
   in CNetPlayer, `SNetSlot`, `CNetEventSink`, `m_phase` etc.) and pad splits. Another agent (W4C) edits the same
   file; writes can fail transiently with PermissionError, retry.
4. New headers: `include/audio/engineemitter.h` (duplicates `audio/engineaudio.h`'s CEngineAudioSource: merge),
   `include/world/trafficsystem.h`, `include/world/environment.h`.
5. `harness/net/snapshothandlers.recv.cpp` includes the real `src/net/netmsgpeers.cpp` as the Receive target.
6. CLobbyClient slot 19 (`Vfn19`; 0xFD6B0 calls it with four ints and a callback) needs a signature before
   0xFD6B0 can be written.

## Deferred (>= 0x600 bytes, not attempted)

camera: 0x15A030, 0x15A970, 0x15C130, 0x15E550, 0x15F5E0, 0x160B90, 0x160080, 0x162440; online: 0xB4B10;
hud/stylisedtext2d: 0x5AC20, 0x5B670, 0x5BAE0, 0x5C380, 0x5CA10, 0x5DFD0; net: 0xFCE80, 0x103950, 0x103150;
world/vehiclefire: 0x18A170, 0x18AB50; world/trafficjunction: 0x19B890; trafficmodels: 0x1A4710, 0x19F560, 0x1A13F0, 0x1A20F0,
0x1A2B20, 0x1A6070, 0x1A3470, 0x19EBA0, 0x19FFA0, 0x1A0B70.

## Not started

audio/engineemitter remainder, render/medalpilesprite, world/firesparks, world/markerboard, world_010, trackbloom, C_vt_003A9384, C_vt_003ABE64,
statkeys, hud/stylisedtext2d (all), online_002/003, C_vt_003AA0C4, players, C_vt_003A93BC/93D0, cameratuning,
C_vt_003AC6E8, most of trafficmodels, world/trafficjunction, most of environment, net/snapshothandlers 0xFDBA0/0xFDE90, the rest of net/sessionresults.

## Proposed symbols.csv rows

```
0x0019FF80,CTrafficCar::UpdateFrame,func,"this=ecx",matched,src/world/trafficsystem.cpp,
0x001A06F0,CTrafficCar::Unlink,func,"this=stack ret 4",matched,src/world/trafficsystem.cpp,
0x001A30B0,CB3TrafficSystem::RandomLane,func,"this=ecx",matched,src/world/trafficsystem.cpp,
0x001A41A0,CB3TrafficSystem::QueuePending,func,"this=eax d=ecx",matched,src/world/trafficsystem.cpp,
0x001A41F0,CB3TrafficSystem::QueueRemoved,func,"this=eax d=ecx",matched,src/world/trafficsystem.cpp,
0x001A46B0,CompareByFloat4,func,cdecl,matched,src/world/trafficsystem.cpp,
0x001A46D0,CompareByKeyByte9,func,cdecl,matched,src/world/trafficsystem.cpp,
0x000FC300,CNetPlayer::PostTick,func,"this=eax",matched,src/net/netsession.cpp,
0x000FC360,CNetPlayer::TakeGrid,func,"this=eax grid=ecx first=esi",matched,src/net/netsession.cpp,
0x000FC990,CNetSession::Func_FC990,func,"this=esi",matched,src/net/netsession.cpp,
0x000FCBF0,CNetSession::Func_FCBF0,func,"this=eax",matched,src/net/netsession.cpp,
0x000FCD00,CNetSession::IsLastRanked,func,"this=esi",matched,src/net/netsession.cpp,
0x000FD660,CNetSession::IsGameOwner,func,"this=esi",matched,src/net/netsession.cpp,
0x000FD720,NotifyLobbyEvent,func,"cdecl value session=stack",matched,src/net/netsession.cpp,
0x000FD760,CNetSession::ParseLobbyAddress,func,"this=stack ret 4",matched,src/net/netsession.cpp,
0x000FE230,HandleStamp,func,cdecl,matched,src/net/snapshothandlers.cpp,
0x000FE2C0,HandleBlocks,func,cdecl,matched,src/net/snapshothandlers.cpp,
0x000FE590,CNetSession::FindSlot,func,"this=esi id=edi",matched,src/net/sessionresults.cpp,
0x000FE760,LobbyEventTextId,func,"kind=eax",matched,src/net/sessionresults.cpp,
0x000FECE0,LobbyErrorTextId,func,"code=eax",matched,src/net/sessionresults.cpp,
0x000FED70,IsReliableMsgType,func,cdecl,matched,src/net/sessionresults.cpp,
0x00188880,CEnvironment::FixupPointers,func,"this=esi",matched,src/world/environment.cpp,
```
