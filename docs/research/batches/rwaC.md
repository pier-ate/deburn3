rwaC: RenderWare Audio package C, "Streams" (src/renderware/audio/). Checked with tools/rwmatch.py, function by function.
104 of 112 functions match (111 of the map and one it lacks, 0x2005B0). 8 are open, each marked NONMATCHING in the source. No ORDER line.

COMPLETE FILES (22 functions). rwlink.py --check with each of them in place of the original's code: the image has the original's SHA-1
  xbox/rwathread.c            5
  stream/rwastreambuf.c       1
  stream/rwastreaminit.c      3
  stream/rwastreamhdr.c       3    0x2023D0, 0x202410, 0x202450 (the map gives them to the file stream)
  stream/rwaifstream.c        2
  stream/rwastreamcommand.c   8    NEW FILE, 0x201E70-0x201F90, split from rwastreameng.c (see RULES)

FILES WITH OPEN FUNCTIONS (they cannot take their place in the link yet)
  stream/rwastream.c      35/36
  stream/rwastreameng.c   32/35
  stream/rwafilestream.c  15/19

  va       | size | state       | rows | note
  0x1F90F0 |   58 | NONMATCHING |   7  | the object is loaded into ESI before the first call
  0x2010E0 |  202 | NONMATCHING |  34  | i in EBP, list on the stack; rwperm.py gets to 7 with meaningless uses of i
  0x2011B0 |  752 | NONMATCHING |  70  | the game tests the FALSE results of two inlined functions again
  0x201B60 |  226 | NONMATCHING |   4  | which of two equal exits the jumps take
  0x202700 | 1508 | NONMATCHING | 194  | registers and slots
  0x202FC0 |  180 | NONMATCHING |  24  | registers; 3 rows with `if (numSubstreams >= 1) do { } while`
  0x203610 |  763 | NONMATCHING |  56  | one block "unlock, return" is there twice in the game
  0x203910 | 2780 | NONMATCHING |  71  | registers of the zero and of found
  The number of forms tried stands in the note at each function.

BEST NEXT STEPS
  0x203910 and 0x202700 with rwperm.py for longer than 200 s; 0x201B60 and 0x202FC0 are nearest. rwperm.py's 45-row form of 0x203910
  (build/rwperm/rwafilestream.c__0x203910/best.cpp) is wrong code (headerSize as char) and was not taken over.

MAP CORRECTIONS (address,name,file,evidence)
  0x1F9130,StreamEndFrame,stream/rwastream.c,was BeginFrame: RwaClass.endFrame
  0x1F9170,RwaStreamSetPosition,stream/rwastream.c,was RwaStreamRequest: copies an RwaStreamSeek and posts it
  0x1F9220,RwaStreamGetPosition,stream/rwastream.c,was GetInfo
  0x1F9310,RwaStreamSetLooped,stream/rwastream.c,was Play
  0x1F9350,RwaStreamOpen,stream/rwastream.c,was SetLoop
  0x1F9410,RwaStreamSetSubstreamVolume,stream/rwastream.c,calls 0x201F20
  0x1F94A0,RwaStreamGetSegmentInfo,stream/rwastream.c,was GetPosition
  0x1F95D0,RwaStreamGetSubstreamInfo,stream/rwastream.c,was GetCue
  0x1F9670,RwaStreamGetVoice,stream/rwastream.c,calls 0x200CD0
  0x1F98B0,StreamAttrGetNumSegments,stream/rwastream.c,was GetState; 0x1F9770 / 90 / B0 are state / source state / voice state
  0x200200,_rwaStreamEngineForAllVoiceNodes,stream/rwastreameng.c,calls a function for the nodes of every voice
  0x200280,_rwaStreamEngineForAllNodes,stream/rwastreameng.c,the same for the list of all nodes
  0x200540,_rwaStreamEngineGetStatus,stream/rwastreameng.c,fills the three states; shorter than the map's 137 bytes
  0x2005B0,EngineResetNode,stream/rwastreameng.c,MISSING in the map: 25 bytes behind 0x200540's jump table; a callback
  0x200A70,_rwaStreamEngineCreateConverter,stream/rwastreameng.c,creates a converter for two formats
  0x200D30,_rwaStreamEngineSetUp,stream/rwastreameng.c,called by 0x201C50
  0x200E90,_rwaStreamEngineFindConverters,stream/rwastreameng.c,recursive search for a chain of converters
  0x2010E0,_rwaStreamEngineAddVoices,stream/rwastreameng.c,voices without a converter
  0x2011B0,_rwaStreamEngineAddConverters,stream/rwastreameng.c,voices with converters
  0x201500,_rwaStreamEngineBuildGraph,stream/rwastreameng.c,called when the header is there
  0x201CA0,_rwaStreamEngineDoCommand,stream/rwastreameng.c,carries out the flags of the command
  0x201E70-0x201F90,(8 functions),stream/rwastreamcommand.c,another object: the order of the functions
  0x2023D0-0x202450,(3 functions),stream/rwastreamhdr.c,rwafilestream.c begins at 0x2024A0
  0x2024A0,FileStreamClose,stream/rwafilestream.c,static; frees memory lock and rings
  0x2025A0,RwaFileStreamClose,stream/rwafilestream.c,calls 0x2024A0
  0x2025B0,_rwaFileStreamFindSegmentByUUID,stream/rwafilestream.c,RwaUUIDCompare over the segments
  0x202610,_rwaFileStreamFindSegmentByName,stream/rwafilestream.c,vecStrcmp over the segments
  0x202670,FileStreamRequestNext,stream/rwafilestream.c,static; starts the next read or seek
  0x202700,FileStreamCopy,stream/rwafilestream.c,static; first ring to second ring
  0x202CF0,RwaFileStreamGetBuffer,stream/rwafilestream.c,gives the next full buffer
  0x202EA0,RwaFileStreamFreeBuffer,stream/rwafilestream.c,takes it back
  0x202FC0,FileStreamGetEnd,stream/rwafilestream.c,static; how much of the last buffer is data
  0x203080,RwaFileStreamSeek,stream/rwafilestream.c,substream and offset to a file position
  0x203290,RwaFileStreamFlush,stream/rwafilestream.c,empties the rings
  0x203410,RwaFileStreamGetOffset,stream/rwafilestream.c,
  0x203460,FileStreamAlloc,stream/rwafilestream.c,static; memory for a ring
  0x203490 / 0x2034C0,RwaFileStreamSetSegmentByName / ByUUID,stream/rwafilestream.c,names follow rwanode.h's exchanged ones (HEADER WISHES)
  0x2034F0,RwaFileStreamUpdate,stream/rwafilestream.c,
  0x203610,RwaFileStreamGetStatus,stream/rwafilestream.c,also asks for the next reads
  0x203910,_rwaFileStreamCallBack,stream/rwafilestream.c,the file requests' callback; the whole opening is in it
  0x2043F0,RwaFileStreamOpen,stream/rwafilestream.c,
  0x204670,_rwaThreadInitialize,xbox/rwathread.c,was IsRunning
  0x2046D0,_rwaThreadStart,xbox/rwathread.c,was Create
  0x36E928,rwaUUIDConverterInterface,not found,data: {0xAB505CC9,0x14A0,0x4FE2,{0x94,0x52,0xDB,0x11,0x43,0x31,0x20,0x00}}; defined in another file
  All names are guesses from what the code does.

