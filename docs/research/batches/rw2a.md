Batch rw2a: RenderWare package A "core"

Result: 88 of 98 functions match, 10 are marked NONMATCHING. All variables equal, no ORDER line in the seven files.
The five extra functions (bacamera.c, bamemory.c) were not attempted.
All numbers are from tools/rwmatch.py (one object per file). No link was made.

FILES (all new)
file         match   open
badevice.c   12/12   -
baimage.c    21/21   -
bavector.c    8/10   0x1DB2C0 (9 rows), 0x1DB6D0 (22 rows)
bamatrix.c    9/10   0x1E0130 (5 rows)
batextur.c   21/22   0x1E3140 (159 rows, cause proven)
baresamp.c    1/4    0x1E7B20 (109 rows), 0x1E7DB0 (48 rows), 0x1E8000 (46 rows)
palquant.c   16/19   0x1E90C0 (33 rows), 0x1E9E60 (4 rows), 0x1EA320 (261 rows)

va | size | status | note
0x1DB2C0 | 856  | NONMATCHING | same size; loop control: counter prepared otherwise. --n >= 0 gives the control but spoils the float code
0x1DB6D0 | 753  | NONMATCHING | 736 bytes; the same loop control, plus operand roles. 13 rows reached in rwbatch only
0x1E0130 | 560  | NONMATCHING | 561 bytes; two products with right.y take their factors in the other order
0x1E3140 | 1270 | NONMATCHING | RwTextureCreate inlined; with #pragma auto_inline(off) around it the file is 22/22
0x1E7B20 | 648  | NONMATCHING | 669 bytes; 1/255 loaded in front of the branch
0x1E7DB0 | 578  | NONMATCHING | 579 bytes; second stack copy of length; searched only with a stand-in callee
0x1E8000 | 352  | NONMATCHING | 354 bytes; ECX/EDX exchanged; two forms tried
0x1E90C0 | 1017 | NONMATCHING | 1005 bytes; sums at the end of LeafAddPixel; four forms tried
0x1E9E60 | 1212 | NONMATCHING | 1211 bytes; one load/multiply pair of green; nothing tried yet, the cheapest one left
0x1EA320 | 1148 | NONMATCHING | 1163 bytes; the game reads QuantDepth again for every pixel
0x1D7D90 0x1D88E0 0x1D8A80 0x1D8FA0 0x1E0B40 | not-attempted | try brackets first (rule 1)

DECISION FOR THE COORDINATOR
#pragma auto_inline(off)/(on) around RwTextureCreate makes batextur.c complete (22/22, tested). It is NOT in the source: tools/gate.py
rejects it and nothing shows the original had it. Allowing it would complete one more file.

RULES (docs/research/renderware-matching.md, "Rules from the core files (rw2a)")
1. Brackets around float products and differences decide the order of the operations. Matched by it: 0x1DFF10, 0x1E03C0, 0x1E0740; and
   0x1E2D30 with grouping in an integer `|`. Worth trying on other open float functions; not tested on /GL game code.
2. A block opened behind some statements differs from its variable at the top: 0x1E0740 (8 rows -> MATCH).
3. The rest (squared lengths, _mm_cmpgt_ss, float returns as x87, _ftol2, signed counters) stands in the docs section.

MAP CORRECTIONS (address,name,file,evidence)
0x001E03C0,_rwMatrixIdentityError,src/plcore/bamatrix.c,subtracts 1 from right.x/up.y/at.z and sums pos squared; third in RwMatrixOptimize (csv: _rwMatrixNormalError)
0x001DF1A0,_rwImageGammaCorrectArrayOfRGBA,src/baimage.c,stack arguments so not static (csv: ImageGammaCorrectPixels)
0x001DF570,RwImageRead,src/baimage.c,stack arguments so not static (csv: ReadImage)
0x001DD760,_rwDeviceRegisterPlugin,driver/xbox/xbdevice.c,called by badevice.c (csv: _rwXbDeviceRegisterPlugins)
Guessed names: 0x1DB2C0 0x1DB620 0x1DB6D0 0x1DB9D0 (VectorMultPoints/Point/Vectors/Vector).

UNCHECKED
- That the NONMATCHING functions behave like the original was judged by reading and by their diffs, not by running them. This matters most
  for 0x1EA320 and 0x1E7B20, whose diffs are too large to read as pure register differences.
- rwEngineInstance is only declared extern. It should be a 0x4000-byte COMMON; where it is defined is open.
- The finished files of others were compared after my header changes only through the full rwmatch run (every open function in it is in a
  file of another running batch or of mine), not against a saved per-function baseline from before.
- tools/test_rwmatch.py: 1 of 13 fails, test_every_file_names_its_source, on driver/xbox/xb2drend.c. Fifteen files of rw2b/rw2c lack the
  credit sentence; at least that one says it was written from the disassembly. The seven files here have it.

NEW FILES
src/renderware/src/{badevice,baimage,batextur,baresamp}.c, src/renderware/src/plcore/{bavector,bamatrix}.c,
src/renderware/driver/common/palquant.c, include/renderware/{rwmodule,palquant}.h, tools/rwbatch.py (no test file)

CHANGED, NOT CREATED BY ME
include/renderware/rwplcore.h  E_RW_* codes, prototypes, brackets in RwV3dScaleMacro / RwV3dIncrementScaledMacro
include/renderware/rwcore.h    RwRGBAReal moved in from rpworld.h, texture, dictionary, resample, engine and image prototypes, RwTexDictionary
include/renderware/rpworld.h   RwRGBAReal moved out
include/renderware/rwmath.h    body of rwSqrtInvSqrt
docs/research/renderware-matching.md  one section
