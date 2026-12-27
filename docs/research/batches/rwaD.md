rwaD: RenderWare Audio package D, converters and Xbox waves (72 functions, 21,081 bytes)

60 of 72 functions match, 12 marked NONMATCHING, all 72 written. 11,785 of 21,067 bytes (sums of rwmatch's per-file totals).
NO FILE IS COMPLETE, so nothing of this package can go into the final link yet.

FILES
file                          match    bytes          rwlink.py --check
audio/convert/rwaconvert.c    19 / 28   6819 / 13849  not complete (9 functions; two PLACE rows for float constants, not analysed)
audio/xbox/rwasoundheap.c      6 / 7     615 / 1006   one obstacle left: 0x24D910
audio/xbox/rwaxboxwave.c      13 / 14    868 / 1110   one obstacle left: 0x20E010
audio/xbox/rwawmasource.c     22 / 23   3483 / 5102   one obstacle left: 0x20F030
Data of the four files: no "differs" row, no ORDER row. New headers: include/renderware/audio/rwaconvert.h, rwasoundheap.h.

OPEN. "variants" = template variants in the logs build/agent_rwaD/rb_*.txt unless said otherwise
va       | size | status      | attempts        | note
0x204720 |  676 | NONMATCHING | 168 variants    | one `add esi, found` too early
0x2051F0 |  872 | NONMATCHING | 864 variants    | 242 rows, 836 bytes; `sample = 0` behind the choice of type gives 195 (not taken over). Declaration order untried
0x205560 | 1013 | NONMATCHING | 279 variants    | 2 rows: [esi+edi] for [edi+esi]
0x205D80 | 2174 | NONMATCHING | written once    | 320 rows, 2,198 bytes. NOT WORKED ON
0x206600 |  460 | NONMATCHING | 64 variants     | 78 rows, 461 bytes. Declaration order untried
0x2068B0 | 1139 | NONMATCHING | written once    | 110 rows, 1,123 bytes. NOT WORKED ON
0x206D30 |  325 | NONMATCHING | 624 variants    | 85 rows, 317 bytes; best template vagenc2.c 65 rows, 325 bytes (not taken over)
0x206E80 |  207 | NONMATCHING | 1,552 variants  | 65 rows, 216 bytes; best template 47 rows (not taken over)
0x206F50 |  164 | NONMATCHING | 760 variants    | 22 rows, ecx and edx exchanged between two locals
0x20E010 |  242 | NONMATCHING | 2,300 variants, | 22 rows, 237 bytes, register of the wave. The permuter's best (5) reads an uninitialised
                                rwperm 1500 s     variable: not used
0x20F030 | 1619 | NONMATCHING | ~1,200 variants | 25 rows, same size, order of stores only. The count is from my notes, the log keeps only the last
                                rwperm 900 s      run of 192. The permuter went from 29 to 26 on the older form
0x24D910 |  391 | NONMATCHING | 1,300 variants, | 6 rows, 390 bytes, al for cl. The permuter's best (1) reads an uninitialised variable: not used
                                rwperm 1500 s
MATCH: the other 60, listed by `rwmatch.py <file>`. Last finds: 0x2067D0, 0x207820, 0x207A40.
rwperm's decomp-permuter half cannot read rwaconvert.c, so for that file only its own mutators ran.
Next: the order of the declarations in 0x205D80, 0x2068B0, 0x206600 and 0x2051F0. Templates: build/agent_rwaD/v/ (run with rb.sh there).

CHANGED IN ANOTHER PACKAGE'S FILES
include/renderware/audio/rwathread.h, src/renderware/audio/xbox/rwathread.c (rwaE): _rwaThreadInitialize (0x204670) returns RwaThread *.
  rwathread.c still 5 of 5; rwlink --check rwathread: SHA-1 of the image == the original.

MAP CORRECTIONS (address, name, file, evidence); names are guesses from what the code does
0x204720-0x207DE4, all functions, audio/convert/rwaconvert.c: one object. The codecs' tables (from 0x3C29C8) stand in .data in front of the
  table of converters (0x3C2B30), in .text the converter comes first. The names are those of the FUNCTION rows of the file.
0x36E3AC-0x36E5C7, 27 format ranges, audio/convert/rwaconvert.c: defined there
0x20E940, WmaSourceAttrSetLooped, audio/xbox/rwawmasource.c: symbols.csv has RwaOwnerSetFlagE8
0x20E970, WmaSourceAttrGetLooped, audio/xbox/rwawmasource.c: symbols.csv has RwaOwnerGetFlagE8
0x20E9B0, WmaSourceAttrGetHeader, audio/xbox/rwawmasource.c: symbols.csv has RwaOwnerGetSub34
0x20F950, (first function of the next file): rwawmasource.c ends in front of it
0x36EC58, UUID of the WMA source's class
0x41B740, _rwaThreadPriority, .bss: the file that defines it is not known; rwawmasource.c declares it extern
0x20E280, two equal functions folded: 0x20E370 loads the address twice. The second (XboxWaveFreeBlock) is now an extern with `// EXTERN:`. As a
  copy in rwaxboxwave.c it matched, but rwlink put the pair at the wrong place. Which object had it is not known.
No symbols.csv rows proposed: the coordinator generates the map from the FUNCTION rows.

HEADER WISHES
rwawave.h / rwawave.c (rwaA): take _rwaConvert* from rwaconvert.h. The third parameter of _rwaConvert is the position (not void *unknown), and it
  returns the bytes as RwUInt32. rwaWAVEFORMATFLAG1 = samples without a sign. RwaWave.pad48 = length (dataSize for PCM, dataSize * 7 / 2 for
  Xbox ADPCM).
rwanode.h (rwaB): RwaNodePins.pad0C / pad10 = list of the output formats and its count; the size parameter of _rwaBufferRingInitialize is
  probably RwUInt32 (rwawmasource.c casts the function); names for the state and request values.
rwastream.h (rwaC): RwaStreamSourceSeek stands locally in rwastreamsource.c and rwawmasource.c and belongs in one shared header.
Prototypes of _rwaXboxWave* and _rwaWmaSourceClass* stand locally in rwaplatform.c and others.

BUGS OF THE GAME, kept and noted in the source
WmaSourceConstruct: the description is converted with the author's length.
WmaSourceGetBuffer: the rest of the buffer that was there before is cleared, not that of the new one.
rwawmasource.c (above line 275): a position in bytes is taken for milliseconds.

RULES LEARNED: docs/research/renderware-matching.md, "Rules from the converters and Xbox waves (rwaD)". The most useful: the order of the
declarations decides the stack slots, so try it first.

FLAGS: /O2 /Ob1 /G6 for all four files. On 0x20F030, /G5 /GB /arch:SSE /Op /Gy /Ox change nothing, /G7 and /Oa are worse.
