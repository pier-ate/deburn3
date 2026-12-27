rwa1: RenderWare Audio, groundwork (0x1F5670-0x20F9AE, 0x24D5E0-0x24DAD2)

STATE: map done (774 functions, 102,897 bytes, 66 files). 22 files begun, 14 complete; 147 of 160 written functions match (10,177 of 12,379
bytes), 13 marked NONMATCHING. One mapped function of a begun file is not written: 0x1F7BC0 (928 bytes, rwaphyslistener.c).
627 functions / 92,720 bytes are open. A match is evidence for one function only.

1. PACKAGES (functions / bytes open; build/agent_rwa1/packages.py prints this again)

A Objects and waves: 158 / 19,385, 18 files. Headers: owns rwaobject.h rwabase.h rwalistener.h rwawave.h rwauuid.h.
  core/: rwaclass 21/2696, rwatype 11/1714, rwacore 13/751, rwalistenmgr 7/739, rwawaveformat 23/2880, rwawave 13/1689, rwawavedict 33/3173,
  rwanullwave 6/262, rwafile 16/2224, rwalength 1/127; the open rest of rwaphyslistener 4/1306, rwaobject 2/799, rwalistener 2/184,
  rwainterface 1/121, rwaid 1/83, rwaheap 2/228, rwafreelist 1/291, rwaendian 1/118.
  Hard: 0x1F7BC0 (928 bytes of x87), 0x1FE900. Start with rwaclass and rwatype: all others call them.
B Sounds and nodes: 165 / 17,227, 15 files with open functions. Owns rwasound.h rwanode.h; reads rwawave.h rwalistener.h.
  core/: rwasound 42/2402, rwaobjectref 10/857, rwasoundmgr 11/2259, rwaif3dvoice, rwaifvoice, rwaifdevice 2/82 each;
  stream/: rwawavequeue 35/3445, rwawavesource 16/2024, rwamixer 14/1917, rwastreamsource 19/2546, rwaringbuffer 5/403, rwastreamparse 1/882,
  rwaifsound, rwaifstreamsource, rwaifwavesource 2/82 each. The easiest package: many small functions, six interface files like rwaifnode.c.
C Streams: 111 / 19,335, 8 files. Owns rwastream.h (the least complete header).
  stream/: rwastream 36/2899, rwastreameng 42/7404, rwafilestream 19/8449, rwastreamhdr 3/180, rwastreambuf 1/11, rwastreaminit 3/111,
  rwaifstream 2/82; xbox/rwathread 5/199. Hard: 0x203910 (2,780 bytes), 0x201500 (1,625), 0x202700 (1,508).
D Converters and Xbox waves: 72 / 21,081, 5 files. Needs new headers for the codecs and the WMA source; XDK's own headers.
  convert/: rwaconvert 5/1956, rwacodecs 23/11893; xbox/: rwaxboxwave 14/1110, rwasoundheap 7/1020, rwawmasource 23/5102.
  Hard: rwacodecs almost entirely (sample loops), 0x205D80 (2,174). Split it if one agent is not enough.
E Xbox device and voice: 121 / 15,692, 6 files. Owns rwavoice.h; needs XDK <xtl.h>, <dsound.h>.
  xbox/: rwadevice 27/4930, rwavoice 87/10277, rwaplatform 1/120, rwaeffectparam 2/199, rwaifxboxdevice 2/82, rwaifxboxvoice 2/84.
  Hard: 0x20D130 (2,852), 0x20A540 (2,521), 0x20CA50 (1,534). Most of rwavoice.c is small attribute functions.
A, B and E can start at once. C and D depend on nothing that A or B still have to write, but on rwastream.h and the codec headers.

2. FILES WRITTEN
Complete (all functions of the map match): core/ rwaextn 1, rwaiflistener 2, rwaifphyslistener 2, rwalist 9, rwalowbit 1, rwamemory 8, rwamixdesc 4,
rwamixlev 5, rwamul64 1, rwanamed 7, rwatimer 4, rwavolume 1; stream/ rwaifnode 2, rwanode 22.
Open:
va       | size | status      | attempts | note
0x1F5B10 |  206 | NONMATCHING | ~600 forms | 12 rows; the game passes cls on the stack, ours in esi
0x1F6050 |  593 | NONMATCHING | with it  | 42 rows, probably only a consequence of 0x1F5B10
0x1F73C0 |   92 | NONMATCHING | many     | 4 rows, scheduling (cross product)
0x1F7440 |   92 | NONMATCHING | many     | 12 rows, the same
0x1F7AF0 |  194 | NONMATCHING | 2        | 6 rows, stores between x87 instructions
0x1F7BC0 |  928 | not-attempted | 0      |
0x1F80B0 |   92 | NONMATCHING | as 1F73C0 | 4 rows
0x1F8130 |   92 | NONMATCHING | as 1F73C0 | 12 rows
0x1FD5A0 |  121 | NONMATCHING | 2        | 5 rows, the else block stands behind the end
0x1FE420 |   83 | NONMATCHING | 3        | 16 rows, registers
0x1FE590 |  139 | NONMATCHING | few      | 58 rows, registers
0x1FE710 |   89 | NONMATCHING | 21       | 11 rows, exit of the loop
0x1FE900 |  291 | NONMATCHING | few      | 101 rows, registers and stack slots
0x1FFD80 |  118 | NONMATCHING | few      | 24 rows, how bytes are put together
rwperm.py (the source permuter) was not run on any of them.

