# Wave 1: world / game modes / front end (`F_world_modes_fe`)

Results, matching rules, names and friction from the wave-1 agent that owned the 13 leaf TUs
listed under `F_world_modes_fe` in `build/wave1.json`. Every harness run used
`/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL`.

## Results

**15 of 22 functions matched.**

| TU | Functions | Matched | Notes |
|---|---|---|---|
| `src/gamemodes/gamemodes_010.cpp` | `0x28440` `C_vt_003A9280::Slot63` | 1/1 | needed `if (x) return true; return false;` (rule 1) |
| `src/gamemodes/gamemodes_014.cpp` | `0x2C070` `C_vt_003A98A0::Slot63` | 1/1 | same as above |
| `src/gamemodes/bothplayers.cpp` | `0x243A0` `CGameModeB::BothKindZero` | 1/1 | returns `int`; `this` dropped, `ret 8` |
| `src/gamemodes/gamemodes_004.cpp` | `0x241A0` `RefillBoost`, `0x241D0` `CB3GameMode::GetQueryValue` | 2/2 | racer in EDX, tail `jmp [edx+0xC]` |
| `src/gamemodes/normaliselength.cpp` | `0x2C0D0` `NormaliseLength(CVec4&)` | 1/1 | an out-of-line copy of a vector helper (54 callers) |
| `src/world/world_012.cpp` | `0x19E210` `CDistancePath::DistanceBetween` | 1/1 | `this` EAX, `a` XMM2, `b` on the stack |
| `src/world/distancepath.cpp` | `0x19E160` `CDistancePath::ParamAt` | 0/1 | loop pointer bias (rule 3) |
| `src/world/gamedatareset.cpp` | `0x18B150` `CB3GameData::Reset` | 1/1 | matched on the first try |
| `src/world/texanim.cpp` | `0x19B1E0` `CTexAnimator::Update` | 0/1 | aliasing and register allocation (rule 6) |
| `src/world/trafficcars.cpp` | 7 traffic functions `0x19E2A0`-`0x19E860` | 5/7 | `0x19E430` differs only in register allocation; `0x19E860` has one hoisted conversion |
| `src/frontend/screens/screens_031.cpp` | `0x8D630` `PickRandomUnlocked` | 0/1 | RNG add order, and the pick/id registers |
| `src/frontend/widgets/vlist.cpp` | `0xEEFD0` `C_vt_003AB528::Release`, `0xEF060` `CB3VOptionsSelectComponent::Init` | 1/2 | `Release`: the `+4` is folded into the hoisted index |
| `src/frontend/widgets/C_vt_003AB548.cpp` | `0xEE490` `C_vt_003AB548::Release` | 0/1 | same `FeFree` folding as `0xEEFD0` |

New headers (all new files):
- `include/gamemodes/racer.h`, `include/gamemodes/moderules.h`;
- `include/world/distancetable.h`, `eventdata.h`, `texanim.h`, `roadnet.h`, `trafficlight.h`;
- `include/frontend/feheap.h`, `randomunlock.h`, `vlist.h`, `tip.h`, `voptionsselect.h`.

Drivers are in `harness/{gamemodes,world,frontend/screens,frontend/widgets}/`. Shared stand-ins are in
`harness/gamemodes/moderules.standins.h` and `harness/frontend/widgets/feheap.standins.h`.

No state-machine code was touched, so this wave makes **no assumptions about `CStateMachine`**.

## Matching rules learned

1. **`bool` return through `sete al` alone.** `return m_state == 8;` gives `xor eax,eax; cmp; sete al`.
   `if (m_state == 8) return true; return false;` gives the game's `cmp [ecx+0x60],8; sete al; ret`.
   That holds even for virtuals, whose callers are unknown (`0x28440`, `0x2C070`).
   - The `mov eax,1` / `xor eax,eax` form (`0x243A0`) is an `int` return, not a `bool`.
