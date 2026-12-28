# Wave 3: audio (`W3D_audio`)

What the wave-3 audio agent found on its 15 TUs (`config/waves/wave3.json`). All harness runs use
`/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL`. This wave adds **29 matched of 41 attempted** functions.
`python tools/progress.py audio --jobs 4`: src/audio is 45 / 61 (before: 16 / 22); the filter also
picks up `cg1/audio/audiostream.cpp` (18 / 26, not mine), 63 / 87 in all. Nothing regressed.

## Results

| TU | Functions | Matched | Notes |
|---|---|---|---|
| `audio_006` | `0x141B00` | 1/1 | `CSfxPlayer::StartSpeakerTest` (SFXTESTL/R) |
| `audio_007` | `0x141D20` | 1/1 | `CSfxPlayer::StartEffectsTest` (BOOSTLOOP, FIRE) |
| `audio/enginedecel` | `0x13E640`, `0x13E7B0`, `0x13E910` | 2/3 | engine deceleration sound; `Update` NONMATCHING (XMM numbering) |
| `audio/layeredloop` | `0x152290`, `0x152330`, `0x152400` | 0/3 | two-layer positional loops; see below |
| `audio/musicstream` | 11 functions `0x155720`–`0x155F70` | 9/11 | music stream (DirectSound stream + WMA decoder) |
| `C_vt_003AD174` | `0x1356A0`, `0x1356E0`, `0x135710`, `0x135740` | 3/4 | `CSoundMgr` vtable slots 0/1, `StopAll` copy, `SetSfxVolume` (XMM swap) |
| `audio_011` | `0x142200`, `0x142340`, `0x142390` | 3/3 | intro sting, swoosh, cash cues |
| `audio/soundmgrshutdown` | `0x135500` | 1/1 | `CSoundMgr::Shutdown`. `0x1354E0` is 5 bytes of padding, **not a function** |
| `audio/caralarms` | `0x151EC0`, `0x1520D0` | 2/2 | replay car alarms (`CTrackAudio`, 0x40F270) |
| `vehicleaudioai` | 6 of 9 | 4/6 | `Init` 0x1357E0, `Load` 0x135B40, `Release` 0x135BC0 not attempted |
| `vehicleaudio` | 26 | — | not attempted (34 KB; 0x137F50 and 0x13B480 are 13 KB / 9.7 KB ValueDB registrations) |
| `audio/timerticks` | `0x1418A0`, `0x141950`, `0x1419A0` | 3/3 | race timer ticks |
| `soundmgr` | 3 | — | not attempted: `0x135350` duplicates `input/options.h`'s view of the same fields (see merge items); `0x135040`/`0x135240` need the RW-audio init stand-ins |
| `audio/musicplayer` | 45 | — | not attempted: it is `CMusicPlayer` (0x4115E8), whose class lives in `include/frontend/musicplayer.h` (not owned) |
| `audio/trackaudio` | 50 | — | not attempted (30 KB; owner `CTrackAudio` 0x40F270, started in `include/audio/trackaudio.h`) |

### Non-matches

- **`0x13E640` `CEngineDecel::Update`**: every instruction lines up except XMM numbering (the game
  computes rpm/change in XMM0 and keeps the clamp bounds in XMM1/XMM2). ~15 shapes tried (clamp
  helper by value/reference/pointer, smoothstep helper, locals for the fade range).
