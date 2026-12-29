# Post-wave-3 header consolidation

What the post-wave-3 consolidation merged, what it skipped, and the results. It worked from the merge
items in PROGRESS.md 4e-4h and the "Merge items" sections of `wave3-*.md`. The rule was the same as for
the earlier consolidations: no function that matched before may stop matching.

Harness results are per-function evidence only. Only the full-link SHA-1 proves byte identity.

## Results

| | Before | After |
|---|---|---|
| `progress.py` (all of `src/`) | 679 matched / 886 attempted | **684 / 891** |
| `ltcgfull.py` | 202/491 (before wave 3) | **339/891** |

- The 679 baseline is `build/consol3_before.json`, with render replaced by a fresh render run
  (64/94), because the render agent committed after the first baseline was taken. The first
  baseline file gives 675.
- Comparing per function (`build/agent_consol3/cmp.py`): **0 lost, 5 gained.**
- Before/after data: `build/consol3_before.{json,txt}`, `build/consol3_after.{json,txt}`, and
  `build/agent_consol3/ltcgfull.txt`.

| Subsystem | Before | After |
|---|---|---|
| ai | 10/15 | **11/16** |
| app | 21/22 | 21/22 |
| assets | 26/36 | 26/36 |
| audio | 45/61 | 45/61 |
| camera | 27/32 | 27/32 |
| cg1 | 187/241 | 187/241 |
| core | 20/25 | 20/25 |
| frontend | 81/103 | 81/103 |
| fx | 2/2 | 2/2 |
| game | 54/63 | **55/63** |
| gamemodes | 25/28 | 25/28 |
| hud | 14/34 | 14/34 |
| input | 4/5 | **5/5** |
| net | 23/28 | 23/28 |
| physics | 3/4 | 3/4 |
| profile | 16/19 | 16/19 |
| race | 2/2 | 2/2 |
| render (`src/render/` only) | 54/79 | 54/79 |
| score | 5/5 | **7/9** |
| track | 19/25 | 19/25 |
| traffic | 3/9 | 3/9 |
| vehicle | 10/12 | 10/12 |
| world | 28/36 | 28/36 |

New matches:

| Function | TU | Why it matches now |
|---|---|---|
| 0x1F7C0 `RegisterRumbleTuning` | input/rumbletuning | `RegisterFloat` declaration order |
| 0x16AFD0 `CAITuning::Init` | ai/aituning | `RegisterFloat` declaration order; the harness also compiles again |
| 0x18B30 `SwitchSaveFlow` | game/memorymanager | `CurrentStateId` header inline |
| 0x17A0F0, 0x17A320 | score/boostbar | the harness compiles again (`OpenFile` return type) |

## Merged

### 1. One `CFileDevice`

- `include/core/loadqueue.h` drops its own `CStream`/`CFileDevice` and includes `cg1/hddfile.h`.
  The queue's stream is an `IFile *`, using these slots:

  | Slot | Was | Now |
  |---|---|---|
  | 1 | `Close` | `Close` |
  | 2 | `Read` | `Read` |
  | 5 | `Wait` | `Update(wait)` |
  | 6 | `Cancel` | `Cancel` |
  | 7 | `GetState` | `Poll` |

  The states are `EFileState`.
- The device side:
  - `GetStatus() == CFileDevice::STATUS_DISC_ERROR` (6);
  - the disc-error screen gets `m_status` (+8; was `m_drive`);
  - `Open` becomes `OpenFile(name, FILEOPEN_READ | FILEOPEN_ASYNC)`.
- IFile slot 6 `Slot6` is renamed `Cancel` (the IFile declarations, `CDvdFile`, `CHddFile`,
  audio/musicstream and the fs harnesses).
- `CFileDevice::OpenFile` returns `CFile *`, as the wave-3 gameplay agent's harnesses expected. This
  fixed the aituning and boostbar builds. The valuedb and rumbletuning stand-ins were updated to match.
- `audio/musicstream.h`'s `g_fileDevice` is now the same declaration.

### 2. `RegisterFloat(name, group, var, cfg, min, max, count, flags)`

- The new order is in `core/valuedb.h` and `src/cg1/valuedb/valuedb.cpp`.
- The 106 call sites in aituning and rumbletuning, and valuedb's driver, were reordered
  mechanically (the method from `build/agent_w3h/exp/full.py`).
- valuedb stays 12/12, and two functions gain (see the rules below).

### 3. audio_005 / audio_009 use the shared audio-core stand-ins

- Both drivers include `harness/audio/soundcore.standins.h`.
- The diff falls from 40 to 11 lines (audio_005) and from 76 to 9 (audio_009). Both still differ:
  - audio_005 has a stack-slot order difference;
  - audio_009 has a load-order difference.

