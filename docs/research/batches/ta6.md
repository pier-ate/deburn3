# ta6: RenderWare, the last files without a record

30 files of `src/renderware`, `include/renderware` and `include/rw` read in full; all 30 are in `build/coord/reviews_ta6.json`, none held back.
**With them every file of these three folders has a record**: the other 138 had one, and no record of theirs was touched.

First reading: rwaconvert.c from line 420, rwaconvert.h, rwauuid.h, rwavoiceid.h, rwaxboxwave.h, include/rw/rwcore.h. The rest is the second one after rv16, rv17 or sc4.

Checks: `rwmatch.py` on 39 files of `src/renderware` (all changed ones and all users of the changed audio headers): every function matches. `commentcheck.py`: one row for this part, the local
`sound` -> `voice` in rwadevice.c. No line with a credit changed (`git diff`). No whole-tree run, no full link; `include/rw/rwcore.h`, which the game's code includes, has only new comments.

## Statements that were false

| File | Was | Is | Proof |
|---|---|---|---|
| rwastream.h, rwaringbuffer.c | A thread of the files reads the ring and writes the indices | No second thread in this game; the lock and `volatile` are the library's precaution | `_rwaFileStreamCallBack` comes only from `_rwaFileRequestPoll`, called in RwaBeginFrame and RwaEndFrame |
| rwastream.h | port/rw/audio/rwastream.cpp describes the file | xbox-platform.md does | No such file |
| rwastream.h | Status END: the segment has been read | It has been asked for | RwaFileStreamGetStatus 0x203610 |
| rwafile.h | Poll is TRUE when nothing goes on | Also when a read has just been finished, and the next may have begun | FileStep |
| rwaconvert.h | The sample rate converter leaves out what is in front of position | Only without a new rate or without a target | the two returns of 0x2051F0 |
| rwawmasource.c | A packet's position counts bytes of the file | Bytes of decoded samples; nobody reads it | WmaThreadRun, WmaSourceGetBuffer |
| include/rw/rwcore.h | The graphics library ends at 0x20F9AE | At 0x1F5670; the audio library follows | FUNCTION lines |
| include/rw/rwcore.h | A raster with a parent is a part of it | A whole raster is its own parent | baraster.c:141 |

## Mistakes of the original, not in original-bugs.md yet

| Address | What the code does | Player | Sure |
|---|---|---|---|
| 0x1FCFE0 FileFindChunkStep | To pass over a chunk it moves the file, but reads the next header from the request's own position, inside the chunk. A stream other than the first of a file cannot be found | Nothing: the game always takes the first | read in the code, disassembly looked at |
| 0x20EB60 WmaThreadRun | Counts the full packets as the empty ones (0x20EC78 to 0x20ECB4), so it decodes only when none is full or more than two are: often one buffer ahead instead of four | Nothing: the game opens no WMA file through RenderWare | read in the code, disassembly looked at |
| 0x2051F0 ConvertSampleRate | Sets the "last" sample after every sample written, so of several new samples between two old ones only the first is interpolated | Nothing seen: the game's waves have formats that the Xbox plays | read in the code |
| 0x207820 IMAEncode | Encodes a sample of 0 in a block's spare last place, which changes the step index of the next block | Nothing, as above | read in the code |
| 0x2043F0 RwaFileStreamOpen | With another file type than rws it returns FALSE and keeps its two semaphores | Nothing | read in the code |

Also still missing there, from sd4: 0x1FE420, 0x1FD480.

## Wishes

- include/rw/rwcore.h: the arrays as the driver has them (`include/renderware/rwxbox.h`): g_rwXbRenderState, Dirty and List [166], g_rwXbStageState [32][4], g_rwXbStageStateList [32][4]
  (declared as 168, 34 and 106; they only reach up to the next global). NumDirty is unsigned in the driver, signed here.
- rwawmasource.c: the local `empty` in WmaThreadRun -> `numFull`, if the comment is not enough.
- `rwaUUIDDeviceSet4`: its purpose is not known, the name stays.
