# RenderWare 3.6: matching the graphics half

RenderWare Graphics in Burnout 3 is an internal build of 3.6 (`RW36Active` in its `$Id` strings). No SDK of that build is known. This
page describes how its C source is being written again: the map, the compiler flags, the loop, the rules, the differences from 3.7, and
how compiled objects can later take the place of the code that is still copied from the XBE.

| What | Where |
|---|---|
| Functions: address, size, file, name, confidence, evidence | `config/renderware_functions.csv` (602 rows) |
| Data: the addresses each file's code uses, per section | `config/renderware_data.csv` |
| Source | `src/renderware/<path of the original>.c` |
| Types | `include/renderware/*.h` |
| Loop, tests | `tools/rwmatch.py`, `tools/rwvary.py`, `tools/test_rwmatch.py` |

## The range

| Range | What |
|---|---|
| `0x1D7040`-`0x1F5670` | RenderWare Graphics, 601 functions, 66 objects |
| `0x1F5670`-`0x20F9AE` | RenderWare Audio and others (not looked at) |
| `0x24D5A0`-`0x24D5D8` | `batkbin.c`, one function; the linker took it later because something further back needed it |
| `0x24D5E0`-`0x24DAD2` | called only from RenderWare Audio, so not part of graphics |

## How the map was made

1. **Files.** 67 `$Id` strings stand in .rdata in link order. The code, .rdata, .data and .bss of the objects follow the same order. The
   ranges were found from the code (which functions use which `$Id`-neighbouring data) and then checked against the other sections: the
   addresses that only one file uses were listed per section, and in .rdata (19 files), .data (29) and .bss (39) no file's addresses
   overlap the next file's. Four sections agreeing independently is the evidence for the boundaries.
2. **Names.** Each file's functions were aligned with the functions of the same file in RenderWare 3.7: in file order, by the shape of
   the code (calls, constants, field offsets). `confidence` says how good the match was.
3. **Annotations.** A function that has source in `src/renderware/` gets its name from there.

`confidence` column:

| Value | Meaning | Rows |
|---|---|---|
| `exact` | source exists here (189 rows), or the shape equals the 3.7 function's | 236 |
| `high` | 80% or more alike, in file order | 129 |
| `medium` | 65-80% alike, or a 3.7 name given by hand after the function's role; check when writing it | 60 |
| `guess` | the name is made up from what the function does | 78 |
| `none` | no name known (`rw_<address>`) | 99 |

`exact` is about the code, not about the name. Where the evidence says "the name is not known from RenderWare 3.7", the name in our source is made
up or taken from public RenderWare knowledge. Nearly all names of the Xbox files with `Xb` in them are guesses.

A `medium` name can be wrong. Writing `im3dpipe.c` showed that `0x1EBE80` returns the node "ImmInstance.csl" and `0x1EBE90` the node
"XboxSubmitNoLight.csl"; the first map had given the second name to the first function.

Guessed, not proved:
- `rwgrp.c` (`0x1E22B0`) and `p2define.c` (`0x1EAA00`) have no `$Id`; the names come from their contents.
- The last object, `0x1F4EA0`-`0x1F5670`, has no `$Id` and no known name.
- All names in the driver files except the public API.
- The data table lists the addresses that code refers to. An object can begin earlier and end later than its row says.
- The bytes at `0x3C0848`-`0x3C0948` (between `badevice.c`'s and `xbraster.c`'s data) are read only by RenderWare Audio code (`0x24D6B0`).
  Whose they are is open.

Ghidra's start `0x1D8B70` is wrong: it lies inside `CameraBuildParallelClipPlanes` (`0x1D8A80`-`0x1D8F9A`), behind an instruction whose
last byte is `CC`. `tools/rwmatch.py` takes its sizes from the CSV, so correct the CSV when another start proves wrong.

## Compiler flags

The compiler is the game's (CL 13.10.3077 from XDK 5849). RenderWare is plain C and not `/GL`: a file compiled alone has its final bytes.

**All files: `/O2 /G6 /arch:SSE`. One exception: `resmem.c` needs `/Ob1` in place of `/O2`'s `/Ob2`.**

Functions that match under each flag set, over the 34 files (190 functions, 184 of them match with the common flags):