2. **VC 7.1 unrolls counted `for`/`while` loops, but not `do`-`while` loops.**
   - `0x8D630`: `for (i = 0; i < 100; i++)` is unrolled ×5.
   - `0x19E160`: the walk loops are unrolled ×4.
   - The game's loops are rolled. Written as `do { ... } while (++i < n)` (guarded by an `if` where needed), they stay rolled and the block layout matches.
   - Store-only count-down loops (`0x18B150`: 12 and 20 iterations) stayed rolled as plain `for`.
   - This refines the pilot's rule 7 (`pilot-frontend.md`).
3. **Strength reduction bases the walking pointer on the array read first in the source.**
   - `0x19E5B0`/`0x19E640` read `linkNode[i]` and `linkPoint[i]` (24 bytes apart).
   - The game's pointer is `&linkNode[i]`, with `[p+0x18]` for the point. That required reading `point` **first** in the source: `int point = links[1][i]; int node = links[0][i];`.
   - Reading `node` first based the pointer on `linkPoint`.
4. **Hoist the struct's fields into locals inside a header inline.** `CDistancePath::DistanceAt` (inlined 2–5 times per function in world_012 and world/trafficcars) matched only with `int count = m_table->count; const CDistanceEntry *entries = m_table->entries; int prev = i - 1;`. Reading `m_table->entries[...]` directly re-loads the pointer and indexes `[eax*8-8]` instead of through `prev`.
5. **Name the two sides of a float comparison, and return early from the "keep" side.**
   - `0x19E2A0` computes `toCar` before evaluating the third `DistanceAt`.
   - Its comparison is `comiss toNext,toCar; ja keep`.
   - That needed `float toCar = ...; float toNext = ...; if (toNext > toCar) return car; return next;`.
6. **Globals inside escaping objects.** Several functions re-read a global after a store through an unrelated pointer:
   - `0x557A4C` in `0xEEFD0`;
   - `0x557A54` in `0xEF060` (`mov dx,word [g]` then `add dword [g],5`);
   - `owner->set` after the tick-counter stores in `0x19B1E0`.

   Under LTCG a plain global whose address is never taken is known not to alias, so the harness hoists it. Taking its address in the driver (`void *volatile harness_escape = &g;`) restores the game's re-reads. In the game these globals sit inside larger objects (the front-end manager around `0x557A20`, the world object at `0x60EA00`) whose addresses are passed around. This made `0xEF060` match.

   Side effect: escaping the tick counters in `0x19B1E0` moved its stack argument into EBX.
7. **Library callees need opaque stand-ins.** A CRT callee outside LTCG (`atol` `0x243A41`) must clobber every caller-saved register, including XMM. A pinned stand-in with a visible body lets LTCG keep XMM values live across the call. Calling through a `volatile` function pointer inside the stand-in fixes that (`harness/world/texanim.drv.cpp`).
8. **The callee's real body decides the caller's code.**
   - `0x19E6D0` matched once the real `0x19E860` was linked in its place. That callee's stack argument and register clobbers differ from a function-pointer stand-in.
   - With the stand-in, LTCG passed `light` in EAX.
9. **Pilot rule 2 holds again.** Stack arguments + `ret N` + no `this` set-up means a member function that doesn't use `this`. This gave matches for `0x241D0` (`ret 0xC`), `0x243A0` (`ret 8`) and `0x19E5B0`/`0x19E640` (`ret 0x10`), and the right convention for `0x19E430` (`ret 8`) and `0x19E860` (`ret 4`).
10. **Unsolved: a header-inline helper whose index is offset by a constant and which takes the address of a sub-object (`FeFree`).**
    - The game keeps `layer + 1` as a value, as in `lea edx,[eax+1]`, with the sum kept in a stack slot.
    - It indexes with `shl edx,4; lea esi,[edx+base+4]`.
    - The harness folds that into `layer*16 + 0x14`, or hoists `layer*16 + 4`.

    About 10 shapes were tried:
    - a member `Free` on the `+4` sub-struct;
    - a free function with a pointer to the sub-struct;
    - a free function with a reference to the record;
    - `short` layer;
    - re-reading `m_layer` per call;
    - the helper in a separate (non-inline) module, which `/Ob1` doesn't inline.

    This blocks `0xEEFD0` and `0xEE490` (frees are inlined 7× in the latter).