- **`0x152290`/`0x152330`/`0x152400` (`CLayeredLoop`)**: `Start` must take the sound in EDX and keep
  it there across the out-of-line constructor (the game's allocator knows 0x1CD180 leaves EDX alone);
  here it arrives in EAX and is copied to ESI. `UpdateLayer` calls the constructor out of line *and*
  expands the MinF/MaxF asm, which `inline_depth(0)` can't reproduce. `Update` follows the callees.
  The tuning arrays at 0x40F798–0x40F7E4 are zero in the XBE and never written.
- **`0x155900` `CMusicStream::Update`**: the game keeps a zero in EBP across the switch; the free-packet
  search is shaped differently.
- **`0x155F70` `CMusicStream::SetVolume`**: identical code. `build/map/functions.csv` gives it 0xFFE
  bytes, so the tail jump into the adjacent XDK stub counts as an internal branch (harness artifact).
- **`0x135740` `CSoundMgr::SetSfxVolume`**: XMM0/XMM1 swapped inside the inlined `SetSfxGains`.
- **`0x135900` `CVehicleAudioAI::Update`**: ECX/EDX swapped (zero register vs temporaries).
- **`0x135DC0` `CVehicleAudioAI::UpdateIdle`**: the game calls `StopIdle` out of line here (after the
  asm `ClampF`); the harness expands it.

## Matching rules learned

1. **The `CSoundParams` mystery was the stand-ins.** The game keeps the constructor's dead
   `m_sound = 0` store and never hoists the sound's loads above later field stores. Cause: the real
   `Play` (0x1CD8D0) and `SetParams` (0x1CC3E0) pass the block on (to 0x1CC910), so it escapes; a
   stand-in that only reads through the pointer lets LTCG prove the block private, delete the store
   and reorder. Stand-ins must store the pointer to a volatile global (recipe 8 applies to LTCG
   stand-ins too, not only non-LTCG libraries). With that and the constructor written in field order,
   the parameter blocks of 0x141B00/0x141D20/0x142200/0x13E7B0/0x151EC0/0x1520D0/0x135C80 match.
   `audio_005`/`audio_009` (not mine) drop from 40/76 to 11/9 diff lines with
   `harness/audio/soundcore.standins.h`.
2. **Callee-saved homes are allocated by use count first, then reverse declaration order.** A stand-in
   for `Play` (this=ESI, params=EDI) can't get that from a plain member (always params=ESI). A tail
   call to a static helper declared `(params, player)` forwards the registers; when the helper's
   uses change, the counts decide (adding `player` uses fixed it again).
3. **`FindSound` (0x1C9E50): the real body plus `CONV_STACK(flags)`** gives id=EBX, flags loaded into
   EDI, node in ESI, exactly as the game (the open question in ltcg-conventions.md).
4. **A `bool` temporary for a range test** (`bool counting = s >= 0 && s < 5; if (!counting) {...}`)
   puts the failure block first; `if (s < 0 || s >= 5)` and every `&&` form give the other layout
   (0x141950).
5. **Out-of-line copies of an inline constructor.** The game calls `CSoundParams::CSoundParams`
   (0x1CD180, this=EAX) from 18 sites and expands it at others, even within one TU (0x13E7B0 expands,
   0x13E910 calls). That is the whole-program inliner's choice. `#pragma inline_depth(0)` around the
   one function reproduces it in the harness (0x13E910, 0x152330), but also out-lines every other
   inline in that function (asm helpers, `SoundPos`), so it only works where the constructor is the
   only inline.
6. **A dead `CVec4` local reproduces a 16-byte-aligned frame** (`and esp,-16`) in a function where
   nothing aligned survives (0x1520D0).
7. **`CVec4` copies**: `vel.v = src.v` gives `movaps`; `CVec4 vel = src` gives four integer moves.
   `CVec4 pos = car->GetPosition()` gives the aligned temporary of 0x151EC0.
8. **Constant folding.** `log10(g) * 20.0f * 100.0f` folds to 2000 and `x * (1/255.f) * 0` folds the
   1/255 away; separate statements (`float db = log10(g) * 20.0f; return (LONG)(db * 100.0f);`,
   `float volume = m_sfxVolume * (1.0f/255.0f); UpdateEngine(volume * g_sfxVolumeScale, ...)`) keep
   both multiplies. A `double` temporary turns the second constant into a qword.
9. **A clamp through references** (`ClampRef(float &v, const float &lo, const float &hi)`) keeps the
   clamped value in a stack slot like 0x13E640; by-value helpers keep it in registers.
10. **An argument passed through an inline method** (`m_stream->SetMixBins(&bins)` vs the C call) and
    **the order of `= { 0 }` locals** decide store scheduling in 0x155720.
11. **`(unsigned)` targets**: `float -> unsigned` stays x87 and goes through `_ftol2` with `fimul`; the
    field `CSoundParams::m_voice` (+0x40, start offset in samples) is `unsigned` for that reason.
12. **Recursive functions keep thiscall** (0x155900 calls itself).
13. **Header inline in a header** (`CSoundMgr::StopAll`, out-of-line copy 0x1356A0 at the head of
    C_vt_003AD174, inlined in 0x135500 and 0x135240) and `CVehicleAudioAI::StopIdle` (`inline` in the
    .cpp: expanded in Pause/Stop, called from Init/UpdateIdle) follow the known placement rules.

## Names and layouts

- `CSfxPlayer` (0x411560 = `g_soundMgr+0x6250`): +0x08/+0x0C test voices, +0x13 swoosh toggle,
  +0x1C test level, +0x48 test timer, +0x60 last countdown second, +0x64 tick count. `m_channelA/B`
  (+0x78/+0x7C) are **sound banks**, not channels.
- `CSoundParams` (0x48): +0x28 is the **pan** (-1 left, +1 right), +0x40 the start offset (unsigned),
  +0x45 makes `Play` skip its volume/range cull. Position is a union with `CVec3f m_pos`.
- `CVoice` (= `audio/sound3d.h`'s `CSound3D`): +0x14 id (changes on reuse), +0x24/+0x28 release
  fades, +0x37 bit 2 release. `CSound3DParams` is `CSoundParams`.
- `CSoundMgr` (0x40B310): +0x8 stream set, +0x2DC4 voice pool, +0x2E00 state (0x17 loaded, 0x18 shut
  down), +0x4794/98/9C SFX gains (x1, x0.85, x`[0x3EC424]`), **+0x6250 `g_sfx`, +0x62D8 `g_musicPlayer`**
  (0x4115E8; its stream +0x8 = 0x4115F0), +0x6B50 generic bank, +0x6B64 volume (0..255).
- `CMusicStream` (0x4115F0): states 1 opening, 2 decoder, 4 playing, 5 closing, 6 idle; 16 packets
  of 0x2000 bytes, 6 mix bins (FL, FR, BL, BR, C, LFE), song shuffle `CRandom` at 0x47A080.
- `CTrackAudio` (0x40F270): six `CLayeredLoop` at +0x10, car alarms at +0x8EC..+0x93D.
- `CEngineDecel` (CVehicleAudio+0x14C, config +0x70), `CVehicleAudioAI` fields +0x148..+0x164.
- Sound IDs decode as base-40 (`build/agent_w3d/cgs.py`): SFXTESTL/R, STATICLP, BOOSTLOOP, FIRE,
  P_INTRO_L/R, P_SWSH1/2, P_CASH, TIMER, CARALARMLP.

### Proposed `config/symbols.csv` rows

```
0x00141B00,CSfxPlayer::StartSpeakerTest,func,"this=stack ret 4",matched,src/audio/audio_006.cpp,SFXTESTL/R
0x00141D20,CSfxPlayer::StartEffectsTest,func,"this=stack ret 4",matched,src/audio/audio_007.cpp,BOOSTLOOP/FIRE
0x00142200,CSfxPlayer::PlayIntro,func,"this=stack ret 4",matched,src/audio/audio_011.cpp,P_INTRO_L/R
0x00142340,CSfxPlayer::PlaySwoosh,func,"this=esi",matched,src/audio/audio_011.cpp,
0x00142390,CSfxPlayer::PlayCash,func,"this=eax",matched,src/audio/audio_011.cpp,
0x001418A0,CSfxPlayer::PlayTimerTick,func,"this=esi vol=stack ret 4",matched,src/audio/timerticks.cpp,
0x00141950,CSfxPlayer::PlayCountdownTick5,func,"this=edi left=stack ret 4",matched,src/audio/timerticks.cpp,
0x001419A0,CSfxPlayer::PlayCountdownTick10,func,"this=edi left=stack ret 4",matched,src/audio/timerticks.cpp,
0x0013E640,CEngineDecel::Update,func,"this=eax racer=ebx cfg=edi",guess,src/audio/enginedecel.cpp,NONMATCHING
0x0013E7B0,CEngineDecel::Start,func,"racer=ecx cfg=eax this,level=stack ret 8",matched,src/audio/enginedecel.cpp,
0x0013E910,CEngineDecel::UpdateVoice,func,"this=esi racer=eax",matched,src/audio/enginedecel.cpp,
0x00152290,CLayeredLoop::Update,func,"this=ecx up=al",guess,src/audio/layeredloop.cpp,NONMATCHING
0x00152330,CLayeredLoop::Start,func,"this=ebx sound=edx layer=stack ret 4",guess,src/audio/layeredloop.cpp,NONMATCHING
0x00152400,CLayeredLoop::UpdateLayer,func,"this=esi layer=edx",guess,src/audio/layeredloop.cpp,NONMATCHING
0x00155720,CMusicStream::Init,func,"this=eax",matched,src/audio/musicstream.cpp,
0x00155900,CMusicStream::Update,func,thiscall,guess,src/audio/musicstream.cpp,"NONMATCHING; recursive"
0x00155BB0,CMusicStream::Resume,func,"this=eax",matched,src/audio/musicstream.cpp,
0x00155C00,CMusicStream::Stop,func,"this=esi",matched,src/audio/musicstream.cpp,
0x00155CA0,CMusicStream::PacketDone,func,stdcall,matched,src/audio/musicstream.cpp,stream packet callback
0x00155CB0,CSoundtrackInfo::Load,func,"this=eax index=stack ret 4",matched,src/audio/musicstream.cpp,
0x00155D20,CMusicStream::Play,func,"id=eax this=ecx ret 8",matched,src/audio/musicstream.cpp,
0x00155D60,CMusicStream::OpenSong,func,"this=esi song=eax",matched,src/audio/musicstream.cpp,
0x00155DB0,CMusicStream::CreateDecoder,func,"this=esi",matched,src/audio/musicstream.cpp,
0x00155E10,CMusicStream::SetMixLevels,func,"this=esi ret 0x10",matched,src/audio/musicstream.cpp,
0x00155F70,CMusicStream::SetVolume,func,"this,gain=stack ret 4",guess,src/audio/musicstream.cpp,"harness artifact only"
0x001356A0,CSoundMgr::StopAll,func,"this=esi",matched,src/audio/soundmgrpause.cpp,header inline copy
0x001356E0,CSoundMgr::Slot0,func,thiscall,matched,src/audio/soundmgrpause.cpp,"vtable 0x3AD174 slot 0: pause"
0x00135710,CSoundMgr::Slot1,func,thiscall,matched,src/audio/soundmgrpause.cpp,"slot 1: resume"
0x00135740,CSoundMgr::SetSfxVolume,func,"this=esi v=stack ret 4",guess,src/audio/soundmgrpause.cpp,"NONMATCHING; input/options.h calls it SetMusicVolume"
0x00135500,CSoundMgr::Shutdown,func,"this=eax ret=al",matched,src/audio/soundmgrshutdown.cpp,
0x00151EC0,CTrackAudio::AddCarAlarm,func,"this,car=stack ret 8",matched,src/audio/caralarms.cpp,CARALARMLP in replays
0x001520D0,CTrackAudio::UpdateCarAlarms,func,"this=esi",matched,src/audio/caralarms.cpp,
0x00135900,CVehicleAudioAI::Update,func,thiscall,guess,src/audio/vehicleaudioai.cpp,NONMATCHING
0x00135A40,CVehicleAudioAI::Stop,func,thiscall,matched,src/audio/vehicleaudioai.cpp,
0x00135AE0,CVehicleAudioAI::Pause,func,thiscall,matched,src/audio/vehicleaudioai.cpp,
0x00135C20,CVehicleAudioAI::StopIdle,func,"this=eax",matched,src/audio/vehicleaudioai.cpp,
0x00135C80,CVehicleAudioAI::StartIdle,func,"this=stack ret 4",matched,src/audio/vehicleaudioai.cpp,
0x00135DC0,CVehicleAudioAI::UpdateIdle,func,"this=esi racer=eax",guess,src/audio/vehicleaudioai.cpp,NONMATCHING
0x001CD180,CSoundParams::CSoundParams,func,"this=eax",likely,disasm,"18 out-of-line calls; inlined elsewhere"
0x001CCDD0,CVoice::IsPlaying,func,"this=eax ret=al",likely,disasm,
0x001CC3E0,CVoice::SetParams,func,"this=eax params=edi",likely,disasm,
0x001CD760,CSoundPlayer::StopAll,func,"this=stack ret 4",likely,disasm,
0x001CC0C0,CVoicePool::StopAll,func,"this=eax",likely,disasm,
0x001CE1F0,CSoundStreams::StopAll,func,"this=ebx",likely,disasm,
0x001C9DE0,CSoundBankList::Unload,func,"this=ebx bank=eax",likely,disasm,
0x001C9C80,CSoundBankList::Load,func,"stack4",likely,disasm,"(banks, name, flags, 0x2000)"
0x001CA5A0,CSoundMgr::IsIdle,func,"this=esi ret=al",guess,disasm,
0x001CA680,CSoundMgr::PauseVoices,func,thiscall,guess,disasm,
0x001CA710,CSoundMgr::ResumeVoices,func,thiscall,guess,disasm,
0x00153310,CMusicPlayer::Stop,func,"this=ebx",guess,disasm,
0x00153660,CMusicPlayer::NextSong,func,"this=eax ret=eax",likely,disasm,
0x0040F270,g_trackAudio,data,,likely,src/audio/caralarms.cpp,CTrackAudio
0x004115F0,g_musicStream,data,,likely,src/audio/musicstream.cpp,"g_musicPlayer+8"
0x0047A080,g_musicRandom,data,,guess,src/audio/musicstream.cpp,CRandom
0x0073C610,g_playerCar,data,,likely,src/audio/audio_007.cpp,"racerPool[0]+0x2440"
0x003EC424,g_sfxGainCScale,data,,guess,src/audio/soundmgrpause.cpp,0.3
```

## Split corrections

- `audio/soundmgrshutdown` starts at 0x1354E0 with 5 bytes that are not a function (padding after the
  out-of-line `Service` at 0x1354A0). The module is `Service` + `Shutdown`.
- `C_vt_003AD174` starts with the out-of-line copy of the header inline `CSoundMgr::StopAll`.
- `build/map/functions.csv` gives 0x155F70 a size of 0xFFE (it runs into audio/proximityaudio); the real
  function is 0x5E bytes.

## Merge items

- **`include/frontend/musicplayer.h`** (not owned): `CMusicPlayer` is `CSoundMgr+0x62D8` and owns
  `CMusicStream` at +8 (`include/audio/musicstream.h`). Move the class to `include/audio/` and make it
  a `CSoundMgr` member; then `MusicPlayerNextSong`/`MusicPlayerStop` (free-function placeholders in
  `musicstream.h`/`soundmgr.h`) become `NextSong`/`Stop` members and audio/musicplayer can start.
- **`include/input/options.h`** (not owned): declares 0x135740 as a `__stdcall` free function
  `SetMusicVolume` and the SFX gains (0x411C08/0x411C10, 0x3EC928/0x3EC92C, 0x4115E8, 0x4116B4,
  0x411B4C...) as separate globals. They are `CSoundMgr` members (`SetSfxVolume`,
  `m_sfxGain*`) or fields of `g_sfx`/`g_musicPlayer`. soundmgr.cpp's 0x135350 is the same code as
  input/options's `ApplySound` view.
- **`include/game/racers.h`** (not owned): `CRacer` +0x40 sound position (`CVec3f`), +0x18FA
  "mute audio" bool, +0x1920 kind, +0x2440 car pointer (`g_playerCar` 0x73C610 is racer 0's).
  Current workarounds: `CRacerSoundPos` (enginedecel.h), `CRacerAudioView` (vehicleaudioai.cpp),
  `TickMuted` (timerticks.cpp).
- **`include/vehicle/carentity.h`** (not owned): +0xB0 velocity (`CVec4`, sound3d.h's `CSlotCar`),
  +0x198 moving flag, wheel contact bools at +0x8D3/+0x993/+0xA53/+0xB13 (stride 0xC0).
- **`include/core/maths.h`** (not owned): `ClampF` (SSE asm min/max) is now in
  `include/audio/audiomath.h` and in `src/race/replaycamerastate.cpp`; it belongs next to MinF/MaxF.
- **`include/core/loadqueue.h` vs `include/cg1/filedevice.h`**: two different `CFileDevice` classes
  (the compiler refuses both in one TU). `musicstream.h` redeclares `g_fileDevice` with the cg1 one.
- **`audio/sound3d.h`**: `CSound3D` = `CVoice`, `CSound3DParams` = `CSoundParams`; unify once
  audio/enginevoicemove is switched over (its harness also needs the escaping `SetParams` stand-in).
- **`audio_005`/`audio_009`/`audio/proximityaudio`/`audio/enginevoicemove` harnesses** (not mine): switch to
  `harness/audio/soundcore.standins.h` (rule 1). The `CSoundParams` constructor was rewritten in
  field order and `m_28` renamed `m_pan`; those TUs still compile and stay 0/1.
- `CSfxPlayer::m_channelA/B` should become `void *m_bankA/m_bankB` (Play's first parameter too);
  kept as `int` so audio_008/010/012 and the front-end stand-ins compile unchanged.
- `CSoundMgr::Service` now computes `float volume = m_sfxVolume * (1/255)` as its own statement
  (rule 8); `audio/soundmgrservice` is unchanged at 2 diff lines.

## Friction

- `harness.py --show` prints each diff *before* its `0x...: differs` line, so the block after a
  label belongs to the next function. A per-function filter (`build/agent_w3d/fn.py out.txt
  <symbol> [x]`) was essential.
- `variants.py` can't vary headers: inline helpers in a header needed hand-run loops (and one ran
  over the 2-minute shell limit).
- `tools/progress.py audio` with the default job count reported 0/0 for some files at the start (the
  same files compiled fine alone); `--jobs 4` was stable.
- No base-40 decoder in `tools/` (wrote `build/agent_w3d/cgs.py`; worth promoting next to
  `xbedata.py`).
