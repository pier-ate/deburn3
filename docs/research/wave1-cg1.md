# Wave 1: engine services (cg1)

Agent A_cg1. TUs from `build/wave1.json` "A_cg1". Flags `/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL`.

## Status

`python tools/progress.py cg1`: **13 matched / 24 attempted**.

| TU | Result | Notes |
|---|---|---|
| `src/cg1/fs/statemachine.cpp` | **6/6** | F03 owner base: Init, Shutdown, Notify, FindState, OnLeave, OnEnter |
| `src/cg1/movie/movie_002.cpp` | **1/1** | `CRenderTarget::CreateFromRasters` |
| `src/cg1/render2d/rendertarget.cpp` | 0/1 | `CRenderTarget::Create`: only the aligned frame differs |
| `src/cg1/render2d/packedtexture.cpp` | 2/3 | `CPackedTexture` GetMipChainSize and GetDataSize match; Fixup has an ESI/EDX swap |
| `src/cg1/movie/movie_003.cpp` | 0/1 | `CPackedTexture::Unfixup`: the D3D callee convention (ECX) can't be reproduced |
| `src/cg1/string/unicode.cpp` | 1/3 | `UnicodeToUtf8` matches; the two decoders differ only in register allocation |
| `src/cg1/string/wstring.cpp` | 2/7 | WStrCat and WStrFormat match; the rest are convention or register issues |
| `src/cg1/timer/timer.cpp` | 1/2 | `CFrameTimer::Init` matches; Update is a first draft |

These weren't started (the session ran out): render2d/viewfrustum, movie/xmvmovie, online_003/004/005/006/008/009,
C_vt_003AC7CC, render2d_002/003, valuedb/cgsid, timer/raceclock, geometry, pad, filedevice and savedevice.
Leads for the next agent:
- **render2d/viewfrustum** (`0x1C8F70`, this/src=EAX, dst=ECX): copies two vec4 rows (src+0x94/+0xA8) and
  transposes four 0x14-stride rows (src+0xBC…0xF8) into a 4x4 at dst+0x20. Its frame is 16-aligned,
  with CVec4 temporaries.
- **movie/xmvmovie** (`0x1C9480`): XMV decoder close plus an inlined `D3DResource_Release` on two textures.
  It needs a d3d8ltcg-shaped Release stand-in: use the force-inline plus address-taken trick below.
- `0x1B57A0`/`0x1B57E0` (CSV tu 529, "timer.cpp") are **input** code: rumble-state broadcast to four
  objects (this=EDI, flag in AL), and the XInput open/close/poll loop over four pads (stride 0x20).
  They belong to pad.cpp.
- **timer/raceclock**: `0x1B5A80` reads `0x4A1EB4` and `0x49C120` (the step that `0x15B7F` stores).

## The state machine (`include/cg1/statemachine.h`)

The header is authoritative, from the matched `0x1B4170`–`0x1B42E0` and from `0x146E0`'s use of
slots 4 and 5.

The evidence:
- **Slot order.** `SetState` `0x146E0` calls `vtbl+0x10` (slot 4) with `(next, arg)` *before* it
  changes `m_current`, and `vtbl+0x14` (slot 5) with `(prev, arg)` *after*.
- **Slot 4** (`0x1B42B0`) sends message **2** to the current (outgoing) state, so it is
  `OnLeave(next, arg)`.
- **Slot 5** (`0x1B42E0`) sends message **3** to the new current state, so it is
  `OnEnter(prev, arg)`. This agrees with the frontend pilot's finding that message 3 means "enter,
  b = previous".
- **Slots 1–3.**
  - Slot 1 `0x1B41F0` broadcasts message 1 to every table state (`Shutdown`).
  - Slot 2 `0x15570` sends message 4 to the current state with `(0, 0)` (`Update`).
  - Slot 3 `0x1B4230` sends message 5 with `(a, b)` (`Notify`).
