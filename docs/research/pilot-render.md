# Pilot: render / gamemodes / audio TUs (parallel workflow)

One agent's results from the first parallel decompilation pilot. It covers five TUs from
`config/tu_split.csv`, the matching rules learned on the way, and the friction met with the workflow
and tools. All harness runs use the fixed flags `/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL`.

## Results

| TU | Functions | Matched | Notes |
|---|---|---|---|
| `src/audio/vehicleaudiomgr.cpp` | `0x134ED0`, `0x134F80`, `0x134FE0` | 2/3 | `0x134F80` (container constructor) differs only in the register for `this` |
| `src/gamemodes/gamemodes_002.cpp` | `0x23BD0`, `0x23C10`, `0x23C20` | 2/3 | `0x23BD0` differs only in the callees' conventions |
| `src/render/hudbar.cpp` | `0x48430`, `0x485F0` | 1/2 | `0x485F0` (`Lerp`) has 4 instructions scheduled differently |
| `src/render/blursetup.cpp` | `0x458C0`, `0x45910` (`0x459C0` not attempted) | 2/2 | `0x459C0` (0x51B bytes) needs nine helper stand-ins first |
| `src/audio/proximityaudio.cpp` | `0x156300` (`0x155FD0` not attempted) | 0/1 | callee conventions; `0x155FD0` (0x321 bytes) needs four helper stand-ins first |

That's **7 of 11 attempted matched**, with 2 large functions not attempted.

