# rwp3: the PC version runs on the original RenderWare Audio source

**Now original, unchanged:** 65 of the 67 C files of `src/renderware/audio/`. Deleted: `port/rw/audio/`, `port/rw/os/`, `port/audio/headless.cpp`,
`port/xbeleaves/rwaprops.cpp`, RenderWare's five functions in `port/xbeleaves/misc.cpp`. src/ and include/ are untouched by this job. How it works: pc-port.md "RenderWare Audio from the original source".

**Overridden** (`port/src/`)
| File | What | Why |
|---|---|---|
| renderware/audio/xbox/rwavoice.c | `VoiceEndFrame`, original plus two calls | tells the mixer which volume dial a sound belongs to; feeds the voice log |
| renderware/audio/core/rwatimer.c | whole file | reads the processor's counter with assembly; now the game's clock at the console's 733 MHz |
| cg1/audio/audioengine.cpp | alignment of the local `SDspDesc` in `CSoundPlayer::Init` 0x1CD200 | it is 0x10 bytes, RenderWare writes 0x14 (headroom); on the PC that destroyed a neighbour and crashed at start |

**Your decision:** a fifth member `float headroom;` in that `SDspDesc` (src/cg1/audio/audioengine.cpp:2355) would replace the third override. Match not checked.
**Still ours:** `port/audio/dsbuffer.cpp` and `port/include/dsound.h` (the console's DirectSound, each rule with its address in the DSOUND section),
the mixer, `gpfx.cpp`, `dsstream.cpp`, `wma.cpp`, `port/rw/names.cpp`. The volume dials, mute and `B3_AUDIO=null` are kept.

**Mistakes and simplifications of ours that are gone**
- Distance: DirectSound's law with a fade over the last fifth; sounds behind were 20% quieter; now RenderWare's straight rolloff, 1 to 0 between min and max.
- Pan: a law of our own. Doppler: 343.3 instead of 340 and other limits. A 6 dB cut "for the HRTF", which this game never uses.
- Every sound played; the original gives 24 voices to the most audible. A voice took its loudest output's level instead of a level per output.
- A loop with a start offset repeated only the rest of the wave. Sound banks were read whole in one frame; streams had a thread of their own.
- Mix flags, effect attachment, listener settings and some queries did nothing. In stereo the 2D sounds never reached the reverb.

**Does it match the original?** (voice log `B3_AUDIO_VOICELOG`; build/rwp3/checklog.py and dist2.py compute the values again from the formulas)
- 410,000 rows of positioned sounds (race, world tour, a grand prix with three long races). Distance: 6 rows differ, with the original's 7-bit square root and
  rolloff factor 0.01. Volume: 322 differ, all where a sound stops. Doppler: 103 differ, mostly by 2-3 steps of 1/4096 octave. Pan, checked for the
  167,000 rows nearly level with the listener: 0 differ.
- 24 shared voices: exactly 24 buffers in the crash scene; in races I did not count them at one moment (voices get new buffers there).
  Slow motion: the pitch comes from the game's unchanged code; I did not recompute a row.
- **Two runs do not give the same log to the byte.** The frame numbers are shifted by up to 10 (the start of the game; it varied before too), and 12 of 102,000 lines
  differ besides; the three I looked at start a loop one sample apart. Probably the millisecond clock of the shared voices; not proven.

**Tests**
| Test | Before (rwp1) | Now |
|---|---|---|
| full, runs | 13 of 13 | 13 of 13 |
| full, against xemu | 0 FAIL, 3 KNOWN | 0 FAIL, 3 KNOWN; sum of differences 472.2 -> 472.1 |
| full, against our own old baseline | 16 FAIL | **56 FAIL**, see below |
| options / saves | 7 EXACT / 11 of 11 | the same |
| `--noasm` full | | every row as the normal build |
| onlinetest, one race | PASS | PASS |
| onlinetest `--races 3` | FAIL (script stuck after race 1, menu) | the same FAIL at the same script line |
| units | 6 of 7 | 6 of 7, the same one (`b3port.ini` migration) |
| timing p50 / p95 / p99, ms, same hour | 5.88 / 6.87 / 7.77 | 5.85 / 6.89 / 8.50 and 5.95 / 6.93 / 7.93 |
| three races of 80 s in a row; hangs anywhere | | PASS; none |

**The 40 new FAIL rows** come from longer loading: a sound bank is read in pieces of 64 KB, one per frame, as in the original (0x1F6CA0). The game starts 85 frames
later, so menus, whose scripts count frames, are photographed at another moment of their animation. Cars and traffic in the races of 8 scenes are equal at every
logged step. In `world_tour` other rivals drive: their generator steps once per frame and that scene does not pin it (`use fe_rng`). I did not check every
picture one by one. The baseline needs recording again, if you agree; I did not.

**Not tested, not done**
- Imitated, because it is not known: the reverb's sound, the engine filter's program, how the hardware resamples.
- Nobody has listened to it, and no run used a real sound device. All levels are from logs; the player's engine is as loud as before (within 1 dB).
- A stream's ring holds 64 KB (0.4 s of music). If the PC draws no frame for longer, one hears a gap, as on the console; our old thread hid that. Not measured.
- Not supported, with a message, never seen in the tests: 3D, submix and ADPCM buffers. Traps left: one, `CBuddyClient::GetMessageA`, as before.
- Web build: not tried. names.cpp has some 50 more `/alternatename` names that need forwarding functions there. Someone else changed src/ and include/ meanwhile. The tested exe is from 16:18; later changes are not in it.
- `porttest.py units` writes `deburn3.ini` beside its exe. My run with the main folder's `deburn3_online.exe` put one in build/port there, which would have
  overridden the user's settings in build/port/run; I deleted it (and the one here). The test should be changed.
