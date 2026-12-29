# Wave 1: audio / vehicle / camera leaf TUs

What one agent found on the `E_audio_vehicle_camera` list in `build/wave1.json`. All harness runs use
`/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL`.

## Results

| TU | Functions | Matched | Notes |
|---|---|---|---|
| `vehicle/getposition.cpp` | `0x106600` | 1/1 | header-inline copy of `CCarEntity::GetPosition` |
| `vehicle/applyforce.cpp` | `0x1064B0`, `0x106500`, `0x106590` | 3/3 | rigid-body impulse/force accumulators; `0x1064B0` is a header-inline copy |
| `vehicle/networkcarsetup.cpp` | `0x18C260`, `0x18C280` | 2/2 | |
| `vehicle/snapshotbuffer.cpp` | `0x190110` | 1/1 | net snapshot header (`this` = `0x64B288`) |
| `audio/soundmgrservice.cpp` | `0x1354A0` | 0/1 | header-inline `CSoundMgr::Service`; only the callee's `this` convention differs |
| `audio/b3xboxfx.cpp` | `0x14A4E0` | 1/1 | `CSoundMgr::LoadEffects` (vtable `0x3AD174` slot 3) |
| `audio/dspfilter.cpp` | `0x152B00`, `0x152B50`, `0x152BE0` | 1/3 | 4 more functions not attempted (see below) |
| `audio/enginesoundcfg.cpp` | `0x159470`, `0x1594E0` | 2/2 | not camera code: engine-sound config and parameters |
| `camera/screenlayout.cpp` | `0x1587E0`, `0x158840`, `0x1588A0` | 1/3 | header-inline layout helpers |
| `audio/engineparamlimit.cpp` | `0x1595A0`, `0x1596B0`, `0x159710` | 3/3 | |
| `audio/enginecurves.cpp` | `0x158DE0`, `0x158E30`, `0x158F40` | 2/3 | |
| `camera/cartables.cpp` | 7 functions `0x158A60`–`0x158D10` | 7/7 | car id tables, track-data relocation |

That's **24 of 30 attempted functions matched**. Four `audio/dspfilter` functions weren't attempted:
`0x1526A0`, `0x152720`, `0x152800` (0x2F2 bytes) and `0x152CC0`. They need stand-ins for about ten
RW-audio-side DSP calls (`0x20A1B0`, `0x20B450`, `0x20BC00`/`40`/`60`, `0x20BCB0`, `0x20C2D0`,
`0x1F5A10`, `0x1F5AA0`, `0x1F6370`, `0x1F63B0`), and `0x152800` has its own custom convention
(EAX, EBX, ECX, EDI and a stack argument).

### Non-matches

- **`0x1354A0` `CSoundMgr::Service`**: everything matches except that the harness *pushes* `this` for
  the engine update `0x1CA530`, where the game passes it in EAX. That's a stand-in problem.
  The stand-in (`harness/audio/soundmgrservice.engine.cpp`) is shaped after `0x1CA530` and its callees.
  Depending on the shape, LTCG gives `this` in EBX, EBP or on the stack, never EAX.
- **`0x1587E0` `GetLayoutPoint`**: the game computes `shl ecx,2` once, then loads
  `[ecx+tbl]`/`[ecx+tbl+2]`. Every shape we tried gives `[ecx*4+tbl]` (5 shapes: field access, pointer,
  reference, `short[][2]`, byte-offset cast).
- **`0x1588A0` `GetLayoutBoxEnd`**: the index stays on the stack instead of EDX, which shifts the
  register allocation. The arithmetic and the split multiply agree.
- **`0x158F40` `EvaluateCurve`**: ESI and EDX are swapped between the points pointer and `n-1`.
  The clamp, the search loop (unrolled ×4 by VC itself) and the interpolation agree.
- **`0x152B00` `CDspFilter::ToFixed` and `0x152B50` `SetGains`**: the game stores
  `min(x,1)*8388607` back to the argument's stack slot and runs `cvttss2si` from memory. Ours
  converts from XMM0. Tried: writing back into `x`, a by-reference converter, explicit asm, and an
  Abs-style asm min.

## Matching rules learned