## Names, layouts and evidence

- **Game modes.**
  - `C_vt_003A9280` (`g_game+0x2DED0`) and `C_vt_003A98A0` (`+0x2DF44`) both override slot 63 as `state == 8`, with the state at `+0x60` and `+0x68` respectively.
  - Slot 57 (`0x241D0`) is shared by six modes and returns `query->+0x4C` through an out-pointer.
  - Slot 65 (`0x243A0`) is shared by `0x3A9B18`/`0x3A9FB8` and tests two racers' `+0x1920`.
- **Racer** (`0x27E0` bytes):
  - `+0x16C4` boost;
  - `+0x1920` kind;
  - `+0x19BC` signed slot index into `g_racerSlots` (`0x64B380`, `0x30`-byte records, object pointer at `+0xC`).
  - `RefillBoost` (`0x241A0`) sets boost to 1.0 and calls the slot object's slot 3.
- **`0x2C0D0`** is `float NormaliseLength(CVec4&)`.
  - It is `CVec4::Normalise` (`0x11640`) that also returns the length.
  - It is placed in gamemodes/normaliselength as the first module that didn't inline it.
  - It uses its own `.rdata` copy of `kVec4One` (`0x386194`).
  - It belongs in `include/core/vec4.h`.
- **Distance tables (world streaming/traffic).**
  - `CDistancePath` is the first member of each `0x4C`-byte traffic path at `0x60EC2C`. It holds a pointer to `{+4 entries (8-byte), +0x10 count}`.
  - `DistanceAt(t)` (inline) gives the distance at a parameter.
  - `ParamAt` (`0x19E160`) is its inverse.
  - `DistanceBetween` (`0x19E210`) is `DistanceAt(a) - DistanceAt(b)`.
- **Traffic.**
  - Cars at `0x63DCB0` (`0x50` bytes):
    - `+0x10` stop distance (`-1` = none);
    - `+0x2C` braking reach;
    - `+0x30` path parameter;
    - `+0x41` path;
    - `+0x44`/`+0x45` behind/ahead links;
    - `+0x46` mode (1 = driving, 2 = stopping);
    - `+0x49`.
  - `g_laneCars` (`*0x649B7C`) maps a path point (path `+4` base + point) to a car.
  - Traffic lights are `0x18` bytes at world `+0x117CC`, with the count at `+0x363AF`. Their fields:
    - lanes `+0`;
    - timing `+4` (phase times at `+4/+8/+0xC`);
    - phase start/length `+8/+0xC`;
    - queued cars `+0x10`;
    - phase `+0x14`.
  - The light functions:
    - `0x19E6D0` cycles the phases 0→1→2→0;
    - `0x19E800` releases the queued cars;
    - `0x19E860` queues approaching cars that can stop (with a 0.8 braking margin).
- **Road junctions.** Nodes at `0x6137E4` (`0x118` bytes, spline at `+0x40`). Junction links are `node[24]` at `+6`, `point[24]` at `+0x1E` and a count at `+0x48`.
- **World environment block** (world `+0x1265C0`):
  - `0x18B150` resets 20 slots, 5 channels, 6 ints, 4 timers and 12 pairs, then sets mode 1 and clears 4 flags.
  - `0x18B250` (next) switches on the mode.
- **Animated textures.**
  - `0x19B1E0` walks the active list (`set+0xE`/`+0x10`) of `0x28`-byte entries.
  - It reads hold counts from frame-name suffixes with `atol(name + strlen(frame0name))` (texture name at `+0x48`).
  - It also steps a 2-tick/17-phase counter (`0x4D6664`/`0x4D6660`).
