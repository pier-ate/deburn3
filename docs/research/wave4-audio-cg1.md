# Wave 4: audio and cg1 (`W4E_audio_cg1`)

Partial pass. Harness runs use `/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL`. A harness MATCH is per-function
evidence only. Scratch files: `build/agent_w4s_audio-cg1/`.

## Results

| va | size | status | attempts | note |
|---|---|---|---|---|
| 0x13E4F0 | 181 | MATCH | 5 | `CEngineLayers::Stop`; the 3-dword zeroing is `memset` |
| 0x13E5B0 | 137 | MATCH | 2 | `CEngineDecel::Init(name=EAX, this=EDI)` |
| 0x137E20 | 299 | MATCH | 1 | drift loop; static, racer first (EAX), sound object second (EBX) |
| 0x136120 | 51 | MATCH | 2 | `CVehicleAudio::Update` |
| 0x136460 | 423 | MATCH | 3 | `Release`; counter decrement written through a local |
| 0x136210 | 586 | MATCH | 5 | `Load(CgsID)`; ValueDB registration, real valuedb as callee |
| 0x136F80 | 544 | MATCH | 3 | `InitCommon`; needs the declared convention (pinned) |
| 0x14A6A0 | 8 | MATCH | 1 | `CSoundMgr::DisableEffects` |
| 0x14A6B0 | 91 | MATCH | 1 | `CTrackAudio::Jitter` (x87 random factor) |
| 0x150620 | 68 | MATCH | 1 | `CTrackAudio::StopVoice864` |
| 0x13DBC0 | 221 | NONMATCHING | 8 | voice-record flags or-ed through `[eax+0x37]` after `add eax, base` |
| 0x137D90 | 142 | NONMATCHING | 3 | game loads the voice per arm; racer is copied EAX->ESI |
| 0x136160 | 172 | NONMATCHING | 3 | vtable load scheduled before the two stores |
| 0x136C50 | 321 | NONMATCHING | 4 | voice/zero register allocation in the tail |
| 0x135F40 | 475 | NONMATCHING | 5 | release loop registers, sound-set search 3 bytes shorter |
| 0x1371A0 | 334 | NONMATCHING | 5 | one `lea` vs `add` |
| 0x136DA0, 0x1372F0, 0x137460, 0x137600, 0x137950, 0x137AF0, 0x13B270, 0x13DCA0 | | not attempted | | float/SIMD heavy; 0x1372F0 and 0x137460 are control-flow only and worth doing next |
| 0x136610, 0x13DE10, 0x13B480 (with 0x13DAA0), 0x137F50 | >=0x600 | deferred | | |
| audio/trackaudio (47 others), audio/musicplayer, soundmgr, audio/trafficaudio, C_vt_003AC6F8 (65), online_001, audioengine, math/spherequery/4/5/6, math/intersection, entitymgr | | not started | | |

Counts: 10 matched / 16 attempted.

## Split corrections

- **0x13DAA0 is not a function.** 0x13DA9E is `mov edx, 0x3AD7CC` (5 bytes), so 0x13DAA0 is mid-instruction.
  It is the tail of the ValueDB registration function 0x13B480, which spans 0x13B480-0x13DBB5 (10037 bytes).
- Candidate mid-instruction starts, not yet verified (`build/agent_w4s_audio-cg1/splitcheck.py`; jump-table data
  gaps also trigger it): 0x1490E0, 0x14A8F0, 0x14C930, 0x14EAC0, 0x1530D0, 0x154270, 0x1552E0, 0x1AB130,
  0x1AC470, 0x1B9790, 0x1BCDD0, 0x1BD0A0, 0x1BDBB0, 0x1BDD50, 0x1BEC20, 0x1BEC90.

## New matching rules

1. A zeroing run of 3 or more adjacent dwords is `memset(p, 0, n)`: it gives `xor ecx,ecx; mov edx,esi; stores` (0x13E4F0).
2. Re-read `g_valueDB->m_registry` in each registration call. A cached `CValueRegistry *r` is spilled and changes
   the frame (0x136210).
