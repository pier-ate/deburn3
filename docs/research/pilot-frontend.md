# Pilot: front-end TUs (parallel workflow)

Results, matching rules, layouts and workflow friction from the first parallel-agent pilot. It covered six
front-end TUs from `config/tu_split.csv`. Every harness run used `/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL`.

## Results

| TU | Functions | Matched | Notes |
|---|---|---|---|
| `src/frontend/widgetmgr.cpp` (tu 116) | `0x603A0` `CWidgetMgr::CWidgetMgr` | 1/1 | 46 vptr stores; matched on the first try |
| `src/frontend/screenmgr.cpp` (tu 120) | `0x63B80` `CScreenMgr::CScreenMgr` | 1/1 | needed nested members and ICF-folded classes (rules 1 and 2) |
| `src/frontend/flow/menuflow.cpp` (tu 122) | `0x64230` ctor, `0x64470` `CMenuFlow::Init`, `0x64480` `CMenuFlow::GetStates` | 3/3 (`progress.py` shows 2/3) | `0x64470` is a tail jump that `harness.py` misreads (friction 1) |
| `src/frontend/flow/noticechoice.cpp` (tu 155) | `0x698E0`, `0x69B90` (`OnMessage` of states `0x3AC158`/`0x3AC140`) | 0/2 | bodies are right; only callee conventions differ (rule 9) |
| `src/frontend/screens/modeselect.cpp` (tu 195) | `0x765E0` `C_vt_003ABE1C::Activate` | 0/1 | register allocation; widget stand-ins have the wrong conventions |
| `src/frontend/screens/movieupdate.cpp` (tu 202) | `0x787C0` `C_vt_003ABEFC::Slot0` | 0/1 | frame and blocks match; register allocation differs |

That's 6 of 9 functions matched (1,632 bytes per `progress.py`, plus `0x64470`). All the code is in `src/frontend/`,
with headers in `include/frontend/` and drivers in `harness/frontend/`.

## New matching rules

1. **Container constructors (`0x603A0`, `0x63B80`, `0x64230`).** Nothing is needed beyond the class
   layout and an empty user-defined constructor called from a global's dynamic initialiser. Details:
   - The `.CRT$XCU` thunk (`mov eax,g; jmp ctor`) gives `this` in EAX by itself.
   - Members whose classes derive from an abstract interface (pure virtuals) emit only the final vptr store. The
     base-vptr stores are dead and disappear, which answers the `classes.md` §10 question. The harness needs a
     `_purecall` stub.
   - Store order is construction order: own vptr first, then members in declaration order, with nested members
     right after their parent's vptr.
   - **Don't use arrays of polymorphic members.** `C m[4];` makes the parent's implicit constructor go out of
     line (`call` to a vector-constructor loop). Write 4 separate members instead. Runs of one class then come
     out as `mov ecx,vt` followed by `mov [eax+x],ecx` ×4, as in the game.
2. **ICF-folded vtables show up as immediates.** Within one constructor the compiler CSEs a vtable used several
   times into a register. A vtable stored twice as *immediates* (`0x3ABFFC` at `+0xBC78`/`+0xBC7C`,
   `0x3AC084` at `+0x6E20`/`+0x9500`) therefore belongs to **two different classes** whose vtables the linker's
   ICF merged. Modelled as follows, and both give the game's code:
   - `C_vt_003ABFFC_2`: both slots are the shared empty function `0x20CD0`, so it is a second class with the
     same empty bodies.
   - `C_vt_003AC084_2`: derived from `C_vt_003AC084` with no overrides.

   So `config/vtables.csv` undercounts classes: one vtable VA can stand for several classes.
3. **The vptr is padded to 8 bytes when a class has an `__int64` member.** In `CState` the id sits at `+0x08`
   and nothing lives at `+0x04` (the base `Init` `0x1B4170` writes `[child+8]`/`[child+0xC]`). Declaring an
   `int` at `+4` shifts every state by 8, because each state then becomes `0x20` bytes.