- **Messages.** `EStateMsg` covers 0 INIT, 1 SHUTDOWN, 2 LEAVE, 3 ENTER, 4 UPDATE and 5 NOTIFY.
  The second `OnMessage` argument is always the owner's `+0x08` (`m_context`).
- **Table row.** `{ CgsID m_id; int m_offset; }` is 16 bytes, padded by the `__int64` (no explicit
  pad needed). A zero id ends the table.
- **Times are floats.**
  - Init writes `-1.0f` with `movss` to the owner's `+0x14` and to every state's `+0x10`.
  - `SetState` copies `clock+0x20` into both. It does this with integer moves, which is a plain
    float copy.
  - The clock is the global `0x4AE1E0`; `+0x20` = `0x4AE200` is the pad activity time.
- **State.** The vptr is followed by padding at `+4`, then `CgsID m_id` at `+8`, then
  `float m_enterTime` at `+0x10`. Size `0x18`.
- **Init's argument order.** The stores come out `+0x10, +0x08, +0x0C` when the source assigns
  `m_context`, `m_table`, `m_clock` in declaration order. The CFG's store order isn't the source
  order.

### Migration list (not applied: other agents' files)

**`include/frontend/statemachine.h`.** Delete it and include `cg1/statemachine.h`. Then make these
changes:
- **Slots 4 and 5.** `Enter(CState*,int)` becomes `OnLeave(CState *next,int)` (slot 4), and
  `Leave(CState*,int)` becomes `OnEnter(CState *prev,int)` (slot 5). **The names were swapped.**
- **Slots 1–3.** `Slot1` becomes `Shutdown`, `Slot2` becomes `Update`, `Slot3(a,b)` becomes
  `Notify(a,b)`.
- **`ChangeState`** becomes **`SetState`** (`0x146E0`).
- **Owner fields.**
  - `m_arg0` becomes `m_context`.
  - `m_states` becomes `m_table`.
  - `m_clock` keeps its name.
  - `m_14` becomes `m_enterTime`.
- **`CStateClock::time`** becomes `CStateClock::m_time`.
- **`CStateEntry` fields.** `id`/`offset` become `m_id`/`m_offset`.
- **`CState` fields.** `m_10` becomes `m_enterTime`. `m_14` keeps its name (padding).
- **Uses to update:**
  - `src/frontend/flow/training.cpp`: `ChangeState` becomes `SetState` (4 sites). `m_id` is
    unchanged.
  - `src/frontend/flow/menuflow.cpp`: the `CMenuFlow::Init` signature already matches. The
    `ms_states` aggregate initialiser is unchanged.
  - `include/frontend/menuflow.h`: change the include.
  - `harness/frontend/flow/training.state.cpp`:
    - `m_states` becomes `m_table`, and `e->id` becomes `e->m_id`;
    - `Enter(s,arg)` becomes `OnLeave(s,arg)`, and `Leave(old,arg)` becomes `OnEnter(old,arg)`;
    - `m_14`/`m_10`/`time` become `m_enterTime`/`m_enterTime`/`m_time`.
  - `harness/frontend/flow/training.drv.cpp`: `ChangeState` becomes `SetState`.
  - `harness/frontend/flow/menuflow.drv.cpp`:
    - drop the stub `CStateMachine::Init`/`Slot*`/`Enter`/`Leave`, or rename them;
    - **its stub Init writes `m_14 = 1.0f`, but the game writes `-1.0f`.**
    - Better still, link `src/cg1/fs/statemachine.cpp` as an extra stand-in
      (`harness/frontend/flow/menuflow.statemachine.cpp` containing `#include "../../../src/cg1/fs/statemachine.cpp"`).
- `OnMessage(int msg, int a, int b, int c)` overrides can keep their parameter names. Suggested
  names: `(msg, context, a, b)`.

