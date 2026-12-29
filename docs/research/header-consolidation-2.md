# Header consolidation, second pass (PROGRESS.md item 2b)

This pass applied the post-wave-2 merge list (PROGRESS.md "Next actions" 2b, collected from every
`docs/research/wave2-*.md`) and the wave-2 split corrections. The method was the same as the first
pass (`header-consolidation.md`), with one addition: besides the per-function MATCH status, every
step was compared by **diff-line count per target** against a baseline snapshot of the whole tree
(`build/agent_merge2/dc.py`). A step that made any non-matching function worse was reworked or
backed out.

## Result

| Measure | Before | After |
|---|---|---|
| `tools/progress.py` (harness) | 378 / 490 | **380 / 491** |
| `tools/ltcgfull.py` (whole program) | 200 / 491 | **202 / 491** |

- **No function that matched before was lost, in either tool, and no file has fewer matches.**
- Harness: +2 (below). The extra attempted function is audio/soundmgrservice's 0x1354A0, whose harness
  compiles again.
- ltcgfull: +2.
  - `app/mathcopies.cpp` goes from 3/7 to 4/7: the 0x13E50 fix also holds in the whole-program link.
  - `race/placement.cpp` goes from 0/2 to 1/2: `CPlacement::GetMatrix` now calls the real
    `CQuat::ToMatrix` member.

New matches (harness):

| Function | What fixed it |
|---|---|
| 0x13E50 `CQuatPos::ToMatrix` (app/mathcopies) | the quaternion product is the member `CQuat::ToMatrix`: callers set up the return slot (EAX) before `this` (EDX) |
| 0x17B70 `CInput::AnyComboHeld` (input/menuinput) | `CPad::IsComboHeld` returns `bool` (one `return a && b && ...;`), so the caller tests AL |

Closer, still NONMATCHING (diff lines):

| Function | Before | After | Change |
|---|---|---|---|
| 0x51230 `CB3HUDLap::Update` (hud/buttonprompt) | 245 | 165 | `CPad::Button16` is a header inline, so the clamp is inlined as in the game |
| 0xEEFD0 `C_vt_003AB528::Release` | 46 | 8 | FeFree is the `inline` `CFeTexDict::Free` (see below) |
| 0xEE490 `C_vt_003AB548::Release` | 287 | 242 | same |
| 0x1419F0 (audio_005) | 42 | 40 | `CSoundParams` constructor defaults |
| 0x142020 (audio_009) | 76 | 74 | same |
| 0x156300 (audio/proximityaudio) | 47 | 46 | same |

`audio/soundmgrservice.cpp` didn't compile in its harness before this pass (its engine stand-in defined
a `CVoice` that clashes with `audio/soundparams.h`). The stand-in type is now `CEngineVoice`; the
file is back at 0/1 (0x1354A0, 2 diff lines).

## What changed

### Net session and lobby client
- `include/cg1/lobbyclient.h` is the only `CLobbyClient`. `net/netsession.h` includes it;
  its minimal 31-slot view is gone. `QueryPlayers` (0x1BB6B0) moved into the cg1 class, and a
  size check pins the class at 0x4D0 bytes (the buddy client follows at session+0x984C).
- `CNetPlayer::m_inSlots` starts at **+0x2C**, not +0x34. `SNetMsgSlot` is now
  `{state, m_04, msg, pad[3]}`, the layout of `cg1/networkheadset.h`'s `SJoinMsgSlot`, so `msg` keeps
  its offset (+0x34 / +0x274) and the code is unchanged. The out-table starts at +0x26C.
- The net drivers that instantiate `CNetSession` share `harness/net/lobby_vstubs.h` for the
  lobby client's virtual slots.

### Maths: `CQuat` and `CQuatPos` in `core/matrix.h`
- `include/race/quat.h` was deleted. `CQuat` (with `ToMatrix`, 0x13D10) replaces the free
  `QuatToMatrix` at the same place in `core/matrix.h`, so header order still follows address
  order. `CQuatPos::rot` is a `CQuat`.
- `cg1/gtcamera.h`'s `QuatPosFromMatrix` is now `CQuatPos::FromMatrix`. 0x1C8770
  (`CChildGroup::Activate`) is unchanged at 2 diff lines: the game sets up `lea eax,[m]` (the
  matrix, `this` of `GetQuat`) before `mov ecx,edi`. Seven shapes were tried (member of `CQuat`,
  local references, inlined in the caller); none changed the order.
- Into core, from `cg1/viewcamera.h` and the duplicates in `assets/skin.h`/`cg1/gtcamera.h`:
  `Tan()` (x87 `fptan`) in `core/maths.h` after `Cos`; `g_vecX/Y/Z` and `g_vecOrigin` in
  `core/vec4.h`.