HEADER WISHES
  rwanode.h (rwaB): rwaPOSITIONSEGMENTUUID 1 / NAME 2 are exchanged. 1 = name, 2 = UUID: 0x1F9170 copies kind 1 with strncpy, 0x202610
    compares strings through 0x7593B4. RwaFileStreamSetSegmentByName 0x203490 really looks for a UUID (calls 0x2025B0), ..ByUUID 0x2034C0
    for a name; the cases in rwastreamsource.c and rwawavesource.c need the same exchange. The code is right, only the names are not.
  rwanode.h: RwaNodeData.pad04 / pad08 are an RwLLLink (the engine's lists nodes and voices, object+0x2C)
  rwanode.h: RwaNodePins +0x0C = the precision of the voice's rate in bits, 0 = it cannot change it; +0x10 = the cost of a converter
    (0x2011B0 tries the cheapest first, 0x201500 reads +0x0C, 0x200B00 rounds with it). For stream source classes +0x04 file types,
    +0x08 their number, +0x0C formats, +0x10 their number (0x2006E0)
  rwawavesource.h: RwaWaveSourceGetVoiceParams.pad04 = substream; RwaWaveSourceParams.pad24[0] / [1] = function and data called when a voice
    ends (0x2014A0)
  RwaStreamSourceSeek / Params / Node: move from rwastreamsource.c to rwastream.h, with the real names of the unions' members
  core/rwafile.c, stream/rwaringbuffer.c: include rwathread.h instead of declaring _rwaSemaphoreCreate

RULES: docs/research/renderware-matching.md, section "Rules from the audio streams (rwaC)". From the first half of the work, not in that section:
  - An inlined body that equals a public function's comes from a `static __inline` helper (0x1F96D0, 0x1F9730, 0x1F97D0, 0x1F9840); /Ob1 does not
    inline public functions.
  - A switch with one case gives mov / dec / jne, an if gives cmp (0x1F94A0).
  - The copy of a parameter's target through the parameter itself (`file = &stream->file`) instead of a new local (0x1F9350).
  - `result = FALSE; if (x != T) result = TRUE; return result;` keeps the zero register (0x204650).
  - A thread function declared cdecl void and cast in CreateThread (0x2046A0).

CHECKED
  rwastream.h changed (members the file thread writes are volatile). Behind that, rwaB's files that include it are as before: rwastreamsource
    19/19, rwaringbuffer 5/5, rwawavesource 16/16, rwanode 22/22, rwamixer 13/14, rwawavequeue 34/35, rwastreamparse 0/1 (the open ones are
    marked by their owner).
  --data: no variable of my files differs from the game.

NOT CHECKED
  The names, against anything but the code. Several members are still called pad.. (pad160 and pad168 of RwaFileStream are the first buffer
    to fill and the oldest one in use). Nothing was run: no build, no emulator.
  _rwaFileStreamCallBack's branch for CLOSING calls entry +0x28 of the file interface, taken as rwftell from the order of RwFileFunctions.

NEW FILES
  include/renderware/audio/rwathread.h; src/renderware/audio/xbox/rwathread.c;
  src/renderware/audio/stream/{rwastream,rwastreambuf,rwastreamcommand,rwastreaminit,rwastreamhdr,rwastreameng,rwafilestream,rwaifstream}.c