- **Front end.**
  - Widget base (I11):
    - `+4` next in `g_feWidgets` (`0x557A58`);
    - `+8` short layer, handed out 5 at a time from `0x557A54`;
    - `+0xA`/`+0xB` flags.
  - Per-layer heaps at `*0x557A4C` (16-byte records: mode, heap (free list at `+0x10`), used list). Blocks have an 8-byte `{next, prev}` header.
  - Slot 1 of `0x3AB528` and `0x3AB548` frees their blocks.
  - `0xEF060` is `CB3VOptionsSelectComponent::Init`, called from `0x60784` with `g_widgetMgr+0xB9C`.
  - `0x8D630` picks a random unlocked id from 100 u64 ids (`0x39D870`) and flags (`0x44D068`, profile `+0x548`). It uses a front-end RNG at `0x4D1FD8` with a `(short)` high half.

### Proposed `config/symbols.csv` rows

```
0x00028440,C_vt_003A9280::Slot63,func,thiscall,matched,src/gamemodes/gamemodes_010.cpp,"state(+0x60) == 8"
0x0002C070,C_vt_003A98A0::Slot63,func,thiscall,matched,src/gamemodes/gamemodes_014.cpp,"state(+0x68) == 8"
0x000243A0,CGameModeB::BothKindZero,func,"ret 8 (this dropped)",matched,src/gamemodes/bothplayers.cpp,slot 65
0x000241A0,RefillBoost,func,"racer=edx",matched,src/gamemodes/gamemodes_004.cpp,
0x000241D0,CB3GameMode::GetQueryValue,func,"ret 0xC (this dropped)",matched,src/gamemodes/gamemodes_004.cpp,slot 57
0x0002C0D0,NormaliseLength,func,"vec=eax ret xmm0",matched,src/gamemodes/normaliselength.cpp,"CVec4 header inline; out-of-line copy"
0x0019E210,CDistancePath::DistanceBetween,func,"this=eax a=xmm2 b=stack ret 4",matched,src/world/world_012.cpp,
0x0019E160,CDistancePath::ParamAt,func,"this=eax d=xmm0",guess,src/world/distancepath.cpp,"NONMATCHING: loop pointer bias"
0x0018B150,CB3GameData::Reset,func,"this=eax",matched,src/world/gamedatareset.cpp,
0x0019B1E0,CTexAnimator::Update,func,"ret 4 (this dropped)",guess,src/world/texanim.cpp,"NONMATCHING"
0x0019E2A0,CTrafficPath::CarNear,func,"this=eax param=stack ret 4",matched,src/world/trafficcars.cpp,
0x0019E430,CTraffic::NearestNeighbour,func,"ret 8 (this dropped)",guess,src/world/trafficcars.cpp,"NONMATCHING: regalloc"
0x0019E5B0,CRoadNetwork::FindLinkAtOrBefore,func,"ret 0x10 (this dropped)",matched,src/world/trafficcars.cpp,
0x0019E640,CRoadNetwork::FindLinkAfter,func,"ret 0x10 (this dropped)",matched,src/world/trafficcars.cpp,
0x0019E6D0,CTrafficLight::Update,func,"this=esi now=stack ret 4",matched,src/world/trafficcars.cpp,
0x0019E800,CTrafficLight::ReleaseCars,func,"this=edx",matched,src/world/trafficcars.cpp,
0x0019E860,CTrafficLights::QueueCars,func,"ret 4 (this dropped)",guess,src/world/trafficcars.cpp,"NONMATCHING: one hoisted cvttss2si"
0x0008D630,PickRandomUnlocked,func,"ret edx:eax",guess,src/frontend/screens/screens_031.cpp,"NONMATCHING"
0x000EEFD0,C_vt_003AB528::Release,func,thiscall,guess,src/frontend/widgets/vlist.cpp,"NONMATCHING: FeFree folding"
0x000EF060,CB3VOptionsSelectComponent::Init,func,"this=eax",matched,src/frontend/widgets/vlist.cpp,"probably CB3VOptionsSelectComponent's own TU"
0x000EE490,C_vt_003AB548::Release,func,thiscall,guess,src/frontend/widgets/C_vt_003AB548.cpp,"NONMATCHING: FeFree folding"
0x0064B380,g_racerSlots,data,,likely,,0x30-byte records
0x0060EC2C,g_trafficPaths,data,,likely,,0x4C-byte records; CDistancePath first
0x0063DCB0,g_trafficCars,data,,likely,,0x50-byte records
0x00649B7C,g_laneCars,data,,likely,,unsigned char*
0x006137E4,g_roadNodes,data,,likely,,0x118-byte records
0x004D6664,g_texAnimTick,data,,likely,,
0x004D6660,g_texAnimPhase,data,,likely,,
0x0044D068,g_unlocked,data,,guess,,char[100] inside profile 0x44CB20
0x0039D870,g_unlockableIds,data,,guess,,u64[100]
0x004D1FD8,g_feRandom,data,,likely,,CRandom
0x00557A54,g_feNextLayer,data,,likely,,
0x00557A58,g_feWidgets,data,,likely,,
```