None of these TUs calls RenderWare directly, so `include/rw/rw_min.h` was not created. The only
RenderWare call nearby is in the 2D library's flush, `0x1C69C0`, which calls `0x1D7D50(prim, count,
vertices, 0x18)`. That RW function calls `0x1D7040`, then forwards all four arguments to
`D3DDevice_DrawVerticesUP` (`0x34FD80`). It's a RenderWare Xbox draw-primitive-UP wrapper, and its
RW name is still unknown.

## Matching rules learned

1. **Base-class vtable stores really are dead-store eliminated, and the base class is needed to
   match.** This confirms `classes.md` §4.2 and answers its "next step" for `0x134FE0`. Arrays of
   polymorphic members constructed by an inline constructor give two different shapes:
   - **Without a base class**, VC CSEs the vptr into a register for the 2-element array
     (`mov ecx,vt; mov [eax+0x210],ecx; mov [eax+0x3B0],ecx`). The last element of a 5-element
     array folds to `mov [ecx+0x168],vt`.
   - **With an abstract base**, every element gets an immediate store, and the unrolled loop keeps
     `add ecx,stride; mov [ecx],vt` to the end, exactly as in the game. That base has pure
     virtuals and the shared interface's slot list (I16 for `CVehicleAudio`/`CVehicleAudioAI`, I17
     for `0x3AD148`/`0x3AD190`).

   The base vtables are not emitted (`/OPT:REF`), but the object still references `_purecall`, so
   the harness driver has to define it. Evidence: `harness/audio/vehicleaudiomgr.drv.cpp`.
2. **A member function whose `this` is unused loses `this` but keeps callee-pop.** LTCG removes the
   dead `this` argument, so the call site sets up no ECX or other register, but the function still
   returns with thiscall's `ret N`. The rule: **stack arguments + `ret N` + no `this` set-up at the
   call sites means a non-static member function that doesn't use `this`.** A free (cdecl) function
   stays caller-pop, and a static member does too. Evidence: scratch case (`CA::PlayA` gives `ret 8`,
   `CB::PlayB` gives `ret`); `0x156300` (now `ret 8`). The same likely holds for `0x61FC0` (one stack
   argument, `ret 4`, called with no `this`).
3. **LTCG can pass `this` on the stack (`ret` pops it). It's still unexplained.**
   - `0x146E0` (`CStateMachine::SetState`, 117 callers) takes `this` on the stack, the 64-bit id on
     the stack, and an `int` in EDI.
   - `0x155FD0` takes `this` on the stack (`push edx; call`) with `ret 4`.

   A stand-in with the identical body (it matched `0x146E0` instruction for instruction apart from
   the prologue) gets `this` in EAX in the harness. Tried: 3 extra callers, `__stdcall`. `__stdcall`
   gives callee-pop, but LTCG still moves `this` to EAX.
4. **Stand-ins must copy the callee's body shape, not just its signature.** This extends rule 11 of
   `flags-investigation.md`.
   - `Draw2DRects` (`0x1C7430`) got the game's convention (corners in EAX, colour in ECX, three
     arguments on the stack, caller-pop) only once the stand-in passed the colour straight to a
     `PackColour(ECX)` helper as its first action, and kept the others in memory across a batching
     loop.
   - A simple stand-in got four register arguments instead.
   - To make a stand-in **clobber EAX/ECX/EDX** like a callee that calls RenderWare or the CRT, call
     through a function pointer inside it. That moved the caller's long-lived value from EDX to EBX
     (`0x48430`).
   - A stand-in written from the disassembly of `0x1B4260` (`CStateMachine::FindState`, `this` in
     EBX, `ret 8`) came out **byte-identical**: `harness/gamemodes/gamemodes_002.statemachine.cpp`.
5. **When stand-ins come close, LTCG often swaps the two registers it chooses.**
   - `CSoundPlayer::Play` (`0x1CD8D0`): the game has `this` in ESI and params in EDI. A shaped
     stand-in gets params in ESI and `this` in EDI.
   - `FindSound` (`0x1C9E50`): the game has id in EBX and flags on the stack. The harness gives id
     on the stack and flags in EDI. Reordering the parameters to `(flags, id)` gives id in EDI and
     flags on the stack.
   - The container constructor `0x134F80`: the game has ESI; the harness has EDX, and the dynamic
     initialiser tail-jumps instead of `push esi; mov esi,obj; call; pop esi; ret`.

   **Every** container constructor that calls an out-of-line sub-constructor uses a callee-saved
   register in the game: `0x15790` ESI, `0x1A9930` ESI, `0xFC3D0` EBX, `0x134F80` ESI. Tried for
   `0x134F80`, with no change: the sub-constructor in another object, linking an EXE instead of a
   DLL, `/Ob2`, and `/Oy-`. Open question.
6. **A reference to an array element changes store scheduling.** In `0x48430`,
   `corners[n-1].x = x; corners[n-1].y = h;` sinks the `.y` store below the next element's stores.
   `CVec2 &end = corners[n - 1]; end.x = x; end.y = h;` keeps them together, as the game does.
   About 12 other orderings (`.y` first, chained assignment, pointer arithmetic, `CVec2(x, h)`) did
   not.
7. **Inline-asm `sin`/`cos` helpers use a separate output local.** `0x45910` alternates two stack
   slots (`fld [esp+8]; fcos; fstp [esp+0xC]` then `fld [esp+0xC]; fcos; fstp [esp+8]`). That's
   `float r; __asm fld a __asm fcos __asm fstp r return r;`. Writing back into the parameter
   (`fstp a`, the `Abs` pattern) always reuses one slot. Evidence: `blursetup.cpp` `CosV`.
8. **Divide in place, then return a copy.** `0x458C0` is `CVec4 f(CVec4 &v, float s)`:
   `float t = s; v.v = _mm_div_ps(v.v, _mm_load1_ps(&t)); return v;`. Its output is
   `movaps [ecx]` plus a 4-dword integer copy to the return slot (EAX).
9. **`switch` with a byte index table: one try.** `0x23C20`: cases 0-3/7/8 and 4-6 each written
   out, a separate `default: 0.0f`, and a `bool` computed before the `switch`
   (`comiss; jbe; mov dl,1`). Function-pointer HUD callbacks (`0x48430`) and virtuals (`0x23C20`)
   have fixed standard conventions, so they are the easiest targets to match.
10. **`Lerp` near miss (`0x485F0`).** `a + (b - a) * t` with `align(8)` `CVec2` operators that
    build named locals matches except for the y component of the final add: the game stores the
    temporary's y before loading it, then adds `a.y` from memory. About 20 variants all give the
    same 4-instruction difference: operand order, `+=`, a member `Lerp`, the constructor form,
    split statements, and more call sites. The variants are in the scratch `lerp*.cpp` cases.
11. **TU-local float tables are dynamically initialised.** `0x4D58D0` (9 floats, segment 28) is
    filled by one multi-store `.CRT$XCU` function. `render/hudbar`'s atlas UVs (`0x54F36C`…) are
    stored from pool constants, and two of them are copies of the others. Code reads them from
    memory either way, so harness matching doesn't depend on getting this right, but the
    `.CRT$XCU` contents will.

## Layouts and names found

These are placeholders unless noted. `config/symbols.csv` rows are proposed below.

- **`0x40E120` vehicle audio manager**: a sub-object at `+0x10` (constructor `0x134FE0`, `this` in
  EAX), with `CVehicleAudio[2]` at `+0x210` (stride `0x1A0`) and `CVehicleAudioAI[5]` at `+0x550`
  (stride `0x168`). Then `0x3AD148` at `+0xC70`, and `0x3AD190[5]` at `+0xD38` (stride `0xD0`).
- **`0x134ED0`** is called by traffic code (`0x120D9B`) with the car in EAX and a `0xB0`-byte
  per-model record from `0x479560` in ECX. It copies the model id and 8 floats (permuted), then
  writes the front value to wheels 0-1 and the rear value to the rest (wheels at `+0x894`, stride
  `0xC0`, count `char` at `+0x1169`).
- **Racer** (array `0x73A1A8`, stride `0x27E0`): `+0x16C4` boost fill; `+0x1170` boost-locked flag
  (the override `0x29810`).
- **Game-mode slots**: slot 63 is `0x23C10` (`return false`, the ICF copy for 211 slots), and slot
  64 is `0x23C20` `DrainBoost(racer, unused, reason)`, which reads the drain table `0x4D58D0` =
  {0.04, 0.04, 0, 0, 0, 0, 0.025, 0.15, 0.15}. Reasons 4-6 are scaled by `0x60EA1C` (frame time,
  inside the object at `0x60EA00`). Reasons 7-8 never empty the bar.
- **`[g_game.current + 0x1BC]`** is an I05 task (for example `C_vt_003A962C` at `g_game+0x2E070`).
  `0x23BD0` calls its slot 7.
- **F03 state machine** (`classes.md` §4): `+4` current state, `+0xC` the `{u64 id, offset}`
  table, `+0x10` a context whose `+0x20` is copied to `+0x14` and into the new state's `+0x10`.
  `0x146E0` is `SetState(id, arg)`: `FindState`, `vt[4](next, arg)`, swap, `vt[5](prev, arg)`.
- **2D library** (`0x1BF760`–`0x1C8A60`):
  - globals: `0x4A1B78` the current batch texture, `0x4A1B9C` the queued vertex count (unsigned),
    `0x75DB70` the bound texture, `0x752F78` 0x18-byte vertices, `0x4A1B60` a disable state;
  - functions: `0x1C6AF0` `Set2DTexture` (`this` in ESI; the header inline, also inlined into
    `0x48430`), `0x1C6920` `PackColour` (ECX → ARGB, ×255), `0x1C6A20` set primitive (ESI),
    `0x1C69C0` flush, and `0x1C7430` `Draw2DRects(corners EAX, colour ECX, origin, count, uvs)`.
- **HUD element** (callbacks installed at `+0x3C` by `0x4F020`, `0x50200`, …): `+0` position, `+8`
  size, `+0x10` colour (16 bytes). `0x48430` draws a three-piece bar from the atlas texture
  `0x46093C`.
- **Audio engine**:
  - `0x40B7F4` bank list: `FindSound` `0x1C9E50` (EAX this, EBX `const u64 *id`, flags on the
    stack, `ret 4`), with lookup `0x1C99D0` (EAX id, then bank and flags on the stack);
  - `0x40B844` player: `Play` `0x1CD8D0` (ESI this, EDI params);
  - the parameter block is 0x48 bytes; see `include/audio/soundparams.h`;
  - `0x39D670` is a const u64 sound id.

### Proposed `config/symbols.csv` rows

```
0x00134ED0,SetTrafficAudioParams,func,"car=eax params=ecx",matched,src/audio/vehicleaudiomgr.cpp,
0x00134F80,CVehicleAudioMgr::CVehicleAudioMgr,func,"this=esi",guess,src/audio/vehicleaudiomgr.cpp,"NONMATCHING: this reg"
0x00134FE0,CVehicleAudioSet::CVehicleAudioSet,func,"this=eax",matched,src/audio/vehicleaudiomgr.cpp,
0x00023BD0,ReturnToFrontEnd,func,,guess,src/gamemodes/gamemodes_002.cpp,"NONMATCHING: callee conventions"
0x00023C10,CB3GameMode::Slot63,func,thiscall,matched,src/gamemodes/gamemodes_002.cpp,"return false; ICF copy for 211 slots"
0x00023C20,CB3GameMode::DrainBoost,func,"thiscall ret 0xC",matched,src/gamemodes/gamemodes_002.cpp,
0x00048430,DrawSplitBar,func,cdecl,matched,src/render/hudbar.cpp,"HUD callback at element+0x3C"
0x000485F0,Lerp(CVec2),func,"a=ecx b=edx ret=stack",guess,src/render/hudbar.cpp,"NONMATCHING: 4 insns"
0x000458C0,DivideInPlace(CVec4),func,"v=ecx s=xmm0 ret=eax",matched,src/render/blursetup.cpp,
0x00045910,CosV(CVec4),func,"a=ecx ret=eax",matched,src/render/blursetup.cpp,"inline-asm fcos x4"
0x00156300,CProximityAudio::PlaySound,func,"pos=eax ret 8",guess,src/audio/proximityaudio.cpp,"this dropped by LTCG"
0x000146E0,CStateMachine::SetState,func,"this=stack id=stack arg=edi ret 0xC",likely,disasm,
0x001B4260,CStateMachine::FindState,func,"this=ebx ret 8",likely,harness stand-in,"stand-in is byte-identical"
0x001C6AF0,Set2DTexture,func,"tex=esi",likely,disasm,"header inline; also inlined in 0x48430"
0x001C7430,Draw2DRects,func,"corners=eax colour=ecx +3 stack",likely,disasm,
0x001C69C0,Flush2D,func,,likely,disasm,"calls RW 0x1D7D50 -> D3DDevice_DrawVerticesUP"
0x001C9E50,CSoundBankList::FindSound,func,"this=eax id=ebx ret 4",likely,disasm,
0x001CD8D0,CSoundPlayer::Play,func,"this=esi params=edi",likely,disasm,
```

## Merge items

- `include/core/` appeared during the pilot (`vec2.h`, `vec4.h`, `matrix.h`). The local types in
  `include/render/vec2.h` (an `align(8)` `CVec2` with named-local operators) and
  `include/render/vec4.h` (a `CVec4` union of `__m128` and `x,y,z,w`) should be replaced by those
  once they're checked to give the same code.
- `game/b3game.h`: `CStageBase::owner` (`+0x1BC`) should be a `CTask*` (the I05 interface, 8 slots with
  no arguments). `gamemodes_002.cpp` casts it for now. `CTask` is in `include/gamemodes/challenge.h`
  and belongs in a shared header.
- `include/gamemodes/statemachine.h` (`CStateMachine`, `CState`, `CgsID`) is shared with the
  frontend flow (`0x567170`) and the app tasks. `CgsID` is also typedef'd in
  `include/audio/soundparams.h`.
- `include/render/twod.h` (2D library) and `include/audio/soundparams.h` (audio engine) declare
  other modules' functions. Their owners should take them over.
- The H1–H7 header-constant headers: every TU here still needs its `#include` sequence. The files
  carry `TODO(merge)` lines.
