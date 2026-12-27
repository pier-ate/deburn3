rwn1: tidy-up after RenderWare's decompilation

RESULT
  tools/rwmatch.py --quiet    before: 134 files, 1376 of 1376; at the end: 134 files, 1376 of 1376, 222,962 bytes, 0 NONMATCHING
  tools/rwlink.py             134 files, 256,567 bytes of our own (256,406 before the four data finds below), 0 bytes differ, exit 0,
                              SHA-1 2b25b18c759f72386917b711291cf2fb79da5d5c == the original
  tools/rwnames.py            the four tables agree with the source, exit 0
  tools/symstarts.py          exit 0
  tests                       rwmatch rwlink rwbatch rwtrace rwphases rwnames symstarts regorder (also --build) schedorder (--build): all pass
  Not run: progress.py, ltcgfull.py, finallink.py. No game source was changed; three tools the game loop also uses were (see task 5).
  No function was attempted: this was no matching batch (0 / 0 / 0).
  A slip: one command line contained `git --version`, although git was forbidden. It prints a version and changes nothing.

TASK 1: CORRECTIONS FROM THE REPORTS, EACH CHECKED AGAINST THE CODE
Applied
  data finds (each file checked alone with rwlink.py --check, then all together)
    nodeXBoxSubmitNoLight.c   has an $Id after all, at 0x36D2E8, which no code refers to. Added; the file's comment said it had none.
    badevice.c                "\nCore built at Jul 24 2003 06:46:14\n" at 0x36C5D4, behind the file's $Id. Added; its place is the only evidence for the file.
    rwalistener.c             defines rwaUUIDListenerClass (0x36DB9C); it was declared only
    rwaphyslistener.c         defines rwaUUIDPhysListenerClass (0x36DBAC), and an unread pi / 2 stands behind it at 0x36DBBC (name halfPi is a guess)
  headers in place of local prototypes
    rwacore.h                 _rwaInterfaceModuleOpen/Close, _rwaInterfaceOpenAll
    rwaxboxwave.h (new)       the Xbox wave class; users rwaplatform.c rwadevice.c rwavoice.c rwaxboxwave.c rwawave.c
    rwavoiceid.h (new)        the voice attributes' ids, which stood in rwasound.h and in rwavoice.h
    rwanode.h                 mixer, stream source, WMA source classes; RwaStreamSourceSeek
    xbdriver.h                _rwXbFindHighestBit; rpxbox.h: what wrldpipe.c declared itself; rwplcore.h: RwRealMAXVAL
    rwalistener.h             a second _rwaV3dLength prototype removed
  members and names
    RwaWave.pad48 -> pcmSize; RwaMixEntry.unknown8 -> mixBinIndex; RwaNodeData.pad04/08 -> link; RwaNodePins.pad0C/10 -> rateBits/cost;
    RwaStreamFile pad160/168 -> nextAsked/oldestUsed; RwaWaveSourceParams.pad24 -> voiceEnded; rwaWAVEFORMATFLAG1 -> ..UNSIGNED;
    RwaWaveSourceGetVoiceParams was RwaStreamGetVoiceParams with an unnamed member: one type now
  tools/rwmatch.py            a file's own functions and variables win over another file's of the same name, and only while that file is checked
Refused
  world/baworld.c, baworobj.c local prototypes of about 35 functions of 8 files. A header helps only if the 8 defining files include it too; worth a pass of its own.
  NoLightPool (nodeXBoxSubmitNoLight.c) = RwIm3DPool (baim3d.c): same bytes, but each file splits them where its code does. Both comments say so.
  rwacore.c _rwaWaveQueueSetSilenceSize: its header needs the Xbox headers; the comment there says so.
  bacamera.c, bapipew.c, rwanode.c, rwawavesource.c, rwacore.c, rwainterface.c: prototypes of functions the linker folded (EXTERN, on purpose).
  rwlink.py, note for 0x76D878 (rwaM: a dword in DOLBY that only looks like an address): it stops nothing, and a row in config/not_relocs.csv
    would also change relocs.py / delink. The owner of the final link can add it.