**`include/gamemodes/statemachine.h`.** Delete it and include `cg1/statemachine.h`. Then make these
changes:
- **Slots and methods.**
  - `Init(int,int,int)` becomes `Init(int context, const CStateEntry*, CStateClock*)`.
  - `Slot1/2/3` become `Shutdown/Update/Notify`.
  - `OnLeave`/`OnEnter` are already correct.
  - `SetState` keeps its name.
- **`CStateEntry`.** `m_pad` goes; `m_id`/`m_offset` stay.
- **`CStateContext`** becomes `CStateClock`, and `m_value` (int) becomes `m_time` (**float**).
- **Owner fields.**
  - `m_08` becomes `m_context`.
  - `m_context` (pointer) becomes `m_clock`.
  - `m_contextValue` (int) becomes `m_enterTime` (float).
  - `m_table` keeps its name.
- **`CState`.**
  - `m_pad`/`m_context` (int at `+0x10`) are replaced by `CgsID m_id` (`+8`) and
    `float m_enterTime` (`+0x10`).
  - `CgsID` is now defined in `cg1/statemachine.h`.
- **Uses to update:**
  - `src/gamemodes/gamemodes_002.cpp`: the include only.
  - `harness/gamemodes/gamemodes_002.drv.cpp`: update the stub signatures (`Init`, `Shutdown`,
    `Update`, `Notify`).
  - `harness/gamemodes/gamemodes_002.statemachine.cpp`:
    - `m_context->m_value` becomes `m_clock->m_time`;
    - `m_contextValue` becomes `m_enterTime`;
    - `next->m_context` becomes `next->m_enterTime`;
    - or replace the `FindState` copy with an `#include` of the matched `src/cg1/fs/statemachine.cpp`.

`0x146E0` (`SetState`) belongs to the app TU. `0x15570` (`Update`, shared slot 2 of every F03 vtable)
sits right after the per-player Init thunk `0x15560`. It is probably defined with the game object,
or is an out-of-line copy of a header virtual. My driver carries stand-ins for both.

## Names found (proposed `config/symbols.csv` rows)