- `g_frameTime` (`0x60EA1C`) is a member of the object at `0x60EA00`.

## Workflow friction and tool suggestions

1. **`// FUNCTION: 0x… <symbol>  (NONMATCHING: …)` can't be used.** The workflow documents this
   format, but `harness.py`'s `FUNC_RE` requires end-of-line after the symbol, so the function
   silently disappears from the run (and from `progress.py`). Constructors and operators need the
   symbol, so for them `NONMATCHING` has to go on the next comment line. Fix: allow trailing text,
   or a `NONMATCHING` keyword before the symbol.
2. **There's no way to dump a non-target function** (stand-ins, callers, initialisers). Conventions
   are the main problem in these TUs, so I needed it constantly and wrote a scratch `dump.py`
   around `harness.pe_text`/`map_symbols`. This repeats the `--dump` proposal in
   `flags-investigation.md`; it's needed even more for parallel work.
3. **Address masking can hide wrong-global bugs.** Any image address matches any other, so
   swapping two globals (for example `kMidLeft`/`kRightStart`) would still "MATCH". Suggestion:
   require masked addresses to map consistently (a bijection orig↔new per function), or report the
   mapping.
4. **There's no data reader.** Reading pool constants and `.CRT$XCU` initialiser values needed a
   scratch float reader and hand disassembly of each segment. Suggestions: `xbedis.py --data <va>
   [f32|u32|u64|str]`, and a per-segment listing of `.CRT$XCU` entries with destination and value
   (`xcu_segments.csv` has only ranges).
