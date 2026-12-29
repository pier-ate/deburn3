# Wave 1: game, app, assets and track leaf TUs

Results of wave 1's `D_game` assignment: 19 leaf TUs from `config/tu_split.csv`, with flags
`/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL`. `python tools/progress.py` reports:

| TU | Matched | What it is |
|---|---|---|
| `track/track_003` | 1/1 | `CLapCounter::IsOnLastLap` (0x2DD30) |
| `track/vec2subtract` | 1/1 | out-of-line copy of `CVec2::operator-` (0x2DD80) |
| `track/vec2multiply` | 1/1 | out-of-line copy of `CVec2::operator*` (0x2DDC0) |
| `track/texdict` | 1/1 | `CTexDict::Find` (0x2DDF0) |
| `app/paddriving` | 6/6 | empty ICF function (0x20CD0) and the `CPad` queries |
| `app/padaxis` | 1/1 | `CPad::Axis0` |
| `app/padbuttons` | 4/4 | `CPad` queries |
| `app/padcombo` | 2/2 | `CPad::Button16`, `CPad::IsComboHeld` |
| `assets/hull` | 1/1 | `CHull::MakeBox` (0x156510, 1425 bytes) |
| `assets/skin` | 0/1 | `CSkinData::Skin` (first draft only) |
| `assets/assets_008` | 2/3 | vehicle database check and lookups |
| `assets/assets_009` | 1/1 | `FindVehicleClass` |
| `game/game_003` | 0/1 | `CInput::UpdateRumble` (near) |
| `game/game_004` | 2/3 | rumble jolts |
| `game/game_005` | 1/2 | `CInput::SetLargeHold`, `CInput::Init` (near) |
| `game/game_007` | 1/1 | `CStatusTable::SetDone` (virtual) |
| `game/game_008` | 1/1 | `CStatusTable::GetValue` (virtual) |
| `input/menurepeat` | 2/3 | `MaxF` and `CPadRepeat::Update` (header copies), `CMenuInput::Update` |
| `app/mathcopies` | not started | 8 out-of-line copies of maths header inlines (see below) |

**28 of 35 attempted functions match.** `app/mathcopies` wasn't attempted: its functions belong in
`include/core/vec4.h`/`matrix.h`, which this wave couldn't edit.

## What the code is

- **0x4AE20C `CInput`** (`include/game/input.h`): four `CPad` slots at +0x518 (stride 0x188).
  Per-player rumble state is at +0xB38..+0xB90, and `g_padDevices` sits at 0x4AE2A4
  (= +0x98, stride 0x120, but always addressed absolutely).
  - The rumble model has two motors per player. The "small" motor is a timer. The "large" motor
    has an amount, a time and a fade; above the steady level it fades at 0.3125×.
  - These are driven by the `Input/rumble.cfg` values (`Big Air jolt type/amount/time/fade`).
- **`CPad`** (`include/app/pad.h`): the queries in 0x20CE0–0x214A9 are all built on one inline,
  `Value(i)`. It reads the device's analogue value `i` (0 if disconnected) and stamps
  `lastActive` with `g_timeNow` (0x4AE200) when the value is above the 0.15 dead zone.
  - Device layout: `connected` +8, `wasDown[28]` +9, `isDown[28]` +0x25, `value[28]` +0x44,
    `port` +0x11C.
  - Indices seen: 0/1, 2/3 and 24/25 are axis halves; 22/23 are the triggers (brake and
    accelerate in the player car, 0x117FE7); 12–21 are buttons.
- **`CMenuInput`** (at `CPad+8`): menu axes with stick boost past ±0.75, plus 27 `CPadRepeat`
  auto-repeat states. The repeat timing is 0.67 s initial and 0.2 s repeat, with the rate rising
  from 1× to 3× between 0.4 and 0.9 deflection. The button table is at 0x384168.
- **`CStatusTable`**: a polymorphic table of 16-byte records selected by `(type, index)` and a
  mode at +0x984.
  - Its two virtuals, 0x19460 and 0x196F0, have **no references at all**. They're reached only
    by tail `jmp`s from derived overrides at 0x23A64 and 0x23B6C, and the base vtable was never
    emitted.
  - Declaring them `virtual` is what gives the standard `thiscall` convention (see rule 6).
