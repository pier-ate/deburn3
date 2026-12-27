rwaA: RenderWare Audio package A, objects and waves
===================================================

RESULT
148 of the 158 open functions match, 10 stay NONMATCHING (each has a note in the source), none is unwritten.
Whole package: 226 of 236 functions in 19 files. Last full run (python tools/rwmatch.py audio): 67 files, 736 of 775 functions match, 77367 of
102906 bytes, with the parallel agents' unfinished files; no DIFF in audio/core. After it only rwaheap, rwafreelist and comments changed, checked
file by file (a second full run stopped on an object file that another agent's run had open; audio/core was through by then, unchanged).
No function that matched at the start was lost in my files.

COMPLETE FILES
  linked alone with rwlink.py --check, and the image's SHA-1 was the original's (all checked after the last change to them or a header):
    rwacore (13), rwafile (16), rwawaveformat (23), rwanullwave (6), rwaid (11), rwaendian (1),
    new since the first report: rwaclass (21), rwaobject (16), rwatype (11), rwainterface (10), rwawavedictread (16)
  all functions match in the game's order, but rwlink cannot check it before the CSV names the new file (see MAP, first item):
    rwawavedict (17)

THE COORDINATOR'S REQUESTS
- 0x764170 is _rwaMemoryAlignment now, declared in rwacore.h, defined in rwacore.c; stream/rwastreamparse.c uses it (its local extern is gone).
- 0x36DFA0 / 0x36DFB0 were in rwauuid.h already, as rwaUUIDTypeUInt8 / rwaUUIDTypeInt8. rwaB read them as reals 0..1 and -1..1; the table that
  registers them (0x3C1E48) says one byte each, with the ranges 0..255 (0x3C1DE4) and -128..127 (0x3C1DE0). stream/rwaifsound.c uses the names;
  its functions do take reals, which a comment there says.
- rwtrace.py: used for 0x1F6CA0 (solved by its rule 4), 0x1FAE90, 0x1FE590, 0x1FE900.

FILES WITH OPEN FUNCTIONS (match / all)
  rwalistenmgr 6/7, rwawave 12/13, rwalength 0/1, rwaheap 8/9, rwafreelist 6/7, rwalistener 13/15, rwaphyslistener 20/23

FUNCTIONS OF THIS ROUND
va       | size | status      | attempts                                | note
0x1F5B10 | 206  | MATCH       | about 800, rwperm 200 s                 | the second loop indexes its array
0x1F6050 | 593  | MATCH       | 2                                       | order of ObjectInitialize's parameters
0x1F6CA0 | 159  | MATCH       | about 200, rwperm 370 s                 | a name for read->dict
0x1F8970 | 208  | MATCH       | about 60, rwperm timed out              | the list through its structure's pointer
0x1FD5A0 | 121  | MATCH       | about 100, rwperm 300 s                 | the flags set in one place, by a second test
0x1FDE10 | 395  | MATCH       | about 350                               | the inlined function's last parameter is the call
0x1F73C0 | 92   | NONMATCHING | rwa1, rwperm 90 s, 20 sets of flags     | 4 rows, scheduling
0x1F7440 | 92   | NONMATCHING | 270, rwperm 90 s, 20 sets of flags      | 12 rows; rwperm 8 with a second name for listener without a reason, not applied
0x1F7840 | 368  | NONMATCHING | about 100, 20 sets of flags             | 16 rows, scheduling of one structure copy; 14 with a pointer
0x1F7AF0 | 194  | NONMATCHING | rwperm 90 s, 20 sets of flags           | 6 rows; rwperm 3, with a meaningless second pointer and a goto: refused
0x1F80B0 | 92   | NONMATCHING | rwperm 90 s, 20 sets of flags           | 4 rows, twin of 0x1F73C0
0x1F8130 | 92   | NONMATCHING | 70, rwperm 90 s, 20 sets of flags       | 12 rows; 10 with the product written out, rwperm 8, not applied
0x1FAE90 | 259  | NONMATCHING | about 350, rwperm twice                 | 7 rows; in the game size has a register of its own at the call of write
0x1FE590 | 139  | NONMATCHING | about 450, rwperm 220 s                 | 56 rows; 28 with rwtrace --keys place-100: only the rank of place is too high
0x1FE900 | 291  | NONMATCHING | about 700                               | 51 rows (101 before), 282 bytes, with two inlined functions that are a guess
0x1FFE00 | 127  | NONMATCHING | about 300, rwperm 150 s, 20 sets        | 10 rows; z is copied as an integer in the game
Everything else in the files above is MATCH. The largest: 0x1F7BC0 _rwaPhysListenerHear (928), which was not written before.
Next steps I would take: 0x1FE590 with rwtrace --shares place (what raises its rank), then 0x1FAE90 (what gives size a value of its own).

WHAT TO KNOW FIRST: FLAGS OF COPIES
rwmatch.py chooses audio's flags by the path, so rwvary.py and rwperm.py compile a copy under build/ with /arch:SSE. Searches on audio's float
functions were worthless because of that (also mine, for most of this batch). A line "// RWMATCH-FLAGS: /O2 /Ob1 /G6" in the source fixes it;
rwalistener, rwalistenmgr, rwaphyslistener and rwalength have it now.
Better: let rwperm.py and rwvary.py write the flags of the original path into the copy (tools are not mine).

RULES (also in docs/research/renderware-matching.md, "Rules from the objects and waves (rwaA)")
- the flags above
- where failure blocks stand: return at the end, else { return NULL; }, goto, break and test again
- parameters reused in place of locals; parameters of a static step function copied to typed locals (0x1FCA50 97 to 31 rows)
- one named pointer more or less turns eax/ecx/edx round (0x1F70C0, 0x1FCD40)
- a file's variables as one structure (0x1FCA50)
- two values in one stack slot can be one variable (0x1F7BC0: 17 rows to 0)
- a function that CL puts at the end of the object can show a file border (0x1F6720)
- forms for characters, byte swaps, x87 dot products, clamping with ?:
- NEW: an else block behind the function's end: the same condition tested twice (0x1FD5A0)
- NEW: a parameter in a register where the game has it on the stack: index the array in the loop instead of counting a pointer (0x1F5B10)
- NEW: which argument is computed first shows the order of an inlined or static function's parameters (0x1F6050, 0x1FDE10)
- NEW: a loop over a list inside a structure goes through the structure's pointer (0x1F8970)
- NEW: a form that did not compile was not tried: read one 9999 row; `{{&uuid` in a table is taken for a mark by rwvary.py
- NEW: 20 sets of compiler flags do not explain the rows that are only scheduling

MAP
Files (config/renderware_audio_functions.csv), needed before rwawavedict.c can be linked:
  the 16 functions 0x1F6890, 0x1F68D0, 0x1F68F0, 0x1F6930, 0x1F6A20, 0x1F6A80, 0x1F6AA0, 0x1F6AD0, 0x1F6AF0, 0x1F6B20, 0x1F6C40, 0x1F6CA0,
  0x1F6D40, 0x1F6E40, 0x1F6EB0, 0x1F70C0 -> audio/core/rwawavedictread.c
  evidence: with one file CL emits 0x1F6720 last because it calls 0x1F6E40; no .bss variable of the file is used from 0x1F6890 on.
  The border is still a guess. data.csv: .data 0x3C1150 and .rdata 0x36DB58-0x36DB98 go with it (0x36DB58, 0x36DB68 could be either file's).
Names (address,name,file,evidence); evidence is the function's code unless said:
  0x1F56A0 / 0x1F56B0, set the "file is ready" / "cancel" callback, rwacore.c
  0x1F6470,_rwaWaveDictGetByIndex  0x1F64A0,_rwaWaveDictGetCount  0x1F64C0,RwaWaveDictSetID  0x1F64F0,RwaWaveDictForAllWaves
  0x1F6550,_rwaWaveClassIsUsed  0x1F65F0,_rwaWaveDictGetCurrent  0x1F6660,_rwaWaveDictFreeReadBuffer      (rwawavedict.c)
  0x1F6890,RwaWaveDictReadInitialize (not Finish)  0x1F68F0,WaveInstanceCallBack  0x1F6930,_rwaWaveDictHeaderSwapEndian  (rwawavedictread.c)
  0x1F7800,RwaListenerSetSelection  0x1F7810,RwaListenerSetCurrent (rwalistenmgr.c)  0x1F7BC0,_rwaPhysListenerHear (rwaphyslistener.c)
  0x1F9D80 formats equal  0x1FA010 range to format  0x1FA070 range fits  0x1FA0D0 set formats  0x1FA110 stream size
  0x1FA130,RwaWaveClassSupportsFormat  (rwawaveformat.c)
  0x1FABB0 isBusy  0x1FACB0 / 0x1FACE0 set / get wave flag 0x80  0x1FAE90,RwaWaveConvert  (rwawave.c)
  0x1FC760 write  0x1FC790,NullWaveRead  (rwanullwave.c)
  0x1FC9A0,_rwaFileSeek  0x1FC9F0,_rwaFileGetPosition  0x1FCA00 / 0x1FCD90,_rwaFileModuleClose / Open  0x1FCA50,FileStep
  0x1FCD40,_rwaFileRequestPoll  0x1FCE00 start  0x1FCEB0,_rwaFileJobCancel  0x1FCFA0,_rwaFileRequestCancel  0x1FCFB0,_rwaFileRead
  0x1FCFE0 step of find chunk  0x1FD0E0 callback  0x1FD130,_rwaFileOpen  0x1FD1D0,_rwaFileClose  0x1FD230,_rwaFileFindChunk
  0x1FD280,_rwaFileReadChunkHeader  (rwafile.c)
  0x1FD9A0 / 0x1FD9E0 public, not static (all arguments on the stack)  0x1FDCF0 create pointer  0x1FDDA0 create derived  (rwatype.c)
  0x204630 semaphore create, 0x204650 try to wait (rwaplatform's side)
  Library names that are wrong in the tables: 0x1D1608 is WaitForSingleObject (listed as an ASN1BERDecOpenType), 0x1D19FD is CloseHandle.
All names are guesses from the code, except where a string says it.

HEADER WISHES
- rwawavesource.h (rwaB): drop its own declarations of 0x1F5870, 0x1FA070, 0x1FA7D0, 0x1FAE90, include rwacore.h / rwawave.h.
- 0x1FD300, 0x1FD2C0, 0x1FD710 (_rwaInterfaceOpenAll, ModuleOpen, ModuleClose) belong in rwaobject.h (mine); rwacore.c and rwaE's rwaplatform.c declare
  them locally with different types. Not done, because the other file is not mine.
- 0x204630 and 0x204650 need a header; rwafile.c declares them locally.
- the stream files should use RwaFileRequest from the new rwafile.h.
- _rwaFileJobCancel (0x1FCEB0) is in no header.
- acosf (0x175A00) is declared locally in rwaphyslistener.c: <math.h> has it for C++ only.

ERRORS OF THE ORIGINAL (kept as they are)
- 0x3C10C0: the module table has the closers of wave dictionary and wave exchanged.
- 0x1F6720: the waves of the last dictionary are destroyed twice.      - 0x1F6C40: the flags are cleared after they were set, the memory is never freed.
- 0x1F6EB0: the result of the UUID comparison is not used.              - 0x1F79B0: a NULL nearest listener is used.
- 0x1FDA50: withDerived FALSE loops for ever.                            - 0x1FCA50: a failed read is overwritten with the full size.
- 0x1FD130: a failed fopen only formats a message.                       - 0x1FE420: the two tests for letters differ.

NOT CHECKED / GUESSES
- structures in rwawave.h, rwafile.h and RwaSoundHeard: member names from use only.
- src/renderware/audio/xbox/rwadevice.c line 340 opens a file with "rb" (not mine); the string at 0x36DB98 is "rbs". Worth one look with --data.
- 0x1F8B10 calls a static helper through a pointer variable so that it is not expanded: matches, but the source probably had another reason.

FILES
new:     src/renderware/audio/core/{rwaclass,rwatype,rwacore,rwalistenmgr,rwawaveformat,rwawave,rwawavedict,rwawavedictread,rwanullwave,rwafile,rwalength}.c,
         include/renderware/audio/rwafile.h
changed: src/renderware/audio/core/{rwaheap,rwaid,rwaendian,rwalistener,rwaphyslistener,rwafreelist,rwainterface,rwaobject}.c,
         include/renderware/audio/{rwacore,rwaobject,rwawave,rwalistener,rwauuid}.h, docs/research/renderware-matching.md (one section),
         at your request also stream/rwaifsound.c and stream/rwastreamparse.c (names and includes only)
No symbols.csv rows proposed; the names above are guesses. Nothing committed.