3. `g = g - 1` through a local (`int n = g - 1; ...; g = n;`) gives `mov eax,[g]; dec eax; ...; mov [g],eax`
   instead of `dec [g]` (0x136460).
4. A CgsID parameter is two stack dwords, passed by value. Do not rebuild it from two ints.
5. A trailing unused stack parameter is dropped under LTCG (`ret` shrinks) unless the function's address is taken.
   0x136F80 keeps `this`=ECX and `ret 0xC` in the game; pin it (`PIN_METHOD`) in the driver.
6. A one-element array search written with an `unsigned` index reproduces `cmp ecx,0xC8; jb`. A signed index
   gives a pointer compare with `jl`.
7. A `char` parameter is spilled and pushed as `mov eax,[mem]; push eax` (0x135F40's `Play(char kind,...)`).
8. A static inline helper used once can come out as a custom-convention function; `__forceinline` inlines it as the game does.
9. Static member with the racer first and the sound object second gives racer=EAX, object=ECX/EBX (0x137E20).

## Header changes (include/audio, mine)

`vehicleaudiomgr.h` is reworked:
- `CVehicleAudio` has full fields; `CEngineLayers` and `CVehicleAudioCfg` (0x38 bytes, table at 0x479EC8) are defined.
- `Init(CgsID, int)` returns bool, `Load(CgsID)`, `Play(char, CgsID, int)` returns bool, on all vehicle sounds.
- `CVehicleSoundSet` base now carries `m_bank` (+0x30) and `m_inUse` (+0x5D).

Also changed: `enginedecel.h` (`m_bank`, `Init`), `soundparams.h` (`CVoice::Stop`, `SetMixLevels`),
`trackaudio.h` (`Jitter`, `StopVoice864`, `m_voice864`).

Other files touched (harness only): `vehicleaudioai.drv.cpp` and `vehicleaudiomgr.drv.cpp` updated for the new
signatures (vehicleaudioai still 4/6, vehicleaudiomgr still 2/3). New harness files:
`vehicleaudio.drv.cpp`, `.valuedb.cpp`, `.decel.cpp`, `trackaudio.drv.cpp`. `soundcore.standins.h` gained a
`SOUNDCORE_OWN_DISABLEFX` guard.

## Merge items

- Another agent also edits `include/audio/soundparams.h` (it added `CSoundBankList::Load`). Keep both edits.
- `RegisterIntValue` (hand-registered int) is duplicated in `ai/aituning.cpp`, `input/rumbletuning.cpp` and
  `vehicleaudio.cpp`; it belongs in `core/valuedb.h`.

## Proposed config/symbols.csv rows

0x00136120,CVehicleAudio::Update,func,"this=ecx racer stack ret 4",matched,src/audio/vehicleaudio.cpp,
0x00136210,CVehicleAudio::Load,func,"this=ecx CgsID stack ret 8",matched,src/audio/vehicleaudio.cpp,
0x00136460,CVehicleAudio::Release,func,"this=ecx",matched,src/audio/vehicleaudio.cpp,
0x00136F80,CVehicleAudio::InitCommon,func,"this=ecx declared convention ret 0xC",matched,src/audio/vehicleaudio.cpp,
0x00137E20,CVehicleAudio::UpdateVoiceD,func,"racer=eax va=ebx",matched,src/audio/vehicleaudio.cpp,
0x0013E4F0,CEngineLayers::Stop,func,"this stack ret 4",matched,src/audio/vehicleaudio.cpp,
0x0013E5B0,CEngineDecel::Init,func,"name=eax this=edi",matched,src/audio/vehicleaudio.cpp,
0x0014A6B0,CTrackAudio::Jitter,func,"this=eax amount stack ret 4 st0",matched,src/audio/trackaudio.cpp,
0x00150620,CTrackAudio::StopVoice864,func,"this=edi",matched,src/audio/trackaudio.cpp,
0x00479EC8,g_vehicleCfgs,data,,likely,src/audio/vehicleaudio.cpp,"6 x 0x38 tuning blocks"