4. **`/Zp8` evidence.** The menu-flow state table at `0x38A8F0` has 16-byte rows of `{u64 id, int offset}`
   (the padding word is 0). With `/Zp4` the rows would be 12 bytes. This settles the `/Zp` open question in
   `flags-investigation.md` in favour of `/Zp8`, or at least the default.
5. **Header float constants under `/GL`.**
   - `const float k = 640.0f;` is a pool constant. The compiler may even fold it into `push 0x44200000`.
   - `const float k2 = k;` (one const from another) gets a **dynamic initialiser and a per-TU variable**.

   The game's H-block copies are the second kind: `0x765E0` does `mov ecx,[0x56AD10]; push ecx`, and segment
   188 copies `640.0` from `0x3B1F00` into `0x56AD10`. Evidence: a scratch harness in which `kB = kA`, `kC =
   Twice(320)` and `kD = kA - 30` are all loaded from `.data`, but `kA` comes from `.rdata`. So the H1–H7
   headers define each constant from a literal constant in another header.
   `include/frontend/fecommon.h` (`kScreenWidth`) and `flow.h` (`kH2_A`/`kH2_B`) use this form.
6. **The inlined music `SetMode` (`0x152E0`, `0x69B90` ×2, `0x787C0` ×2, ~20 sites).** Getting it right
   needed:
   - `__forceinline`: the plain in-class inline stays out of line under `/Ob1` because it's too big;
   - a **5-entry jump table with identical targets**: `case 1:`…`case 5:` each calling the *same* inline
     helper. Shared `case` labels give a range check instead;
   - `volatile int m_mode`: the original re-reads `m_mode` right after storing it (`cmp [0x411BE0],4` is
     not folded);
   - `int old = m_mode;` as the *first* statement, so the read happens before the bitfield store;
   - a 1-bit **bitfield** for the paused flag, which gives the game's `mov dl,[x]; and dl,0xFB; mov [x],dl`.
     A plain `m_flags &= ~4` gives `and byte ptr [x],0xFB`;
   - `restarted` passed **by reference** to the helper (`StopTrack(bool &)`), so it's one local set to 0 at the
     top (`xor bl,bl`, which is also used for the `false` store).
7. **A count-down pointer loop isn't unrolled.** `for (int n = 4; n; n--, p++)` gives the game's
   `mov ecx,4 … dec ecx; jne`. `for (i = 0; i < 4; i++) pads[i]` is fully unrolled (`0x765E0`).
8. **`and esp,-16` with a `0x24` frame (`0x787C0`) is a 16-aligned local struct.** Here it is a rect of two
   `CVec2`, whose halves are passed by reference. Making `CVec2` itself `align(8)` gives `and esp,-8`, and
   `align(16)` gives a frame that's too big.
9. **Unsolved: `this` or the first argument on the stack.**
   - `0x146E0` `ChangeState(sm, u64 id, int arg)`: `sm` and `id` are on the stack (ret `0xC`), `arg` in EDI,
     and the body loads `sm` into EBX.
   - `0x155420` and `0x1552E0`: `this` is on the stack (ret 4), and the body loads it into EBP.

   Stand-ins with instruction-identical bodies (`noticechoice.state.cpp` reproduces `0x146E0` exactly apart from
   the entry) still get `this` in EAX. Variants tried for `ChangeState`:
   - free function;
   - `__stdcall`;
   - member function;
   - extra callers with different owners and arguments.

   This is the same open question as `0x4E300`/`0x2DD80`. It blocks all four non-matching functions here.

## Class layouts and names discovered

- **`CWidgetMgr`** (`0x54FF30`, size ≥ `0x7640`): 45 I11 widgets plus `C_vt_003A9AEC` nested at `+0x20`
  inside the widget at `+0x60C0`. The member offsets are in `include/frontend/widgetmgr.h`. `+0x0000`
  (`0x3AB4F0`) is a fader/overlay widget whose fields `+0x8`…`+0x69` are poked inline by screens.