3. ANSWERS
- No text in the XBE names source files or a version. Plain C, cdecl; no vtables, no thiscall.
- Flags /O2 /Ob1 /G6, no /arch:SSE; rwaheap.c and rwafreelist.c /O2 /G6. Proved on the begun files, not on convert/ and xbox/ (nothing written there).
- All file and function names are guesses; the csv says so per row.

4. HEADERS (include/renderware/audio/)
Used by matching code: rwabase.h rwamix.h rwaobject.h rwauuid.h rwalistener.h rwanode.h.
Written from reading only, NOT yet used by a matching file: rwawave.h rwasound.h rwastream.h rwavoice.h. Sizes and some offsets are checked by a scratch
compile (build/agent_rwa1/v/sizes.c); meanings are not. Expect corrections, most in rwastream.h and in the later half of RwaVoice / RwaDevice.
config/renderware_audio_fields.csv: 483 rows, structure offset -> readers, writers. It is a register trace: rows can be missing, and rows from
unrelated functions are mixed in (RwaSound has many below 0x28).

5. RULES: docs/research/renderware-matching.md, section "RenderWare Audio (rwa1)".

6. MAP AND NAME CORRECTIONS (address,name,file,evidence)
Names in config/symbols.csv that do not fit the code (not edited):
0x1FB140,RwaSoundSetWave,core/rwasound.c,is RwSoundSetCallback in symbols.csv; stores the wave and takes its sample rate; voice slot 11
0x1FB1A0,RwaSoundSetOutput,core/rwasound.c,voice slot 14; that it is the mix levels is not proved
0x1FB100,RwaSoundPlay,core/rwasound.c,is RwSoundStop; second argument TRUE plays and FALSE stops
0x1FBAE0 0x1FBB40 0x1FBBB0,RwaObjectRefSet / SetValue / GetValue,core/rwaobjectref.c,are RwSoundSetVec / SetParam / GetParam; they work on any object reference
0x1F6720,wave dictionary destroy,core/rwawavedict.c,is RwListFree
0x1F5F30,RwaObjectDestroy,core/rwaobject.c,is RwAudioFree
0x1FEDC0,RwaFree,core/rwamemory.c,is OnlineFree
port/rw/audio/rwa3d.cpp: its comment "+0x60 distanceFactor" is wrong, +0x58..0x60 is the right vector; distance factor +0x6C.

7. TOOLS CHANGED
- tools/rwmatch.py: audio ranges, both function csvs through table(), AUDIO_FLAGS, sweep row.
- tools/rwlink.py, ONE WORD in rwl's file (about line 201): rwmatch.RANGES -> rwmatch.GRAPHICS, so that the audio ranges do not enter its view.
  For rwl: lines 98 and 331 still read only renderware_functions.csv; use rwmatch.table() when audio is to be linked.
- After the changes: test_rwmatch.py OK (13 tests); graphics 729 of 760 over all 89 files, rwlink --list 71 of 89 files complete (that count includes audio
  files, whose real completeness it cannot judge yet, see above). test_rwlink.py was not run by me.

8. NOT CHECKED
- Borders between files where a run of functions has no variable of its own.
- 0x1FBBF0 RwaObjectRefGetReal: the same as GetValue without the NULL check; "Real" is a guess, two callers (0x1FBFC0, 0x1FC501) not read.
- Which device parameter is the 2D and which the 3D headroom; which effect index is I3DL2 (both from the port).
- Length of RwaDeviceParams beyond 0x3C. Number and types of RwaWaveClass.allocBlock's arguments.
- Factor names of RwaPhysListener rest on the alphabetical order of DSOUND's functions, not on symbols.
- config/renderware_audio_*.csv come from build/agent_rwa1/mkmap.py, names.py and fieldcsv.py, which are untracked. Keep them, or move them to tools/.

9. NEW FILES
config/renderware_audio_functions.csv, _data.csv, _fields.csv; include/renderware/audio/ (10 headers); src/renderware/audio/ (22 files).

10. SYMBOLS ROWS: none proposed; names are guesses and stay in the audio csv.