### ValueDB: `include/core/valuedb.h`
`include/cg1/valuedb.h` (the registry's full view) and `include/physics/valuedb.h` (the users'
view) were merged into `core/valuedb.h`, with `UnregisterValue`. rumbletuning's private copy of
`UnregisterValue` was dropped. The header forward-declares `CFileDevice`; `valuedb.cpp` and its
drivers include `cg1/hddfile.h` themselves.

### Input (`include/game/input.h`)
- `AnyPressed`/`Func_179D0` were removed. The movie screen (C_vt_003ABEFC) calls
  `MenuAccept(0) || ButtonAPressed(0, true)`, which is what 0x78A92 does (AL = 0, BL = 1).
- `CPad::IsComboHeld` returns `bool` (gains 0x17B70).
- **`CPad::Button16` is an in-class header inline.** 0x211B0 sits at the head of app/padcombo (its
  first out-of-line user, 0x1180B9), as header-inline copies do. app/padcombo marks it with
  `HEADER_INLINE`; its driver forces the out-of-line call with `#pragma inline_depth(0)`.

### Game object, racers, cars
- `CB3Game` (`game/b3game.h`) gained:
  - `padSwitch` +0x702C (0x4AE1CC, was the front end's `g_fe_4AE1CC`);
  - `feLocalPlayer` +0x2E1DC and `fe2E1E4` +0x2E1E4 (were `g_fe_4D537C`/`g_fe_4D5384`);
  - `b2E21E` +0x2E21E (was race/placement's `g_race2E21E`).
  The race/placement driver now takes `&g_game` instead of the old global's address.
- **`g_saveMode` is `g_saveDevice.m_error`.** 0x4D1FC0 = 0x4D13C0 + 0xC00, which is
  `CSaveDevice::m_error`. C_vt_003AADEC uses it so.
- `CRaceProgress` (`game/racers.h`) gained `time` +0x0C, `boostBar` (`CBoostBar`) +0xCC,
  `message`/`messageTime` +0x264/+0x268, `startTimer` +0x2D0, `opponent` +0x324 and
  `playerIndex` +0x1700. `racers.h` now includes `score/boostbar.h`, which no longer includes
  `racers.h`. The accessor shims (`RacerTime`, `RacerPlayerIndex`, `RacerBoostBar`,
  `RacerStartTimer`, `RacerMessage`, `RacerMessageTime`, `RacerOpponent`, `RacerRemote`) are gone.
  - +0x1700: wave2-gameplay read it as the local player index (it indexes `g_playerFlows`) and
    wave2-misc as a "remote flag" (the game modes test it `== 0`). It is one `int`, named
    `playerIndex`.
- `CCarEntity` (`vehicle/carentity.h`) gained `m_world` (`CMatrix`, +0x10), `m_control` +0x215,
  `m_racer` +0x13F4, `m_1550` and `m_velocity` +0x18E0. The accessor shims in `ai/cargap.h` and
  `score/boostbar.h` (`CarAt`, `CarPos`, `CarVelocity`, `CarFlag1550`, `CarControl`, `CarRacer`)
  are gone.

### Game modes, status table, random, sound
- `gamemodes/gamemode.h`: slot 46 is `CanRestart`. Slots 7, 13 and 43 were already declared. The
  views `frontend/femode.h`'s `CFeModeView` and `score/boostbar.h`'s `CBoostRules` were removed;
  `FeCurrentMode()` returns `CB3GameMode*`.
- `game/memorymanager.h`: the base vtable is now
  `V00, V01, Update, TryLock, SetDone, V05, GetValue`. That is what the derived vtable 0x3AAE48
  shows: slot 2 0x23800 calls 0x18BD0, and slots 3, 4 and 6 tail-jump to 0x19110, 0x19460 and
  0x196F0. The game_007/008/locks harnesses share `harness/game/statustable_vstubs.h`.
- `core/random.h`: `CRandom::Int()`, which replaces audio's `RandomInt`. screens_031's
  hand-inlined generator step now uses it too (same diff).
- `CFe411560` is `CSfxPlayer` (`audio/sfxplayer.h`). `CSfxPlayer` gained the front end's
  `m_started` +0x11 and `m_backStarted` +0x12, plus `Func_141400`/`Func_141440`. The front end
  uses `g_sfx`, `m_channelA`/`m_channelB` and a **float** last argument of `Play` (`fade`; the
  front end's `int flags` was wrong: audio_008 passes 0.15f).
- **`CSoundParams` constructor.** It now holds the defaults of the five plain users (position
  FLT_MIN, volume -1, velocity 0, sound 0, m_20/frequency -1, m_28 FLT_MIN, m_34 0, max 50,
  min 15, voice -1, bytes 0). 0x156300 sets max 64 and priority 10 itself. The earlier attempt
  (wave2-misc) worsened audio/proximityaudio because 0x156300 didn't set those two. With them set, and with
  the store order `pos, volume, velocity, ...`, all three users improve. Five orders were tried
  (`build/agent_merge2/sp.py`).

### Strings, text and the 2D library
- **`cg1/wstring.h` WStrCpy uses the two-pointer loop** (wave2-frontend rule 5). 0x1B2DF0 is
  unchanged: the body already matched, and the remaining 8 lines are swapped registers (dst/src
  in ECX/EAX instead of EAX/ECX). Four loop shapes give the same result.
- The number separators `g_thousandSep`, `g_decimalPoint` and `g_minusSign` (0x3F7B00/04/0C)
  are declared once, in `cg1/wstring.h`. The HUD's `FormatNumber` is `IntToWStr` (0x1B2EF0).
- `include/core/textbank.h`: `CTextBank`/`g_textBank` (0x4D532C), shared by the front end and
  the HUD (was `CTextDB`/`g_textDB`).
- **The 2D library header.** `render/twod.h` moved to `include/cg1/twod.h`; its owner is
  render2d/batch2d (tu 548, which holds `Flush2D`, `Draw2DRects` and the 0x1C6AF0 copy).
  - `C2DTexture` is now a typedef of `track/texdict.h`'s `CTexture`, whose palette is a
    `D3DPalette*`.
  - The HUD's `HudSetTexture`, `g_hudBoundTexture`, `g_hudBatchCount`, `g_d3dTexture` and
    `HudFlushBatch` were the library's `Set2DTexture`, `g_2dTexture`, `g_2dBatchCount`,
    `g_2dBoundTexture` and `Flush2D`. They were replaced by the library names.
- **FeFree is `CFeTexDict::Free`.**
  - `CFeTexDict` (0x557A20) moved from `frontend/fecommon.h` to `frontend/feheap.h`. Its +0x2C is
    `m_layers` (= `g_feHeapLayers`).
  - The widgets call `g_feTexDict.Free`.
  - The definition is `inline` in the stand-in file `harness/frontend/widgets/feheap.standins.h`
    (recipe 6: an `inline` defined in its own .cpp is still inlined across files). Its address
    is taken so that the out-of-line copy stays.
  - The free-function `FeFree` was removed.
  - Writing the body through the layer pointer (`l->blocks.used`, no `CFeBlockList*` local) took
    0xEEFD0 from 46 to 8 diff lines. What is left is the game's per-iteration
    `lea esi,[esi+edx+4]`: the game addresses the block list, this build the layer.
  - **When render2d/batch2d is decompiled, this body belongs there.**

### Owners
- `include/world/entitymgr.h` (the 0x60EA00 entity manager, tu 517 `src/world/entitymgr.cpp`,
  .CRT$XCU segment 498) declares `g_frameTime` (+0x1C) and `g_worldTime` (+0x20). It replaces the
  copies in `ai/aiplanner.h`, `gamemodes/gamemode.h`, `hud/hudwidget.h`, `render/skids.h`,
  `world/texanim.h` and `src/ai/aibehaviourstart.cpp`.
- `rw/rwcore.h` gained `RwV2d`, `RwMatrix`, `rwMATRIXTYPEORTHONORMAL`, `RwMatrixUpdate`,
  `RwFrameUpdateObjects`, `RwCameraSetViewWindow` and the `RwCameraGetFrame`/`RwFrameGetMatrix`
  macros, all from `cg1/viewcamera.h`.
- `cg1/xmvmovie.h` notes that moviectl.cpp (tu 557, not decompiled yet) shares it. There was no
  duplicate to merge.

## Split corrections (`config/tu_split.csv`)

Only `start_va`/`end_va`/`n_funcs`/`code_bytes` were changed, and the evidence was appended to
(tagged `header-consolidation-2`). Rows that are not TUs became empty ranges (`n_funcs` 0) at the
end of the TU that absorbs them. No rows were moved or deleted.

| tu | Change |
|---|---|
| 543 / 544 / 545 | math/spherequery runs to 0x1C0430; 544 and 545 are not TUs (false starts inside 0x1BF760) |
| 534 / 535 | C_vt_003AC6F8 runs to 0x1BD0A0 (0x1BCDD0-0x1BD098 is the tail of 0x1BCA20); online/openrankquery = 0x1BD0A0 only |
| 524 / 525 / 526 / 527 | filedevice gets 0x1B3E00/0x1B3E20; fs/hddfile = 0x1B3EC0-0x1B4170; statemachine = 0x1B4170-0x1B4310; savedevice starts at 0x1B4310 |
| 538 / 539 | 0x1BD970 moves to online/lobbyservices; online_007 starts at 0x1BD9D0 |
| 214 / 215 | screens/newprofile runs to 0x7E660; screens_018 is not a TU |
| 226 | 0x833A0 is not a function (n_funcs 3 → 2) |
| 320 / 321 | 0xE2D30 (`CB3ScrollVSelectComponent::Init`) starts CB3ScrollVSelectComponent's TU |
| 330 / 331 | 0xEF060 (`CB3VOptionsSelectComponent::Init`) starts CB3VOptionsSelectComponent's TU (first-pass item; the source still sits in vlist.cpp) |
| 421 / 422 | 0x156EB0 is the tail of 0x156D50; assets/meshdebug starts at 0x156F20 |
| evidence only | 29/30 (input code), 69 (render/isnearzero marker), 386/388 (vehicle-physics file), 474 (boost-bar code), 530/541 (two groups each), 551 (camera code), 556 (water light packer), 560 (range confirmed: 0x1CEFC0 ends at 0x1CF05E) |

`code_bytes` moves by the moved functions' sizes in `build/map/functions.csv`. 0x1BCDD0 isn't in
`functions.csv` (one of the two unresolved starts), so tu 534 gains the rest of tu 535's bytes.

## Deferred

- **`CStateMachine::SetState` and `CB3Game::Set2f0` as header inlines: not done.** Both were
  tried and both lose matches.
  - **`SetState`:**
    - Evidence for a header inline: 0x146E0 is the first function of feloadtask.cpp (tu 5),
      where header-inline copies sit.
    - The cost: five harnesses (gamemodes_002, locks, flow/training, C_vt_003A9D4C,
      cg1/fs/statemachine) define it as an out-of-line stand-in whose clobbers their matches
      depend on. As an inline, those per-file harnesses would inline it, while the game calls
      it out of line.
    - `track/series.h`'s `FlowSetState` stays as the inlined copy.
  - **`Set2f0`:**
    - Evidence against a header inline: 0x172F0 is in the middle of gameobj, so it is not a
      header copy. It is recipe 6's case: `inline` in gameobj.cpp.
    - Tried that way, gameobj's harness can't emit the out-of-line copy (unresolved external),
      so 0x172F0 would be lost. `championshipchallenge.cpp` keeps its hand-inlined copy.
  - Both need the tooling item PROGRESS 3(a) (headers' `// FUNCTION:` annotations), or a
    harness mode that keeps out-of-line copies of inlines.
- **Not made `CB3Game` members:**
  - `g_playerFlows` (+0x28980): `CPlayerFlow` is polymorphic, so every driver that defines
    `g_game` would need the whole `CStateMachine` vtable.
  - `g_saveDevice` (+0x2A220): `cg1/savedevice.h` includes `<xtl.h>`, which clashes with the
    HUD's own D3D declarations once `b3game.h` includes it. That was tried, and five HUD files
    stopped compiling.
- **Members still declared as free functions:**
  - `CRaceProgress::SetResult` (0x197750, still the `__stdcall` `SetRaceResult`) and `IsAhead`
    (0x194200): converting them changes the stand-in conventions in two harnesses;
  - `CB3Game`'s `CStageBase+8` race set-up block (`CRaceSetup` in `track/series.h`).
- **One `CFrontEnd` object at 0x557880:**
  - it should absorb `g_feFade`, `g_feScreenPhase`, `g_feCurrentScreen`, `g_feWidgets`,
    `g_feHeapLayers`, `g_feStrings` and `g_feTexDict`;
  - this pass only made `g_feTexDict.m_layers` = `g_feHeapLayers`.
- **cg1-b leftovers:**
  - `cg1/hddfile.h` is filedevice.cpp's header in all but name (filedevice isn't decompiled);
  - a shared `cg1/eaonline.h` for the EA lobby/buddy externs.
- **`config/function_starts_vtable_agent.csv`** should drop 0x1BFD00 and 0x1C01C0 (wave2-cg1-a).
  It was not edited, because only `tu_split.csv` was in scope.
- **0x1B2DF0 `WStrCpy`:** dst/src register roles (above).
- **0x1C8770 `Activate`:** argument set-up order (above).

## Scratch

`build/agent_merge2/`, containing:
- `dc.py`: per-target diff-line snapshots and comparisons;
- `base_dc.json`: the baseline;
- `hvar.py`: header/source variant runs;
- `sp.py`: the `CSoundParams` search;
- `before.*` / `after.*` / `ltcg_*.txt`: the runs;
- `orig/`: a copy of `include/`, `src/`, `harness/` and `tu_split.csv` before the pass;
- `deleted/`: the removed headers.