1. **Header-inline copies explain lone one-function "TUs".** `vehicle/getposition` (`0x106600`),
   `audio/soundmgrservice` (`0x1354A0`) and `camera/screenlayout` are each inlined at some call sites and called
   elsewhere. Like the core maths block, they are the out-of-line COMDAT copies at the head of
   the next module. Use `HEADER_INLINE` plus `#pragma inline_depth(0)` in the driver.
   `0x1064B0` (`ApplyImpulse`) is inlined into `0x10782A` but has an out-of-line copy at the
   head of `vehicle/applyforce`.
2. **Accumulating through an inline helper keeps the store in place.** `m_force = Vec4Add(m_force, f)`
   stores before the later `m_matrix` load (`0x106500`). `m_force.v = _mm_add_ps(...)` lets VC
   hoist the load above the store.
3. **A by-reference helper turns load/add/store into `add [mem],reg`.**
   `template<class T> void Reloc(T *&p, int base)` gives memory-RMW adds. The game's
   relocation code (`0x158B70`, `0x158CC0`, `0x158D10`) writes `p = (T *)((int)p + base)` inline.
   In batches of independent fix-ups, **statement order picks the register for each load**. For
   example, `0x158B70` needs `p2C` before `recsA`, and `pAC, p9C, recsC`.
4. **Out-parameter vs return slot.** `0x106590` takes `this` in EAX and the result pointer as its
   first *stack* argument. `void TorqueAt(CVec4 &out, ...)` reproduces that. `CVec4 TorqueAt(...)`
   gets the return slot in EAX and `this` in ECX.
5. **Load order inside an inlined clamp.** In `0x1595A0`, reading `cur`, `min` and `max` before
   `prev` (locals in that order inside the helper) fixes the XMM1/XMM2 swap in every block but the
   first.
6. **A switch whose `case 1` survives lowering.** `dec ecx; je; sub ecx,2; jne` with case 1
   jumping to the same code as default (`0x190110`) is written as a flag-setting switch with
   `case 1:`, `case 3:` and `default:`, followed by `if (flag)`. `if (mode == 3)` and
   `case 1: default:` both drop the case-1 test.
7. **Globals that the rest of the game writes must escape in the driver**
   (`void *volatile g_escape[] = {&g, ...}`). Otherwise LTCG constant-folds never-written globals
   (whole stand-in loops vanished) or reorders loads around stores through `this` (`0x190110`).
8. **Stand-in leaves must clobber registers.** An empty or trivial stand-in for an RW/XDK
   function lets LTCG keep values in EAX/ECX/EDX across the call. Calling through a volatile
   function pointer fixes it, and it also fixed `this` for `Service` (EAX → ESI).
9. **Chained assignment keeps a float constant in an XMM register.** `o[9] = ... = o[0] = 1.0f;`
   gives `movss [..],xmm3` stores (`0x158E30`). Separate statements store `0x3F800000` as an integer
   immediate. The chain's right-to-left order is the store order.
10. **Parameter order picks registers.** Two more cases: `LimitParamChange(prev, cur, limits)`
    (cur=ECX, prev=EDX, limits=EAX) and `FindNextCar(current, limit, cls)` (cls=EBX, current=EDI,
    limit on the stack).
11. **VC 7.1 unrolls simple search loops by 4** with a remainder loop (`0x158F40`). That's
    compiler output, not hand-unrolled source.
12. **`XGetAudioFlags() & 0xFF`** gives `and eax,0xff`. A `(unsigned char)` cast gives
    `movzx eax,al` (`0x14A4E0`).
13. **Large local struct initialisation**: constants shared with earlier code (`4`, `0xD`, `0xE`)
    are hoisted into registers. Get the store order right by matching the source order to the
    game's stores. The game initialised `route[10..20]` before `route[0..9]`.

## Names and layouts

- **`CCarEntity`** (`include/vehicle/carentity.h`): `+0xBC` speed, `+0xF0`/`+0x100` impulse
  and angular-impulse sums, `+0x110`/`+0x120` force and torque sums, `+0x204` matrix,
  `+0x1400` throttle, `+0x1444` boost clamp flag, `+0x149C` engine rad/s, `+0x14A4` engine off,
  `+0x14C8` gear. The player slots at `0x64B380` (stride `0x30`) hold the car at `+0xC`.