5. **`/NODEFAULTLIB` surprises.** Stand-ins and abstract bases pull in `_purecall`, `__ftol2` and
   `__aullrem`. A shared `harness/support/crt_stubs.cpp`, linked by default, would help.
6. **Scratch cases outside the repo** build into `build/harness/..__..__…`. Those names start with a
   dot, so `ls` hides them.
7. **`xbedis.py` disassembles from any address**, including mid-instruction (`0x45968`). It also
   has no `--help` (`-h` crashes).
8. **Stand-in effort dominates.** Four of the five non-matches come down to callee or caller
   conventions, not to the function's own body. Stand-ins written from the callee's disassembly
   (rules 4-5) are reusable by every TU that calls the same helper. Suggestion: keep them in a
   shared `harness/standins/<module>.cpp` library, so they are written once and owned by the
   callee's TU.
9. **Parallel collisions.** Another agent created `include/core/vec2.h`/`vec4.h` while this pilot
   was defining its own. A short "claimed shared types" list, checked before creating a type, would
   avoid that.
10. **TU split.** `0x134ED0` (traffic audio set-up) heads `vehicleaudiomgr.cpp`, as the split puts
    it. Its only caller is traffic code, which suggests the TU starts with traffic-facing audio
    helpers. Nothing contradicts the split.