### 4. Front end

- **0x1C6850 is `CFeTexDict::Alloc(int layer, int parent)`** (feheap.h).
  - `Find(int)` is removed. `C_vt_003ABEFC`'s call is really `Alloc(layer, texture)`: the game
    passes the layer in EAX.
  - fesprite.h's `FeAllocSprite` is removed.
  - C_vt_003AB498 and its stand-in now use the member.
- **`w3a_standins.h` + `w3b_standins.h` became `harness/frontend/widgets/widget_standins.h`.**
  - Pieces are selected with `FE_*` macros. `FE_W3B_SET` is W3B's set.
  - `FeFreeRootSprite` and the sink and clobber globals are shared.
  - W3B's case uses the real-body `Alloc`.
  - The drivers were renamed to use it (`g_feSink`, `g_feClob`, `FE_ALIGNED_FRAME`).
- **widgetmgr.h includes the 12 per-widget headers** (478, 480, 498, 4B0, 4C0, 4E0, 540, 560, 580,
  598, 5A8, 5B0) instead of declaring them opaquely. Each has a `CheckSize` typedef at the old size.
- **screenext.h is gone.** Its contents became real members:

  | screenext.h | Now |
  |---|---|
  | `ActivateScreen_003ABED4/003AC0C8/003ABFA4/003ABE5C/003AC00C` | `Activate()` on each screen. The stack-`this` ones use `CONV_STACK_THIS` in their stand-ins |
  | `g_fe_55B5BC/5C0/638/63C/640` | `C_vt_003ABED4::m_93C/m_940/m_9B8/m_9BC/m_9C0` (size check 0x9D0) |
  | `g_fe_55ABC8` | `C_vt_003AC0C8::m_cursor` |
  | `g_fe_55AB64` | `C_vt_003ABE5C::m_selection` |
  | `PollPromptBar` | `C_vt_003AB5A0::Poll(player, accept)` |
  | `SfxFunc_141480` | `CSfxPlayer::Func_141480` (sfxplayer.h) |
  | `FeLinkVehicleId` | `CStageBase::VehicleId()` (b3game.h; see the `__int64` rule below) |

  screens/crasheventtitle 0x73AE0 is now `C_vt_003AC00C::Activate()`, with `this` on the stack as in the game.
  It still differs only in the documented `and esp,-8` frame.

### 5. State-machine header inlines

- `CurrentStateId` and `ChangeState` (the inline SetState) moved into `cg1/statemachine.h`.
  `game/flowstate.h` is deleted, and track/series.h's `FlowSetState` became `ChangeState`.
- memorymanager.cpp 0x18B30 written with `CurrentStateId(&g_saveFlow) == kStateSlaveSaving` **matches**.

### 6. The rest

- **`CNetTransport`** is a pure interface in `cg1/xnetlink.h`; `CXNetLink` derives from it.
  netsession.h includes it. net/resetmessages's slot-13 call is `Vfn13()`, because `CXNetLink` already
  has a non-virtual `Reset`. net/resetmessages's driver defines a stub subclass.
- **Buddy API signatures:**
  - `BuddyApiFind(ref, const char *name)` is 0x211580;
  - 0x2115C0 is now `BuddyApiGetRoster(ref, int index)` (was `BuddyApiFindName`);
  - `BuddyApiSetSort` takes `BuddySortT`, and the two-argument `BuddyCompareEntries` overload is
    removed;
  - `CBuddyClient::GetBuddyName(int index, …)`, `GetBuddyState(const char *name, …)` and
    `GetBuddyFlag(const char *name, …)`;
  - online_007/008 and their drivers are updated. All online functions keep their status.
- **`CSub` → `CSeriesView`** (b3game.h, member `series`). It adds `stage` (+0x10, 0x4D5220), which
  replaces screens/cheatmenu's separate `g_seriesStage` global. hud/buttonprompt and gameobj are updated. It is a
  data view, not `CSeries` itself (see the polymorphic-member rule below).
- **0x39D870 is `g_vehicleIds`** (assets/progressiondata.h). randomunlock.h's `g_unlockableIds` is gone,
  and `kNumUnlockables = kNumVehicleIds`.
- **`ClampF`** moved into `core/maths.h` after MaxF. `audio/audiomath.h` and the ai copy are gone.
  audio/enginecurves/011's plain-C static clamps were renamed `ClampValue` so they can't collide with it.
