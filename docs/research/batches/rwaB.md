rwaB: RenderWare Audio package B, "Sounds and nodes" (src/renderware/audio/), written from the disassembly
==========================================================================================================
Checked with tools/rwmatch.py, function by function, and with --data. That is no link: nothing here has been through rwlink.py or a final link.

161 of 165 functions match (14,919 of 17,227 bytes); 11 of 15 files complete. The 4 open functions are marked NONMATCHING in the source.

COMPLETE FILES (all functions match; all variables at a known address, except those named below)
  core/rwasound.c            42      stream/rwaifsound.c          2
  core/rwaobjectref.c        10      stream/rwaifstreamsource.c   2
  core/rwaif3dvoice.c         2      stream/rwaifwavesource.c     2
  core/rwaifvoice.c           2      stream/rwawavesource.c      16
  core/rwaifdevice.c          2      stream/rwastreamsource.c    19
                                     stream/rwaringbuffer.c       5
  Also still complete after my header changes: stream/rwanode.c 22/22, stream/rwaifnode.c 2/2 (rwa1's files).

  "no address" in --data: the D3D tables (D3DDIRTYFROMTEXTURESTATE and 4 more) come from xtl.h in rwaringbuffer.c and rwawavesource.c (also in
  rwawavequeue.c and E's interface files). The string "rws" of rwastreamsource.c is 0x36E3A8, shared with 0x2043F0 (rwafilestream).
  Whether the linker drops the first and folds the second has not been tried. For rwl.

OPEN (va | size | state | tried)
  0x001FFB10 | 545 | 1 row  | stream/rwawavequeue.c, _rwaWaveQueueFill. Game clears EDI once more behind the loop (0x1FFC6B), for nothing. for / while / do,
                              exits in all orders, ?:, scopes of the locals (about 450 combinations), rwperm dp
  0x00208A30 | 448 | 1 row  | stream/rwamixer.c, MixerConstruct. Base and index exchanged in one store (0x208B6A). About 35 spellings, inline setters,
                              member types, order of the locals, rwperm dp
  0x00209BF0 | 882 | 7 rows | stream/rwastreamparse.c, _rwaStreamHeaderParse. In the loop of the segment names the game makes the address first, then loads
                              the name. 72 spellings of the pointer and the test, scopes, rwperm mix twice
  0x001FBE70 | 433 | 72 rows| core/rwasoundmgr.c, RwaSoundManagerSetVoices. The game adds the four sizes one after another, ours merges n*0x18 + n*4 into
                              n*0x1C; the registers follow. One expression, += steps, inline helpers, address taken, signed types, pointer arithmetic.
                              rwperm reaches 49 by rewriting the size as one expression and the loop as a while; not taken over, no cause found.
                              The code does the same thing; only the way the size is added differs.
  The first three need a new idea, not more spellings. For 0x1FBE70 look first for another form of the size; the terms in the game are: voice slots*8 + 0x28,
  device slots*8 + 0x1C, (n+1)*0x18, n*4. The source writes 0x1C as sizeof(RwaImplementation) and 0x28 as sizeof(RwaInterface); the second is my reading of
  the number, not proved.

HEADERS CHANGED
  rwasound.h (mine)     names of the voice / device ids as E uses them
  rwawavesource.h (new) wave source and its queue
  rwanode.h (mine)      RwaBufferPosition, RwaBufferDesc, RwaBufferRelease, RwaNodePins, RwaNodeAllocator, state and request enums;
                        RwaNodeParams.param08 is RwaStreamHeader *header, .numBuffers; RwaNodeData.frame is signed (0x208719);
                        _rwaBufferRingRemove has a second, unused parameter (0x20910A pushes two); _rwaNodeInitialize is now _rwaNodeConstruct (5 arguments);
                        _rwaNodeAttrGetState 0x2089F0; ids of the stream source and wave source interfaces
  rwanode.c             follows the header; _rwaNodeAllocator 0x3C29B8 is now defined here (the two functions in it are this file's; the file
                        is a guess, the address lies directly behind the data of rwaifnode.c)
  rwastream.h (no owner; additions, and some pads named)
                        RwaStreamCue / Segment / Substream / Header, RwaFileStreamEntry, fields of RwaFileStream and RwaFileStreamParams,
                        rwaFILESTREAMFLAGLOOPED, RwaRing + 5 functions, _rwaStreamHeaderParse, RwaFileStreamUpdate / GetStatus / GetBuffer / GetOffset.
                        RwaFileStream.flags and .current2 are VOLATILE: whoever writes rwafilestream.c must know it (0x2093B0, 0x208F20 match only so)

HEADER WISHES (other owners)
  rwacore.h (A)   _rwaUnknown764170 is the alignment of the memory, 16: name it and declare it (rwastreamparse.c has its own extern)
  rwafile.c (A)   can drop its own _rwaSemaphoreCreate and include rwathread.h, as rwaringbuffer.c now does
  rwauuid.h (A)   types 0x36DFA0 (real 0..1) and 0x36DFB0 (real -1..1), declared in rwaifsound.c now
  rwawave.h (A)   RwaWaveFormat byte +0x19 is set to 1 at 0x1FF840; RwaWave flags 0x20 and 0x40 are set there; RwaClass.pinTable of a node is RwaNodePins
  rwavoice.h (E)  device +0x30 is the physical listener; voice +0xB4 the mix levels; attribute 0x36DE6C "wave is not positional";
                  rwaxboxwave.c's 0x20DF70 and 0x20DFA0 need a header

MAP CORRECTIONS (address,name,file,evidence); config csvs not edited
  0x001FB1A0,RwaSoundSetMixLevels,rwasound,sends attribute mix levels
  0x001FB210,SoundAttrSetPriorityWeight (guess),rwasound,weight used by SoundUpdateAudibility
  0x001FB230,SoundAttrGetPriorityWeight (guess),rwasound,same field
  0x001FB680,SoundAttrGet2D,rwasound,get table
  0x001FB6F0,SoundAttrSetMixLevels,rwasound,set table
  0x001FBB40,RwaObjectRefSetReal / SetUInt32,rwaobjectref,one function for both (4-byte value)
  0x001FBBB0,RwaObjectRefGetUInt32,rwaobjectref,returns the value
  0x001FBBF0,RwaObjectRefGetPointer,rwaobjectref,0x1FBFC0 reads the listener with it
  0x001FC070,SoundStop,rwasoundmgr,releases the voice (map: assign)
  0x001FC130,SoundUpdateAudibility,rwasoundmgr,computes gain * weight and sorts the list
  0x001FC640,SoundPlay,rwasoundmgr,map: rebalance
  from 0x001FEEB0 (wave queue) and to 0x00208660 (wave source),names in include/renderware/audio/rwawavesource.h,rwawavequeue / rwawavesource,all renamed there
  0x00201FD0,_rwaNodeConstruct,rwanode,five arguments of a constructor
  0x002089F0,_rwaNodeAttrGetState,rwamixer,used by three get tables
  0x00208A30 and file,-,rwamixer,not a mixer: gives every substream's part of a buffer to that substream's output; a better file name is wanted
  0x00209220,_rwaStreamSourceSetPosition,rwastreamsource,set table
  0x00209300,_rwaStreamSourceGetPosition,rwastreamsource,get table
  0x00209A40,_rwaRingInitialize,rwaringbuffer,and A80 Deinitialize / A90 Put / B30 Get / BC0 Flush
  0x003C29B8,_rwaNodeAllocator,rwanode,{_rwaNodeMalloc,_rwaNodeFree,NULL,0}

LEFT OVER, IN NO FILE
  0x3C32E0 (3 set rows), 0x3C3320 (4 get rows), ids 0x36E928 / 938 / 948: the tables of an interface with no function in the image. Probably an
  interface file whose functions the linker dropped. Not written: there is no code to check it against. For rwl.

ODDITIES OF THE ORIGINAL (kept)
  0x1FF7D0 does not reset its pointer into the format list; 0x1FC130 goes from the source to the object by subtracting objects, not bytes;
  0x1FC3A0 sends the pan undivided; 0x208A30 allocates 0x10 bytes too many for each input buffer.
  To check only: include/cg1/audioengine.h declares Rw1FAFA0(int a..e); the real order is (parent, params, flags, alloc, data).

RULES: section "Rules from the audio sounds and nodes (rwaB)" in docs/research/renderware-matching.md. The most useful: a field read again where the
compiler could keep it is volatile; counters declared inside the loop decide the stack slots.

NOTE: at my last run over audio/ (59 files, 615 of 641) stream/rwastream.c (34/36) and core/rwaphyslistener.c (19/23) had open functions that are not marked;
both belong to others and were being worked on. 0x1F90F0 and 0x1F9220 of rwastream.c: I did not look into them.
