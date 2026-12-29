# Wave 2: world / game modes / audio / net / vehicle / camera (`W2G_misc`)

Results, matching rules, names and friction from the wave-2 agent that owned the 38 TUs listed under
`W2G_misc` in `config/waves/wave2.json`, plus the convention-recipe ports for gamemodes_002, hud/speedo
and hud/buttonprompt. Every harness run used `/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL`. Scratch:
`build/agent_w2g/` (`h.py` runs one TU and counts diff lines per target, `var.py` tries source
variants, `gen_*.py` generated the files).

None of the 38 rows is marked "not a TU" or "header-inline copies" in `config/tu_split.csv`.

## Results

**38 of 50 attempted functions match** (21 of the 38 TUs attempted, plus the three convention TUs).
`python tools/progress.py`: 369 matched / 484 attempted overall, with no regressions against the
baseline taken at the start (`build/agent_w2g/baseline_progress.json`).

### Convention-recipe ports

| TU | Before | After | What changed |
|---|---|---|---|
| gamemodes_002 | 2/3 | **3/3** | SetState stand-in `CONV_STACK_THIS(); CONV_STACK(id);`, `SetupFrontEnd` `__stdcall` (declaration in the src file and the stand-in) |
| hud/speedo | 0/2 | **1/2** | `FormatNumber` stand-in replaced by the recipe shape (out/value first, two pins, opaque call): `0x59BD0` Update matches. Init: 105 → 24 diff lines (see below) |
| hud/buttonprompt | 0/2 | **1/2** | `CB3HUDComponent::Init` stand-in pinned (`this` + 4 ints) → SAME; then `0x511C0` needed `g_hudTextures` escaped in the driver (wave-1 rule 6) → **MATCH** |

All five HUD TUs share `harness/hud/hud_standins.h`; hud/aftertouchicon/004/007 keep their match counts.
Other stand-in fixes made there:
- `CB3Game::IsShowingReplay` (0x17310): body-shaped (mode in ESI, calls), this=EAX → SAME.
- `CHudView::FreeSprite` (0x1C68C0): the old stand-in had `this`=ECX, pool=EAX, sprite on the stack
  (the game: `this` on the stack, pool=ECX, sprite=EAX). Fixed with `CONV_STACK_THIS()`, the sprite
  used first, and the pool used as a **variable shift count** (forces ECX).
- `CHudSprite::SetImage` (0x1C19A0): every stack parameter pinned; the old stand-in had uv0 and pivot
  swapped. Pivot still arrives in ESI (game: EDI).

Remaining:
- **hud/buttonprompt `0x51230` Update.** The game inlines `CPad::Button16()` (0x211B0, src/app/padcombo.cpp),
  which has no direct callers and no address references. A shadow copy of `game/input.h` with
  Button16 defined inline fixes the clamp block. The rest is the ESI/EDI swap caused by the SetImage
  pivot register. The source now calls `pad->Button16()`; the harness links app/padcombo
  (`harness/hud/buttonprompt.pad.cpp`).
- **hud/speedo `0x59850` Init.** 24 lines remain: u/v store scheduling, numberPos x/y order, and
  g_hudFont kept in ESI. Helpful changes were escaping `g_hudFont`, re-reading `m_root` per
  AllocSprite, and writing numberPos through a reference.

### Assigned TUs