- **`CScreenMgr`** (`0x559390`, size ≥ `0xDD70`): 91 screen vptrs. The screen at `+0xC0` (`0x3ABF74`) embeds
  10 items: an I15 at `+4`, 4×`0x3AC074` (I15, stride `0x18`), an I15 at `+0x74` and 4×`0x3AC01C` (I15,
  stride `0xC`).
- **`CMenuFlow`** (`0x567170`): a `CStateMachine` (F03) plus 57 `CState` (I01) members, with `m_968` at
  `+0x968`. Slot 6 (`GetStates`, `0x64480`) returns the state table `0x38A8F0` (58 rows; the id
  `0x94414018F847A2EA`, for the state at `+0x610`, appears twice).
- **`CStateMachine`** (F03): `+4` current state, `+8` `arg0`, `+0xC` state table, `+0x10` clock
  (`->+0x20` time), `+0x14` time. `0x1B4260` = `FindState(id)` (this in EBX). Slots 4/5 (`0x1B42B0`/`0x1B42E0`)
  are Enter/Leave(state, arg).
- **I01 messages**:
  - `0`: init;
  - `3`: enter, with `b` = the previous `CState*` (`0x69B90` saves `prev->m_id` to return to);
  - `5`: screen result, with `b` = the result code;
  - `2`: seen in `0x69B90`.
- **State ids → members**: `0x94413FC178615E97` = `+0x490` (`0x3AC140`), `0x94413FC035B0F871` = `+0xC0`,
  `0x94413FD6EF6E02D9` = `+0x138`.
- **`CFlowMessage`** (`0x463C48`): `{style, textId, value}`, read by the message screen
  `g_screenMgr+0x37F8` (`0x3AC06C`, `Show` = `0x86F70`).
- **Screen activation** (inlined in `0x85440`, `0x86F70`, `0x765E0`): if the current screen (`0x557A70`) is
  `g_screenMgr+0xBFC`, reset `0x557880` (`0x63670`). Then set the current screen and write
  `0x55927F`=0, `0x557A5C`=0.0 and `0x557A64`=2.
- **`C_vt_003ABE1C`** (`g_screenMgr+0x214`): a menu of up to 10 items.
  - `+4` count, `+8` cursor (set by the flow states before `Activate`), `+0xC` title text id.
  - `+0x10` text ids, `+0x38`/`+0x42` enable flags, `+0x4C` "fewer than 2 pads".
  - `+0x54` items `{text, enabled, highlight}`.
- **`C_vt_003ABEFC`** (`g_screenMgr+0x37E4`): the intro/attract movie screen. A phase machine
  `0..4` at `+4`, driven by `0x14FB0`/`0x151D0` (loader `0x4D4008`, which `raceobj.h` calls `g_thing`).
- **Music player** `0x4115E8` (audio, `0x153000`–`0x155720`):
  - `+0x5F8` mode, `+0x5F4` state, `+0x564` flag bits, `+4` fade (`0.455`);
  - `0x153A20`/`0x153A40` predicates (this in EAX/ESI).
- Language global `0x45B9BC`: languages 2–6, 10 and 11 pick per-language message styles in `0x698E0`.

## Workflow friction and tool suggestions

1. **`harness.py` doesn't end a function at a tail-call `jmp`.** `func_insns` keeps disassembling after
   `jmp <imm>` and compares the next function's bytes, so `0x64470` (`mov [ecx+0x968],0; jmp 0x1B4170`)
   reports "differs". A fix that matched all frontend targets in the scratch wrapper: stop at any `ret`/`jmp`
   whose address is ≥ the furthest pending branch target.
2. **The documented `NONMATCHING` annotation breaks the harness.**
   - `// FUNCTION: 0x… (NONMATCHING: …)` makes `FUNC_RE` take `(NONMATCHING:` as the symbol, the regex fails,
     and the function silently disappears (`0/0` in `progress.py`).
   - I used a separate `// NONMATCHING: …` line under the annotation instead.
   - Either `FUNC_RE` should accept the suffix, or `DECOMP_WORKFLOW.md` should change.
