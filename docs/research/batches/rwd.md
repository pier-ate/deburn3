# rwd: second reader of rv17 (RenderWare Audio)

40 files read whole: 34 HOLDS, 3 FIXED, 3 OPEN. Evidence for the 37 in `build/coord/second_rwd.json`. Only comments changed; `tools/commentcheck.py` names no file of RenderWare Audio. No compile, no link.

| Verdict | Files (rv17's list) |
|---|---|
| FIXED | rwalistener.h, rwawave.h, xbox/rwaxboxwave.c |
| OPEN | xbox/rwavoice.c (one comment corrected all the same), stream/rwafilestream.c, stream/rwastreamparse.c |
| HOLDS | the other 34 |

Corrections:

| Where | Was wrong or missing | Proof |
|---|---|---|
| rwalistener.h:110 | "the sound's at vector" at 0x54 | rwasound.h:93: it is listenerRelativeVel |
| rwawave.h, `RwaWave.data` | read as an address | rwaxboxwave.c, AllocData and XboxWaveSetBlock: a RwaSoundBlock, before that an offset |
| rwawave.h, `pad19`; flag 0x80 | "written 0 with every initialisation"; no condition | rwawavequeue.c:523 writes 1; 0x20D678 is reached only with speakers 4 and encodedPan |
| rwaxboxwave.c:191 | "a failed read goes unnoticed" (also rv17's evidence) | filedevice.cpp, CDvdFile::DoRead: state 3; 0x1F6CBA and 0x1F70FB go on only with 1 |
| rwavoice.c:1700 | speakers "belong to VoicePan" | 0x20D9C3: not for a voice with an outputVoice |

OPEN needs: rwavoice.c `rwaUUIDVoiceSetOutput`/`GetOutput` -> `..MixLevels` (the voice also has a real outputVoice); rwafilestream.c and rwastreamparse.c `RwaSubstream.pad18` -> `pieceSize`, `RwaFileStreamEntry.pad08` -> `start`.

## Row 0x1FC130: rv17 is right

0x1FC136-0x1FC142: volume 0 jumps to the end with audibility 0. 0x1FC14F -> 0x1FC285: without a position 1.0 is loaded and the volume (0x1FC1EA) is left out. New text:

| 0x1FC130 | SoundUpdateAudibility | A sound without a position counts as full volume unless its volume is 0 | Its volume, as for a sound with a position | With more than 24 sounds, a quiet one can keep a voice from a louder one | read in the code |

## rv17's possible mistakes: six checked, ready rows

| Address | Function | What the code does | Probably meant | What a player would see | Sure |
|---|---|---|---|---|---|
| 0x1FBDF0 | _rwaSoundManagerTick | Cuts each frame's time to whole milliseconds and drops the rest (0x1FBE39) | The rest kept | Sounds that have no voice for a while run about 4% slow at 60 frames, so they come back a little early in the recording | read in the code |
| 0x203080, 0x203610 | RwaFileStreamSeek, RwaFileStreamGetStatus | At a repeat the count of buffers begins anew (0x20325F) while old ones still wait | Counted from the first buffer of the new round | Nothing: the game sets "repeat" only before a stream starts (0x150E06, 0x150EC5, 0x1CBA2B) | read in the code |
| 0x20B4B0 | VoiceResetBuffer | Looks for the reverb among the mix bins before they are filled (count 0), so a voice's first wave has none | Filled first | Nothing: only voices that DirectSound places need it, and the game's are panned by the library (0x1000000) or have no position | read in the code |
| 0x201E90 | _rwaStreamCommandResetVolumes | Sets all volumes to 1 when a file is ready, also those set meanwhile | Kept | Nothing: the game sets them only while a stream plays or is paused, every frame (0x1CBA60) | read in the code |
| 0x1CA820, 0x20B610 | CreateChannelVoice, VoiceEncodeLevels | The levels are in the order front, back, centre, extra send; the voice takes them as front, centre, subwoofer, back, so the send scales the right back speaker | One order | Not known, probably nothing: the same frame writes the levels over them (0x20D9C3) | read in the code |

CONFIRMED: 0x1FBDF0, with an effect; 0x203080, 0x20B4B0 and 0x201E90 without one. WRONG: 0x20E2B0 (the reader waits for ever, and the game shows "disc error"). 0x1CA820 WRONG in part: always six levels, never five (enginedsp.cpp:30-32), and the sixth is not 1.0; the crossed order is right.
Not checked in the disassembly, taken as not reached: 0x201B60/0x201CA0, 0x201500, 0x1F5F30, 0x1FC640, 0x20BD30, 0x1FBC90, 0x1FDBB0, 0x1FF7D0, 0x1FF2B0, 0x1F63B0, 0x1F94A0, 0x2023D0. 0x1F7270 is not reached: both listeners are added (0x135179, 0x13519A). New: 0x24D6B0 `_rwaSoundHeapCreate` rounds 58,140 units up to 58,144, so the last four lie behind the memory (only with a full heap). Row 0x1FD130/0x1FCA50: check "old sound again and again"; after a failed read 0x1FCD40 also waits for state 1.

## rv17's rename wishes

AGREE: `..StreamGetPitch`, `rwaUUIDDeviceSet4`, `SetMixLevels`/`GetMixLevels`, `RwaMixLevels *`, `rwaFILESTREAM*` in 0x208F20, `start`, `pieceSize`, one PhysListenerData, `rwacounter.c`. Better for `_rwaSoundGetAt`: `_rwaSoundGetListenerRelativeVel`; the listener's table shares it, as its neighbours do.
