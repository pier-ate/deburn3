# Header consolidation (PROGRESS.md items 2 and 5c)

This pass merged the shared types that parallel agents had duplicated or declared in conflicting
ways. Every step was checked with `tools/progress.py` against a baseline taken first
(`build/agent_merge/before.json`). Non-matching targets were also compared by diff-line count, with
the pre-step files temporarily restored, so that nothing got worse silently. Render (`src/render`,
`include/render`, `harness/render`) was off limits because another agent was working there; the
render merges are listed at the end.

## Result

| Measure | Before | After |
|---|---|---|
| `tools/progress.py` (harness) | 138 / 198 | **155 / 220** |
| `tools/ltcgfull.py` (whole program) | 87 / 213 | **91 / 220** |

- **Harness:** none of the 138 functions that matched before was lost, and no file has fewer
  matches.
  - +5 are new: the app/mathcopies copies, below.
  - +12 are render files that the render agent changed meanwhile, not this pass.
- **ltcgfull:** no file regressed.
  - `cg1/fs/statemachine.cpp` went from 2/6 to 6/6, because the front end now calls the real base
    with the real types.
  - app/mathcopies is 0/7 there, like every header-inline copy that has no decompiled out-of-line caller.

Harness matches per subsystem:

| Subsystem | Before | After | Notes |
|---|---|---|---|
| app | 13/13 | 18/20 | new `mathcopies.cpp`: 5 of 7 maths copies match |
| assets | 4/6 | 4/6 | |
| audio | 4/9 | 4/9 | |
| camera | 15/18 | 15/18 | |
| cg1 | 13/24 | 13/24 | |
| core | 18/25 | 18/25 | |
| frontend | 6/13 | 6/13 | |
| game | 11/15 | 11/15 | |
| gamemodes | 8/9 | 8/9 | |
| hud | 3/11 | 3/11 | `0x511C0` improved (17 to 14 diff lines) |
| net | 19/23 | 19/23 | |
| render | 6/10 | 18/24 | the render agent's work, not this pass |
| track | 4/4 | 4/4 | |
| vehicle | 7/7 | 7/7 | |
| world | 7/11 | 7/11 | |

## What moved where

### State machine (item 5c, `wave1-cg1.md` migration list)

- `include/cg1/statemachine.h` is now the only state-machine header.
  - `include/frontend/statemachine.h` and `include/gamemodes/statemachine.h` were deleted.
  - All users were renamed as wave1-cg1 lists: `ChangeState` became `SetState`, `Enter`/`Leave`
    became `OnLeave`/`OnEnter`, and `m_states`/`m_14`/`m_10`/`time` became
    `m_table`/`m_enterTime`/`m_time`.
- **menuflow driver.** The stub `CStateMachine::Init` that wrote `+1.0f` is gone. The driver now links
  the matched `src/cg1/fs/statemachine.cpp` as an extra stand-in
  (`harness/frontend/flow/menuflow.statemachine.cpp`), so Init writes the game's `-1.0f`. Only
  `Update` (0x15570) is still a stand-in.
- `frontend/flow.h`: `FLOW_MSG_*` are now aliases of `EStateMsg`.

### Header constants: `include/core/hconst.h` and `include/core/hconst/h1.h`–`h7.h`

- **Why per-block headers.** H1–H5 change order between TUs (`H2 H1`, `H4 H5` vs `H5 H4`), so each
  block has its own header.
  - `core/hconst.h` includes the most common profile, `H1 H2 H3 H5 H4`. TUs with any other profile
    include the blocks directly.
  - The values are non-const `static float` (pilot-hud rule 9).
- **H6 (26 values)** was decoded from segment 231 (entries 7208–7233) with `xbedata.py --xcu`. The
  names are placeholders.
- **Moves:**
  - H1 `kRandScale` moved out of `core/random.h`, which now includes `h1.h`.
  - H5 moved from `hud/screenlayout.h`, which was deleted.
  - `kScreenWidth` was removed from `frontend/fecommon.h` and `kH2_A`/`kH2_B` from
    `frontend/flow.h`.
- **TODO(merge) notes replaced.** Each TU now includes its blocks in the order of its `.CRT$XCU`
  segment (`build/map/xcu_segments.csv`). That covers:
  - every HUD TU and the touched frontend TUs;
  - `audio/proximityaudio` (`H2 H1 H3 H4 H5`) and `vehicleaudiomgr`;
  - gamemodes_002/004/006/010/014/016;
  - world/gamedatareset/006/011/012/013.
