Batch p302_audi report

va         | size  | status      | attempts | note
0x00137600 | 0x34a | MATCH       | 5        | VehicleAudioFunc137600 (src/audio/vehicleaudio.cpp); stand-in in harness/audio/vehicleaudio.drv.cpp removed
0x00146A70 | 0x358 | MATCH       | 2        | CAmbientSlot::InitTuning (src/audio/audio_014.cpp), new harness/audio/audio_014.registry.cpp
0x00150670 | 0x37d | NONMATCHING | 7        | CTrackAudio::Func_150670; see below
0x0014C4E0 | 0x394 | MATCH       | 1        | CTrackAudio::Func_14C4E0 (this=EBX)

Counts: 3 MATCH / 4 attempted / 4 assigned. progress.py: vehicleaudio 11->12, audio_014 23->24, audio_015 11->12; no regressions.

0x150670 NONMATCHING: the game builds the CSoundParams twice (Play path and SetParams path, ctor stores duplicated per path)
in one shared 0x50 frame and strength-reduces the racer loop on racer+0x2440 (ebx-0xb46 flag, ebx-0x2400 pos, [ebx] = info).
Ours: two locals -> 0x9c frame; one local -> ctor hoisted above branches (code 0x69 bytes shorter) and loop based on racer+0x40.
Tried: 2 locals, 1 local at loop top / before the voice test, car pointer before the flag test, Play/SetParams stand-ins
non-escaping (SOUNDCORE_PLAY_NOESCAPE / SOUNDCORE_SET_NOESCAPE guards added to harness/audio/soundcore.standins.h, default
unchanged; not used by any driver now). Tail (stop when no racer flagged) = StopVoice864 body expanded inline (hand-written),
the in-loop stop calls 0x150620 out of line. Everything else (quiet flag chain, ramp up/down, SetParams path) follows the asm.

New matching rules
- x87 float expressions with `double` literals (4.0, 3.333...): the game keeps float locals in st0 (no store), so write
  `float t = (level - 0.25f) * 4.0; a = t * 0.28f + 0.42f;` (float t). A `double t` makes every float literal a qword
  constant (`fmul qword`) instead of `fmul dword [0.28f]` (0x137600).
- `t * -0.25f + 0.5f` / `0.5f + t * -0.25f` fold to `fsubr 0.5` (0.5 - t*0.25); two statements `m = t * -0.25f; m += 0.5f;`
  keep `fld [-0.25]; fmul st(1); fadd [0.5]` (0x137600).
- An explicit `params.m_looped = false;` before `params.m_sound = ...` moves the CSoundParams ctor's byte store (0x5d) after the
  other byte stores like the game (dead-store of the ctor store, 0x137600).
- Registry registration chains: call `g_valueDB->m_registry.RegisterFloat(...)` each time (reloads g_valueDB per call, as the
  game); a cached `CValueRegistry *r` keeps it in EBP and mismatches (0x146A70).
- RegisterIntValue14 (hand-inlined Register + entry stores + Apply + IsFileEnabled==true ? Notify : free) matches 0x146A70 as in
  vehicleaudio.cpp's RegisterIntValue (same statement order type,var,count,min,max).

Split corrections
- none. 0x146DD0 (next function, CAmbientSlot::Reset) starts right after 0x146A70..0x146DC7 as expected.