| Flags | Match | Says |
|---|---|---|
| `/O2 /G6 /arch:SSE` | 184 | the base |
| `/G5`, `/GB` for `/G6` | 184 | the same code; `/G6` is assumed because the game uses it |
| `/GS` added | 184 | no function so far has a buffer it would protect: open |
| `/Op` added | 182 | absent in `bacamera.c` and `balight.c` (one function each) |
| `/Ob1` | 180 | absent in `baresour.c` (-2), `balight.c`, `bamemory.c`, `p2heap.c` (-1 each); `resmem.c` +1 |
| `/Ob0` | 178 | absent |
| `/Ox` for `/O2` | 178 | absent, 4 files: `/O2` also turns on `/Gs`, `/GF` and `/Gy` |
| no `/arch:SSE` | 176 | present |
| `/Oi-` | 173 | `/Oi` present, 4 files |
| `/Ow` / `/Oa` added | 147 / 139 | absent |
| `/G7` | 104 | absent |
| `/Oy-` | 27 | absent |
| `/O1`, `/Os` | 21 | absent |

A row proves a flag for the files it changes. The other files agree with the base and do not decide it.

Not decided by any function so far: `/GX` (C code has no unwinding), `/MT` (no code difference), `/GS`. `/Gy` is certain: the linker folded
equal functions of these objects with others (`_rwerror` is `0x2087B0`, `_rwPipeInitForCamera` is `0x20CD0`) and dropped unused ones,
and it can do that only with functions in sections of their own.

`resmem.c`: `ResHeapSplitBlock` is static, has one caller and is not inlined. `/Ob1` gives that. A second caller in a function the
linker dropped would give it too, so the flag may be a stand-in for a missing function. The file says so in its `// RWMATCH-FLAGS:` line.

Run `python tools/rwmatch.py --sweep` again when there are more files; one that disagrees with the table is a finding.

## The loop

```sh
python tools/rwmatch.py                       # every file, one line each, totals; writes build/reports/rwmatch.json
python tools/rwmatch.py baframe --show        # aligned diff of what differs
python tools/rwmatch.py --find <file>         # where functions without an address occur in the game
python tools/rwmatch.py --data <file>         # the file's variables: address, contents equal or not
python tools/rwvary.py build/x/copy.c 0x1D8FA0 --show    # try {{one<|>another}} spellings of a copy
```

The comparison masks the four bytes of each relocation and then checks its target: a function or variable must be the one the game
names, a constant or string must have the game's contents, and a variable without a known address must get the same address at every use.
A match is evidence for one function. Only the SHA-1 of a full link proves the image.

`src/renderware/` is `.c`, and `progress.py`, `ltcgfull.py`, `finallink.py` and `progressmap.py` take only `src/**/*.cpp`, so the game's
numbers and links do not see it. `tools/srcsets.py` (`OTHER_DIRS`) drops the folder as well, and `tools/test_rwmatch.py` checks both.

## Rules that decided matches

**Shape**
- Write a public macro as the macro. `RWERROR((code, args))` is: pluginID = 1, errorCode = `_rwerror(code, args)`, then `RwErrorSet`.
- The engine's function pointers are called through a local (`RwStandardFunc fp = RWSRCGLOBAL(stdFunc[..]); fp(..)`): `mov eax,[..]; call eax`.
- `if (ok) { ..; return TRUE; } return FALSE;` and an early return lay the blocks out differently. Follow the game's order.
- `~flags & USED` compiles to `not; test`, `!(flags & USED)` to `test`. They are not interchangeable.
- Unsigned `size > 0` gives `jbe`, `size` or `size != 0` gives `je`.
- A constant expression of a loop that is written inside the loop is moved behind the loop test. It also changes which parameters get
  registers (`RwFreeListCreateAndPreallocateSpace`).
- `rwLinkListInitialize` in both branches is not the same as once behind them (`0x1E1CD0`).
- A `switch` inside a macro with a known value folds away (`RwCameraCreate`), so the camera's scale code is one macro in three functions.
- Read a field through its pointer each time where the game does; a local copy keeps it in a register.

**Statics.** A static function gets its arguments in registers even without `/GL`: `CameraSync`'s helpers take the camera in EAX or ESI.
Which one depends on the callee's body, so a caller can only match once the callee does or takes the same register.