- **Engine sound**: `CEngineAudioParams` (rpm, gear, throttle×3, mph, extra; 0x1C bytes).
  `CEngineSoundCfg` (pointer at vehicle-audio `+0x34`) holds `limits[6]` at `+0`, curve groups at
  `+0x3C`, and the group count at `+0x40`. Curves are piecewise-linear `(x,y)` tables mapping an
  input parameter to one of 20 outputs per group.
- **`CSoundMgr`** (`0x40B310`, vtable `0x3AD174`): `+4` surround flag, `+0x2DFC` DSP image,
  `+0x2E04` effects-on flag, `+0x6B64` SFX volume (0..255). Its engine update `0x1CA530` takes
  `this` in EAX.
- **`CSnapshotBuffer`** (`0x64B288`): header fields `+0x0C`/`+0x10` local and remote racer counts,
  `+0x20` 64-bit session id (from `[0x4D5370]+0x70`), 6 racers × 8 bytes at `+0x28`.
- **Car tables**: ids `0x39FC90` (67 × u64), class `0x3A01D8`, rank `0x3A02E8`, and 40 more ids at
  `0x3A06F0`.

### Proposed `config/symbols.csv` rows

```
0x00106600,CCarEntity::GetPosition,func,"this=ecx ret=eax",matched,src/vehicle/getposition.cpp,"header inline copy"
0x001064B0,CCarEntity::ApplyImpulse,func,"this=esi imp=eax pt=stack ret 4",matched,src/vehicle/applyforce.cpp,"header inline copy"
0x00106500,CCarEntity::ApplyForce,func,"this=eax f=ecx pt=stack ret 4",matched,src/vehicle/applyforce.cpp,
0x00106590,CCarEntity::TorqueAt,func,"this=eax out,pt,f=stack ret 0xC",matched,src/vehicle/applyforce.cpp,
0x0018C260,CVehicleModelSet::GetAltValue,func,"this=ecx",matched,src/vehicle/networkcarsetup.cpp,"set at 0x734FC0"
0x0018C280,CVehicleModelSet::GetStats,func,"this=eax ret 0xC",matched,src/vehicle/networkcarsetup.cpp,
0x00190110,CSnapshotBuffer::FillHeader,func,"this=eax ret=al",matched,src/vehicle/snapshotbuffer.cpp,
0x001354A0,CSoundMgr::Service,func,"this=esi",guess,src/audio/soundmgrservice.cpp,"NONMATCHING: stand-in convention"
0x001CA530,CSoundMgr::UpdateEngine,func,"this=eax stack4 ret 0x10",likely,disasm,
0x001F5810,AudioBeginFrame,func,cdecl,likely,disasm,"RW audio side"
0x001F5840,AudioEndFrame,func,cdecl,likely,disasm,"RW audio side; frame counter 0x41B418"
0x0014A4E0,CSoundMgr::LoadEffects,func,thiscall,matched,src/audio/b3xboxfx.cpp,"vtable 0x3AD174 slot 3"
0x0014A6A0,CSoundMgr::DisableEffects,func,thiscall,likely,disasm,"vtable 0x3AD174 slot 4"
0x00152B00,CDspFilter::ToFixed,func,"x=stack ret 4",guess,src/audio/dspfilter.cpp,"NONMATCHING"
0x00152B50,CDspFilter::SetGains,func,"this=ecx a=xmm0 b=stack ret 4",guess,src/audio/dspfilter.cpp,"NONMATCHING"
0x00152BE0,CDspFilter::SetParam,func,"this=esi id=eax v=stack ret 4",matched,src/audio/dspfilter.cpp,
0x00159470,CEngineSoundCfg::Relocate,func,"this=edi",matched,src/audio/enginesoundcfg.cpp,
0x001594E0,CEngineAudioSource::GetEngineParams,func,"this=eax out=edx f=stack ret 4",matched,src/audio/enginesoundcfg.cpp,
0x001595A0,LimitParamChange,func,"cur=ecx prev=edx limits=eax",matched,src/audio/engineparamlimit.cpp,
0x001596B0,CRelocGroup::Relocate,func,"this=ebx base=edi",matched,src/audio/engineparamlimit.cpp,
0x00159710,CRelocSet::Relocate,func,"this=esi base=eax",matched,src/audio/engineparamlimit.cpp,"block at g_game+0x2E204"
0x001587E0,GetLayoutPoint,func,"layout=ecx ret=eax idx=stack",guess,src/camera/screenlayout.cpp,"NONMATCHING; header inline copy"
0x00158840,GetLayoutBoxPos,func,"layout=ecx ret=eax idx=stack",matched,src/camera/screenlayout.cpp,"header inline copy"
0x001588A0,GetLayoutBoxEnd,func,"layout=ecx idx=edx ret=eax",guess,src/camera/screenlayout.cpp,"NONMATCHING"
0x00158DE0,CTrackData::Relocate,func,"this=ecx",matched,src/audio/enginecurves.cpp,
0x00158E30,CEngineSoundEval::EvaluateCurves,func,"stack3 ret 0xC (no this)",matched,src/audio/enginecurves.cpp,
0x00158F40,EvaluateCurve,func,"curve=edi inputs=ecx out=ebx",guess,src/audio/enginecurves.cpp,"NONMATCHING: ESI/EDX"
0x00158A60,FindCarIndex,func,cdecl,matched,src/camera/cartables.cpp,
0x00158AA0,GetCarId,func,"idx=ecx ret=edx:eax",matched,src/camera/cartables.cpp,
0x00158AD0,FindTrafficIndex,func,cdecl,matched,src/camera/cartables.cpp,
0x00158B10,FindNextCar,func,"cls=ebx cur=edi limit=stack",matched,src/camera/cartables.cpp,
0x00158B70,CTrackScene::Relocate,func,"this=esi base=edx",matched,src/camera/cartables.cpp,"block at [0x6137E0]"
0x00158CC0,CTrackSplines::Relocate,func,"this=ecx base=edx",matched,src/camera/cartables.cpp,
0x00158D10,CTrackSceneItem::Relocate,func,"this=eax base=edx",matched,src/camera/cartables.cpp,
0x00734FC0,g_vehicleModelSet,data,,guess,src/vehicle/networkcarsetup.cpp,
0x0064B380,g_playerSlots,data,,guess,audio/enginesoundcfg/vehicle/getposition,"stride 0x30; car at +0xC"
0x0039FC90,g_carIds,data,,likely,src/camera/cartables.cpp,"67 x u64"
```