- **Checked that the code is unchanged.** The const-from-const form (frontend pilot) and the
  `static float` form give identical code in screens/modeselect, flow/noticechoice and C_vt_003ABEFC.

### Maths helpers into core (header order = address order)

- **`core/maths.h`**, in order:
  - `Clamp` (0x13B80), after `Max`;
  - `MinF`/`MaxF`, after `ATan2` and before `Floor` (the MaxF copy is at 0x198E0);
  - `ACosDeg` (0xFEFD0), after `Sqrt`.
  - `MaxF` sits in a `#ifndef RENDER_SHAPEPARTICLES_H` guard, because `render/shapeparticles.h` still
    defines an identical copy (render merge item).
- **`core/vec4.h`**:
  - members after `GetZ`: `operator+=(const CVec4&)` (0x13BD0), `Length` (0x13C10), `Dot` (0x13C60),
    `NormaliseLength` (0x2C0D0) and `NormaliseFast` (0xFF030);
  - free helpers after the class: `Vec4Add`, `Vec4Sub`, `Vec4Cross` (= render's `Cross`, 0x328F0) and
    `Lerp`.
- **`core/vec2.h`**: the `CVec2` component product.
- **`core/matrix.h`**, after `QuatUp`: `TransformPoint` (0x13CA0, inline asm), `QuatToMatrix`
  (0x13D10) and `CQuatPos::ToMatrix` (0x13E50).
- **Where the bodies live.** `NormaliseLength`, `NormaliseFast` and `ACosDeg` are *declared* in core
  and *defined* in the TU that holds their code (gamemodes/normaliselength, net/normalisefast, net/acosdeg). The reason:
  - As header inlines they still matched in the harness, but `ltcgfull` dropped them, because no
    decompiled caller calls them out of line.
  - A plain member is inlined across modules by LTCG just the same.
- **What was emptied.**
  - `hud/hudmath.h` now holds only `MinInt`/`MaxInt`.
  - `vehicle/carentity.h` has no maths left.
- **MinInt/MaxInt, reconciled but not removed.** `MinInt` has the body of `Min`, and `MaxInt(a, b)`
  has the body of `Max(b, a)`; the remaining difference is `__forceinline`. With plain `inline`, the
  harness calls the copies in 0x51970. It is unknown whether that is a harness inlining-budget
  artefact.
- **app/mathcopies** (`src/app/mathcopies.cpp`, new; driver `harness/app/mathcopies.drv.cpp`): 5 of 7 match.
  - **Lesson:** `TransformPoint` only matched as inline asm that names `m` and `p`, which keeps both
    on the stack.
  - **NONMATCHING `QuatToMatrix`.** Frame, products and stores match; the register allocation
    differs. 15 product orderings were tried (`build/agent_merge/qvar.py`).
  - **NONMATCHING `ToMatrix`.** Only two argument set-up instructions are in a different order.
  - **0x13B20** isn't maths: a 31-dword fill to -1, called from the CB3Game constructor. Not
    attempted.

### Input: `include/game/input.h`

- One header now holds `CPadDevice`, `CPadRepeat`, `CMenuInput`, `CPad` and `CInput`. It replaces:
  - `include/app/pad.h` (deleted);
  - fecommon's `CPadDevice`/`CPadSlot`/`CInput`. `CPadSlot` was `CPad`, so `m_00` became `index`.
- `CInput` gained `AnyPressed` and `Func_179D0`.
- `m_b38` is a **signed char**: 0x787C0 reads it with `movsx`. A `bool` cost one diff line in
  C_vt_003ABEFC.

### Racers: `include/game/racers.h`

- **One layout.** `CRacer` (0x27E0) embeds `CRaceProgress` at +0x10D0. It holds every field from the
  four former views:
  - from gamemodes: `boost` +0x16C4, `kind` +0x1920, `slot` +0x19BC;
  - from rumble: `state` +0x134C, `out` +0x27D8;
  - from the snapshot: `snapA`/`snapB` +0x1970, `snapFlag` +0x69.
- **The +0x1170 byte** was `m_boostLocked` in gamemodes and is now `finished` (HUD). The drain
  override skips finished racers.
- **`CRaceState`** has `racers[6]`, then `numLocal`/`numRemote` (0x73A1C0/4), `racerPool[8]` and
  `f0c`/`f10`.
- **Replaced views:**
  - `CRacerRecord`, `g_racers` and `g_numLocalRacers`;
  - `CSnapRaceState`/`g_snapRaceState`;
  - the gamemodes `CRacer`s.
- **Game-mode headers.**
  - `gamemodes/moderules.h` and `gamemodes/racer.h` were folded into `gamemodes/gamemode.h`: one
    `CB3GameMode` with slots 57/63/64/65 in order, plus the racer slots.
  - `hud/racestate.h` now holds only the player cars.

### Sound: `CSoundMgr`

`m_banks` (+0x4E4, was `g_soundBanks`) and `m_player` (+0x534, was `g_soundPlayer`) are members now.
The types stay in `audio/soundparams.h`.

### raceobj (`include/game/raceobj.h`)

- **New members** of `CB3Game`:
  - `input` (+0x706C), replacing `g_input` everywhere;
  - `lapCounter` (+0x2E0D0), replacing `g_lapCounter`;
  - `sub.event` (+0x2E07C);
  - `IsShowingReplay` (0x17310).
- **0x4D4008 is `g_frontEnd`.** `CB3FrontEnd` moved to the new `include/app/feloader.h`.
- **`CStageBase` is polymorphic.** It has slot 6 `GetLapCount`, `mode` at +0x1B8 and `owner` at +0x1BC,
  which is now a `CTask*`. It absorbed the HUD's `CB3GameMode`/`g_currentMode`, `g_raceSub` and
  `g_game`.
- **Why `CStageBase` isn't the F01 `CB3GameMode`.** `current+0x1B8` is the F01 rules object, and the F01
  objects are only 0x74 bytes apart (+0x2DED0 and +0x2DF44), so none of them can have an `owner`
  field at +0x1BC.

### Other moves

- **`CTexDict`/`CTexture`** went to `include/track/texdict.h`: `Find` is in track/texdict, and
  `include/render/` was off limits.
- **`rwcore.h`**: `include/cg1/rwcore.h` became `include/rw/rwcore.h`. It doesn't include
  `rw/rwcore_min.h`, because the typedefs are identical.
- **Frontend widgets:**
  - `fecommon.h`'s `CFeLayer`/`g_feLayers` became `g_feHeapLayers`;
  - `widgetmgr.h`'s `CWidget` became `CFeWidget`, whose slot 1 is `Release`;
  - `widgetmgr.h` now includes the three per-widget headers;
  - the opaque `m_data` arrays shrank by the 8 bytes of base fields;
  - `CB3BackgroundComponent` uses the base's `m_layer`/`m_active`/`m_0B`.
- **`CgsID`** is typedef'd once, in `core/defs.h`. Five headers used to declare it.

## Deferred

- **Render (off limits):**
  - delete `MaxF` in `render/shapeparticles.h`, then drop the guard in `core/maths.h`;
  - switch `vec4ext.h`'s `Cross` to `Vec4Cross`;
  - move `MulInPlace` to core as `CVec4::operator*=(const CVec4&)`;
  - move `LengthSq`/`IsNearZero` to core;
  - merge `rw/rwcore_min.h` with `rw/rwcore.h`;
  - give the 2D library (`render/twod.h`) and `g_frameTime` (`0x60EA00` object) their owners;
  - include the H blocks in the render TUs (14 `TODO(merge)` notes);
  - give `CTexDict` a render home.
- **`CB3Game::Is370` as a header inline.** It wasn't moved, and the evidence is against it: 0x17370
  sits inside the gameobj module, not in a run of copies at a module head.
- **Same objects under two names:**
  - `g_racerSlots` (gamemode.h) is `g_playerSlots` (vehicle/carentity.h), and its object is the
    `CCarEntity`;
  - `hud/racestate.h`'s `CPlayerCar` overlaps `CCarEntity`;
  - `g_padDevices` is `g_game.input+0x98`;
  - `g_timeStep`/`g_timeNow` are `g_game` members (+0x705C/+0x7060).
- **0x13B20 and the two app/mathcopies non-matches** (above).
- **TU split corrections** (`config/`, not mine):
  - 0xEF060 belongs to `CB3VOptionsSelectComponent`'s own TU;
  - world/distancepath/012 may be one TU.

## Scratch

`build/agent_merge/`, containing:
- `check.py`: progress compared per function with the baseline;
- `setcmp.py`: diff-line counts with backed-up files restored;
- `bak*/`: per-step backups;
- `deleted/`: copies of the deleted headers.