**Floats**
- Square root: `rwSqrt(&root, x)` is an inlined function over `_mm_sqrt_ss`. Its inverse is `rsqrtss` masked with `x > 0`.
- `RwV3dNormalizeMacro` is expanded in place in the camera code, not called.
- `RwMatrix` is 16-aligned; copies are `movaps`.

A function whose callers push all its arguments is not static, whatever 3.7 says (`PipelineNodeDestroy` `0x1E83A0`): declared static it
took one argument in EBX and neither it nor its caller matched.

**Return values.** `return f() != FALSE;` gives `neg; sbb; neg`. So does `if (!f()) return FALSE; return TRUE;`, but the two place the
other `return FALSE` differently (`RpWorldPluginAttach` `0x1ED200`). A result kept in a variable from the start gives `mov eax, 1` in front
of the branch (`RpGeometryDestroy` `0x1F1020`).

**Order in the object.** The linker keeps it, so it matters for the final link and not for a match; `rwmatch.py` prints an `ORDER` line.
Functions stand in the order of the source. Zero variables without an initialiser get the compiler's own order: seven files had it
wrong until their variables were written in address order with `= 0` / `= {0}`. A gap between two variables is data whose reader the
linker dropped (`bamateri.c`, `0x3C0EAC`: a new material's surface properties).

**Data.** An uninitialised variable that is not `static` is a COMMON symbol and stands at the end of .bss, just in front of the engine
(`_rxPipelineGlobalsOffset` `0x7591D8`, `resourcesModule` `0x7591D0`). A `static` one stands in the file's own .bss. The address tells which it was.

## 3.6 for Xbox against 3.7 for GameCube

| | 3.6 Xbox | 3.7 GameCube |
|---|---|---|
| `RwFrame` | `0xB0` bytes, matrices 16-aligned | smaller |
| Free lists | default alignment 4 | 32 |
| `RwFreeListPurge` | returns bytes freed | |
| Library version | streams from `0x34000` to `0x36003` | |
| `rwID_CAMERAMODULE` | `0x0005` | |
| World sector | `0x88` bytes | |
| `RwStreamWriteInt32` | never reports a failure | |
| Only in 3.6 | `_rwFrameInit` `0x1DD080`, `_rwFrameDeInit` `0x1DD330`, `RwFrameSetStaticPluginsSize` `0x1DD310`, `_rwPluginRegistrySetStaticPluginsSize` `0x1E18B0`, `_rwMatrixMultiply` `0x1E0650` | |

An empty cell means the difference was seen while writing the function but the other side's value was not recorded.

`fread` is `0x2459A5` and `fwrite` `0x245861`. The library match names both `fread` because their code is equal; `0x24574A` is `_fwrite_lk`.

## Status

185 of 190 functions of 34 files match (16,487 of 21,658 bytes), and in all 34 the functions and variables stand in the game's order.
These do not match:

| Address | Function | What differs |
|---|---|---|
| `0x1D7D90` | `CameraBuildPerspClipPlanes` | order of the float operations, 126 bytes shorter |
| `0x1D88E0` | `CameraBuildPerspViewMatrix` | order of the products, XMM registers |
| `0x1D8A80` | `CameraBuildParallelClipPlanes` | as above; frame 16 bytes smaller |
| `0x1D8FA0` | `CameraBuildParallelViewMatrix` | XMM registers; 46 rows at best |
| `0x1E0B40` | `_rwFreeListFreeReal` | base and index of one address swapped, 2 rows |

For the four camera functions the meaning was compared by reading only.

## Into the final link

Not built. `tools/ealink.py` already does the same for EA's online SDK, and that link has the target's SHA-1 (`final-link.md` "p4x"), so
the recipe is known. Everything outside the EA ranges was a copy there.

Today `finallink.py` cuts the two code ranges of `b3rw.lib` and `b3rw2.lib` and their .rdata, .data and .bss from the XBE
(`BLOB_LIBS`, `LIB_BLOB_DATA`) and puts them on the link as libraries, before `xonlines.lib`. To put one matched object in:

1. **Only whole files.** An object goes in when all its functions match, `--data` shows equal contents for all its variables and there is no
   `ORDER` line. A file with one open function stays a copy.
2. **Cut the copy at the object's borders.** The code range becomes two blobs, before and behind. Do the same in .rdata, .data and .bss.
   The borders come from the object itself (its section sizes and alignment), checked against `config/renderware_data.csv`.
3. **Same place in the library.** `blob_libraries()` packs members in address order. The compiled object takes the address of its first
   function as its position, so all four sections fall into place together.
4. **Join the names.** The copies refer to addresses (`_f_<va>`, `_d_<va>`); the object defines real names and needs others. As in
   `ealink.py`, the copy's relocations should name the object's symbols directly, and the copy should define the names the object needs.
   `/ALTERNATENAME` works too, but `finallink.py` notes that the linker resolves it only after a whole library sweep, which moves library
   members. A static that a copy refers to has no name for the linker: then the file waits until the neighbour is compiled as well.
5. **Shared constants.** Float constants and strings are COMDATs that the linker keeps once, at the first object that has them. Four of
   them in this range are shared with other libraries (`LIB_BLOB_LITERALS`: `0x36C418`, `0x36D0D8`, `0x36D6B8`, `0x36E830`, `0x36E844`).
   They must keep their compiler names (`__real@..`) in the copies.
6. **Commons.** They stand outside the file's .bss. As long as copies refer to them, the copy defines them and the object's common symbol
   joins it; when all users are compiled they come from the objects. Their order there has not been studied.
7. **Folded functions.** `_rwerror` and `_rwPipeInitForCamera` were folded into functions of other objects. That needs `/OPT:ICF` for these
   COMDATs, as `ealink.py` has for `0x1B35F0`, or the object's copy must be aliased to the other function.
8. **`$Id` strings.** They stand in .rdata, so the source needs them with the original text, or the .rdata has a hole. Write
   `static const char rcsid[] = "@@(#)$Id: .. $";`: the compiler keeps it although nothing reads it (without `const` it lands in .data).
   33 of the 34 files have theirs, equal to the game's; `rwgrp.c` has none. The number of `@` in front differs from file to file.
9. **Dropped functions.** A function that the game does not link can have left a literal or a table behind (`final-link.md` "p4x", point 4).
   Where the .rdata of a file has contents that no code reads, that is the likely reason.

Begin with `baraster.c` or `basync.c` (all functions match, own data in place) and with a tool of its own in the manner of `ealink.py`: copies around, one
object in, compare the image. Do it for one file before the packages below are finished, so that a problem with point 4 or 6 shows early.

## The rest, in four packages

Sizes are bytes of code. "Near" means that RenderWare 3.7 has the function or one with the same role; "new" means that it must be written from the disassembly.

| Package | Files | Functions | Bytes | Exact shape | Near | New |
|---|---|---|---|---|---|---|
| A core | `badevice bavector bamatrix baimage batextur baresamp palquant` | 98 | 24,677 | 1,523 | 23,154 | 0 |
| B pipeline and world | `baim3d p2define p2dep p2resort`, `baclump bamesh bameshop baworobj` | 113 | 21,602 | 2,645 | 18,957 | 0 |
| C driver | `xbcache xbrendst xbraster xbdevice xbmemory xb2drend xbsprite` | 101 | 27,043 | 0 | 0 | 27,043 |
| D formats and pipelines | `xbconvrt xbtexdic nodeXBoxSubmitNoLight native xbvtxfmt xbpixelshader nodeXBoxWorldSectorAllInOne xblights nodeXBoxAtomicAllInOne xbpipe`, the unnamed last object | 101 | 25,114 | 0 | 0 | 25,114 |

The four open functions of `bacamera.c` (5,003 bytes) belong to nobody yet. They are float scheduling and register choice, and are best
tried again after `bavector.c` and `bamatrix.c`, which have the same kind of code.

In C and D the map gives many functions a `high` or `medium` name. That is a likeness to other platforms' driver code, or a public name,
and no source to start from.

- A and B should go like the first 34 files, where 185 of 190 functions match. Four of the five exceptions are float-heavy, so expect the
  same trouble in `bavector.c`, `bamatrix.c`, `palquant.c` and the light and sort code.
- C and D need the types first: the XDK's D3D8 headers give the calls and states, the driver's own structures (raster and device
  extensions, vertex formats) come from the offsets. `xbvtxfmt.c` (8,869 bytes, 25 of 27 functions without a name) is the largest piece.
- `include/renderware/` is shared. One package owns each header (`rwplcore.h`, `rwcore.h`: A; `rxpipe.h`, `rpworld.h`: B; the
  new driver headers: C). The others send changes to the owner.
