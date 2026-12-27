rwl (Opus): matched RenderWare objects into the final link

RESULT IN SHORT
- finallink.py --own-rw: SHA-1 == the original with 84 files of src/renderware (104,236 bytes of code, 13,857 of data; Graphics and Audio).
  build/finallink_rwl/default.final.xbe, snapshot q37t. RenderWare's other 128,884 bytes of code were copied from the original in that link.
- python tools/rwlink.py (no whole-program link): 100 files, 135,187 bytes, SHA-1 == the original. A finished file joins by itself.
- The full link has NOT been repeated with the 16 files finished since, nor with the changes to rwlink.py marked (*) below.

1. tools/rwlink.py (tests: tools/test_rwlink.py [--link], 17, all pass)
   python tools/rwlink.py            all complete files together
   python tools/rwlink.py --check F  obstacles of one file, then the link with only this file in it
   python tools/rwlink.py --list     one line per file
   Command and table of obstacles for the writing agents: renderware-matching.md "Is my file ready for the link?"
   - Audio: both function maps through rwmatch.table().
   - Folded functions, also with a relocation (rw3b's obstacle): write `// EXTERN: 0x..` on the body or declaration. The references go to the function the
     game kept, in a copy of the object. bamemory.c goes in. An EXTERN body with other bytes than the game's is an obstacle now.
   - (*) 0x22F73 (rwaE's obstacle): checked. `push 0x3C3E00` is the size argument of XPhysicalAlloc in 0x22F60; the next calls pass 0x1A37000 and 0x20C00 in
     the same place, and C_vt_003AAE48.cpp (MATCH) says the same. relocs.py had no list of exceptions: new config/not_relocs.csv, read by relocs.py and
     rwlink.py. rwaifxboxdevice.c goes in. A fresh relocs.csv differs from the shared one by this row only, and the delinked relink with it has the
     original's SHA-1 (build/agent_rwl/delinktest.py).
   - (*) Two of RenderWare's 1,376 functions have no reference in the image (0x204670 rwathread.c, 0x1F3EC0 xblights.c); /OPT:REF dropped ours and the image
     differed. They are named for the link now.

2. finallink.py --own-rw (off by default; needs --own-data --blob-libs). Command: final-link.md "rwl". About 60 minutes with other work running.
   run 1  0x10 bytes: "return 1" (0x1E8760, now in our resmem.obj) was another copy than the game's. Repaired: FinalPart.choices() -> linkicf.CHOICES.
   run 2  45 files, 2 bytes of .text differ: ERROR IN GAME CODE below. rwlink.py now gives our function another name for the link and prints the pair.
   run 3  51 files, .text too long: a folded function with a relocation, see 1. Ended by my own time limit.
   run 4  failed in rwlink.py: a file without a public function (bameshop.c). Repaired.
   run 5  84 files: every name in place, 39 traps as in q37t, SHA-1 == the original.

3. imagestatus.py: DONE (q38x's report has its result; its files had not changed since 12:10). RenderWare: done 117,783, copied 128,884, todo 8 (before: done 0,
   copied 233,112). xbe_finalize.py's text likewise. placerun.py: the state of our RenderWare data goes by the game's address, because statics have no name
   in the map and were counted as the library's in front of them.

ERROR IN GAME CODE (not touched)
   src/render/graphicsmgr.cpp:334-335 has two names wrong: 0x1DD490 is called RwEngineOpen and 0x1DB150 RwEngineFunc_1DB150. RwEngineOpen is 0x1DB150
   (src/renderware/src/badevice.c); 0x1DD490 is _rwXbGetDefaultVideoMode (xbdevice.c, name made up there).
   config/symbols.csv, rows to change (address,name): 0x001DB150,RwEngineOpen   0x001DD490,_rwXbGetDefaultVideoMode
   config/renderware_functions.csv had _rwXbEnumAdapterMode for 0x1DD490, the source has _rwXbGetDefaultVideoMode.
   config/renderware_audio_functions.csv has _rwaThreadIsRunning for 0x204670, the source _rwaThreadInitialize; also _rwaThreadCreate / _rwaThreadStart 0x2046D0.

NAMES THAT DISAGREE BETWEEN AUDIO FILES (the files stay a copy until repaired; `python tools/rwlink.py` prints the current list)
   rwasound.c, rwaeffectparam.c: _RwaObjectRefSetUInt32 (0x1FBB40) is RwaObjectRefSetReal in rwaobjectref.c

MERGE ITEMS
   - CLAUDE.md, Commands: python tools/rwlink.py [--check FILE | --list]; finallink.py --own-rw
   - build/map/relocs.csv in the main checkout: python tools/relocs.py --out .. when no other link runs. Not needed for rwlink.py.
   - tools/progressmap.py:423 says of RenderWare "extracted from the original; no plan to decompile it".
   - New: tools/rwlink.py, tools/test_rwlink.py, config/not_relocs.csv. Changed: tools/finallink.py, placerun.py, imagestatus.py, test_imagestatus.py,
     xbe_finalize.py, relocs.py, docs/research/renderware-matching.md, docs/research/final-link.md.

NOT CHECKED / OPEN
   - xbvtxfmt.c brings 0x1F30D0 (`return 4`), into which the game folded functions of its own. When it is complete it takes the same way as 0x1E8760;
     no full link has shown that yet.
   - bacamera.c has a function folded into the game's 0x20CD0. By the rule in 1 it should go in; not tried.
   - The order of the commons (`int x;` in a public scope) in .bss. They hold no bytes of the file.
   - The files' ranges are 118,093 bytes, imagestatus.py counts 117,783 as done; I explained 15 of the 310 (4 bytes at 0x36D6B8 a copy, 3 "library", 8 todo).

SCRATCH: build/agent_rwl/, build/finallink_rwlbg/, build/rwlink/check_*/