- **Vehicle database** (`include/assets/progressiondata.h`): `g_vehicleDb` (0x4D1FE8) has groups,
  which have classes (0x18 bytes), which have vehicles (0x40 bytes, `info` at +0x34, with the
  64-bit `CgsID` at `info+8`). `g_vehicleIds[100]` (0x39D870) maps IDs to save/unlock indices.
- **`CHull::MakeBox`**: builds a box as a convex hull (8 vertices, 12 triangle planes, 18 edges).
  The axis constants are at 0x4130C0–0x413110.
- **`CLapCounter`** (0x4D5270 = `g_game+0x2E0D0`): lap bytes at +0xB0..+0xB3. In the
  `g_special` mode (0x4D4798), half the laps count.

## Matching rules learned

1. **A `volatile` clock global.** `g_timeNow` (0x4AE200) is reloaded on every use: three
   `Value()` calls in one function each reload it inside their branch.
   - A plain global was loaded speculatively once and kept in XMM4 (0x20E70).
   - `volatile` matches every pad query, and it explains the per-iteration reload in 0x18050.
   - The frame time `g_timeStep` (0x4AE1FC) is used as a `subss` memory operand, so it isn't
     volatile. It still doesn't match yet (0x17C50).
2. **`__forceinline` when one function inlines the same helper many times.** 0x21210 inlines
   `Value()` nine times. With plain `inline`, VC 7.1 /Ob1 stops after four and calls an
   out-of-line copy.
3. **`if (c) return 1; return 0;` with an `int` return gives `mov eax,1`/`xor eax,eax`**
   even when the caller tests AL (0x21210, 0x20D40). `bool` gives `mov al,1`.
4. **A `char` local assigned in both arms of an if/else and used after the join** gives byte ops
   (`mov al,[m]; shr al,1; movzx edx,al`) and a tail-duplicated return (0x2DD30). A ternary does
   the same. A pre-assigned local or an inline helper doesn't.
5. **A `char` loop counter moved `this` from a register onto the stack** (0x18050, `ret 4`).
   With `int i` LTCG chose ESI and a different loop shape. Try `char` counters when the original
   has `this` on the stack.
6. **Virtual methods keep the standard convention, even if never called virtually.** A base
   virtual reached only by a derived override's tail call (`mov [esp+4],edx; jmp base`) is
   `thiscall` with stack arguments.
   - The harness reproduces this with a derived class whose override calls
     `Base::F(...)`. The other virtual needs a stand-in, because the vtable references it.
   - `harness/game/game_00{7,8}.*.cpp` simply `#include` the other TU's source.
7. **`inline` on a function defined in a `.cpp` is inlined across modules under LTCG.**
   - `FindVehicleIndex` (0x157720) is inlined into 0x157760 and also into 0x157850, which is a
     different TU. Its out-of-line copy is emitted at its textual position in its own file and
     keeps cdecl for its 19 callers.
   - In a harness, the driver must `PIN_FUNC` it or the copy disappears.
8. **A local `CgsID id = veh->info->id;` before the inlined search** fixed the register choice
   (ECX vs ESI). The same applies to `&cls->vehicles[v]` taken in the loop body, rather than a
   pointer induction variable (0x157760, 0x157850).
9. **Plain `float` maths helpers can be inline asm too.**
   - `MaxF` (0x198E0) is `movss xmm0,a; maxss xmm0,b; movss r,xmm0` in `__asm`: cdecl, a 4-byte
     slot, `push ecx`.
   - The `_mm_max_ss` intrinsic version gets an aligned EBP frame instead.
10. **Dead `add reg,N` after a store means the inline setter returns `*this`.**
    `CHullVec &Set(...)`, `CHullTri &Set(...)` and similar in 0x156510 leave
    `add esi,0x10`-style dead adds after every call. Arguments are evaluated right to left, which
    gives the original's load order (z, y, then x).
11. **Repeat-state branch order:** `if (held) { if (value > 0.01) {...} else held = 0; } else if (...)`.
    The original tests `held == 0` with `je` to the not-held block placed last, and
    `comiss value,0.01; jbe` to the release block.

## Not matched