| TU | Matched | Notes |
|---|---|---|
| world/meshrenderer | 1/1 | `CMeshGroupList::Render` (0x19B1B0) |
| world/staticworld | 2/3 | static-world relocation; `0x19B4E0` NONMATCHING (operand order in two loops, a copy through ESI) |
| gamemodes_005 | 2/3 | `ResetForRace` (slot 27), `Slot60`; `0x242E0` RecordGoals NONMATCHING (racer load placement) |
| gamemodes/crashpartystart | 1/1 | slot 18 `OnRacerResult` (0x3A93E8/0x3A9C40) |
| gamemodes_012 | 1/1 | group-C slot 27 (tail-calls the base) |
| gamemodes_015 | 0/1 | `FormatWithText`: `name` in EAX instead of ECX |
| C_vt_003AADEC | 0/1 | save-flow `CState::OnMessage`; block layout, tail merging, and one inlined Notify |
| audio_008 | 2/2 | `CSfxPlayer` cues |
| audio/pointsounds | 3/3 | `StopVoice` and two cues |
| audio_012 | 5/5 | cues |
| audio/takedownrows | 1/1 | countdown tones |
| audio/carscrape | 1/1 | `CAmbientAudio::Reset` |
| audio_005 | 0/1 | sound-parameter defaults and the FindSound stand-in (id must be EBX) |
| audio_009 | 0/1 | same, plus the audio RNG |
| net/redteamcount | 2/2 | player count callback + query |
| vehicle/raceposition | 1/2 | `CRaceResults::Init`; comparator differs in load order only. `0x18E890` not attempted |
| vehicle/carcontrols | 2/3 | control packing; Unpack differs by a byte vs dword `shr`. `0x18FFB0` not attempted |
| camera/tracklookup | 6/6 | event/track tables (not camera code) |
| camera/tracktables | 3/3 | track info lookups |
| camera/regions | 0/1 | `IsRegionAvailable`: the game inlines FindTrackIndex/GetTrackRegion (see rule 1) |
| audio/enginevoicemove | 0/1 | engine-voice 3D update: the game keeps the param block's dead default stores |

**Not attempted** (out of time; most are large SSE/maths or need several custom-convention stand-ins):
world/firesparks, world/markerboard, world/trafficjunction, world/trafficaxle, world_010; C_vt_003AAE48; audio/enginedecel, audio_006,
audio_007, audio/layeredloop, audio/musicstream; render/medalpilesprite, render/panelexsprite, render/barsprite; vehicle/trackdebugdraw, vehicle/hulldebugdraw; audio/engineemitter,
audio/enginedspupdate. Observations for the next agent:
- audio_006 (0x141B00) and audio/engineemitter (0x159060) build the same `CSoundParams` block as audio_005/009.
- audio/enginedspupdate (0x159240) inlines `CDspFilter::ToFixed` (already NONMATCHING in audio/dspfilter) and calls
  `SetGains`/`SetParam`/`0x152CC0`.
- world_010 (0x19DFD0) and world/markerboard (0x19AAC0) are CVec4 maths using the core helpers
  (`Normalise` 0x11640, `Dot` 0x13C60, `Length` 0x13C10, `0x11F10`).
- vehicle/hulldebugdraw (0x1170B0) is a debug draw of the car hull (SSE 4x4 transforms).

## Matching rules learned

1. **The game inlines plain cross-TU functions that the harness never inlines.** Two cases:
   - `CPad::Button16` (0x211B0) into `0x51230`;
   - `FindTrackIndex` (0x158640) and `GetTrackRegion` (0x1586A0) into `0x158920`.

   Both callees also have out-of-line copies, inside their own modules (not at a module head), so
   they are not header inlines. Forcing them inline in a scratch build cut `0x158920` from 96 to 35
   diff lines. Either the final link's inliner has a budget the per-TU harness doesn't reproduce, or
   these were header inlines whose COMDAT copies landed mid-module. Unresolved. A whole-program
   check (`ltcgfull.py`) is the place to test it.
2. **Argument load order tells you which pointer is `this`.** Arguments are evaluated right to left,
   and `this` last. At `0x19B1B0` the game computes the group address first and loads the stack
   argument second. That only fits `renderer->RenderGroup(&groups[i])`: `this` on the stack (pinned
   with `CONV_STACK_THIS`), group in EBX. It does not fit `groups[i].Render(ctx)`.