```
0x001B4170,CStateMachine::Init,func,"thiscall ret 0xC",matched,src/cg1/fs/statemachine.cpp,"F03 slot 0; table walk, STATEMSG_INIT"
0x001B41F0,CStateMachine::Shutdown,func,thiscall,matched,src/cg1/fs/statemachine.cpp,"F03 slot 1; msg 1 to all"
0x00015570,CStateMachine::Update,func,thiscall,likely,disasm,"F03 slot 2; msg 4 to current"
0x001B4230,CStateMachine::Notify,func,"thiscall ret 8",matched,src/cg1/fs/statemachine.cpp,"F03 slot 3; msg 5"
0x001B4260,CStateMachine::FindState,func,"this=ebx ret 8",matched,src/cg1/fs/statemachine.cpp,
0x001B42B0,CStateMachine::OnLeave,func,"thiscall ret 8",matched,src/cg1/fs/statemachine.cpp,"F03 slot 4; msg 2 (a=next)"
0x001B42E0,CStateMachine::OnEnter,func,"thiscall ret 8",matched,src/cg1/fs/statemachine.cpp,"F03 slot 5; msg 3 (a=prev)"
0x000146E0,CStateMachine::SetState,func,"this=stack id=stack arg=edi ret 0xC",likely,disasm,
0x004AE1E0,g_stateClock,data,,likely,disasm,"clock passed to every F03 Init; +0x20 float time"
0x001C8C10,CRenderTarget::Create,func,"this=esi w=ebx h=edi depth=stack ret 4",guess,src/cg1/render2d/rendertarget.cpp,"RW camera + raster + z-raster"
0x001C8CF0,CRenderTarget::CreateFromRasters,func,"this=esi raster=edi z=ebx",matched,src/cg1/movie/movie_002.cpp,
0x001C8DA0,CPackedTexture::Unfixup,func,"this=edi",guess,src/cg1/movie/movie_003.cpp,"addresses -> offsets"
0x001C8E20,CPackedTexture::Fixup,func,"this=ecx",guess,src/cg1/render2d/packedtexture.cpp,"offsets -> addresses via D3DResource::Register"
0x001C8E90,CPackedTexture::GetMipChainSize,func,"this=ecx",matched,src/cg1/render2d/packedtexture.cpp,"P8 / DXT1 / DXTn sizes"
0x001C8F20,CPackedTexture::GetDataSize,func,"this=edi",matched,src/cg1/render2d/packedtexture.cpp,
0x001B2B90,UnicodeToUtf8,func,"src=eax dst=ecx size=stack",matched,src/cg1/string/unicode.cpp,"ConvertUTF-style"
0x001B2C60,Utf8ToUnicode,func,"dst=eax src=edx size=stack",guess,src/cg1/string/unicode.cpp,"100 callers"
0x001B2CE0,Utf8ToUnicodeChecked,func,"dst=eax src=edx size=stack",guess,src/cg1/string/unicode.cpp,"returns ConversionResult"
0x003A6868,kTrailingBytesForUTF8,data,,likely,disasm,"then offsetsFromUTF8 0x3A6968, firstByteMark 0x3A6980"
0x001B2DF0,WStrCpy,func,"dst=eax src=ecx",guess,src/cg1/string/wstring.cpp,"header-inline out-of-line copy"
0x001B2E20,WStrNCpy,func,"dst=eax src=ecx size=stack",guess,src/cg1/string/wstring.cpp,
0x001B2E60,WStrCat,func,"dst=eax src=ecx",matched,src/cg1/string/wstring.cpp,
0x001B2EA0,WStrNCat,func,"dst=eax src=ecx size=stack",guess,src/cg1/string/wstring.cpp,
0x001B2EF0,IntToWStr,func,"dst=eax value=ecx stack2",guess,src/cg1/string/wstring.cpp,"thousands separator"
0x001B2F90,CopyToNextArg,func,"dst=edi(&) fmt=esi(&)",guess,src/cg1/string/wstring.cpp,"static"
0x001B2FF0,WStrFormat,func,"5 stack + arg4=ebx caller-pop",matched,src/cg1/string/wstring.cpp,"%1..%4"
0x001B5880,CFrameTimer::Init,func,"this=esi 2 floats ret 8",matched,src/cg1/timer/timer.cpp,"QPF * ms * 0.001 -> int64"
0x001B58E0,CFrameTimer::Update,func,"this=esi ret 8",guess,src/cg1/timer/timer.cpp,"fixed-step frame count"
0x004CF338,g_game.frameTimer,data,,likely,disasm,"game object 0x4A71A0 + 0x2E198"
0x001B57E0,CPadMgr::PollDevices,func,"stack1 ret 4",likely,disasm,"XGetDeviceChanges/XInputOpen/Close/GetState x4"
0x00351B50,D3DResource_BlockUntilNotBusy,func,"res=ecx",likely,disasm,"d3d8ltcg"
0x0034C970,D3DResource_IsBusy,func,"res=ecx",likely,disasm,"d3d8ltcg"
```

## TU split corrections

- `0x1B4160` (`mov eax,[ecx+0x20]; ret 4`) is slot 5 of the file device vtable `0x3AAD84`, whose
  other slots are `0x1B3ED0`–`0x1B40E0`. So **tu 525 (fs/hddfile) ends at `0x1B4170`**, not `0x1B4160`.
- `0x1B4310` (called from `0x15F60`, this=ESI) resets eight `0x154`-byte records indexed
  `port = i>>1, slot = i&1`: the memory units. It belongs to **savedevice.cpp, so tu 527 starts at
  `0x1B4310`**.