## Merge items

- **Racer layout.** `include/gamemodes/racer.h` unions the fields in `gamemode.h` (`CRacer`) and `hud/playercars.h` (`CRacer`/`CRaceProgress`). One shared racer header should replace all three.
- **Game-mode base.** `include/gamemodes/moderules.h` re-declares `CB3GameMode` because it can't include `gamemode.h` (two different `CRacer`s). Fold the two into one header.
- **`NormaliseLength`** belongs in `include/core/vec4.h` as a `CVec4` member next to `Normalise`. The src file would then keep only a `HEADER_INLINE` marker.
- **Front-end widgets.**
  - `include/frontend/feheap.h`'s `g_feHeapLayers` is `fecommon.h`'s `g_feLayers`.
  - `CFeWidget` is `widgetmgr.h`'s `CWidget` with its fields.
  - `widgetmgr.h` should include the per-widget headers (`vlist.h`, `tip.h`, `voptionsselect.h`) instead of declaring opaque copies.
- **TU split.** `0xEF060` (`CB3VOptionsSelectComponent::Init`) is probably the head of `CB3VOptionsSelectComponent`'s own TU (its virtuals follow at `0xEFF90`/`0xF0910`), not part of `vlist.cpp`.
- **Traffic path vs distance table.** `CTrafficPath` (in `trafficlight.h`) embeds `CDistancePath` (in `distancetable.h`). `world/distancepath`, `world_012` and `world/trafficcars` share these; world/distancepath/012 may be one TU (adjacent and tightly related).
- **H1–H7 header-constant includes** are still `TODO(merge)` in every file.

## Friction

1. **The harness has no "escape this global" or "opaque library callee" helpers.** Rules 6 and 7 needed hand-written `volatile` tricks. A `harness/common/escape.h` (`ESCAPE(g)`) and an `OPAQUE_CALL` helper next to `pin.h` would help.
2. **Rule 8 makes stand-ins for big callees nearly useless.** Under LTCG the callee's real body sets the caller's convention and clobbers. Decompiling the callee first (even when it won't match) beat any stand-in. The workflow's "work bottom-up" advice is worth stressing.
3. **Existing pilot headers declare opaque, conflicting types** (`CRacer` ×2, the `C_vt_*` widgets with private `m_data`, `CFeLayer`). New TUs can't include them together with real layouts, so each wave adds parallel declarations. A rule that shared classes get one owner header with real fields would cut merge work.
4. **The harness reports one target per line, with no diff size.** Iterating over variants needed an `awk` count of `!!` lines per target. A `--summary` mode (differing-instruction count per target) would speed up variant search.