| VA | Function | What differs |
|---|---|---|
| 0x17EC0 | `CInput::Jolt` | Convention only. The original keeps `type` and an unused 4th argument on the stack (`ret 0x14`). LTCG here passes `type` in ECX and drops the unused argument (`ret 0xC`). 6 body/signature variants were tried. Same open question as 0x4E300 in `flags-investigation.md`. |
| 0x18050 | `CInput::Init` | One instruction: the volatile `g_timeNow` load is scheduled before the `index`/`device` stores; the original loads it after them. About 15 variants tried. |
| 0x17C50 | `CInput::UpdateRumble` | Logic and block layout match. Two differences: `cmp [count],ecx; jle` with an earlier `push esi`, and `g_timeStep` subtracted from memory in each block where this build hoists one load into XMM2. |
| 0x19A10 | `CMenuInput::Update` | The original passes the pad in EDI and `this` in EDX, with EBX=0 as a zero register. This build passes the pad on the stack, so register allocation differs throughout. A free-function form behaved the same. |
| 0x157680 | `CheckVehicleDb` | The first loop matches. In the second, the inlined search is unrolled ×5 here; the original keeps a pointer loop and re-reads `numClasses`. The asserts it fed are compiled out. |
| 0x156AB0 | `CSkinData::Skin` | First draft only. The original copies each bone matrix into XMM1–4 and keeps the blended matrix in a stack local. It probably used `CVec4` `+=`/`+` operators that `include/core/vec4.h` lacks. |

## Merge items

- **`include/app/pad.h`**: `CPad`/`CPadDevice` duplicate `CPadSlot`/`CPadDevice` in
  `include/frontend/fecommon.h`.
  - Suggest one `include/input/pad.h`; `CInput` in `include/game/input.h` would join it.
  - `MaxF` belongs in `include/core/maths.h`, before any user. Its out-of-line copy is at the
    start of `input/menurepeat`.
- **`include/game/b3game.h`** (not edited):
  - `CLapCounter` (`include/track/crashtournament.h`) is a `CB3Game` member at +0x2E0D0.
  - `CInput` is at +0x706C.
  - `g_timeStep`/`g_timeNow` (0x4AE1FC/0x4AE200) are probably members too, of a timer at about
    +0x7058.
  - `g_thing` (0x4D4008) is `g_frontEnd` in `fecommon.h`. `game_003` compares
    `g_game.current` with it through a `(CStageBase *)` cast.
- **`include/game/racers.h`** duplicates the racer block in `include/hud/playercars.h` and
  `include/vehicle/snapshotbuffer.h` (0x73A1C0 count, 0x73A1D0 records of 0x27E0).
- **`CTexDict`** (`track/texdict`) is declared in `include/hud/hudwidget.h` and should move to a
  render/texture header.
- **`include/hud/playercars.h` also defines a `CRaceProgress`**, which is why the lap type here
  is named `CLapCounter`.
- **`app/mathcopies` (0x13B20–0x13EB0)**: needs additions to `include/core/vec4.h`/`matrix.h`.
  - 0x13B80 is a 3-int MMX clamp.
  - 0x13BD0 is `CVec4::operator+=` (returns by value).
  - 0x13CA0 is a matrix×point transform.
  - 0x13D10 is quaternion→matrix with a √2 prescale.
  - 0x13E50 is quaternion plus position → matrix.
  - 0x13C10 and 0x13C60 are inline asm (Ghidra shows them empty).
- **TU boundaries:**
  - `track/vec2subtract`/`track/vec2multiply` aren't TUs; they're `CVec2` COMDAT copies at the head of the module
    that also holds `track/texdict`.
  - `app/paddriving`–`app/padcombo` are almost certainly one pad source file.
  - `input/menurepeat` starts with two header copies (`MaxF`, `CPadRepeat::Update`).
- **The harness needs other TUs' sources as stand-ins:**
  - `harness/game/game_007.getvalue.cpp` and `game_008.setdone.cpp` include each other's TU.
  - `harness/assets/assets_009.vehicles.cpp` includes `assets_008.cpp`.

## Proposed `config/symbols.csv` rows