For other owners (outside the worktree task, not changed)
  port/rw/audio/rwa3d.cpp:48  RwaListenerObj.distanceFactor is at +0x6C (its pad6c); +0x60 is the z of the right vector. Line 203 writes 1.0 there.
                              Source: RwaPhysListener in include/renderware/audio/rwalistener.h.
  build/map/libhits.csv       0x1D1608 is WaitForSingleObject (listed first as ASN1BERDecOpenType). symbols.csv 0x1D19FD CrtCloseHandle is CloseHandle.
  CLAUDE.md                   has no lines for rwlink.py, rwtrace.py, rwbatch.py, rwnames.py, rwkeysearch.py, rwphases.py
  vc70.pdb in the root        untracked, dated Dec 27; I did not find what wrote it. Do not commit it.
Data that still belongs to no object: table in docs/research/renderware-matching.md "How the map was made". Largest: 0x3C2240 (1 KB, 256 floats, never read)
and the 256-byte bit table 0x3C0848, which belongs to badevice.c or bavector.c. A data-only converter interface file is probable (0x36E928, 0x3C32E0, 0x41C994).

TASK 2: TABLES
  tools/rwnames.py writes config/renderware_functions.csv (601), renderware_audio_functions.csv (775) and both _data.csv (140, 120) from the source.
  513 names and 26 file columns corrected; sizes of 0x20F9A0 (16 -> 14) and 0x24DAA0 (64 -> 50); data ranges are now the objects' sections.
  confidence now speaks of the NAME: graphics 373 exact, 2 high, 226 guess; audio 775 guess.
  renderware_audio_fields.csv: RwaWaveCodec -> RwaWaveClass (6 rows, 0x1F9F40); every structure named there exists in the headers now.

TASK 3: config/symbols.csv
  Changed: 0x20A540 RwaCreateDirectSound -> DeviceConstruct (used nowhere, still a guess); 0x1DACF0 RwEngineStart guess -> likely.
  Not changed: 192 names that contradict the source, all of them used by game code, headers, harness or port (112 by port/ alone).
  Full list with users: build/reports/rwn1_symbols.txt (python tools/rwnames.py --symbols). The worst, because they say something else than the function does:
    0x1FB100 RwSoundStop         = RwaSoundPlay(sound, play): starts it with 1
    0x20BCE0 RwSoundStopHandle   = RwaVoicePlay(voice, play)
    0x1FB140 RwSoundSetCallback  = RwaSoundSetWave(sound, wave): no callback
    0x20BEB0 RwSoundDetachHandle = RwaVoiceSetWave(voice, wave): "flags" is the wave
    0x20A1F0 AudioAttachEffects  = RwaDeviceSetListener
    0x1F9170 RwStreamRequest     = RwaStreamSetPosition; 0x1F9220 RwStreamGetInfo = RwaStreamGetPosition; 0x1F94A0 RwStreamQuery = RwaStreamGetSegmentInfo
    0x1F6890 RwBankFinish        = RwaWaveDictReadInitialize; 0x1F6720 RwListFree = RwaWaveDictDestroy; 0x1F68D0 RwListDestroy = RwaWaveDictReadDestroy
    0x1F5F30 RwAudioFree         = RwaObjectDestroy; 0x1FEDC0 OnlineFree = RwaFree; 0x1FACB0 RwVoiceSetMixFlag = RwaWaveSetFlag80 (a wave, no voice)
    0x1D7D10 LightDraw           = RwXbDrawIndexedPrimitive; 0x7592A0 g_glowViewBlock = rwEngineInstance