Merge items for header owners (additions only)
- include/audio/audio014.h: CAmbientSlot::InitTuning() declaration (0x146A70, this=EAX).
- include/audio/trackaudio.h: CTrackAudio::Func_14C4E0() (this=EBX) declaration (added after Func_150670).
- harness/audio/soundcore.standins.h: added #ifndef SOUNDCORE_PLAY_NOESCAPE / SOUNDCORE_SET_NOESCAPE guards (behaviour unchanged by default).
- harness/audio/audio_015.callees.cpp: removed the Func_150670 stand-in (now defined in src/audio/audio_015.cpp).
- New externs declared locally in src/audio/audio_014.cpp (g_amb* at 0x3EC294..0x3EC2D0, g_ambTuningRegistered 0x4A1DCC) and
  src/audio/vehicleaudio.cpp (g_engineDuckTime 0x40E12C, also extern'd in audio_015.cpp/C_vt_003AD188.cpp): merge into headers.
- include/audio/ambientaudio.h:38 `kMenuSound` (0x40B7F4) is really g_soundMgr.m_banks (CSoundBankList), not a CgsID.

Proposed config/symbols.csv rows
0x00137600,VehicleAudioFunc137600,function,stdcall(racer=EAX; va stack),medium,p302_audi,tail of 0x137460; boost-level layered one-shots (BoostSml/BoostBig)
0x00146A70,CAmbientSlot::InitTuning,function,thiscall(this=EAX),medium,p302_audi,registers Sound/L Train squeak tuning values once
0x0014C4E0,CTrackAudio::Func_14C4E0,function,thiscall(this=EBX),medium,p302_audi,sets vehicle set index +0x8C1 from race id (us_/eu_/AS_ names)
0x00150670,CTrackAudio::Func_150670,function,thiscall(this stack; ret 4),medium,p302_audi,rumble/scrape loop voice of local racers
0x003EC294,g_ambMaxPitchGain,data,float,medium,p302_audi,ValueDB "Max pitch gain"
0x003EC298,g_ambMinPitchGain,data,float,medium,p302_audi,ValueDB "Min pitch gain"
0x003EC29C,g_ambPitchGainStep,data,float,medium,p302_audi,ValueDB "Pitch gain step"
0x003EC2A0,g_ambSqueakLength,data,int,medium,p302_audi,ValueDB "Length of squeak (frames)"
0x003EC2A4,g_ambSqueakGap,data,int,medium,p302_audi,ValueDB "Frames between squeaks"
0x003EC2A8,g_ambSqueakBaseVolume,data,float,medium,p302_audi,ValueDB "Squeak base volume"
0x003EC2AC,g_ambSqueakVolumeRange,data,float,medium,p302_audi,ValueDB "Squeak volume range"
0x003EC2B0,g_ambRailsVolume,data,float,medium,p302_audi,ValueDB "Rails volume"
0x003EC2B4,g_ambMaxDistance,data,float,medium,p302_audi,ValueDB "Max distance"
0x003EC2B8,g_ambMinDistance,data,float,medium,p302_audi,ValueDB "Min distance"
0x003EC2BC,g_ambSqueakLengthVar,data,int,medium,p302_audi,ValueDB "Squeak duration variation (frames)"
0x003EC2C0,g_ambSqueakGapVar,data,int,medium,p302_audi,ValueDB "Time between squeaks variation (frames)"
0x003EC2C4,g_ambSqueakBasePitch,data,float,medium,p302_audi,ValueDB "Squeak base pitch"
0x003EC2C8,g_ambSqueakPitchRange,data,float,medium,p302_audi,ValueDB "Squeak pitch range"
0x003EC2CC,g_ambGroup,data,const char *,medium,p302_audi,"Sound/L Train/"
0x003EC2D0,g_ambCfgPath,data,const char *,medium,p302_audi,"../export/ValueDB/Sound/LTrain.cfg"
0x004A1DCC,g_ambTuningRegistered,data,bool,medium,p302_audi,set after InitTuning registered the values

Context pack errors / gaps
- 0x137600: pack's CBoostBar struct guess is wrong: eax+0x40/0x44/0x48 is the racer position and +0x11D4/+0x1920 are CRacerStart fields (already in vehicleaudio.cpp); suggest preferring a struct already used by the sibling function in the TU.
- 0x40B7F4 listed as `kMenuSound` const CgsID; it is g_soundMgr.m_banks (the FindSound `this`).
- 0x146A70: pack named the first global "g_activeAmbientSlots+0x4?"; it is a bool "registered" flag at 0x4A1DCC. Callee Register/Apply/IsFileEnabled/Notify stand-ins were not listed for the audio_014 TU (none existed): I added harness/audio/audio_014.registry.cpp.
- 0x146A70 `this` is a CAmbientSlot (stride 0x130) from CAudioGame1A90::Init's 16-slot loop, not the 1A90 object.
- 0x137600 convention: header/driver declared (racer, va) __stdcall with a stand-in; fine, stand-in removed.