```
0x00020CD0,NullFunction,func,,matched,app/paddriving,"ICF-folded copy of every empty function"
0x00020CE0,CPad::AnyButton,func,"this=eax ret=al",matched,app/paddriving,
0x00020D40,CPad::Button12,func,"this=ecx edge=stack ret=eax",matched,app/paddriving,"value 12, optional edge"
0x00020DB0,CPad::Accelerate,func,"this=ecx ret=xmm0",matched,app/paddriving,"value 23 clamped to 1"
0x00020E10,CPad::Brake,func,"this=ecx ret=xmm0",matched,app/paddriving,"value 22 clamped to 1"
0x00020E70,CPad::SteerX,func,"this=eax ret=xmm0",matched,app/paddriving,"v3-v2+v24 clamped"
0x00020F50,CPad::Axis0,func,"this=eax ret=xmm0",matched,app/padaxis,"v0-v1+v25 clamped"
0x00021030,CPad::Button14,func,"this=ecx ret=xmm0",matched,app/padbuttons,
0x00021080,CPad::Button17,func,"this=ecx ret=xmm0",matched,app/padbuttons,
0x000210E0,CPad::Button18,func,"this=ecx ret=xmm0",matched,app/padbuttons,
0x00021140,CPad::Button19Press,func,"this=ecx ret=xmm0",matched,app/padbuttons,
0x000211B0,CPad::Button16,func,"this=ecx ret=xmm0",matched,app/padcombo,
0x00021210,CPad::IsComboHeld,func,"this=ecx ret=eax",matched,app/padcombo,"debug button combo; caller 0x17B70"
0x0002DD30,CLapCounter::IsOnLastLap,func,"this=ecx ret=al",matched,track_003,"this=0x4D5270"
0x0002DDF0,CTexDict::Find,func,"this=esi stack1 callee-pop",matched,track/texdict,
0x00017C50,CInput::UpdateRumble,func,"this=edx player=cl ret=al",guess,game_003,"near match"
0x00017EC0,CInput::Jolt,func,"this=eax mask=edx amount=xmm0 stack5",guess,game_004,"convention differs"
0x00017F00,CInput::JoltSmall,func,"this=eax time=xmm0 stack2",matched,game_004,
0x00017F60,CInput::JoltLarge,func,"this=eax xmm0 xmm1 stack3",matched,game_004,
0x00017FF0,CInput::SetLargeHold,func,"this=ecx player=dl xmm0 stack1",matched,game_005,
0x00018050,CInput::Init,func,"this=stack ret=al",guess,game_005,"near match"
0x00019460,CStatusTable::SetDone,func,thiscall,matched,game_007,"virtual; tail-called from 0x23A64"
0x000196F0,CStatusTable::GetValue,func,thiscall,matched,game_008,"virtual; tail-called from 0x23B6C"
0x000198E0,MaxF,func,cdecl,matched,input/menurepeat,"inline asm maxss; header copy"
0x00019900,CPadRepeat::Update,func,"this=eax value=xmm1 repeat=ecx stack1",matched,input/menurepeat,"header copy"
0x00019A10,CMenuInput::Update,func,"this=edx pad=edi stack1",guess,input/menurepeat,
0x00156510,CHull::MakeBox,func,"this=eax min=edx max=ecx",matched,assets/hull,
0x00156AB0,CSkinData::Skin,func,"this=ebx stack2",guess,assets/skin,
0x00157680,CheckVehicleDb,func,,guess,assets_008,"assert-only loops"
0x00157720,FindVehicleIndex,func,cdecl,matched,assets_008,"inline; 19 callers use this copy"
0x00157760,FindVehicle,func,cdecl,matched,assets_008,
0x00157850,FindVehicleClass,func,cdecl,matched,assets_009,
0x004AE20C,g_input,data,,likely,game_005,"CInput (g_game+0x706C)"
0x004AE2A4,g_padDevices,data,,likely,game_005,"4 x 0x120"
0x004AE200,g_timeNow,data,,likely,app/paddriving,"volatile float clock"
0x004AE1FC,g_timeStep,data,,likely,game_003,"frame time"
0x004D5270,g_lapCounter,data,,likely,track_003,"g_game+0x2E0D0"
0x004D1FE8,g_vehicleDb,data,,likely,assets_008,
0x0039D870,g_vehicleIds,data,,likely,assets_008,"100 x CgsID"
0x00384168,g_menuButtons,data,,likely,input/menurepeat,"31 ints"
0x0073A1C0,g_numLocalRacers,data,,likely,game_003,
0x0073A1D0,g_racers,data,,likely,game_003,"stride 0x27E0"
```

## Friction

- `PIN_METHOD` can't take a member-pointer type containing a comma. Use a `typedef` first.
- `harness.py` only reads annotations from the files it's given. Stand-ins that `#include`
  another TU's source work cleanly: their targets aren't double-counted.
- There's no `--dump` for non-target functions. Checking what LTCG did to a driver's caller
  needed guesswork.