## Merge items

- **CVec4 helpers**: `Vec4Add`/`Vec4Sub`/`Vec4Cross` are in `include/vehicle/carentity.h` and
  belong in `include/core/vec4.h`. Keep `Vec4Add` as a by-value inline helper (rule 2).
- **`include/hud/playercars.h`**: `CRaceState::racers` is really `racers[6]`, followed by the local
  and remote counts at `0x73A1C0`/`0x73A1C4`. `vehicle/snapshotbuffer` uses its own view (`CSnapRaceState`).
  The flags case `research/phase1/harness/flags/flags_memcpy.cpp` has a second copy of
  `CSnapshotBuffer`, which now lives in `include/vehicle/snapshotbuffer.h`.
- **`include/audio/soundmgr.h`** (new) now gives `CSoundMgr` its vtable. Its sub-objects
  `g_soundBanks` (`+0x4E4`) and `g_soundPlayer` (`+0x534`) are separate globals in
  `include/audio/soundparams.h` and should become members.
- **TU split**: the camera rows `camera/cartables`/`006`/`010`/`011` are mostly vehicle-audio and
  track-data code. `vehicle/getposition`, `audio/soundmgrservice` and `camera/screenlayout` are header-inline copies heading the
  next module.
- **Shared stand-ins**: `harness/audio/soundmgrservice.engine.cpp` (the `0x1CA530` tree) and the
  clobbering-leaf pattern (rule 8) could live in a shared stand-in library.

## Friction

- With the full harness output, counting `!!` lines across all targets hides per-function
  progress. A scratch `tryf.py` (one target's diff count) and `dump.py` (any symbol's code) were
  essential. This repeats the earlier `--dump` request.
- `xbedis.py` disassembles from any address, so the instructions just before a call site are
  misaligned. A `--before N` option that starts at a known function start would help.
- A Git Bash heredoc with an apostrophe broke in one long multi-file command, so the files were
  written with the Write tool instead.