3. **There is no shared stand-in library.**
   - Each TU's driver re-declares the same globals and stand-ins. `movieupdate.music.cpp` `#include`s
     `../flow/noticechoice.music.cpp` as a workaround.
   - Globals owned by another `src/` TU (`g_screenMgr`, `g_menuFlow`) were aliased to raw storage with
     `#pragma comment(linker, "/alternatename:<mangled>=_storage")` to avoid pulling in their constructors and
     ~100 vtable stubs. That works under `/LTCG`.
   - Suggestion: a `harness/common/` directory or a `// HARNESS_EXTRA: path` directive that `progress.py`
     honours.
4. **Stand-in conventions are the bottleneck.** Most of the time went into making other TUs' stand-ins
   receive their arguments in the game's registers (rule 11 of `flags-investigation.md`). Two tools would
   help:
   - a convention probe for the XBE: which registers a function reads before writing them, its `ret N`, and
     which registers callers set before the `call`;
   - a harness report of the conventions LTCG gave each *stand-in*, so a mismatch shows up before the target
     diff.
5. **Vtable identity isn't checked.** Image addresses are masked, so swapping two classes' vtables in a
   constructor still reports `MATCH`. The harness could resolve `??_7<class>@@6B@` from the map and check it
   against the `C_vt_<VA>` name.
6. **A `--dump <symbol>` option is needed.** I used a scratch `dump.py` (`harness.pe_text`/`map_symbols`) to see
   what LTCG did to stand-ins; `flags-investigation.md` proposes the same.
7. **Header-inline functions can't be targets.** Only files passed to the harness are scanned for
   `// FUNCTION:`. So inline virtuals that the game emits next to a constructor (`0x64470`/`0x64480`) have to
   be written out of line in the `.cpp`.
8. Ghidra's size for `0x603A0` is `0x5D` in `build/decomp`; the real function is `0x1C6` bytes.

## Merge items (shared headers needed)

- `include/frontend/statemachine.h`:
  - `CStateMachine`/`CState`/`CStateEntry` are also used by the game object (`0x3AA0E0`) and the static state
    groups. They should move to a core header.
  - `CStateMachine::ChangeState` (`0x146E0`) belongs to `src/app/feloadtask.cpp`.
- `include/frontend/component.h`: `C_vt_003A9AEC` is shared with `g_game`.
- `include/frontend/musicplayer.h`: `CMusicPlayer` and its `__forceinline SetMode` belong in `include/audio/`.
- `include/frontend/fecommon.h`:
  - `CInput`/`CPadSlot` (with `include/game` input work);
  - `CTextBank`;
  - `CB3FrontEnd` (`0x4D4008`, which `include/game/raceobj.h` calls `CThing g_thing`; the name and type need
    unifying);
  - the H5 `kScreenWidth`.
- `include/frontend/flow.h`: the H2 constants `kH2_A`/`kH2_B`.
- **Suggested `config/symbols.csv` rows:**
  - `0x603A0` `CWidgetMgr::CWidgetMgr`
  - `0x63B80` `CScreenMgr::CScreenMgr`
  - `0x64230` `CMenuFlow::CMenuFlow`
  - `0x64470` `CMenuFlow::Init`
  - `0x64480` `CMenuFlow::GetStates`
  - `0x146E0` `CStateMachine::ChangeState`
  - `0x1B4260` `CStateMachine::FindState`
  - `0x765E0` `C_vt_003ABE1C::Activate`
  - `0x85440` `C_vt_003ABFE4::Activate`
  - `0x86F70` `C_vt_003AC06C::Show`
  - globals `0x54FF30` `g_widgetMgr`, `0x559390` `g_screenMgr`, `0x567170` `g_menuFlow`, `0x4115E8`
    `g_musicPlayer`, `0x463C48` `g_flowMessage`, `0x45B9BC` `g_language`, `0x557A70` `g_feCurrentScreen`,
    `0x38A8F0` `CMenuFlow::ms_states`
