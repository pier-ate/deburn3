# rwp2: plan for the exact RenderWare Audio in the PC version

Reading only (2026-12-29): nothing was built, run or changed. "Audible" is concluded from the code and from the flags in the disc's sound files, not from listening.
Paths: `core/`, `stream/`, `xbox/` = `src/renderware/audio/..`; `rwa*.cpp` = `port/rw/audio/..`; `AE` = `src/cg1/audio/audioengine.cpp`.

**Size.** Original: 67 C files, 775 functions, 19,246 lines (core 37 files, stream 19, xbox 10, convert 1). Replaced: `port/rw/audio` (2,241 lines), the audio stubs of
`port/audio/headless.cpp`, the `Rwa*` leaves of `port/xbeleaves/rwaprops.cpp`, `port/rw/os/xbox/osfile.cpp`. To write: a DirectSound buffer/device layer beside
`port/audio/dsstream.cpp` with a new kind of mixer voice (estimate 700 to 1,000 lines), about 3 small partial overrides, the name table, a voice log with its comparer.

## 1. What the original needs from the Xbox

| Need | Where | The port has |
|---|---|---|
| DirectSoundCreate, UseLightHRTF, Release, DoWork | xbox/rwadevice.c:428, :431, :524, :601 | nothing; DoWork may do nothing |
| DownloadEffectsImage, Set/Get/CommitEffectData, SetI3DL2Listener | :365, :194-237, :377, :578, :145 | `paudio::GpLoadImage`, `GpSetEffectData`, `GpSetI3DL2Listener` (gpfx.cpp:302-321); no "get", no returned image description (`src/app/discerror.cpp:198` reads `m_effectImageDesc`) |
| 3D listener (position, factors, CommitDeferredSettings) | :452-454, :506, :544-567 | not needed for sound: see "software 3D" below; keep the values only |
| GetSpeakerConfig, GetOutputLevels, EnableHeadphones | :290, :216, :590 | `XGetAudioFlags` = stereo (port/platform/xapi.cpp:185) |
| CreateSoundBuffer: PCM, FXIN, MIXIN | xbox/rwavoice.c:708, :1374 | `VoiceCreateFxIn` for FXIN; no buffers at all |
| SetBufferData (the device's **whole** wave memory), SetFormat, SetPlayRegion, SetLoopRegion, Set/GetCurrentPosition | :716, :738/:750, :773-775, :1706, :1726 | **missing**: `VoiceQueue` (mixer.cpp) copies finished PCM |
| SetOutputBuffer | :756 | missing; the port only imitates its effect (rwavoice.cpp:118) |
| SetMixBins, SetMixBinVolumes, SetHeadroom, SetVolume, SetFrequency | :442/:1558, :1424, :776/:1381, :1643, :1639 | as in dsstream.cpp `AssignBins`, `ApplyGain` |
| Play, StopEx, GetStatus, Release | :1707, :367/:1712, :349/:375/:1447, :269 | easy with the new voice |
| SetAllParameters, SetRolloffCurve, SetI3DL2Source | :1619, :311, :1753 | hardware-3D voices only; the game makes none |
| Semaphores, Sleep, CreateThread | xbox/rwathread.c:11-62; stream/rwastream.c, rwastreameng.c, rwafilestream.c, core/rwafile.c | Win32 as it is (web build: port/web/platform/win32.cpp:427) |
| WMA decoder and its thread | xbox/rwawmasource.c:689 only, for .wma streams | not needed: the game opens .rws. Link failing stubs; check the class still opens (xbox/rwaplatform.c:19) |
| Physical memory | none: one `RwaCalloc` of 0x7FC000 bytes (rwadevice.c:417) | ordinary memory |
| Files | `RwOsGetFileInterface()` (core/rwafile.c 0x1FD130, core/rwawavedictread.c, rwadevice.c:324) and two callbacks, core/rwacore.c:94-104 | the game's own file device is behind it (`InstallRwFileSystem`, `FileUpdate`, `FileCancel`: src/app/discerror.cpp:188-194), and port/platform is below that. Our setters keep the callbacks and nobody calls them (port/rw/os/xbox/osfile.cpp) |
| Clock | core/rwatimer.c: inline `rdtsc`, constant 733,333,333 Hz | wrong on a PC; override with the game's clock |

**The game's direct DirectSound use** (EA Trax, films, voice) is served by dsstream.cpp: streams with packets, volumes, headroom, bins, callbacks. The same layer can serve both: bins,
headroom, millibels and the GP are shared; buffers are a new half. Move `AssignBins`/`ApplyGain` into a shared helper.

**Software 3D: the largest simplification.** Every voice that the game creates has `rwaVOICEFLAGSOFTWARE3D` 0x1000000: the 24 shared voices (AE:2369), the channel voices 0x1400000
(AE:588), the engine filters 0x1420007 (src/audio/dspfilter.cpp:83). RenderWare itself then computes distance, pan and Doppler (rwavoice.c:1540-1615, `VoicePan` :449, core/rwaphyslistener.c:113-207)
and creates the buffers without CTRL3D (:699). HRTF, DirectSound's roll-off and Doppler are **not** involved, so no unknown hardware behaviour is left there. All waves on the
disc are 16-bit mono PCM (40 .awd, 67 .hwd, 67 .lwd read), so ADPCM and 8 bit are only needed for completeness.
What stays an imitation: the reverb's sound (gpfx.cpp:56, own algorithm), the engine filter's DSP code, the console's resampling filter and volume ramps.

## 2. Where port/rw/audio differs from the original

**(c) Our mistakes and simplifications a player can hear**
1. **Distance.** Ours: (min/d)^0.01, so nearly full volume, with a fade over the last fifth (rwa3d.cpp:116-124). Original: (range-d)/(d*0.01+range), nearly linear from min to max
   (rwaphyslistener.c:150-166), times the volume (rwavoice.c:1643). Halfway a sound is about 6 dB quieter there. Ours has rivals, traffic, impacts and scrapes too loud at middle distance.
2. **Level and direction.** Ours takes 6 dB off for an HRTF (rwasound.cpp:96, rwaudio.h `kHrtfGain`) that these voices do not have: near sounds with a position should be about 3 dB louder. Ours
   also makes sounds behind 20% quieter and blends the pan inside min distance (rwa3d.cpp:135-147): invented. Original: constant power by angle, the same behind (rwavoice.c:507-519).
3. **Who is panned.** Ours keeps every channel voice in the middle (rwavoice.cpp:159 reads 0x1000000 as "2D"). Original: the wave's flag 2 decides (rwavoice.c:690). In the files the
   player's engine layers are without position; `tur*`, `gea*`, `dum*` (turbo, gears, dump valve), the tracks' and crash sounds have one. Ours instead asks whether a position was given (rwa3d.cpp:64).
   To check first: a positional wave whose position the game never sets is silent or far away in the original, and plays in the middle here.
4. **Music and slow motion.** `RwStreamSetPitch` is taken as **volume** (rwastream.cpp:684); it is a factor for the sample rate (stream/rwastreameng.c:363-379). The game passes the
   slow-motion factor (AE:1290-1299) except for the crash stream (src/audio/trackaudio.cpp:2378): such music gets quieter here and should get lower and slower.
5. **Reverb.** Ours sends nothing in stereo (rwasound.cpp:88-97; pc-port.md:599-601 says nothing feeds it). In the original the default lists contain FX send 0, which the reverb reads, at 0 dB: 3D list
   rwadevice.c:49 through rwavoice.c:648, stereo list :32. The room is -50 dB in a race, -25 dB on surfaces with flag 0x200, probably tunnels (src/audio/audiogame.cpp:400-414): there an echo is missing.
6. **24 voices.** Ours plays all sounds. Original: 24 voices (AE:2373) go to the most audible, the rest go on silently (core/rwasoundmgr.c:141-377). Busy crashes will sound thinner, as on the console.
7. **Loop with a start offset.** Ours loops only from the offset to the end (rwasound.cpp:219), the original the whole wave (rwavoice.c:774, :1706).
8. **Mix paths.** Ours: loudest speaker level for left and right (rwavoice.cpp:165-190, rwastream.cpp:343). Original: a level per bin, channel by channel (rwavoice.c:1541-1557, :1681-1701). Affects
   music with separate front, rear, centre and LFE levels. A stream voice without a path is silent here and plays on the default bins there.
9. **Doppler.** Ours: 343.3 m/s, each speed limited to half of it (rwa3d.cpp:150-163). Original: 340 m/s, relative speed limited to 150 m/s (rwaphyslistener.c:113-145).
10. **Smaller.** Clearing "looped" ends a playing loop here (rwavoice.cpp:193, rwasound.cpp:98), the original reads the flag only at Play (:1707). Voices start in RwSoundPlay here
    (rwasound.cpp:255), there at the next frame call. The play position counts from Play without wrapping here (rwavoice.cpp:394). A new wave keeps the old frequency here (:303 against rwavoice.c:1625).
    Frequency limits are missing here (rwavoice.c:1634).

**(c) Not audible, but the game sees it:** opening and preparing streams is finished at once (rwastream.cpp:487, :351) instead of over several frames; states 7 and 8 never appear; the wave
dictionary is loaded in one poll (rwawave.cpp:163) instead of in 128 KB steps; +0x60 of a sound is always 0, so `RwSoundSetParam/SetVec/GetParam` calls (AE:1752-2291) have never run on the PC.
Wrong in our documents: "worker thread" (pc-port.md:504, rwastream.cpp:4), "computes no 3D in RenderWare" (pc-port.md:536, rwa3d.cpp:18), "DS3D voices with HRTF" (pc-port.md:577-582).

**(a) PC features to keep, as hooks in the new layer, not in RenderWare:** the dials: .rws streams = music (rwastream.cpp:243), wave "ident" = announcer (rwasound.cpp:216), the rest = game;
`B3_AUDIOLOG`, `B3_AUDIO3DLOG`, `B3_AUDIOPOOL`, `B3_AUDIO_FXIN`, `B3_AUDIO3D`. A buffer only knows its memory region: a table region -> wave (name, category), filled where a voice takes its
wave (override of `RwaVoiceSetWave`), gives the name and the dial. FX-in voices keep dial 1.0 as in mixer.cpp `MixVoice`.

**(b) Work-arounds:** state 4 for one frame because of the uninitialised layer count at voice+0x190 (rwastream.cpp:372) and the index guard (:666): the original's slow opening probably
makes both unnecessary; keep the guard as a log line until proven. Silent voices play on (mixer.cpp `MixVoice`): stays. FX-in on the speakers (rwavoice.cpp:118): the original does it by itself.

## 3. Threads, timing, tests

- **There is no worker thread.** All runs on the game's thread: `RwaBeginFrame` (core/rwacore.c:194) and `RwaEndFrame` (:203), with the stream engine in stream/rwastream.c:155 ->
  rwastreameng.c:1358 -> `DoCommand` :1298. API calls only leave a command under a semaphore. File data moves on in `_rwaFileRequestPoll` (rwafile.c:189). Only the WMA source would start a thread.
- Scripted runs need therefore: the mixer advanced per Swap (`B3_AUDIO_NULLSYNC`, mixer.cpp `SyncPoll`: exists), `B3_DVDSYNC`, and the virtual clock behind rwatimer.c. Our 10 ms reader
  thread and `PortRwaStreamPump` go. `SyncPoll` counts polls of `VoicePollDone` to get out of loading loops; the new `GetStatus` must count there too.
- `VoiceStop` waits **without limit** until the buffer has stopped (rwavoice.c:358-383): `StopEx` must take effect inside the call. `GetStatus` must say "playing" directly after Play.
- Streams write into a ring that is playing (stream/rwawavequeue.c:324, :638). If the PC draws no frame for longer than the ring lasts, one hears silence inserted (:595-629); our thread hid that. Measure at loading.
- Offered today: `B3_AUDIO=null` with `B3_AUDIO_WAV=<file>`, `B3_AUDIO_STATS=1` (RMS and peak per bin and per dial each second), `B3_GPLOG`. `tools/porttest.py` only tests the dials (:1517-1532); no scene compares sound.

**Proposed test, `porttest.py audio`.** `B3_AUDIO_VOICELOG=<file>`: under NULLSYNC the mixer writes per frame one line for every voice that started, stopped or changed: frame, voice kind, wave name, rate x pitch,
volume in millibels, bins with levels, play and loop region, cursor. Both versions pass through `paudio`, so one place serves both; the name comes from the wave table. The comparer pairs events by wave name and nearest
start frame (within 6 frames), then checks frequency (0.5%), summed level per speaker (0.5 dB), loop region, end frame. A table lists the expected differences 1-10 with the formula for each, so that everything
else is an error; e.g. level differences must equal old formula minus new formula at the logged distance. Two runs of the same version must give the same log. In addition RMS per 0.5 s of the WAVs.
Scenes: boot (title music), race, crash, x_crash. The old version's logs have to be made **before** the switch. No reference from xemu exists for sound; that the levels are the console's rests on the code.

## 4. Order of work (each step builds and runs)

1. Voice log and comparer on today's version; keep its logs and WAVs. Show that two runs agree.
2. Mixer: voice kind "region of live memory" with play region, loop region, cursor, output voice. The mixer reads it under its lock, so writes by the game are heard at the next block, as with DMA. Then
   `IDirectSound`/`IDirectSoundBuffer` and `port/include/dsound.h` types. Small self-test: play, loop with offset, stop, status, cursor, FX-in. Nothing uses it yet.
3. `portbuild.py`: compile `src/renderware/**/*.c` (today only `src/**/*.cpp`, :89, and `port/**/*.cpp`, :502). rwp1 needs the same: share it. Names: the game says `RwVoicePlay`, the source `RwaVoicePlay`;
   71 names, joined by address (`FUNCTION:` lines against config/symbols.csv) into generated `/alternatename` lines. Check structure sizes against the XBE's class tables.
4. Overrides: core/rwatimer.c (clock), stubs for the WMA functions. Compile and link all 67 files behind a build switch, run boot only.
5. Switch everything **together**: device, listener, waves, voices, sounds, streams. The objects are not mixable (one class registry, one wave memory). Keep the old seven files selectable until the end of step 6.
   Bind the code pointers of the class and attribute tables (portcode.py) and the audio traps; remove `rwaprops.cpp`'s copies.
6. Dials and debug hooks; go through the comparer's rows; loading and slow motion; frame times.
7. Delete `port/rw/audio`, the headless stubs, osfile.cpp; correct pc-port.md (360-763) and port/README.md. Full porttest, options, saves, `--noasm`, onlinetest (voice chat uses the effects image), web build.

Nothing in `src/` has to change as far as could be seen.

## 5. Risks

1. **The live-memory buffer layer** is new and everything hangs on it: status, stop and cursor rules decide whether sounds end, streams go on, or the game waits for ever.
2. **Game code that never ran here**: parameters set directly on real voices, streams that need several frames to open, loading loops that wait for stream states, all memory from the game's
   heap (8 MB more; not cleared), the uninitialised layer count. Expect hangs at loading before anything else.
3. **The sound changes on purpose** (list above) and nobody can compare it with the console by machine. The user should listen before the old files go; the limits are the reverb and the engine filter.
4. Smaller: stream gaps during long frames; high refresh rates (`RwaEndFrame` per game step or per picture? check port/render); the wave handle +0x4C is a heap block, not an address (xbox/rwaxboxwave.c:141).