3. **A callee-saved stand-in register other than ESI comes from the stand-in's own locals.**
   - To get `this`=EBX (0x1AD050), the stand-in needed an aligned EBP frame (so EBP isn't free), two
     nested loop counters used more than `this`, and `this` used only twice at the end.
   - When `this` was used inside the loops, LTCG gave it EDI or the stack.
4. **Pinning tricks for scratch registers in stand-ins.**
   - **ECX:** use the parameter as a *variable shift count*, or busy ECX at entry with
     `g_x <<= g_shift` so that later parameters move to EDX/EBX. This gave 0x1B4A0 its
     EAX/EDX/BL convention.
   - **EDX:** pass the parameter as the second argument of a pinned `__fastcall` sink.
   - **EAX for a copied-to-callee-saved parameter:** store it plainly to a global first.
5. **convprobe `[check]` compares register sets, not roles.** `regs[eax ecx] stack[+4]` printed SAME
   for FreeSprite with `this` and the pool swapped, for SetImage with uv0 and pivot swapped, and for
   Utf8ToUnicode with dst and src swapped. Always `--dump` the stand-in and read which register feeds
   which use.
6. **Explicit per-element copies vs struct assignment.**
   - `*out = table[i]` (40 bytes) gives `rep movsd`.
   - The game's alternating `mov edx/ecx` pairs came from ten explicit statements indexing
     `g_trackInfo[i].data[k]` (0x1586F0).
   - A function-local static is guarded *after* the code before its declaration (0x158790: the
     lookup comes first, then `static CVec2 s_point`).
7. **Two calls that differ in one argument are tail-merged.**
   - `Play(..., pitch < 2 ? 0.15f : 0.0f)` gives one call with a select.
   - The game's two push sequences jumping to a shared call came from `if/else` with two full calls
     (0x141F90).
8. **Two identical stand-in bodies fold under the harness link** (ICF), and the address check reports
   "addresses map inconsistently". Give each stand-in a distinct body (wave-1 rule, seen again with
   the two RW audio stubs).
9. **A conversion store split into two statements keeps both stores.**
   - `out->analog = x << 5; out->analog -= y;` stores twice, as the game does.
   - The packing constant is `-31.0f` (`.rdata 0x3B1704`), so the game subtracts the converted
     negative value.
   - The order of the two `buttons` statements relative to the `analog` ones moves the stores
     (0x18FE20 vs 0x18FE80).
10. **`bool` from `if (x) return true; return false;`** again decided `setl al` vs
    `xor ecx; setl cl; mov al,cl` (0xFEEA0).

## Names, layouts and evidence

- **Static world** (`include/world/staticworld.h`):
  - `CStaticWorld` is the loaded block header. 0x19B4E0 relocates it from offsets: instances +0x08,
    objects +0x18, four `CMeshGroupList` arrays at +0x24/+0x28/+0x2C/+0x30, materials +0x38/+0x3C,
    tables +0x4C/+0x50.
  - `CDataRef` is a resource reference whose type bits `0x70000 == 0x20000` keep a full pointer;
    otherwise only the low 28 bits are an address.
  - `CMaterial` (0x70 bytes) has 3 `CTexSlot` (0x14 bytes) at +0x20; flag bits at +0x62 say whether
    slots 1 and 2 are present.
  - `CMeshGroup` is 0x60 bytes, with its batch at +0x40.
  - 0x1AD050 is `CMeshRenderer::RenderGroup` (renderer 0x7397B0).
- **Game modes** (`include/gamemodes/gamemode.h`):
  - `CB3GameMode` now declares all 67 slots in order (placeholders `Vnn`). Named: 7 OnQuit, 11, 13,
    18 OnRacerResult, 27 ResetForRace, 43, 44, 57, 60, 63, 64, 65.
  - Fields: +0x08/+0x10/+0x18 are per-local-player timers (0, 10, 4).
  - Group C has an intermediate `CGameModeC`, whose slot 27 is 0x28900.
  - The race stats live in the profile: `g_raceStats` 0x44D620 (20 goal flags + 14 counters),
    `g_goalSet` 0x44CFBC, and the saved flags 0x44D00B.
- **Save flow:**
  - `C_vt_003AADEC` (instance 0x3F9AE0) is a `CState` of the static owner 0x3F9BA0 (vtable 0x3AAE28).
  - It polls `g_saveDevice` = `g_game+0x2A220` (0x4D13C0); `0x4D1FC0` is `g_game+0x2AE20`.
- **Audio:**
  - `CSfxPlayer` = 0x411560. This is `CFe411560` in frontend/fecommon.h.
    - +0x04 looped voice, +0x50 cooldown, +0x68/+0x69 busy flags, +0x78/+0x7C channels.
    - `Play` 0x141010: channel=EAX, `this` unused, ret 0x18.
    - Sound ids are 64-bit (`0xB9A33E7654300000` etc.).
  - `CSoundPlayer::Play` (0x1CD8D0) returns the voice. `PlayLooped` is 0x1CD9F0.
    `FindBankSound` 0x1C99D0 takes id=EAX, bank, flags (ret 8).
  - The audio RNG is 0x40F790 (CRandom, integer step `a = (a<<16) + (short)(a>>16) + b; b += a`).
- **Net:** 0xFEEA0 counts lobby players via `CLobbyClient::QueryPlayers` (0x1BB6B0, thiscall, 6
  args) and returns true when fewer than half have flag bit 1. Counters: 0x47892C/0x478930.
- **Vehicle:**
  - `CCarControls` (0x20 bytes) packs to 3 or 8 bytes for the network.
  - `CRaceResults` lives at world+0x126B50.
  - 0x194200 compares two `CRaceProgress` (ECX/EDX).
- **"Camera" TUs** (camera/tracklookup/002/004/009) are event/track tables and vehicle audio:
  - bonus events 0x39E828;
  - event texts 0x39E348 (12-byte records);
  - special events 0x39E880;
  - track name ids 0x39EE00, track info 0x39EF00 (40 bytes), values 0x39F4A0, points 0x39F5C0;
  - region = the first letter of the track id (A=2, E=1, U=0, else 3).

### Proposed `config/symbols.csv` rows

```
0x0019B1B0,CMeshGroupList::Render,func,"this=edi r=stack ret 4",matched,src/world/meshrenderer.cpp,
0x001AD050,CMeshRenderer::RenderGroup,func,"this=stack group=ebx ret 4",likely,harness/world/meshrenderer.drv.cpp,"renderer 0x7397B0"
0x0019B440,CMeshBatch::Relocate,func,"this=ecx",matched,src/world/staticworld.cpp,
0x0019B4A0,CMeshGroupList::Relocate,func,"this=esi",matched,src/world/staticworld.cpp,
0x0019B4E0,CStaticWorld::Relocate,func,"this=edi",guess,src/world/staticworld.cpp,NONMATCHING
0x001C8E20,CWorldObject::Relocate,func,"this=ecx",guess,harness/world/staticworld.drv.cpp,
0x000241E0,CB3GameMode::ResetForRace,func,"thiscall slot 27",matched,src/gamemodes/gamemodes_005.cpp,
0x000242D0,CB3GameMode::Slot60,func,"thiscall ret 4",matched,src/gamemodes/gamemodes_005.cpp,"returns its argument"
0x000242E0,CB3GameMode::RecordGoals,func,"this=ecx ret 8",guess,src/gamemodes/gamemodes_005.cpp,NONMATCHING
0x0001B4A0,CRaceStats::Record,func,"this=eax event=edx flag=bl",likely,harness/gamemodes/gamemodes_005.drv.cpp,
0x0001D2C0,IsGoalMet,func,"set=edx goal=edi ret=al",likely,harness/gamemodes/gamemodes_005.drv.cpp,
0x0044D620,g_raceStats,data,,likely,src/gamemodes/gamemodes_005.cpp,"profile+0xB00"
0x0044CFBC,g_goalSet,data,,likely,src/gamemodes/gamemodes_005.cpp,
0x00027CC0,C_vt_003A93E8::OnRacerResult,func,"slot 18 ret 8 (this unused)",matched,src/gamemodes/crashpartystart.cpp,"also 0x3A9C40"
0x00197750,CRaceProgress::SetResult,func,"result=eax this=stack ret 4",likely,harness/gamemodes/crashpartystart.drv.cpp,
0x00028900,CGameModeC::ResetForRace,func,"thiscall slot 27",matched,src/gamemodes/gamemodes_012.cpp,
0x0002C080,FormatWithText,func,"name=ecx dst,fmt=stack",guess,src/gamemodes/gamemodes_015.cpp,NONMATCHING
0x00022520,C_vt_003AADEC::OnMessage,func,"slot 0 ret 0x10",guess,src/gamemodes/saveformatstate.cpp,NONMATCHING
0x003F9BA0,g_saveFlow,data,,likely,src/gamemodes/saveformatstate.cpp,"vtable 0x3AAE28"
0x003F9AE0,g_saveState,data,,likely,,vtable 0x3AADEC
0x00411560,g_sfx,data,,likely,src/audio/audio_008.cpp,CSfxPlayer
0x00141010,CSfxPlayer::Play,func,"channel=eax ret 0x18",likely,disasm,
0x00141F90,CSfxPlayer::Func_141F90,func,"this=esi ret 8",matched,src/audio/audio_008.cpp,
0x00141FF0,CSfxPlayer::Func_141FF0,func,"this=esi",matched,src/audio/audio_008.cpp,
0x00142160,CSfxPlayer::StopVoice,func,"this=edi",matched,src/audio/pointsounds.cpp,
0x001421A0,CSfxPlayer::Func_1421A0,func,"this=esi",matched,src/audio/pointsounds.cpp,
0x001421D0,CSfxPlayer::Func_1421D0,func,"this=eax",matched,src/audio/pointsounds.cpp,
0x001423C0,CSfxPlayer::Func_1423C0,func,"this=eax",matched,src/audio/audio_012.cpp,
0x001423F0,CSfxPlayer::Func_1423F0,func,"this=eax",matched,src/audio/audio_012.cpp,
0x00142420,CSfxPlayer::Func_142420,func,"this=eax",matched,src/audio/audio_012.cpp,
0x00142450,CSfxPlayer::Func_142450,func,"this=esi",matched,src/audio/audio_012.cpp,
0x00142480,CSfxPlayer::Func_142480,func,"this=eax",matched,src/audio/audio_012.cpp,
0x001424B0,CSfxPlayer::PlayCountdown,func,"this=eax step=ecx",matched,src/audio/takedownrows.cpp,
0x001521C0,CAmbientAudio::Reset,func,"this=esi ret=al",matched,src/audio/carscrape.cpp,
0x00142020,CSfxVoiceOwner::PlayStart,func,"this=stack ret 4",guess,src/audio/audio_009.cpp,NONMATCHING
0x001419F0,PlayMenuLoop,func,,guess,src/audio/audio_005.cpp,NONMATCHING
0x001C99D0,FindBankSound,func,"id=eax bank,flags=stack ret 8",likely,disasm,
0x001CD9F0,CSoundPlayer::PlayLooped,func,"this=eax params=stack ret 4",likely,disasm,
0x001FB100,RwSoundStop,func,cdecl,guess,disasm,RW audio
0x001FB140,RwSoundSetCallback,func,cdecl,guess,disasm,RW audio
0x0040F790,g_audioRandom,data,,likely,src/audio/audio_009.cpp,CRandom
0x000FEE80,CountPlayer,func,cdecl,matched,src/net/redteamcount.cpp,"QueryPlayers callback"
0x000FEEA0,FewerThanHalfFlagged,func,"ctx=ecx id=edx ret=al",matched,src/net/redteamcount.cpp,
0x001BB6B0,CLobbyClient::QueryPlayers,func,"thiscall ret 0x18",likely,disasm,
0x0018E820,CRaceResults::Init,func,"this=esi ret=al",matched,src/vehicle/raceposition.cpp,"world+0x126B50"
0x0018E860,CompareRacers,func,cdecl,guess,src/vehicle/raceposition.cpp,NONMATCHING
0x00194200,CRaceProgress::IsAhead,func,"b=ecx a=edx ret=al",likely,disasm,
0x0018FE20,CCarControls::Pack,func,"this=edi out=esi ret 4",matched,src/vehicle/carcontrols.cpp,
0x0018FE80,CCarControls::PackFull,func,"this=edi out=esi ret 4",matched,src/vehicle/carcontrols.cpp,
0x0018FEF0,CCarControls::Unpack,func,"this=ecx in=eax ret=al",guess,src/vehicle/carcontrols.cpp,NONMATCHING
0x001585A0,IsBonusEvent,func,cdecl,matched,src/camera/tracklookup.cpp,
0x001585F0,GetEventTextId,func,"type=eax title=cl",matched,src/camera/tracklookup.cpp,
0x00158610,IsSpecialEvent,func,cdecl,matched,src/camera/tracklookup.cpp,
0x00158640,FindTrackIndex,func,cdecl,matched,src/camera/tracklookup.cpp,
0x00158680,GetTrackNameId,func,"index=eax",matched,src/camera/tracklookup.cpp,
0x001586A0,GetTrackRegion,func,"index=eax",matched,src/camera/tracklookup.cpp,
0x001586F0,GetTrackInfo,func,"out=esi id=stack",matched,src/camera/tracktables.cpp,
0x00158770,GetTrackValue,func,"cdecl ret=xmm0",matched,src/camera/tracktables.cpp,
0x00158790,GetTrackPoint,func,cdecl,matched,src/camera/tracktables.cpp,"static CVec2 0x7547F0"
0x00158920,IsRegionAvailable,func,cdecl,guess,src/camera/regions.cpp,NONMATCHING
0x00159330,CEngineVoice::Update3D,func,"gain=eax voice=ebx this=esi ret 4",guess,src/audio/enginevoicemove.cpp,NONMATCHING
0x001CCDD0,CSound3D::IsPlaying,func,"this=eax ret=al",likely,disasm,
0x001CC3E0,CSound3D::SetParams,func,"this=eax params=edi",likely,disasm,
0x0039E828,g_bonusEvents,data,,likely,src/camera/tracklookup.cpp,"u64, 0-terminated"
0x0039EF00,g_trackInfo,data,,likely,src/camera/tracktables.cpp,"36 x 40 bytes"
```

## Split corrections

- **camera/tracklookup/002/004/009 are not camera code:**
  - 001, 002 and 004 are event/track tables;
  - 009 (and 007, 008) is vehicle engine audio.
- **gamemodes_015 (0x2C080) is a text formatter** called from the front end and the HUD (7 callers),
  not game-mode rules.
- **vehicle/raceposition's `0x18E860` is a qsort callback** of `0x18E890` (same TU); fine as is.

## Merge items

- **`include/game/racers.h` (not owned).** Add these `CRaceProgress` fields:
  - +0x264 message id and +0x268 message time (racer+0x1334/0x1338);
  - +0x2D0 start timer (racer+0x13A0);
  - +0x324 opponent racer (racer+0x13F4);
  - +0x1700 remote flag (racer+0x27D0).

  Also add the members 0x197750 `SetResult(const CRaceResult*)` (result=EAX, `this` on the stack)
  and 0x194200 `IsAhead`. They are currently free `__stdcall`/`__fastcall` stand-ins of the same
  interface in `gamemodes/racestats.h` and `vehicle/raceposition.h`.
- **`include/game/input.h` (not owned).** `CPad::Button16` behaves like an inline at 0x51230 (rule 1).
  Making it an in-class inline fixes the clamp block of `CB3HUDLap::Update`.
- **`include/game/b3game.h` (not owned).**
  - `g_saveDevice` (+0x2A220) and `g_saveMode` (+0x2AE20) are `CB3Game` members.
  - `g_raceState.racerPool[0].progress.slot` is the `0x73BB8C` byte read by 0x18E820.
- **`include/core/random.h` (not owned):** add `CRandom::Int()`; see `RandomInt` in `audio/carscrape.h`.
- **`include/frontend/fecommon.h` (not owned):** `CFe411560` is `CSfxPlayer` (`audio/sfxplayer.h`).
- **`include/audio/soundparams.h` (mine; left unchanged).**
  - Five functions (0x1419F0, 0x141B00, 0x142020, 0x159060, 0x159330) build `CSoundParams` with
    the same defaults: pos FLT_MIN, vel 0, sound 0, volume/m_20/frequency -1, m_28 FLT_MIN,
    m_34 0, max 50, min 15, voice -1, bytes 0.
  - The header's constructor (64 / 15 / priority 10, no position) was inferred from 0x156300 alone.
    Changing it took 0x156300 (audio/proximityaudio, not mine) from 47 to 54 diff lines, so it wasn't changed.
    0x156300 probably sets 64 and 10 explicitly.
- **Cross-owner edit (flagged):** `harness/audio/proximityaudio.engine.cpp`. The `CSoundPlayer::Play`
  stand-in now returns `CVoice *`, because the header declares the game's return value. The diff
  is unchanged (47).
- **Duplicate track table.** The camera tables use `g_trackVariants` (0x39EBC0) from
  `assets/events.h`; `IsEventLocked` mirrors frontend's `IsLocked`.
- **`CB3GameMode` slot views.** `frontend/femode.h` (`CFeModeView`) and `score/boostbar.h`
  (`CBoostRules`) can now use `CB3GameMode` directly; all 67 slots are declared in order.
- **`include/hud/hudwidget.h`:** `CPlayerInput` is now `typedef CPad` (includes `game/input.h`).

## Friction

- **Shell heredocs.** Heredocs containing apostrophes or `'''` broke the Bash tool twice and lost
  whole multi-file commands. Writing generator scripts with the Write tool was reliable. A Python
  `open(p,'w')` before a failing `.replace` truncated a file once.
- **convprobe `[check]` set comparison** hides swapped roles (rule 5). It should print the
  per-parameter mapping.
- **No way to test cross-TU inlining** of plain functions (rule 1) in the per-TU harness.
- **`var.py`-style variant runs** were the fastest loop. A `harness.py --variants file.py` mode
  would help every agent.