- `0x1B57A0`/`0x1B57E0` are input. **pad.cpp (tu 528) ends at `0x1B5880`**, which agrees with
  `subsystems.md`.
- The "movie" TUs 552–555 aren't movie code. Two are a RenderWare render-target creator and two are
  a packed D3D texture fix-up.

## New matching rules

1. **Inlining library LTCG code into game functions.** `d3d8ltcg.lib` functions such as
   `D3DResource_Register` are inlined into game code. A stand-in reproduces this when it is
   defined `__forceinline` **and** has its address taken (`void *volatile p = &fn;`). The address
   keeps an external copy for the link, and LTCG still inlines the body across modules. Without
   `__forceinline`, `/Ob1` won't inline it. Without the address, the link fails. Evidence:
   `harness/cg1/movie/d3dstub.h`, `0x1C8E20`.
2. **A stand-in whose result is unused disappears when LTCG sees no side effect.** A volatile read
   isn't enough. Give it a store.
3. **ICF folds identical stand-ins.** Two RenderWare stand-ins with the same body
   (`RwCameraSetNearClipPlane`/`Far`) became one function and the harness reported "addresses map
   inconsistently". Make every stand-in body distinct.
4. **RenderWare calls are plain cdecl, so pin them.** To make the caller reload memory and spill
   registers like the real code, have each stand-in call through a function pointer. This fixed
   `0x1C8CF0`'s reloads of `m_camera`.
5. **`for (;;) { switch (f()) { case 0..4 … default: goto fail; } }` is how the game writes a loop
   whose condition is the switch's range check.** The loop test then is `cmp eax,4; jbe table`.
   Writing `while ((n = f()) <= 4) switch (n)` instead gives `jg`/`ja` twice. Evidence: `0x1B2FF0`.
6. **`-(int)ptr` locals.** When the game computes `neg` early and later `add`s it, write
   `int offset = -(int)x; … += offset;`, not a later subtraction (`0x1C8F20` matched only that way).
7. **Separate the shift amount in DXT size code.** `int shift = (fmt != DXT1) + 3;` must be its own
   statement before the `>>= 2` lines (`0x1C8E90`).
8. **The CFG store order can follow the declaration order of fields.** `CStateMachine::Init` matched
   only when the source assigned fields in declaration order, even though the binary stores
   `+0x10` first.
9. **Unexplained `and esp,-8`.** `0x1C8C10` builds an aligned frame with no visible aligned local,
   while its twin `0x1C8CF0` (identical apart from not calling `RwRasterCreate`) has none. This is
   likely alignment propagated from the RenderWare callee. A pinned stand-in with an aligned local
   doesn't reproduce it, because it aligns itself.
10. **The game seems to pass at most two integer arguments in registers; the harness's LTCG uses a
    third (EDX).** Seen in `Utf8ToUnicode`, `WStrNCpy`, `WStrNCat` and `IntToWStr`.
    - What didn't help: 30+ extra callers, callers under register pressure, `__fastcall`, and
      parameter reordering. Reordering does change *which* register a parameter gets (`0x1B2F90`).
    - This is the same open question as `0x4E300`, and the biggest blocker in this TU set. A
      harness or linker investigation should look for whatever limits register arguments in the
      game's link (e.g. the module count or code size of the real LTCG link).

## Friction

- `harness/common/pin.h` `PIN_METHOD(cls, m, void (cls::*)())` doesn't compile, because the
  declarator syntax breaks. Pass a typedef'd member-pointer type instead. Fix the documentation
  example or the macro.
- The harness has no `_allmul`/`_alldiv`/`_allshl` CRT stubs. Each case has to add naked stubs.
- Ghidra's split at `0x1C8xxx` labels unrelated code as "movie". The TU boundaries above are off by
  one function in three places.
- D3D LTCG callees (`0x351B50`, `0x34C970`) take the resource in ECX in the game. No stand-in shape
  tried made LTCG choose ECX. EAX was always picked.