- **`CMusicPlayer`** moved from `include/frontend/musicplayer.h` to `include/audio/musicplayer.h`.
  - It gains `Stop()` (0x153310, this=EBX) and `NextSong()` (0x153660, this=EAX). These replace
    the `MusicPlayerStop`/`MusicPlayerNextSong` placeholders in soundmgr.h, musicstream.h,
    audio/musicstream and the stand-ins.
  - `CSoundMgr::m_music` stays a byte range: the player's known fields run to +0x5F8, past the
    manager fields after +0x6370.
- **options.h vs CSoundMgr:** input/options calls `g_soundMgr.SetSfxVolume(...)`. That is 0x135740,
  which audio named and decompiled. options.h's `__stdcall SoundMgrSetMusicVolume` is gone, and the
  stand-in is a member.
- **Render:**
  - `g_2dCorners`/`g_2dUVs` moved to `cg1/twod.h`.
  - render/sparkpool uses the literal `64.0f`: 0x35BF1C is `__real@42800000` (the diff is unchanged at 6
    lines; symbols.csv is updated).
  - `CUVRect` is 0x20 bytes, with four corners, and its constructor's third argument is a size. The
    hud stand-in body is updated.

## Skipped, and why

| Item | Reason |
|---|---|
| `CPadDevice` → `CXInputPad` | `CInput` holds four devices **by value**, and `CB3Game` holds `CInput`. Making the device polymorphic gives `CB3Game` a constructor and a `CXInputPad` vtable reference, and that breaks every harness defining `g_game` (28 users of game/input.h). It needs a plan for the vtable (for example, one shared stand-in TU defining the 5 virtuals) before it can be done safely |
| `CSeries` as a `CB3Game` member | The same constructor and vtable problem, plus series.h pulls in menuflow.h. Done as the `CSeriesView` data view instead |
| HUD / front-end 2D sprite-node unification (`CHudSprite`, `CFeSpriteDef`, `CFeSprite`; `SetupFontText`/`SetImage` declared twice) and `CHudView`/`CSpriteView` | A large cross-subsystem retype (hud, frontend, render, net) whose stand-ins pin conventions per type. Not attempted in this pass: it needs its own agent and a full run per step |
| `Lerp` reconciliation (0x340E0) | Naming the parameters in the asm makes render/streaks 0x340E0 match, but loses hud/laptimer 0x51910/0x51970 and hud/speedo 0x59BD0 (−3 for +1). Reverted |
| `CNetPlayer` message-slot members (netclock.h's free `NetPlayerAddSlot`/`RemoveSlot`), `CFeWidget::Slot0(float)`, gamemodes/saveflow's local `NotifyMenuFlowInline` copies, savegame.h duplicate names, racers.h/carentity.h new fields, `CSound3D`=`CVoice` | Lower priority, not attempted |
| options.h audio globals as `CSoundMgr`/`CSfxPlayer` fields | Several (0x4115E8, 0x4115F4) fall inside `g_musicPlayer`, whose layout disagrees with `CSoundMgr::m_music`. That needs the audio/musicplayer decompilation first |

## New matching rules

These are also in `ltcg-matching.md`.

1. **Parameter declaration order shows at the call sites even when the callee's registers stay the
   same.** `RegisterFloat` takes flags=EAX, group=ECX and name=EDX in any declared order. Only
   `(name, group, var, cfg, min, max, count, flags)` makes the callers load flags before name. Two
   functions with 37 and 69 call sites went from NONMATCHING to MATCH.
2. **Use the header inline, not its open-coded body.** `CurrentStateId(&sm) == id` loads the id
   into registers. `sm.m_current && sm.m_current->m_id == id` compares memory (locks 0x18B30).
3. **An `__int64` member in a class that introduces its own vptr pads the vptr to 8 bytes** and
   moves every field by 4 (the same effect hddfile.h notes for `IFile`). Reach such fields through an
   accessor (`CStageBase::VehicleId()`). Adding a `CgsID` member to `CStageBase` broke C_vt_003AC124 and
   screens/cheatmenu until it was removed.
4. **Don't put polymorphic members in globally-defined aggregates.** `g_game` is defined in dozens of
   harness drivers. A virtual member gives it a constructor and a vtable reference.
5. **A stand-in may already exist as `harness/<tu>.<name>.cpp`.** progress.py links every
   `<tu>.*.cpp` file, so check for one before adding a stand-in to a driver. A duplicate definition
   made screens/crasheventtitle silently report 0 attempted functions.

## Files

Deleted:
- `include/game/flowstate.h`
- `include/frontend/screenext.h`
- `include/audio/audiomath.h`
- `harness/frontend/widgets/w3a_standins.h`
- `harness/frontend/widgets/w3b_standins.h`

Copies are in `build/agent_consol3/old/`.

Moved: `include/frontend/musicplayer.h` → `include/audio/musicplayer.h`.

New: `harness/frontend/widgets/widget_standins.h`.