TASK 4: GAME DECLARATIONS AGAINST THE SOURCE (nothing changed)
  Script: declarations in include/ and src/ outside RenderWare, found by name in symbols.csv, by our name, or by the address in the comment behind them.
  A declaration without any of the three is not found. Both prototypes of every pair: build/reports/rwn1_prototypes.txt
  (its first two HARD rows, 0x1D7040 and 0x1DABA0, are the script's fault: it took the address of the next line's comment).
  No pair differs in the number of parameters. I found none where the difference hides a wrong value. Three deserve a look:
    0x20BCB0  game: void RwDspSetValue(int handle, int value)       include/camera/enginedsp.h:54
              ours: void RwaVoiceSetVolume(RwaVoice *voice, RwReal volume)
              A float passed as int. Both callers (audio_r408.cpp:59, 67) read a member as int, so its bits arrive unchanged; an int VALUE would be a bug.
              include/cg1/audioengine.h:292 declares the same function with float as RwDspSetValueF.
    0x1E0900  game: void *_rwObjectHasFrameSetFrame(void *, RwFrame *)   include/rw/rwcore.h:47
              ours: void. RwCameraSetFrame casts the result; nothing in the function sets it. Do not use what the macro returns.
    0x1F6D40  game: comment in audioengine.cpp:65 "status 1 = failed, 2 = done"
              ours: RwaWaveDictRead.state 1 = idle, 2 = waiting for the file. "done" is 0x100. The code fits (2: try again later), the comment does not.
  The other differences are int for a pointer, void for a result that is ignored, or the reverse: the same registers and stack, so harmless on a 32-bit
  build, wrong on a 64-bit one. Most frequent: handles as int in RwaStream* / RwaVoice* / RwaSound*. Also:
    0x1D7D10 LightDraw(int, int, int) and 0x1D7D50 RwXbDrawWithState(int, int, int, int): the third is a pointer
             (indices, vertices). app_002.cpp:28 calls the count "b" and the vertices "a"; render_007.cpp:162 names them rightly
    0x1FAFA0 Rw1FAFA0(int x5)  = RwaSoundCreate(parent, params, flags, alloc, data);  0x1F9050 Rw1F9050 = RwaStreamCreate, 0x20B450 Rw20B450 = RwaVoiceCreate, same order
    0x1D9420 RwCameraSetup(int, int, int) in discerror.cpp:61 = RwCameraShowRaster(camera, dev, flags);  assets_001.cpp:40 has the right name
    0x1D9280 has four names in the game: RwCameraEndUpdate, FeViewPassB, Prep_FeReleaseHandle, RwObjectRelease (gameobj.cpp:673): it releases nothing
  Structures passed: SRwStreamInfo, SRwStreamQuery, SRwStreamRequest, SRwVoiceLevel, SRwVoiceQuery, SDspParam, SBankOwner agree with ours in every member the
  game names. SRwStreamInfo.level is a time in seconds, no level; mode 3 = segment by index; flag 1 = seconds, 2 = samples. SListenerObj.m_gain (+0x64) is
  the rolloff factor. Layouts in include/rw/ against include/renderware/ were not compared.

TASK 5
  docs/README.md: row for renderware-matching.md added. The doc itself: tables, confidence, status and data gaps brought up to date; the plan in four
  packages, all done, is gone.
  Scripts looked at:
    build/agent_rwaN/phases.py    moved: tools/rwphases.py + test_rwphases.py (the intermediate code in front of each pass; the most general of them)
    build/agent_rwaK/keysearch.py was already in tools/ (rwkeysearch.py)
    build/agent_rw3b/orders.py    not moved: tied to its rb.py; rwtrace.py --operands and sumorder.py answer the same question
    build/agent_rw3b/inlweigh.py  not moved: its variants are text cuts of batextur.c; the method (lowest /d2inlT that expands a call) is worth a rewrite
    build/agent_rw3c/srch.py, mini.py   not moved: srch.py is rwbatch's search again with 0x1F3EC0 built in; mini.py (which choices a match needs) would fit rwbatch.py as an option
    build/agent_rwaK/rankscan.py  not moved: it patches regorder.trace(), which is no longer needed
    build/agent_rwaN/force.py, build/agent_rwaL/sav.py   not moved: one question each
  New tool of this batch: tools/rwnames.py + test_rwnames.py.
  regorder's fault repaired: c2dbg.same_name() compares C names (_f) as a whole and C++ names by part; used by regorder.py, schedorder.py, scratchorder.py.
  slotorder.py, reloadorder.py, allocstate.py and loopblocks.py still take any part of a name.

FILES TO COMMIT
  new: include/renderware/audio/rwaxboxwave.h rwavoiceid.h; tools/rwnames.py rwphases.py test_rwnames.py test_rwphases.py
  changed: config/renderware_*.csv, config/symbols.csv, include/renderware/, src/renderware/, docs/README.md, docs/research/renderware-matching.md,
           tools/rwmatch.py c2dbg.py regorder.py schedorder.py scratchorder.py test_regorder.py
  not mine: vc70.pdb, config/ltcgfull_pad.txt
symbols.csv rows to add: none
