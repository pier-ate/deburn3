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

**All files: `/O2 /G6 /arch:SSE`. Two exceptions: `resmem.c` and `p2define.c` need `/Ob1` in place of `/O2`'s `/Ob2`.**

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
python tools/rwperm.py src/renderware/<file>.c 0x1DD7F0 --time 150 --gen dp   # the source permuter; writes to build/rwperm/ only
python tools/rwtrace.py <file> 0x1F34F0 --colour   # why this register, why this load: the compiler's own decisions ("rw3d"; tests: tools/test_rwtrace.py)
python tools/rwtrace.py <file> 0x1F73C0 --sched    # why this order of instructions; --operands: why this factor first; --ranks: every value before the
                                              # first register is given, also those --colour never shows; --slots: what lives together on the stack ("rwaH")
python tools/rwbatch.py build/x/t.c --all --top 30     # every combination of {{one<|>two}} in a template, thousands of forms a second; several functions
                                              # that share a macro can stand in one template, the score is their sum ("rwaH"; tests: tools/test_rwbatch.py)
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

## Rules from the pipeline and world files (rw2b)

`p2define.c`: with `/Ob2`, `RxLockedPipeAddFragment` (`0x1EB800`) no longer has its own copy of the path code. The file next to it,
`p2dep.c`, needs the common flags.

**Static functions**
- The order of the parameters is free (callers are in the file) and shows in two places: the order in which the caller evaluates the
  arguments (right to left), and which of two registers a parameter gets. It decided `AddEdge` (`0x1EE230`, index and array exchanged),
  its caller, `_ScopeTraceMerge`'s caller (`0x1EC750`) and `TriStripStripTris` (`0x1EE830`): there the arguments of the last call set the
  order of two stack slots, because of two spilled variables the one whose last use is earlier gets the lower slot.
- Solve the small static functions first. Their registers are fixed by their own bodies, and callers of 700 bytes follow
  (`TriStripMarkTriUsed` `0x1EE440` took `TriStripFollow` from 84 to 31 differing rows).
- Macro or `static __inline` function is a difference: an inline function evaluates its arguments once, in front. `_ScopeTraceGetRoot`
  (`0x1EC040`) has to be a function, `_ReqGetEntry` (`0x1EC0B0`) a macro.

**Branches that end alike.** The compiler joins equal ends, and what it chose before that stays visible. If only registers near a common
end differ, write the end into each branch: `RwFreeListFree` in both arms (`TriStripJoin` `0x1EF060`), `if (a) { if (b) X else Y } else Y`
for `if (a && b) X else Y` (`TriStripFollow` `0x1EE540`), and a `return` of its own in the innermost block (`WorldLightSync` `0x1EFBC0`).

**Variables**
- A variable that is used again later for something else keeps its own register or slot. Two uses of one variable in the source gave the
  game's `mov eax,..; mov edi,eax; mov [..],edi; mov [..],eax` in `0x1EE830`.
- `if (x) v = 0; else v = 3;` stores directly; `v = x ? 0 : 3;` can go through a stack slot of its own and make the frame 4 bytes bigger.
- An address that is computed into a local before the stores (`indices = (RxVertexIndex *)(entry + 1)`) moves the loads behind it
  (`0x1EF2D0`).
- A pointer to a struct inside the object (`&atomic->interpolator`) gives `and [mem],imm` (`0x1ED410`).
- Indexing `planes[i]` and walking `plane++` differ in the base of the loop's address: the game's `+0x11` in `0x1EFDC0` is the index form.
- `list[list[n]->bin]->next` for `node->next` is visible as a load through the register of the first comparison (`0x1EE440`).

**Lists.** In the `ForAll` functions (`0x1ED7C0`) the object is computed in front of `next`, and the loop returns instead of breaking.
`do { } while` stands where the first item is known to exist (`0x1EC920`). `while (n-- > 0)` gives `jbe`, `while (n--)` gives `je`.
`p = &a[count++]` and a `count++` at the end place the store differently (`0x1ECA60`).

**Sums of products** in separate statements: `d = x * nx + y * ny; d += z * nz; d -= dist;`. The last two operands of one long sum are
evaluated first, so one expression gives another order (`0x1ED570`, `0x1EFDC0`).

**A test that is made twice.** VC drops the second of two equal tests. In `WorldSyncCamera` (`0x1EFDC0`) the game tests the sign of one
float twice. An int cast in the first and a union in the second keeps both, but the first then jumps past the second instead of to it
(`0x1EFF58`, one byte). With a constant local in the second test (`(sign < 0) != no`) the jump is the game's, without volatile (rw3a).

**DIFF with `0 rows` in `--show`** was such a jump: the same instruction with another target. Compare the bytes.

## Rules from the Xbox driver (rw2c)

Seven files written from the disassembly (`src/renderware/driver/xbox/`: `xbcache xbrendst xbraster xbdevice xbmemory xb2drend xbsprite`),
99 of 101 functions match. The driver's structures are in `xbdriver.h`, the state caches in `rwxbox.h`, the public enums in `rwrender.h`.

**D3D in this code**
- The driver is plain C against `d3d8.h` and `d3d8.lib`: the calls go to `D3DDevice_*`, `D3DTexture_*`, `D3DResource_*`. The header's C
  forms (`IDirect3DTexture8_GetSurfaceLevel(tex, 0, &surface)`) expand to those calls. Both forms call the same function, but the header's
  form takes one more temporary register, which moves the later choice of EAX, ECX and EDX (`0x1E74C0`).
- The header's `Create..` functions return `D3D_OK` or `E_OUTOFMEMORY` after a test for NULL, and VC does not fold that with `FAILED()`.
  The game tests the pointer itself: `IDirect3DDevice8_CreateCubeTexture(.., &p); if (!p)` (`0x1DC940`, `0x1DCB00`).
- `result != D3D_OK` gives `je`/`jne`, `FAILED(result)` gives `jge`/`jl`.
- `xgraphics.h` leaves out `XGSetPaletteHeader` unless `_XBOX` is defined. Without the prototype it is taken for `__cdecl`, and the
  only sign is a missing `add esp` (`0x1DC9B0`).
- Vertices in the push buffer are written through the push pointer itself, `((Vertex *)push)[n].x = ..`, then `push += size`. A vertex
  pointer of its own gives another register (`0x1E6EB0`, `0x1DDB40`).
- The copy with `movntq` in `0x1E6490` (at `0x1E64C5`) is inline assembly in the original; its 16-aligned locals give `and esp,-16`.
- A float passed as a state's value is `*(const RwUInt32 *)&value`.

**Parameter order of a static function, once more.** `_rwXbRasterLock` (`0x1DBDE0`) kept its flags on the stack instead of in EDI in hundreds
of forms of its own body. With `flags` as the last parameter of the static `lockLevel` (`0x1DBD90`) it matched at once. `lockLevel` matches with either
order, so a match of the callee does not prove its parameter order: try the orders when a caller only differs in where a value lives.

**Branches and returns**
- `if (n)` in front of a counted loop with only one test in the code: `if (n) { i = 0; do { .. } while (i < n); }`.
- `break` in a case and one `return TRUE` behind the switch, or `return TRUE` in the case, decides which cases share the last
  `mov eax,1` and where registers are saved (`0x1E7790`: all `break`; `0x1DE3C0`: a mixture). `mov eax,1` at the top of a big switch is
  `RwBool result = TRUE;` with `return result;` (`0x1DA760`).
- Cases with equal bodies, each written out, keep their own targets in the compare tree (`0x1D7180`).
- `if (f & A) x = 8; else if (f & B) x = 8;` keeps two tests; `(f & A) || (f & B)` is folded into one test of both bits in some places
  and not in others (`0x1DC3C0` against `0x1DC9B0`, `0x1DCDC0`). With `(byte << 8)` read into a local first, the pair stays (`0x1DCDC0`).
- One `return` behind an `if`/`else` is copied into both arms by the compiler (`0x1E44E0`). An expression that stands in both arms and is
  hoisted is not the same as one in front of them (`0x1D9D40`, `0x1E3BD0`).
- In `0x1E41B0` the `return NULL` stays inside the loop only as `for (;;) { if (!x) { ..; continue; .. return NULL; } break; }`.

**Order and registers**
- `cmp reg,[mem]` is `if (param != cache.x)`, `cmp [mem],reg` is `if (cache.x != param)`.
- `x = -(a * b)` and `x = 0.0f - a * b` order the operands of `mulss` differently (`0x1DD910`).
- In a block of member copies the loads do not follow the statements. The stores do (`0x1DD670`).
- `size = 0;` as a statement behind a call, or as an initialiser in front of it, decides whether the arguments 0 of that call are
  `push 0` or a zeroed register (`0x1DC760`).
- `width = a >> i; if (!width) ..; height = b >> i; if (!height) ..` differs from computing both first (`0x1DC760`).
- A plugin offset read into a local in front of a test moves its load in front of the test (`0x1DD7F0`).
- `&raster->width` in a local, read as `[0]` and `[1]`, moved the load of `raster` in front of that of the next parameter (`0x1DCED0`).
  It is the only form found for that, not a proven original.
- `static` variables whose address is never taken are not read again after a store through a pointer; public ones are.
- Small public functions earlier in the file are inlined with `/Ob2`; for a middle-sized one the depth of the call decides (`0x1E3F70`).

**An error of the original.** The function that fills the engine's table (`0x1DE190`) tests `standards->nStandard < numFunctions`, the first
entry's number, where the loop's own entry was meant. The source keeps it.

## Rules from the core files (rw2a)

`badevice baimage bavector bamatrix batextur baresamp palquant`. The status of each is in the notes above its functions.

**Brackets count in float code.** CL 13.10 keeps the brackets around a product or a difference, and orders bracketed terms of a sum
otherwise than bare ones. This decided what thousands of orders of factors and sums did not:
- `0x1DFF10` (matrix product): the plain order x, y, z matches with `((a * b) + (c * d) + (e * f))` for nine elements and
  `(a * b) + (c * d) + (e * f) + p` for the last three. Without brackets 50 to 65 rows differ, depending on the order.
- `0x1E0740` (inverse of an orthonormal matrix): found by a search over the brackets alone.
- `0x1E03C0`: `rightX = (right->x - 1.0f)` matches, `rightX = right->x - 1.0f` has one instruction in another place.
- `0x1E2D30`: `(x & m) | ((a << 8) | (a << 12))` matches, `(x & m) | (a << 8) | (a << 12)` does not. Here the brackets change the tree.

So try brackets first, all terms alike, then the order. The SDK's own macros have many of them. Why brackets matter, and what else has the
same effect: "Rules from the open core files (rw3b)", rule 1.

**Sums and products**
- `z*z + (x*x + y*y)` and `x*x + y*y + z*z` take different registers (`0x1DBB70`, `0x1DBA70`, `0x1E0360`, `0x1E04E0`).
- `_mm_cmpgt_ss(r, zero)` and `_mm_cmplt_ss(zero, r)` are different code. With the root stored first and the rest in one named variable
  after another, `rwSqrtInvSqrt` matches (`0x1DBA70`).
- One local reused for x, y and z in turn is loaded where it is used; three locals are all loaded at the start (`0x1DB620`).
- A sum used once, before the first store, is moved to its use.
- A function that returns a float is x87 code here (`0x1E0360`, `0x1E03C0`).
- `(RwUInt32)real` calls `_ftol2`, `(RwInt32)real` is `cvttss2si` (`0x1E8000`).

**Shape**
- A function called with stack arguments inside its own file is not static (`0x1DF1A0`, `0x1DF570`).
- The order of the pointer increments at a loop's end decides their registers (`0x1DF1A0`, `0x1DFCD0`).
- `0x1DF410` needs `if (a || b || c) { short } else { loop }`: which arm is written first decides the layout.
- A block opened behind some statements is not the same as its variable at the top of the outer block: `0x1E0740` matches only with
  `RwV3d *posOut` declared behind the nine other elements (8 rows otherwise).
- `if (x) { ..; return x; } return NULL;` and an early return lay the ends out differently (`0x1DFE90`).
- `c = 255; if (v < 255) c = v;` and `c = v < 255 ? v : 255` are different code (`0x1E8EF0`).
- An `if` in a loop in front of `cur = next(cur)` or behind it: `0x1E3760` needs it in front.
- `sar` for `shr` and `jl` for `jb` in a counted loop: the counter is signed (`0x1E9B40`).

**An inlined call the game does not inline.** `RwTextureCreate` is called in `0x1E3140` but CL inlines our version. `#pragma auto_inline(off)`
around the callee alone makes the caller match. That proves the caller's code; it does not prove the original had the pragma, and
`tools/gate.py` does not allow it in `src/`, so it is a test only. Around the whole file it breaks five functions: test one callee at a time.
The cause here was `for` in place of `while` in the caller: "Rules from the open core files (rw3b)", rule 6. The file matches without the pragma.

`tools/rwbatch.py` tries thousands of spellings of one function in one object file, some milliseconds each. It needs stand-ins for the
callees, so check every find with `rwmatch.py`.

## Rules from the formats and pipelines (rw2d)

`xbconvrt xbtexdic native xbvtxfmt xbpixelshader xblights xbpipe xbrender nodeXBox*`, all written from the disassembly. 90 of 100 functions
match; the note above each open one says what is left.

**A dead parameter's stack place.** A spilled variable takes the place of a parameter that is not read any more. So its place says which came
first: `0x1F4710` keeps `flags` in a new slot only when `flags = geometry->flags;` stands in front of the last use of `self`
(`data = self->privateData;`). With the two exchanged, `flags` gets the slot of `self`. Seven rows, solved by one line's place.

**More about brackets**
- `(start->x * startScale) + end->x * endScale`, only the first product in brackets, loads and multiplies the first term first
  (`0x1F1E00`). Bare, or with both in brackets, the second term comes first in two of three lines.
- Brackets around the whole argument of an inline function count as well: `f(&r, (z*z + (x*x + y*y)))` against `f(&r, z*z + (x*x + y*y))`
  moved instructions 200 bytes behind the call (`0x1F25A0`, `0x1F2B00`).
- For three vectors in a row (length, cross product, length) try the brackets of each separately; the choices interact.

**Vectors**
- One pointer used for one vector after another (`v = &tangents[i]; ..; v = binormal; ..`) is not the same as a pointer each (`0x1F2B00`).
- `t = &tangents[a]; t->z -= part;` gives `lea eax, [eax + ebx + 8]` and a store through it, `tangents[a].z -= part;` does not (`0x1F25A0`).
- `RwV3dSubMacro` whose y and z are overwritten at once leaves no code, but a dead vector in the frame (`0x1F25A0`).
- The names of locals and `do { } while (0)` against a plain block made no difference in these functions.

**Floats and integers**
- `rwInt32FromReal` is an inline function with `__asm cvttss2si eax, x` and no return. An `__asm` block that uses ESI and EDI forces the EBP
  frame (`0x1F1770`).
- Floats copied as integers are `*(const DWORD *)&v->x` (`0x1EB9F0`).
- `(RwUInt32)(x >> 8) << 8` with a signed `x` keeps `sar; shl` (`0x1E6A60`).
- `min = (min < index) ? min : index;` is `cmovae`; the loop variable has the array's own type (`0x1F4A50`).
- `for (n = count; n != 0; n--)` with `RwUInt16 n` is `movzx edx, dx; dec edx` (`0x1F1310`).

**Shape**
- `*dest = x; return TRUE;` in every case, or a local that is stored once behind the switch: the compiler copies the tail into each case
  only in the second form (`0x1E48E0`). `function = NULL; switch .. return function;` keeps the 0 in ESI, `return f` in each case does not
  (`0x1E4D70`, `0x1E53C0`).
- Conditional values as arguments are evaluated from right to left (`0x1F3B30`, `0x1F4620`). `push a` or `push b` in front of one shared
  call is `if (..) f(a); else f(b);` (`0x1F5190`).
- A variable whose address is taken anywhere stands in memory everywhere, also as a loop counter (`0x1E67B0`).
- `got = f(..); if (got != size)` and `if (f(..) != size)` load the arguments in another order (`0x1E6A60`). A pointer argument in a local
  of its own lets the compiler join the `add esp` of several calls (`0x1E67B0`).
- A counter of its own in an inner block (`RwInt32 x;` once more) keeps the outer one out of the address (`0x1E59F0`).
- `for` loops over bytes and floats are unrolled four times, `while (n > 0) { ..; n--; }` is not.

## Rules from the last open functions (rw3a)

Functions that were a few registers or one pair of operands away, and stayed there for thousands of spellings. What solved them is that
CL numbers the expressions and temporaries it has met, also those that leave no code. Order of terms and choice of registers follow from
these numbers. So the lever is something that disappears.

**1. Constants in `const` locals.** In C, CL does not fold a `const RwInt32 bit = 8;` while it reads the source, only later. The code is
the same, the numbering is not.
- `0x1EE0D0` (`SortPolygons`): the bits 16, 8, 4, 2, 1 as constant locals give the game's order of the four comparisons. As literals,
  macros or `static const` of the file they come in one other order, whatever the source says. 34 rows became 18.
- `0x1E6EB0` (`drawSprite`): the terms of an integer sum are ordered by the compiler. Order and brackets in the source do nothing, a
  factor `* one` or a term `+ zero` from a constant local does.
- `0x1EFDC0` (`WorldSyncCamera`): `(sign < 0) != no` keeps a second test that is otherwise joined with the first.

**2. A store of a field into itself** (`p->x = p->x;`) is dropped, but takes a temporary with it.
- `0x1DD7F0` (`setCameraTarget`): scratch registers go round EAX, ECX, EDX over the whole function. One such store in a branch moves the last
  `lea` from EDX to EAX.
- `0x1ED410` (`_rpAtomicResyncInterpolatedSphere`): one on `center.x` moved XMM2 and XMM3 and the last sum. It is no longer needed: the vector
  macros had wrong brackets, and with the corrected ones the function matches without it (rw3b).
- Not every field works: try each one that the function uses, in each block (`{{;<|>p->x = p->x;}}` with `tools/rwvary.py`).

**3. Write a macro out instead of naming its value.** In `SortPolygons` the raster's format compared three times through the macro
(`rwRASTERFORMAT(raster) == a || rwRASTERFORMAT(raster) == b || ..`) gives `xor edx, edx; mov dl, [edi+23h]` and the game's registers. With
the format in a local it is `movzx` and 18 rows. The compiler joins the three reads itself; this is how the SDK's macros look when used.

**4. `do { } while (i-- != 0)` against a copy of the counter.** `mov edi, eax; dec eax; ..; test edi, edi` in `0x1ECF90` is
`current = i; i--; if (current == 0) break;` in a `for (;;)`. The key in a local of the loop's block fixed the registers of the whole
function (EBX and EBP); the swap is then the file's own macro.

**5. One variable more or less decides how a static function gets its parameters.** In `0x1ECB20` a separate variable for the size keeps
`(n - 1) * 28 + 48` unfolded, but `pipeline` comes in ECX then instead of on the stack.

Forms 1 and 2 are marked ONLY-MATCHING in the source: they give the game's bytes, but nothing says that the original was written so. Look
for a form like 3 or 4 first.

`tools/rwperm.py` runs the source permuter on these files. It found the store of rule 2 in 20 seconds after 12,000 spellings by hand; start
it early.

## Rules from the Xbox pipelines (rw3c)

Ten open functions, eight matched. In all eight the answer was ordinary code, and none needed a trick. Most had been given up after
hundreds or thousands of spellings of the *line that differed*; the cause was a variable or a macro somewhere else.

**1. A macro is a block or a `do .. while (0)`, and that is visible.** With `RwXbSetStageStateMacro` as `do { } while (0)`,
`_rxXbDefaultRender` (`0x1F5190`) was 5 bytes short: `mov esi, 0x800` stood behind a jump instead of in front of it and a second `mov eax, 1`
was missing. As a plain `{ if (..) { .. } }` all of it is right. Only the last macro of each branch matters. Try both forms for every
macro at the end of a block where constants are loaded at another place or once too often.

**2. An address-taken variable is changed in place.** `f(&written); left = written; left -= 12;` gives `add ebx, -12`.
`f(&left); left -= 12;` gives `sub ebx, 12` (`_rwXbNativeTextureWrite` `0x1E67B0`, 800 spellings of the subtraction before). A constant is
added negatively to a value that was just loaded, and subtracted from a variable that is changed in place.

**3. Pointers for some operands, indices for the others.** Which of the two an operand uses decides the order of loads.
- `0x1F25A0` and `0x1F2B00`: pointers to the three positions, `texCoords[index]` for the rest. Then the six edge components stand in plain
  order. With indices only, that order had cost 16 bytes of frame.
- `_rpXbInstanceColors` (`0x1F2540`): the colour through `const RwRGBA *rgba = &source[i];`, the test with `source[i].alpha`. With the pointer
  in both it is one byte too long. This is how a macro used on `&source[i]` looks.
- The normalisation takes its vector through a `const` pointer of the macro.

**4. Pointers that go to a call belong in locals.** In `0x1F43B0` they decided the order of the arguments and the register in which the static
function gets a parameter. With `geometry->texCoords[i]` in the loop, `geometry` itself is advanced in ESI, so it comes in EAX. With
`texCoords` in a local it comes in ESI. 187 rows, then none.

**5. The increment stands where the statement stands, if the array has an index of its own.** `dest[n]` with `n += 6;` behind `vertex++`
puts `add` there and the counter's `inc` last (`0x1EB9F0`). `dest[i * 6]` or a pointer puts it elsewhere.

**6. Build a packed colour in steps.** `color = (a << 8) | r; color = (color << 8) | g; ..` gives `movzx edx, red; mov dh, alpha`. One
expression shifts alpha (`0x1F2540`).

**7. Read the value again instead of using the copy.** `current = p->x; Set(p->x);` against `Set(current)` moves the scratch registers of
the rest of the function by one (`0x1F5190`).

**8. After a change of a shared macro, look at the private copies.** `xbvtxfmt.c` had its own cross product and normalisation, tuned
against wrong brackets in `rwplcore.h`. When those were corrected its functions got worse (16 rows to 44), but with the corrected macros the
answer was found in seconds.

**How to search.** Leave the other functions of the file in, or at least all that the function calls. The compiler looks into them: without
the body of `_rwXbNativeTextureGetSize` its pointer argument escapes, and every result for `0x1E67B0` was wrong. Vary the structure
(pointer or index, local or not, macro form) in all places at once and at random. Then take the choices of a match back one at a time:
of nine, two were needed. Five of the matches came after 36 to 1,500 variants of the right structure; `0x1F25A0` took about 70,000 in several
rounds.

The two that stayed open, `0x1F3D40` and `0x1F34F0`, are solved in the next section.

## Rules from two files that hung on one function each (rw3d)

`xblights.c` (`0x1F3D40`) and `xbvtxfmt.c` (`0x1F34F0`) are complete. Both answers are ordinary C, and in neither was it the line that
differed. About 900,000 and 440,000 spellings had not found them. What found them was reading the compiler's decisions from a plain compile
(3 s a time, `tools/rwtrace.py`), then trying the few forms that change exactly that decision.

**1. Loads at one spot in the wrong order: count the locals that leave no code.** Behind the light loop of `0x1F3D40` the four sums are read
back from the stack. The register allocator puts these loads in, one for each value it splits, in ascending order of an internal number.
A split value takes the number of a value that was given up before, the last one first, and new numbers when none is left. A value is given
up when it was merged with another (`end`, a copy of a pointer) or when its uses went into addresses (`const RwRGBAReal *c = &light->color`).

| Locals that leave no code | Order of the four loads |
|---|---|
| `end` | red green blue alpha |
| `end` and a pointer to the colour in one branch | green red blue alpha |
| `end` and a pointer in each of the two branches (**match**) | blue green red alpha |

So the wanted order says how many such locals the original had. Here it was one pointer per branch. This is the way to find a variable
that no instruction shows.

**2. An inlined function with one `return` differs from one with two.** `_rpXbVertexComponentSize` as `if (..) return 4; return n;` and as
`if (..) size = 4; else size = n; return size;` is the same code by itself. Where it is expanded, the second form has a join of its own in
front of the caller's join. In `0x1F34F0` `format`, which had lost its register, is loaded again there, and a jump to that short block is later
replaced by a copy of it. With two returns the load stands in both arms from the beginning, and equal instructions that can open two arms are
moved in front of the test. That happened three times over, so one load was left, in front of the test of `positions`.
Sign: the game loads a value in each arm, or copies it (`mov ebp, ecx`), where ours loads it once and early. Try both forms for every small
function the file expands. The change is made in the small function, not in the one that fails.

**3. Change a running pointer once, behind the `if`.** `offset = f(); .. else offset = g(); mem += offset;` (or `mem += c ? f() : g();`), not
`mem +=` in both arms. The effect is not in the arms: every extra change of `mem` raises its rank (113 against `header`'s 99; changed once per
block 81 against 103), and the two exchange ESI and EDI in the whole function.

**4. A size that is used once may still have had a name.** `size = stride * count; Create(size);` against `Create(stride * count)`: the named
value is given a register like any variable, the unnamed one takes the next scratch register of the ring EAX, ECX, EDX. Every scratch register
behind it moves by one. Sign: many rows that differ only in EAX, ECX and EDX, from one call on.

**How to search with the compiler open.** `tools/rwtrace.py` has two switches that change a decision inside the running compiler. They are for
measuring only and give no source.
1. `--colour` lists the values in the order in which they get registers, with their rank and what each got. Find the first one that is wrong.
2. `--keys header+30` raises a value's rank. When that gives the game's code, or all of it but one spot, look for a source that moves this rank
   and leave the rest alone.
3. `--nohoist` leaves out the moving of equal instructions in front of a test. With one such step left out `0x1F34F0` was a match, before the
   source form was known. So the form was right except for that step, and ten forms of the small function were enough.

## Rules from the open core files (rw3b)

`palquant bamatrix bavector bamemory bacamera baresamp batextur`: functions that differed in registers and in the order of float operands.
All fifteen were solved.

**1. CL numbers the values, and the order of operands is that number modulo 4.** While it walks through a function, CL gives every new
value a number. Of the two operands of a float `+` or `*` it loads the one first whose number is larger *modulo 4*. A tie is decided
otherwise, often by the order in the source. This holds for operands that are used more than once; very small functions keep the source's
order. What each construct adds to the count (measured with test functions, not read from the compiler):

| Construct | Count |
|---|---|
| Load at offset 0 of a pointer, at another offset | 2, 3 |
| The same load again, a constant, code that is dropped | 0 |
| Float operation, also a negation | 1 |
| Conversion of a byte to float | 2 |
| Each pair of brackets around a float operation or a conversion, `((RwReal)(x))` | 1 |
| Brackets around a variable, a load, a parameter or an integer operation | 0 |
| Store or struct copy to memory at offset 0, at another offset | 1, 2 |
| A local that is assigned once | 0 |
| `+=`, `*=`, the second assignment of a local | 1 more |

What follows from it:
- Everything in front of a line decides its order. Exchanging the two factors of the line itself does nothing.
- Four pairs of brackets are the same as none (`0x1DB2C0`, 1,000 variants). This is why brackets worked in the older sections.
- One `+=` in place of an `Add` macro, or one local more, turns every pair behind it. A function that is wrong all over can be one step away.
- In a product the operand with the longer address is counted first, else the right one. `scale = camera->viewOffset.y; .. * scale` counts the
  scalar first, `.. * camera->viewOffset.y` counts it last.
- For `p->field * x` the number of the *address* `p + offset` counts, and an address keeps the number of its first appearance. So the first arm
  of an `if` decides orders in the arms behind it. In `0x1E7B20` one order was wrong all over, and only the brackets in the first arm's four
  lines, or something in front of them, repaired it; those of the other arm changed nothing.
- A file's own macros have brackets too. `baresamp.c` matches with `((RwReal)(((RwReal)(x)) * ((RwReal)(1.0 / 65536.0))))` for a fixed point
  number and `(((RwReal)(i)->red) * (1.0f / 255.0f))` for a component. With one pair around the first product the best was 44 rows.

**2. The vector macros have these brackets.** `Scale` and `IncrementScaled`: one pair per product. `Add` and `Sub`: one around the sum.
`CrossProduct`: one per product. `DotProduct`: two per product, two around the first two products, two around the whole. All are
`do { } while (0)`. With them in `rwplcore.h`, `0x1D88E0`, `0x1D8A80` and `0x1D8FA0` match from plain source, and `0x1ED410` matches without
its store of a field into itself. So use the header's macros and write no private copies.

**3. Take RenderWare 3.7's locals, scopes and order first.** Also what looks useless:
- `0x1E90C0` needs `RwInt32 shift = 8 - QuantDepth;`, which nothing reads.
- `0x1EA320` needs `RwRGBA *color` in each loop and `palette` inside its case. `f(&palette[*src++])` without the local cost 233 rows.
- `0x1D7D90` went from 313 wrong rows to 29 with 3.7's shape: `-viewOffset.x` in a local, one temporary changed in place, and a loop with
  pointers to the near and the far corner declared inside it.

**4. Single points**
- `for (i = 0; i < 4; i++)` with `T *p = &a[i]; T *q = &a[i + 4];` in its body is unrolled completely, with constant addresses. With pointers that
  run along (`p++`) it stays a loop (`0x1D7D90`). So a function with four equal parts may have been a loop.
- Both products of a cofactor have their factors in the order of the rows (`0x1E0130`).
- Base and index of `bitmap[byte]` follow the order in which the two variables get their values (`0x1E0B40`).
- Loops over points are `while (--num >= 0)` (`0x1DB2C0`, `0x1DB6D0`). A by-value argument copied to a local changes the order (`0x1DB6D0`).
- A reciprocal declared at the top of the function and one in a block share different stack slots (`0x1D7D90`).
- One value that goes to two slots or two registers at the top is two locals: `RwReal scale = v; RwReal length = scale;` (`0x1E7B20`,
  `0x1E7DB0`). `length = v; scale = length;` is 47 rows.
- A pointer that is moved to the middle of its struct (`add edi, 2`, then `[edi - 2]` to `[edi + 1]`) was an array index, `pixels[column]`, and
  no running pointer (`0x1E8000`). `rwtrace.py --keys` showed it: with another key for one value only these rows were left.
- `_mm_cmpgt_ss(x, _mm_setzero_ps())` in `rwInvSqrt`, not `_mm_cmplt_ss(0, x)`.

**5. Compare the operand orders, not the rows.** `rwmatch.py` counts rows, and one pointer in another register makes a hundred of them. A
script that writes every float operation of both versions as an expression, and says which operand the game loads first, showed 1 wrong
order of 176 where `rwmatch.py` showed 166 rows. Then add 0 to 3 pairs of brackets in one place at a time: the place where one pair repairs
everything behind it lacks one step, and an ordinary statement that costs one step is the answer. The brackets are only the probe.

One function keeps them, `0x1D7D90`. With the header's macros everywhere 3 of its 176 orders are wrong. It matches with six statements for
x, y and z written out: three pairs of brackets in four of them, none in two. No macro of RenderWare looks like that, so the original had
something else there that counts the same. The function is marked `ONLY-MATCHING`; whoever finds the ordinary form should put it there.

**6. How far is a call from being inlined?** `python tools/rwmatch.py batextur --flags "/O2 /G6 /arch:SSE /d2inlT64"` compiles with another
threshold for CL's own inlining (`ltcg-matching-1.md`, "Inliner thresholds scale with whole-program size (esc27; replaces the esc9 "global budget")").
The default lies between 71 and 75. So the lowest number with which CL expands a call says how far the call is from the limit, and whether a
change of the source moves it the right way, long before anything matches. CL weighs a call by the size of the callee and by how often it thinks
the call runs. `0x1E3140` calls `RwTextureCreate` behind three loops, and the game does not expand it:

| Source of `0x1E3140` | `RwTextureCreate` expanded from |
|---|---|
| Three `for` loops in front of the call | 62 |
| One early return less in front of the loops | 59 |
| `RwTextureCreate` with one call more; with 24 more stores that are optimised away | 70; 62 |
| The first or the last loop left out | 83 |
| The first or the last loop as `i = 0; while (i < n) { ..; i++; }` | 93, matches |
| All three as `while`; as `if (i < n) do { ..; i++; } while (i < n);` | 180; 164, both match |

**A call behind a `for` loop counts as running far more often than one behind the same `while` loop.** The code of the loop itself is the same, so
nothing else shows the difference. No flag would have done: `RwTexDictionaryFindNamedTexture` in `0x1E3670` is expanded in the game and needs 71.
What had no effect: 3.7's order of the functions in the file, returns inside loops and branches, the form of the small functions around the call.
This was measured without `/GL` only. Whether LTCG's inliner makes the same difference in the game's own code has not been tested.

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

Of the first 34 files (rw1) all 190 functions match (21,658 bytes), and in all 34 the functions and variables stand in the game's order. One
of them, `0x1D7D90`, matches only with brackets that no macro of RenderWare has (see "Rules from the open core files (rw3b)", rule 5).

For the files written later, `python tools/rwmatch.py` lists what is open, and the note above each open function says why.

## Is my file ready for the link?

```sh
python tools/rwlink.py --check <file>        # obstacles; without any: links the image with this file in it and compares every byte (2 s)
python tools/rwlink.py --list                # one line per file
python tools/rwlink.py                       # all complete files together (10 s)
```

Run it as soon as most functions of the file match. A MATCH of every function says nothing about these points:

| Row | Means | Usual repair |
|---|---|---|
| `FUNCTION` | a function is open, has no source, or has no `// FUNCTION:` line | |
| `PLACE` | a section would stand elsewhere than in the game, or its users disagree about where it is | variables in address order with `= 0` / `= {0}`; add the variable or function that is missing between two others; `static` in or out (public without initialiser = COMMON, outside the file's .bss) |
| `VALUE` | a table, a start value or a string has other bytes | the row names the variable and the offset |
| `STATIC` | a static variable is used from outside the file | it was public |
| `NAME` | one name at two addresses, or two names for one address in two files | take the name of the file that defines it |
| `UNUSED` | no matching function uses the variable, so nothing says where it stands | `// GLOBAL: 0x..` above it, or it is not the game's |

`note` rows stop nothing. Two of them deserve a look: a *static function* used from outside was either public or an equal function of
another object was folded into it (`HRealloc` `0x1E0DC0`, which RenderWare Audio uses too); a name that *is another name elsewhere*
is a folded `return 1` or a wrong name.

## Into the final link

`python tools/rwlink.py` links every complete file of `src/renderware/` into a copy of the game; the result has the original's SHA-1. There
is no list of files: a file finished later joins by itself, of Graphics as of Audio. What is not one of these objects is still copied from the XBE.

How an object finds its place, and what each step needs:

1. **Only whole files.** A file with one open function stays a copy.
2. **The object's sections get their addresses from the game's own code.** The relocation fields of a matching function name every variable
   and constant it uses, and pointers in data lead on. Only a text nobody uses (`$Id`) is searched for. No table of borders is needed.
3. **The sections must then stand one behind the other** as the linker puts them (object order, alignment). `PLACE` says where that fails.
4. **Names.** The copies name our symbols where the game refers into our objects, and define the names our objects need. A static variable
   has no name for the linker, so a copy that refers to one is an obstacle; a static function gets a public name for the link
   (one byte in a copy of the object's symbol table).
5. **Shared constants** are COMDATs, and the linker keeps the copy it meets first. 1.0f (`0x3B168C`), 2.0f (`0x3B1688`), 0.5f (`0x3B1684`)
   and 1/6 (`0x3B19F4`) stand behind all libraries, in the game's own constants: LTCG named them before RenderWare was loaded. So the
   first copy has them, in a section that sorts last (`.rdata$z`).
6. **Commons** (`int x;` in a public scope) stand at the end of .bss. The copy defines them and the object's common symbol joins it. Their
   order has not been studied; they hold no bytes of the file.
7. **Folded functions.** The three `return code;` functions of `batkreg.c` are one function of RenderWare Audio in the game (`0x2087B0`), and `HMalloc`
   of `bamemory.c` is Audio's `0x1FEDE0`. Write `// EXTERN: 0x<address of the function that stayed>` above the body or the declaration; the tool checks
   that the bytes agree. The linker folds equal functions too (`/OPT:ICF`), but which copy it keeps is the outcome of a sort. So the tool changes the
   references in a copy of the object to the function that stayed; nothing uses ours then and `/OPT:REF` drops it.
8. **`$Id` strings.** Write `static const char rcsid[] = "@@(#)$Id: .. $";`: the compiler keeps it although nothing reads it (without `const` it
   lands in .data). The number of `@` differs from file to file. From 64 bytes on the compiler aligns it to 8.
9. **.bss** begins on the largest alignment that any object asks for (8 since `xbrendst.c`), so the copy's part begins there too.
10. **A number that looks like an address** in the middle of one of our functions (`0x1D8800` at `0x233A4`) is none: no object can name such a place.
11. **Names nothing reads.** Every object with floats asks for `__fltused` (it only brings the C runtime's float code in). An object that uses the D3D
    header's `D3DDevice_SetRenderState` has an own copy of that inline function, which the linker drops, but it wants its callees defined.
12. **Functions nothing refers to.** The game's linker dropped unused functions, yet one of RenderWare's has no reference in the image: `0x204670`.
    What kept it is not known. `/OPT:REF` drops ours, so the link names it (`Plan.unused()`). (`0x1F3EC0`, once listed here, is the middle of
    `0x1F3D40`.)

**In the final link of the whole program:** add `--own-rw` to the `finallink.py` command (it needs `--own-data --blob-libs`). It takes the same
complete files, keeps the rest of RenderWare as blobs, and prints how many files are its own. Two things only show up there, because only
there does our game code call RenderWare by name:

- **A folded function that comes from our object.** 15 slots of the game's class tables hold RenderWare's `return 1` at `0x1E8760`. That function is in
  `resmem.c`, so our object now has to win the linker's sort instead of the blob. The tool repeats it 48 times and `linkicf.py` counts out the
  unreferenced COMDATs that make one of them win. Without that, everything behind it stands 0x10 bytes too low.
- **One name for two addresses.** `render/graphicsmgr.cpp` calls `0x1DD490` `RwEngineOpen`; RenderWare's `RwEngineOpen` is `0x1DB150`. Two such
  names link without a message and the call goes to the wrong function: two bytes differed in the first full link. The tool compares our names with
  `config/symbols.csv`, gives ours another name for the link, and prints the pair. The repair is to correct the game's source.

First equal link: 2026-12-27, `build/finallink_rwl`, 84 files (104,236 bytes of code, 13,857 of data), SHA-1 of the original. 128,884 bytes of
RenderWare's code were still copied there.

## RenderWare Audio (rwa1)

`0x1F5670`-`0x20F9AE` and `0x24D5E0`-`0x24DAD2`: 774 functions, 102,897 bytes. Everything in `src/renderware/audio/` is written from the
game's code: no source of it is known, so files and names are ours. The library is plain C (cdecl, static functions with register
arguments, no vtables), not `/GL`. The XBE has no file name, `$Id` or version string of it; the nearest things are the stream chunk version
`0x1C020009` and the strings `rws`, `rws;1`, `rbs`, `wma`, `failed to open stream file [%s]\n` and `Function '%s' not implemented`.

**The map** is `config/renderware_audio_functions.csv` and `_data.csv`, in the format of the graphics half. The borders between files come
from the order of `.bss` (45 files with one exception), `.data` and `.rdata`, and are guesses inside a run of functions without variables.
`config/renderware_audio_fields.csv` lists for each structure offset the functions that read and write it. It follows registers through the
disassembly, so it is a lead: an offset of a structure passed through a call can be missing or belong to another structure.

**Flags:** `/O2 /Ob1 /G6`, no `/arch:SSE` (the range has no XMM instruction). `rwaheap.c` and `rwafreelist.c` need `/O2 /G6` and say so
in a `// RWMATCH-FLAGS:` line. `rwanode.c`: 21 of 21 with `/Ob1`, 19 with `/Ob2`, 0 with `/Oy-`, 14 with `/G7`. `rwmatch.py` takes these
flags for every file under `audio/`.

**How it is built.** Everything is an object of a class with a 128-bit id (`include/renderware/audio/rwaobject.h`). A class has a table of
attributes to set and one to get, each named by an id and a type; an interface is a list of such ids; an implementation joins the two
as an array of (function, index). A sound sets attribute 11 of whatever voice it has, and the Xbox voice's own function runs. To find what a
function in such a table does, look up its id in the table (`0x3C1158`-`0x3C4200`) and in the interface's table.

Rules that decided matches:

- **Class set-up functions** (ten of them, about 570 bytes): `RwaClassSetID(cls, &uuid, NULL); cls->size = ..; RwaClassSetAlignment(cls);`
  and then the functions one by one (`0x1F74C0`, `0x1F8260`).
- **Class open functions:** every failure as its own `if (!x) { RwaClassDestroy(cls); return NULL; }`. The compiler merges the tails
  (`0x1F7700`, `0x1F84A0`).
- **A load from a parameter's stack slot while a register holds the parameter** is another variable in that slot: an uninitialised local
  (`0x1F5C40`: the result is set only if the class has the function), or a result read back through the parameter (`0x2022C0`).
- **A one-argument call as the last statement** became a `jmp` in a function with one parameter and stayed `push / call / pop ecx / ret` in
  one with two or three (`0x202120`, a destructor; `0x201FC0`: one parameter gives the `jmp`, two and three match).
- **An indirect call with an index from a table:** the index in a local of its own first (`0x202210`, `0x202240`).
- **Loops over 16-bit counts:** the count in an `RwUInt16` local; a `found` flag instead of an early return (`0x1FD370`).
- **"Returns FALSE" at the end:** `if (Create()) { open = TRUE; return TRUE; } return FALSE;` (`0x1FD2C0`).
- **The order of two loads from two tables** followed the order of the assignments (`0x1FD770`: 3 rows, then none).

Mistakes of the original that a port should know: `_rwaBufferRingAdd` (`0x202310`) writes through NULL when the ring is full; `_rwaStrnicmp`
(`0x1FE420`) compares the second string with another condition than the first, so digits differ; the begin- and end-frame functions return an
unset value for a class without such a function.

## Rules from the Xbox device and voice (rwaE)

`audio/xbox/`: `rwadevice.c`, `rwaeffectparam.c`, `rwaplatform.c`, `rwaifxboxdevice.c` and `rwaifxboxvoice.c` match in full, `rwavoice.c` in 84 of
87 functions. The flags are those of the rest of the library, `/O2 /Ob1 /G6`. `rwavoice.h` includes the XDK's own `dsound.h`.

- **How often a parameter is used decides its register.** `VoicePan` (`0x20B8F0`) had 177 wrong rows and no order of the parameters helped (about
  1,200 tried). Its last two `switch` cases end in the same four stores; written in both cases instead of once behind the `switch`, all registers
  were right. The compiler merges the copies, so the code does not show them.
- **Order of the parameters of a static function:** it decides which of them stay on the stack, and it moves the registers of the others too
  (`0x20B8F0`, `0x20B610`: `frontLeft` comes in EAX only behind `centre`). Settle the number of uses first, then the order.
- **Absolute value by hand:** `x >= 0 ? x : -x` gives `test ah, 1 / je`, `x < 0 ? -x : x` gives `test ah, 5 / jp` (`0x20B8F0`).
- **A local with `= 0` whose address is passed:** the store stands where the declaration stands. In `if (buffer) { DWORD status = 0; .. }` it comes
  behind the test (`VoiceStop`, `0x20B590`).
- **Setters in line** (`VoiceConstruct`, `0x20CA50`): each one is a block with its own pointers, from the object to its data and back:
  `RwaVoiceData *_data = &(v)->voice; RwaVoice *_v = (RwaVoice *)((RwUInt8 *)_data - offsetof(RwaVoice, voice));`, the value stored through `_v`, the
  flag set through `_data`. Then every setter loads and stores the flags. With the object's pointer alone the stores of the flags merge; with the data pointer alone
  the values are addressed from the wrong register.
- **A test behind a search loop that is jumped over from inside the loop:** the search is an inline function that returns TRUE or FALSE (`0x20B4B0`).
- **Where the failure block stands:** `if (SUCCEEDED(..)) { .. } else { fail; return; }` puts it at the end, `if (FAILED(..)) { fail; return; }` in line
  (`0x20BEB0`).
- **An address kept in a register through a whole function** goes away when the later accesses are in an inline function that takes the inner
  structure (`0x20A540`).
- **Unused `switch` cases keep their jump table** if they set a local, even one nobody reads (`0x20AF70`).
- **`volatile` device flags:** `RwaDeviceData.flags` is loaded, changed and stored back everywhere, where a plain member gives `or [mem]`. The
  voice's flags are not volatile.
- **Float constants:** `static const float` scalars are read from memory, elements of a constant array or structure are folded into literals. `x / c` becomes
  a product with a new literal. `(a / c) * k` is one product, `((RwReal)(a / c)) * k` two. `c > x` loads the constant first, `x < c` loads x first (`0x20B8F0`).

Traps in the tools: `rwvary.py` and copies outside `audio/` do not get the library's flags, so the copy needs the line
`// RWMATCH-FLAGS: /O2 /Ob1 /G6`; a choice that ends in `}` must be written `} }}`; a `#define` between `// FUNCTION:` and the function hides it.
`push 0x3C3E00` at `0x22F72` is a number that looks like an address of this library (`xboxDeviceSetTable`): it is the size argument of
`XPhysicalAlloc`. Such numbers are listed in `config/not_relocs.csv`; `relocs.py` and `rwlink.py` leave them out.

**DirectSound names.** The linker folded equal DirectSound functions, so one address has several names and the names in the library hits are often the wrong
ones. The pseudo-C has the right ones. As called here:

| Address | Function | Address | Function |
|---|---|---|---|
| `0x2F4217` | Buffer Release | `0x2F422D` | DirectSoundUseLightHRTF |
| `0x2F5500` | GetSpeakerConfig | `0x2F551C` | DownloadEffectsImage |
| `0x2F5543` | GetEffectData | `0x2F556A` | SetEffectData |
| `0x2F5594` | CommitEffectData | `0x2F55AC` | EnableHeadphones |
| `0x2F55E8` | GetOutputLevels | `0x2F5620` | Buffer SetVolume |
| `0x2F563C` | Buffer SetHeadroom | `0x2F5658` | Buffer SetMixBinVolumes |
| `0x2F5674` | Buffer Play | `0x2F56B0` | Buffer StopEx |
| `0x2F56D4` | Buffer SetLoopRegion | `0x2F56F4` | Buffer GetStatus |
| `0x2F5710` | Buffer GetCurrentPosition | `0x2F5730` | Buffer SetCurrentPosition |
| `0x2F6038` | Buffer SetFrequency | `0x2F6054` | Buffer SetOutputBuffer |
| `0x2F6070` | Buffer SetMixBins | `0x2F608C` | Buffer SetAllParameters |
| `0x2F60AC` | Buffer SetRolloffCurve | `0x2F60D0` | Buffer SetI3DL2Source |
| `0x2F60F0` | Buffer SetPlayRegion | `0x2F6734` | Buffer SetFormat |
| `0x2F6750` | Buffer SetBufferData | `0x2F7128` | CreateSoundBuffer |
| `0x2F714C` | SetDistanceFactor | `0x2F7170` | SetDopplerFactor |
| `0x2F7194` | SetOrientation | `0x2F71DE` | SetPosition |
| `0x2F7213` | SetRolloffFactor | `0x2F7237` | SetVelocity |
| `0x2F726C` | SetI3DL2Listener | | |

## Rules from the audio sounds and nodes (rwaB)

`core/`: `rwasound rwaobjectref rwasoundmgr rwaif3dvoice rwaifvoice rwaifdevice`; `stream/`: `rwawavequeue rwawavesource rwamixer rwastreamsource
rwaringbuffer rwastreamparse rwaifsound rwaifstreamsource rwaifwavesource`. 11 of the 15 files match in full, the other four miss one function each.

- **A field read again where the compiler could keep it is `volatile`.** `RwaFileStream.flags` and `current2` are written by the file thread. With
  plain members the flags were loaded once in front of a branch and the index once for two tests; with `volatile` both functions matched at once
  (`0x2093B0`, `0x208F20`), after 13 and 20 spellings that had not helped.
- **A value read into a local for a `switch`, but read from memory again in one later test,** keeps two separate tests; with the local everywhere the
  compiler threads the jumps (`0x208710`).
- **Which pointer reaches the private data:** direct offsets `[obj+0x28+n]` are a structure of object and data, or `(RwaX *)(object + 1)`; a load
  of `[obj+0x20]` first is `object->data`. The two mix within one file (`0x2090D0`).
- **A structure copied member by member:** the compiler loads the first three values rotated (source a, b, c, loaded c, a, b) and stores in source
  order. The function that fills the same structure with defaults has the same order (`0x209030` gives that of `0x209590`).
- **Local counters declared in the loop that uses them** decide the stack slots of nested loops: 20 of 27 wrong rows went when the segment pointer and
  the inner counter were declared inside the outer loop (`0x209BF0`). The order of declarations at the top of the function changed nothing.
- **A pointer to a pointer member,** `T **p = &a[i].p; if (*p) *p = ..`, gives `lea` and `cmp [eax], 0`; `a[i].p` written out gives the indexed form (`0x209BF0`).
- **`for (; x >= n; x -= n) {}`** in place of `do .. while` changed the registers and matched (`0x1FC3A0`). A search written with `goto` gives a loop
  without the test copied in front of it (`0x1FC130`).
- **More arguments pushed at a call than the callee reads** (`add esp, 0x10` for two calls): the prototype has an unused parameter (`0x20910A` for
  `_rwaBufferRingRemove`). A function that gets all its arguments on the stack is not `static`, even if nobody outside the file calls it.
- **`push / call / add esp, 4`, not `pop ecx`,** at the end of a function: it returns what the callee returned.
- **Failure exits:** `if (!x) { .. return NULL; }` twice, not one `if (a && b)` or `||`, for class open functions (`0x209910`; `0x1FB960`).
- **A bug kept as it is:** a mixer block is 0x10 bytes larger for each input buffer than its tables (`0x208A30`); sound pan goes out undivided (`0x1FC3A0`).

One function in each of the other four files was still open after this round. All four match now: `0x1FBE70` and `0x208A30` (rwaF), `0x1FFB10` and `0x209BF0` (rwaL).

## Rules from the objects and waves (rwaA)

Package A of RenderWare Audio: classes, types, waves, wave dictionaries, listeners and the background file reader. Files that need small
functions expanded without `__inline` (`rwaclass.c`, `rwatype.c`, `rwawaveformat.c`, `rwawave.c`, `rwafreelist.c`, `rwaheap.c`) name
`/O2 /G6` in a `RWMATCH-FLAGS` line; the others keep `/O2 /Ob1 /G6`.

**A copy of an audio file under `build/` is compiled with the graphics flags.** `rwmatch.py` picks audio's flags by the path, so
`rwvary.py` and `rwperm.py` work with `/arch:SSE` unless the file names its flags. Integer functions do not care, x87 functions do: every
variant of `0x1F7BC0` scored 331 or more while the file itself stood at 17 rows. Put `// RWMATCH-FLAGS: /O2 /Ob1 /G6` into an audio
source with floats before trying variants. Searches on audio's float functions from before that line say nothing.

**Where the failure stands.** The block `xor eax, eax; ret` stands where the source has it.
- At the very end of the function: `if (ok) { ...; return TRUE; } return FALSE;` (`0x1F9CC0`, `0x1F5880`, `0x1F5990`).
- At the end, from several places: `if (ok) { ... } else { return NULL; }` in each of them. An early `if (!ok) return NULL;` stays in line
  (`RwaWaveCreate` `0x1FACF0`, `RwaClassSetAttributes` `0x1F8B70`: 303 bytes became the game's 281).
- In a loop: `goto failed;` with the successful return behind the loop (`0x1F5740`), or `break` out of a loop whose result is tested
  again behind it (`RwaHeapAlloc` `0x1FE710`).
- One result variable, set in the loop and in the `else` of the outer test: `RwaWaveClassSupportsFormat` `0x1FA130`.

**Parameters and copies.**
- A value built in place of a parameter is the parameter itself: assign to it, take no local (`0x1F8E20`, `0x1FDBB0`, `0x1FACF0`).
- A static function whose parameters are copied to locals at the start: the value that comes in a register then has a stack slot of its
  own, and a parameter's place takes the other local. `FileStep` `0x1FCA50` has the signature of the module's callbacks (`void *data`) and
  went from 97 rows to 31 with it, and its two callers matched at once.
- One temporary too many or too few turns eax, ecx and edx round for the rest of the block. `void *file = read->file;` in front of the
  call decided `RwaWaveDictReadPoll` `0x1F70C0`; `RwaFileJob *job = &request->job;` used for one of the arguments decided `0x1FCD40`.
- A function that ends with a pointer in eax, though nothing seems to be returned, returns it: `NullWaveRead` `0x1FC790`.
- CL gives static functions register arguments. One that takes them all on the stack is not static, even with a single caller
  (`0x1FD9A0`, `0x1F6930`, `0x1F6CA0`).

**One structure for a file's variables.** `rwafile.c` reads its variables again after every store through a pointer, and a 2,048-byte
buffer stands at an address that is a multiple of four only. Both come from one static structure whose buffer's address gets out: the
compiler then takes every store for one that can change the neighbours. Single `static` variables gave other loads, merged tails and
the wrong place (`FileStep`: 28 rows to 15).

**A function that CL puts at the end of the object can show a file border.** `RwaWaveDictDestroy` (`0x1F6720`) matched but was emitted
behind the last function of its file (`ORDER` with `--data`, `PLACE` in `rwlink.py`), although the source had it in its place. The cause was
its call of `_rwaWaveDictFreeData` (`0x1F6E40`), which is defined further down: without that call the order was right. The game's order
says that the callee was in another file, and the variables agree, for no `.bss` variable of the file is used from `0x1F6890` on. So
`0x1F6890`-`0x1F7142` is `rwawavedictread.c` now, and all 17 functions of `rwawavedict.c` match in the game's order. The border is a guess all the same, and
`rwlink.py` cannot check it before the 16 rows of `config/renderware_audio_functions.csv` name the new file.

**Statement order that the code shows.** Two updates that seem to have no order do: `src += 2; dst += 2;` against the reverse is five rows
(`0x1FA560`), and the four updates after the copy in `FileStep` are `dst`, `bytesLeft`, `position`, then the local.

**Characters and bytes.** A condition written with `*a` in every place, and the masked value chosen with `?:`, computes in al and moves the
result to cl (`_rwaStrnicmp` `0x1FE420`; a variable for the character computes in cl). A byte swap written with masks on the whole word,
`((*in & 0xFF) << 24) | ((*in & 0xFF00) << 8) | ...`, gives the byte loads `mov ah, [..+2]` and `movzx eax, byte [src+3]` (`0x1FFD80`).
Byte pointers do not.

**Floats without SSE.** `((ax*bx) + (ay*by)) + (az*bz)`, every term in brackets, makes the x87 code start with y. Without the brackets it
starts with x (`0x1F79B0`; it is RenderWare's own `RwV3dDotProductMacro`, see "rwaH"). A value stored, compared and stored again is
`m = expression; m = m < 0 ? 0 : m > 1 ? 1 : m;`; written with `if` it stores constants (`_rwaPhysListenerHear` `0x1F7BC0`).

**Two values in one stack slot can be one variable.** In `0x1F7BC0` (928 bytes) the scaled distance of one block and the cosine of a later
one share a slot. As two locals they took the other free parameter's place, and every access to it was a row (17 in all). One `value`,
declared at the top and used in both blocks, matched at once.

**Six functions that stood for a long time, and what each hung on.** None of the answers was at the line that differed.

| Function | The difference | The answer |
|---|---|---|
| `RwaInterfaceCreate` `0x1FD5A0`, 5 rows | the `else` block stands behind the function's end | Test the same thing twice. `if (!def) def = alloc(); if (def) { if (inPlace) flags = 2; else flags = 0; ...` The compiler knows on each path how the later tests come out and joins the paths; the arm that is left over goes to the end. An `else` on the first `if` stays in line. |
| `ObjectInitialize` `0x1F5B10`, 12 rows | a parameter in esi for one on the stack | The second loop indexes its array, `list(&getPin[i].x)`, where ours counted a pointer up. The order of the parameters made no difference. |
| `RwaObjectCreate` `0x1F6050`, 2 rows | which of two arguments is loaded first | The order of the static function's parameters. Arguments are computed from the last to the first. |
| `_rwaTypeRegister` `0x1FDE10`, 47 rows | members are copied to the stack before a call that is itself an argument | The same: that call is the *last* parameter of the inlined function, so it runs first and the members are read behind it. The inlined function also has a local copy of the parameter whose address it passes on. |
| `_rwaWaveDictReadData` `0x1F6CA0`, 11 rows | eax, ecx and edx turned round | A name for a value used once: `RwaWaveDict *dict = read->dict;` (section "rw3d", rule 4). |
| Class attributes `0x1F8970`, 32 rows | esi and edi change places | The loop over a list inside another structure goes through that structure's pointer, `&attributes->implementations`, not through a `RwLinkList *` local. |

**A form that does not compile is not a form that was tried.** `0x1F8970` was in the list of variants an hour earlier, with a wrong type name;
its row said 9999 like every other compile error. In the same way, a table initialiser `{{&uuid, ...` in the file is read as the start of a
mark by `rwvary.py`. Look at the message of at least one 9999 row before calling a form tried.

**Flags are not the reason for rows that are only scheduling.** The listener files, `0x1F7840` and `0x1FFE00` were compiled with 20 sets of
flags (`/G5` `/GB` `/G7`, `/Op`, `/Oa`, `/Ow`, `/Ox`, `/Ob2`, `/Oy-`, `/arch:SSE` and others): no open function matched with any of them, and
the sets that change the code at all lose functions that match.

The ten functions that were left open here are solved in "Rules from the last open functions of audio's core (rwaH)".

## Rules from the converters and Xbox waves (rwaD)

Package D of RenderWare Audio: `convert/rwaconvert.c`, `xbox/rwasoundheap.c`, `xbox/rwaxboxwave.c`, `xbox/rwawmasource.c`. 60 of 72 functions
match with `/O2 /Ob1 /G6`. No file is complete. `0x204720`-`0x207DE4` is one object: its `.data` has the codecs' tables (from `0x3C29C8`) in
front of the table of converters (`0x3C2B30`), its `.text` has them behind it.

**The order of the declarations decides the stack slots.** The locals declared first get new places in the frame, later ones take over
parameter places that are no longer needed. If a function has the right instructions with other `[esp+n]` or one register exchanged, try the
orders of its declarations before anything else. `0x205AD0`, `0x207820` and `0x2067D0` matched with it.

**Copies of the pointer parameters.** `const RwUInt8 *from = data; RwUInt8 *to = target;` at the start, instead of stepping the parameters,
changes the registers and frees the parameters' places for locals: `0x207760`, `0x207900`, `0x2067D0`, `0x207820`. The reverse also exists:
`targetData = (RwUInt8 *)targetData + *targetPosition;` on the parameter itself, behind the early return (`0x207110`, `0x207430`, `0x207A40`).

**The order of two independent steps is visible.** `0x207A40` needed `from += blockSize;` in front of `to += numChannels * blockSize;` (the
other way round: 17 rows), and in its other half the step of `targetData` in front of that of `data` (3 rows).

**`static` shows in the convention.** The compiler gives a `static` function register arguments, and its callers know what it clobbers. A
function that takes everything on the stack, though only its own file calls it, was not `static` (`GameCubeDecode` `0x206600` and others).

**Equal functions are folded by the linker, not by the compiler.** `_rwaXboxWaveClassOpen` (`0x20E370`) loads `0x20E280` twice for two members, so
the source had two functions. Both stand in the file; the second has `// EXTERN: 0x0020E280` above its body, which tells `rwlink.py` that the game has it
folded into the first (rwaI: the link with both gives the original's image).

**Smaller forms.**
- `position * ((RwReal)a / (RwReal)b)` loads the integer behind the division, `a / b * position` in front of it (`0x204F90`).
- `return size;` in each of four branches, not once at the end (`0x205560`).
- `to[n++] = ...` with a counter of its own puts the set-up of the pointer behind the test of the loop (`0x205000`).
- A search helper with `return` inside its loop is only expanded with `__forceinline`. The locals of an expanded function share no stack
  places, the locals of separate blocks do (`0x2049D0`).
- A one-case `switch` gives `sub eax, 2`; a `switch` over a signed enum gives `jle`/`jg` (`0x20E750`, `0x20EB60`).
- Nested `if`s with `goto running;` share the clean-up exits (`0x20EF80`); `if (SUCCEEDED(x)) { ...; return object; }` puts the last failure at the
  end (`0x20F030`).
- Several text buffers in one local structure keep their order in the frame (`0x20F030`: 29 rows to 25).

**Read the permuter's best before you believe its score.** Its 1 row for `0x24D910` and 5 for `0x20E010` both came from a variable that is
read before it is set. Neither was taken over.

**Open** (9 functions, each with a note in the source): one instruction or operand in `0x204720` and `0x205560`; registers in `0x206F50`;
`0x206600`, `0x206D30`, `0x206E80` and `0x2051F0` have the wrong frame or registers. `0x205D80` and `0x2068B0` were written once and not worked on, so
the order of their declarations is the first thing to try. `0x24D910`, `0x20E010` and `0x20F030` are solved in the next section, seven of the others in
"Rules from the converters, second round (rwaJ)", the last two, `0x2051F0` and `0x206E80`, in "Rules from the last two converters (rwaM)".

## Rules from three audio files that hung on one function each (rwaI)

`xbox/rwasoundheap.c` (`0x24D910`), `xbox/rwaxboxwave.c` (`0x20E010`) and `xbox/rwawmasource.c` (`0x20F030`) are complete. About 5,000 spellings and the permuter
had not found them. All three answers are ordinary C, and each was read from `tools/rwtrace.py` first.

**1. A variable declared in a block is not one that a pointer may point to.** The scheduler exchanges a store and a load only if the two cannot be
the same memory. In `0x20F030` two structures whose addresses go to calls were declared at the top of the function. Then every store to them waited for the
accesses through `source`, and the other way round. In the game they do not wait: `mov edx, [esp+60h]` stands in front of `mov [esi+278h], ecx`, and the zeros
for the structure stand behind the pushes. As locals of a block `{ WMAXMOFileHeader fileHeader; .. }` they do the same: 25 rows to 12, and with the second
structure in the same block 10. `waveFormat`, at the top of the same function, does wait in the game. So it can be told for each variable where it was
declared. Two blocks one after the other share their stack places, one block does not; the size of the frame says which it was.
Sign: `rwtrace.py --sched --edges` names an edge `mem` between `[esp+n]` and `[reg+n]` that the game's order breaks.

**2. The reverse: a store through a named pointer into the structure waits, and makes others wait.** `release = &source->release; release->function = f;
release->data = object;` against `source->release.function = f;`. The code of the stores is the same. But the compiler no longer knows that
`release->data` and `source->numBuffers` are different memory: the `cmp` with `numBuffers` moves behind the stores, and earlier stores through `source` get
one successor more each, so they rise above register instructions 15 rows further up (`0x20F030`: the last 10 rows).

**3. Use the byte itself; do not name its widened value.** `0x24D910` tests the bits of `bits` (`RwUInt8`) in a loop. With `RwUInt32 byte = bits;` in front of the
loop, `bits` is dead before `k = 0` and takes `al`, the first free register. With `bits & (1 << k)` in the loop the compiler moves the widening out of the
loop itself, behind `k = 0`. Then `k` holds `eax`, and `bits` has to take `cl`. 6 rows, and one line less in the source.
Sign in general: a value is in the second free register, so ask which variable held the first one, and extend that one's life.

**4. A register given to the wrong one of two pointers: take uses away from the one that comes first.** In `0x20E010` `wave` had rank 52 and `device` 20, so `wave`
took `esi`. `--keys device+40` gave the game's code. No form of `device` can gain 32, but the last three blocks gave 44 of `wave`'s 52: two ends with
`wave->data = x; return x ? wave : NULL;` each. With the allocation in an inline function that returns the data there is one end, `wave` has rank 17, and the
compiler copies the end into both arms after the registers are given. So **two equal ends in the game's code can be one end behind an inlined function**.
The pointer `format = &wave->targetFormat` was the other half: it keeps the reload of `dataSize` and makes `wave` live from the start.

**Traps.** A template for `rwtrace.py` needs a function in front of the one that is looked at, or it says "never compiled". In a `rwbatch.py` template every
combination must compile: one bad alternative sends it into a search for the bad ones that takes minutes and prints nothing. For a function of 1,600 bytes a copy
of the file with `#if` around the alternatives and one compile per `/D` combination was enough (400 combinations in half a minute).

## Rules from the audio streams (rwaC)

Evidence: `src/renderware/audio/stream/` and `xbox/rwathread.c`, 104 of 112 functions. The addresses are the functions where a rule turned a
difference into a match, unless it says otherwise.

**Which file a function belongs to**

- CL writes a function that calls another public function of the *same* file behind the last such callee, although `/Ob1` does not inline
  it. So an `ORDER` line can mean "two files". `_rwaStreamEngineSetUp` `0x200D30` stood behind `_rwaStreamCommandSetPlayState` `0x201F90`;
  with the eight command functions `0x201E70`-`0x201F90` in a file of their own (`rwastreamcommand.c`) the line is gone and no function
  changed.

**Locals and slots**

- Two variables of one type that exchange their stack slots: give each `case` or loop its own variable instead of one for the whole function
  (`0x2006E0`: `item` in both cases).
- A local that is passed by address (`&high`, `&low`) in a block of its own shares its slot with a later loop variable (`0x203080`). When only the
  copy lives on (`start = offset - low; rest = start;`), the loop behind it knows that nobody else writes `rest`, reads the loop's bounds
  once and counts down.
- One spill in another slot, nothing else: work through a second name of the parameter (`RwaBufferPosition *to = position;`, `0x1F9220`).

**Loads**

- The same value loaded twice in a row: the first use goes the whole way (`stream->header->substreams[index].bufferSize`), the second one
  through the local pointer (`0x203080`).
- A member read again right behind its test, without `volatile`: an inline function that gets the member's address (`0x2024D7`).
- What the file thread writes is `volatile`: ring indices, entry flags, the next request. A volatile word that the game reads once although
  it is used three times was copied to a local (`0x202670`).
- A count-down loop where the source seems to say `i < p->count`: the count was in a local (two loops of `0x203910`).

**Blocks and exits**

- A search with `found = TRUE; break;` keeps the "not found" block in place; a `goto` out of the loop moves it to the end and turns the loop
  round (`0x201500`).
- An exit that is written once behind an `if` / `else` is copied into both ways by CL (`0x202EA0`). The other way round, one store behind the
  `switch` instead of one in every case changes which parameter gets a callee-saved register (`0x201B60`: 19 rows to 4).
- An unrotated loop with a call: `do { x = f(); if (x) g(x); } while (x);` (`0x203290`).
- The order of the zero initialisations decides whose register holds the zero (`0x201500`).
- A failure that frees with another register than the common one has its own `RwaFree(..); goto failed;` (`0x201B33`).

**Working method.** For small functions `rwperm.py` gives the hint and not the source: `0x1F9220` matched with an unused second name of a
parameter, and using that name everywhere is the plain form that matches too. `rwvary.py` copies need the first line
`// RWMATCH-FLAGS: /O2 /Ob1 /G6`; without it an audio function is compared under the wrong flags and every form looks equally bad.

**Errors of the original**, kept: `0x202700` tests a block size for 2, 4, 8 and 16 in the wrong order, so it always copies in units of two bytes
or one; `0x2011B0` does not free its list of converter classes when it succeeds; `0x2043F0` puts the default allocator into the parameters after they were copied;
`0x1F9170` copies a segment's name but leaves the pointer at the caller's.

The eight functions that were open here match: seven since "rwaK", `0x2011B0` since "rwaN" below.

## Rules from the last open functions of audio's core (rwaH)

Ten functions, each of which held up its file: `0x1F73C0`, `0x1F7440`, `0x1F7840`, `0x1F7AF0`, `0x1F80B0`, `0x1F8130`, `0x1FFE00` (x87 code), `0x1FE590`,
`0x1FE900`, `0x1FAE90` (registers). All ten match, and with them every file of `audio/core/` is complete. One needs an `ONLY-MATCHING` form.

**1. A pair of brackets is also a step for the scheduler.** "rw3b", rule 1, says that each pair around a float operation adds one to the count that decides the
order of factors. `rwtrace.py --sched` shows why, and two more effects. In the intermediate code a pair of brackets is a move of its own (`op 269` in the listing).
It leaves no instruction, but
- it takes a place in a cycle, so what waits for it comes one cycle later;
- it counts among the 81 steps after which the scheduler begins a new region, and nothing is moved across that border.

`0x1F7840` had the second kind of error. The game's code shows where its second region ends, and up to there ours had 30 of the 162 steps too few: 5 for each of
six dot products. RenderWare's `RwV3dDotProductMacro` has ten pairs of brackets where our own macro had five. With RenderWare's it matches.
Sign: the rows that differ are the same instructions in another order, and they stand near one or two places in the function.

**2. Use RenderWare's own macros in audio code too, and change all of a function's macros together.** In `0x1F7BC0` the dot product alone made more rows wrong. With
`RwV3dSubMacro` and the cross product replaced as well, it was right. `0x1FFE00` is `*length = RwV3dDotProductMacro(v, v);`: twelve spellings with single brackets left
12 to 15 rows.

**3. The audio library has a cross product of its own, in two steps.** `o->x = ((a->y * b->z)); o->x = (o->x - ((a->z * b->y)));`, two pairs around a product and one
around the difference (`RwaV3dCrossProduct` in `rwabase.h`). Seven functions use it. Of 6,144 spellings as one expression none matched the two setters and the two
constructors `0x1F71B0` and `0x1F7AF0` together; of 1,200 in two steps this one did. It does not help the two camera functions with a cross product, `0x1D7D90` and `0x1D8A80` (128 variants).
Put all functions that share a macro into one `rwbatch.py` template: a spelling that matches only some of them is not the library's.

**4. A result variable keeps the others out of eax.** `void *mem = NULL; .. mem = entry + 1; .. return mem;` in place of `return entry + 1; .. return NULL;` took
`0x1FE590` from 56 rows to 9. The variable lives through the whole function and wants eax, because it is returned. Values that live at the same time
count that wish as a cost and take ecx, edx, esi. Sign: ours gives eax to the first long-lived value, the game leaves eax to short ones.
`--colour` shows it as `cost eax:2`. Changing a rank with `--keys` had repaired only half of the rows.

**5. A name can cost a register as well.** What was left of `0x1FE590` was two names too many. The game reads `cur->next` again at every place, and it computes
`size + sizeof(RwaHeapEntry)` both times. A local `next` is loaded while `cur` is still in use, so it cannot take over its register; the local `needed` turned
the two registers of one `lea` round. This is the reverse of "rw3d", rule 4. If a form has the right values in the wrong registers, also try it without the names.

**6. Look for the function's twin first.** `0x1FE900` is RenderWare Graphics' `_rwFreeListAllocReal` (`0x1E0A10`) line by line, with one byte more per block. It
matched at the first attempt. Before that it stood at 51 rows with two inline functions that had been invented for it. Audio repeats the algorithms of
the graphics half for free lists and linked lists.

**7. A value with a register but only one use had another use.** In `0x1FAE90` the game loads `size` for a call into eax and `data` into ecx. Ours had it the other
way round, 7 rows. `size` lives in memory at that point. A value that is read there once gains nothing from a register and gets a scratch one (EAX, ECX, EDX in
turn) after all others. The next scratch register behind the call was ecx in the game and edx in ours. So in the game `size` had not taken a scratch register. It had one
of its own, given out before `data`'s, and there must have been a second use whose code is gone. A test with two equal branches is such a use:

```c
if (size > offset) { lastPosition = offset; lastWave = wave; } else { lastPosition = offset; lastWave = wave; }
```

The branches are joined and the test is deleted only after registers are given out. The form is marked `ONLY-MATCHING`; what the original tested is not known.
Everything else tried for a second use is removed earlier and changed nothing: copies of `size` in one branch or in both, also with another type, its address passed to an
inlined function, `size = c ? size : size`, equal branches that hold only such a copy, a maximum or minimum of `size` and `offset` that nobody reads, and an empty `if`.
The branches must hold stores to memory. A template with nine places and
thirteen conditions (468 forms, one second) showed which place and which two values count.

**8. A result stored in a parameter's place is that parameter.** A local may use a stack parameter's place only if the two never live together. By the lists of
`rwtrace.py --slots`, a local that is written in the same block in which the parameter is read for the last time counts as living together with it. So
`newSize = GetSize(.., size)` did not get the place of `size`. It took another parameter's, and the next local made the frame 4 bytes larger. `mov [size], eax` behind such
a call therefore means `size = GetSize(.., size)`.

## Rules from the converters, second round (rwaJ)

`convert/rwaconvert.c`, seven of its nine open functions (26 of 28 match). Each rule names the function it was seen in; most rest on one function.

**1. Integer sums are ordered by variable number, the highest first.** A variable gets its number when the code first mentions it, not where it is
declared, and the sum's result takes over the first operand's register. `IMAEncodeSample` (`0x206F50`) wanted `value - (step >> 1) + difference`. That
order came with `step >> 1` written in both sums, no `step >>= 1`, and no copy of the parameter.

**2. The order of base and index follows the number of the temporary, modulo 256.** `[esi+edi]` or `[edi+esi]`: the larger number is first. `ConvertDepth`
(`0x205560`) had one such pair the wrong way round and needed about 120 more temporaries in front of it. Its twelve loops come from one macro, so
one more local and one more pair of brackets in the macro were enough.

**3. An assignment inside an argument moves the address behind the later argument's push.** `f(from, &(entry = &found[n])->from, TRUE)`: `0x204720`. The
scheduler breaks a tie by the place in the code.

**4. A state shift written in both arms of an `if` differs from one behind it.** `beforeLast = last; last = value;` belonged to the macro for one sample
(`GameCubeDecode` `0x206600`, 78 rows to 19). It changes the ranks and keeps equal products from being moved in front of the test.

**5. A value that is computed once in front of a loop may be written inside it.** `VAGEncodeBlock` (`0x2068B0`) had 29 rows left after about 150,000 variants:
two stack slots exchanged, two products in the wrong order. `scale = (RwReal)(1 << shift);` as a statement of the loop solved all of them. The compiler
moves it out, but behind the addresses it moves out before it, so those are alive while the conversion needs its slot. Sign of it: `lea r,[table+i*8+4]`
stands in front of the `shl`, though the shift belongs to the first statement in front of the loop.

**6. `imul r,r,-28` beside `imul r,r,28` is a value derived from a loop variable.** `left -= n * 28` gives one product and a `sub`. `count = numSamples - position;`
with `position += n * 28` gives both products and two additions (`VAGEncode` `0x206D30`, 85 rows to 13).

**7. The register of a split `add [slot],k` tells the order of the statements.** `ltcg-matching.md` "t6x" describes this ring: EAX, ECX, EDX, ESI, EDI, EBX,
from the end of the block backwards, busy registers skipped, and an addition whose result is in a register takes a step too. `VAGEncode`'s game code has EDI
for `left` where ours had ESI: one step more behind it. Moving `target++` between `position += ..` and `written += 16` gave that step and the match. No
other form of the loop had moved those 13 rows (about 60,000 variants). To see the steps for a C file, set a breakpoint at `0x10785179` with `rwtrace.Job.run`.

**8. A loaded local pins its register against the ones around it.** In `VAGDecode` (`0x206E80`) the filter's number is in EDI because the shift is already
in ECX: the shift is computed in front of the two table reads.

**9. `add r,-2` is `left = count - 2`, `sub r,2` is `count -= 2`.** In `GameCubeEncode` (`0x205D80`, 2,174 bytes) this one line took the search from 149 rows to
the match. `left = numSamples - 2` stands in front of both passes, so `numSamples` itself stays unchanged and the difference gets a stack slot of its own. The
steps before it: rule 5, the target in a local that is set before `from`, and `from = data + channel` written twice (320 rows to 149).

**A trace on a template sees both versions.** `rwtrace.py --choice` finds a function by the start of its name. If the template includes the source file, rename the
source's version to something with another beginning (`#define VAGDecode SrcVagDec`), or the trace shows the wrong one.

`0x206E80` and `0x2051F0` stayed open in this round; "Rules from the last two converters (rwaM)" has their solution.

## Rules from the last functions of nearly complete files (rwaF)

`xbox/rwavoice.c` (`0x20B610`, `0x20BEB0`, `0x20D130`), `core/rwasoundmgr.c` (`0x1FBE70`), `stream/rwamixer.c` (`0x208A30`) and `src/pipe/p2/p2dep.c` (`0x1ECB20`) are
complete. `0x1FFB10` (1 row) and `0x209BF0` (7 rows) stayed open in this round; rwaL solved both (below).

**1. Base and index of an address follow a number modulo 4, and the cause can stand far above.** In `0x208A30` one store had `[ecx+eax+4]` for `[eax+ecx+4]`. About 25,000
forms of that store changed nothing. `rwtrace.py --operands` gave `t#19a > [t#184+0] > 4`: a load through temporary N has the key (N mod 4) * 4000h + 8, a temporary M
has M * 40h, and the larger one comes first. 184h is 0 modulo 4. `memcpy` in place of a struct assignment, 24 lines further up, makes one temporary fewer (183h), and the
function matches. So read the number first. Then change the statements in front one at a time and read it again; most spellings do not move it at all.

**2. A rank can be calculated.** It is the sum over the blocks of N * use, minus N for a block that the value only passes through; both count with the block's weight. N is
the number of values *named* in the block. In `0x1ECB20` `pipeline` had 66 and `j` 60, and `--keys "pipeline@1-6"` gave the game's code. So 6 points were missing, and every
single change could be measured against that. What names a value: a variable whose expression has two operations or more (`size = (n + 3) & ~3;` was worth 2 points and left
the code as it was). What does not: a local for a single load, accessor functions, `do { } while (0)`, jumps, and assignments of a value to itself.

**3. Two equal branches add a use (rwaH, rule 7), and the condition decides whether it helps.** In `0x1ECB20` the store of `slotsContinue` stands in both branches of
`if (entry < j)`. Of the conditions tried at seven stores, those with `j` and `entry` or `node` came to 2 rows. These were the order of two loads: what must be loaded first
is read into a local in front of the test. The form is marked `ONLY-MATCHING`.

**4. Sums that the game does not simplify.** `(n - 1) * 0x1C + 0x30` in the game means that the product was a variable; as one expression it becomes `n * 0x1C + 0x14`, with
any casts (1,728 forms, 4 codes). In `0x1FBE70` four sizes as plain locals were still put together to one expression (1,620 forms, one code). As members of a local
structure they stay apart.

**5. Scratch registers show the order of the source's blocks.** They are given out in turn, in the order that the blocks have at that time. In `0x1FBE70` the clean-up had to
come before the success block, so it stands inside the loop.

**6. A local's block decides its stack slot.** `volumes` in `0x20D130`: declared inside the macro it shares a slot, in the block around it gets its own (86 rows to 18), at
the top of the function it conflicts with too much (106 rows).

**7. All functions match and `rwlink.py` still says PLACE: look at the constants.** In `rwavoice.c` pi / 2 stands in front of `VoicePan`'s other constants. That needs
`PanAngle` as an inline function; with a macro the code was the same and 17 constants stood elsewhere.

**Trap.** In a template a helper between the `// FUNCTION:` line and the function takes the address. Then the tool measures the helper.

## Rules from the last functions of two stream files (rwaL)

`stream/rwawavequeue.c` (`0x1FFB10`) and `stream/rwastreamparse.c` (`0x209BF0`) are complete. In both, the cause stood in front of the row that differed, and
thousands of forms of the code at that row had changed nothing.

**1. A constant that is loaded again behind a loop, though nothing there needs it, tells about the code in front of the loop.** `0x1FFB10` has `xor edi, edi` at
`0x1FFC6B`. The constant 0 is one value from the top of the function to the end. The loop needs its register, so 0 is loaded again at each exit of the loop. The
compiler keeps such a value only if it has more stores than loads:

- A store counts when it goes to memory: a field, or a local that lives on the stack (`result`, `silent`). A compare counts nothing, and neither does an assignment to
  a local that has a register.
- A load counts once for the first one and once for each exit of the loop, here 1 + 3.

With `if (!(flags & SILENT) || numCopied == numVoices) { numCopied = 0; }` it was 4 against 4 and the value was dropped. With `if (..) { numCopied = 0; } else if (..)
{ numCopied = 0; }` it is 5 against 4, and the function matches. The two stores become one instruction after the registers are given out, so the rest of the code is the
same in both forms. The nested form (`if (flags & SILENT) { if (..) .. } else ..`) gives the same code. So count the stores of the constant, and look for an `||` that
can be an `else if`. `docs/RULES.md` (esc50) has this count for the game's code; new here is what the exits of a loop cost.

To see the count, set breakpoints with `rwtrace.Job.run`. The value's balance is at +0x40 of its structure. `0x10782680`: a use (ESI the value, EBP the instruction, EAX
what it counts). `0x1078280F` and `0x10784C21`: a load (EBP the value, ESI the instruction). `0x10782A5E`: EBP is the value that gets its register next. The balance goes up
by one later when a local that takes the constant is moved to the stack.

**2. `T *p = &list[i];` and `list[i].x` written out differ by one step of the scratch ring, and that may show only in the next loop.** With the pointer, the address is made
by an addition in the pointer's own register, and `list` takes no step. Written out, it is a `lea` from a temporary that takes one (EAX, ECX, EDX in turn). In `0x209BF0`
that step gives EAX in the loop over the uuids, so this loop has the same code in both forms, and only the loop over the names behind it differs (7 rows). Both loops had to
be written out together; each alone left 7 rows. The loops over `substreamSizes` and `cues` do need the pointer; where it is declared makes no difference (4 of 108 variants
match).

## Rules from the last functions of the file stream (rwaK)

`stream/rwastream.c` and `stream/rwafilestream.c` are complete. Of the eight functions seven match: `0x1F90F0`, `0x2010E0`, `0x201B60`, `0x202700`, `0x202FC0`,
`0x203610`, `0x203910`. The eighth, `0x2011B0` in `stream/rwastreameng.c`, followed in "rwaN" below.

**1. Same steps, same order, other registers: let the tool say which value it is.** Raise and lower the rank of every value, one at a time
(`rwtrace.py --keys`), and count the rows. For `0x202700` that was 505 runs in 70 seconds. One of them, the widened block size with 300 more, took 153 rows to 13. All
others stayed above 120. Then a finer series gave the range the rank must lie in (457 to about 690; it had 168), and the shares of the rank said what was missing: a block that
uses the value adds N x 2 for each use, a block it only lives through takes N away, where N counts the values used in that block, weighted by the depth of the loops around it.
`tools/rwkeysearch.py` does the search.

**2. One copy in front of an `if` chain can be one use in every branch.** The game has `mov esi, ebp` once, in front of the first test, and `shr esi, n` in each branch.
That looks like `count = blockSize; if (..) { count >>= 1; } else if ..`, and it had stood so at 194 rows. The source is

```c
if (!(blockSize & 1)) { unit = 2; count = blockSize >> 1; } else if (!(blockSize & 3)) { unit = 3; count = blockSize >> 2; } .. else { unit = 1; count = blockSize; }
```

The compiler moves an instruction that all branches begin with in front of the test, but only after the registers are given out. The five uses count for the rank, and one copy is
left (`0x202700`: 7 rows; the order of three declarations did the rest). This is the natural form of "rwaH", rule 7: before you invent a second use, look for one in the branches.
In `0x2010E0` no natural form was found. The counter `i` had rank 26; 36 gives the game's code, 31 and 56 do not. About 14,000 spellings of loop, locals and exits brought nothing,
and in the sample whose ranks were read `i` never rose above 26. Four equal stores in both branches of a second `if (format)` match it (34 rows to 0), marked `ONLY-MATCHING`.

**3. A `goto` to a shared exit changes ranks.** It joins two uses of a parameter into one life. With the failure exits written out, `0x203910` went from 71 rows to 24. The
compiler joins equal ends by itself.

**4. Where the jumps to the plain exit go tells how the branches end.** All conditional jumps to `pop .. ret` go to one copy. `if (c) { a(); } else { b(); } return;` puts that copy
behind `a()`; `if (c) { a(); return; } b(); return;` puts it elsewhere (`0x203910`, 24 rows to 8). `rwmatch.py` counts no row for a jump that goes to another place, so
look at the targets as well. Two relatives: jumps to the copy behind the last `case`, with a copy for `default` alone, are one `if (failed)` behind the `switch` (`0x201B60`), and
a loop whose end repeats the function's beginning, lock and test, is a function that calls itself at its end (`0x203610`, 56 rows to 0).

**5. Two loads of one sum in the wrong order, and the order in the source does nothing:** the numbers of their address temporaries modulo 4 decide, the larger first. A member's
address gets its number at the first test of the member. A member read into a local in front of its test moves the numbers by 3, `x += 16` for `x = 16` by 1 (`0x203910`, 8 rows to 0).

**6. Small forms.** A parameter loaded into a callee-saved register in front of a call and used only behind it is a pointer made from it, `data = &stream->data;` (`0x1F90F0`).
A pointer that steps with the counter belongs in the `for` header, and `x = c; return x;` with one return is not the same as two returns (`0x202FC0`).
`*to = *from++; to++;` gives `inc eax` between the load and the store, `*to++ = *from++;` behind it (`0x202700`). A call's result tested without a name is `test eax, eax`;
put into a variable first it is compared with the register that holds 0 (`0x2011B0`; the game has the first form there).

**How the compiler joins and copies ends** (read in C2.Dll, base `0x10700000`):

- Two jumps to one label with equal instructions in front of them are joined if the equal part, with the 5 bytes of the jump, is longer than 20 bytes (`0x107B7278`,
  `0x107B89A9`). After a join that jump counts as 20 bytes, so more joins with it pass.
- If no code falls into the label, the first pair in the label's list with at least one equal instruction is joined whatever its size (`0x107B6344`, `0x1078EA60`). The
  list stands in reverse source order, with the jumps made by jump threading in front.
- A jump to a block of up to 20 bytes that ends in `ret` or a jump becomes a copy of it (`0x107B4B22`).
- Behind the last register choice, every memory operand of an arithmetic instruction or compare becomes a load of its own. It takes the next free register of a ring over
  all seven, from the end of each block backwards (`0x1078511F`). Behind the scheduler a load that still stands next to its user is folded back into it. Such a register tells
  nothing about names in the source.

## Rules from the last two converters (rwaM)

`convert/rwaconvert.c` is complete: `0x2051F0` (`ConvertSampleRate`) and `0x206E80` (`VAGDecode`) match, in ordinary C, and the link with this file gives the
original's image.

**1. A value that is in memory in the outer loop and in a register in the inner one is a local copy, made in the outer loop's body.** `VAGDecode` has
`mov edi, [esp+10h]` in front of the inner loop and `mov [esp+10h], edi` behind it. The source is

```c
b = beforeLast;
a = last;
for (i = 0; ..) { .. b = a; a = value; .. }
last = a;
beforeLast = b;
```

The first template with these copies had 4 rows. Without them about 160,000 variants (rwaJ and this round) came to 38 rows at best. `a = last` leaves no instruction, because
both have EDX. The encoder of the same format (`VAGEncodeBlock`, `0x2068B0`) had matched before with the same two locals: look at a function's counterpart first.

**2. A rank that is too low says which block names too few values.** rwaJ had found that `--keys data+30` takes the best form from 41 rows to 28: the rank of `data` (398) must rise
above that of `beforeLast` (416). `data` is used in both loops, the other value only in the inner one. Written out, `data` wins only if the outer block names more values than the
inner one, and it had 11 against 13. No spelling of the nibbles or sums tried here changed that. The four values of rule 1 make it 15 against 13: `data` 422, `b` 416, `target` 376,
and the registers are the game's (ESI, EDI, EBX). So read the numbers with `rwtrace.py --shares`, then ask what the block with too few could name. A constant counts too, each different
one once (here 0Fh, 1Ch, 2 and 0Eh in the outer block; a shift count does not). `ltcg-matching.md` "n13x" has the same for the game's code.

**3. Independent statements in front of a loop have an order.** `data += 2;` stands between the shift and the two table reads: 4 rows to 0. Of the 756 possible orders of
the seven statements one matches. A small script can write all of them into one template (`itertools.permutations`); `rwbatch.py --all` then takes 3 seconds.

**4. An index that every arm of a `switch` uses is a local at the top of the loop body.** In `0x2051F0`, `data[frame * numChannels + channel]` written out in each of the four
arms stays in each arm. With `index = frame * numChannels + channel;` as the first statement, the compiler makes two running pointers from it, one for bytes and one for
16 bits, and sets them up in front of the loop, as in the game: 137 rows to 48.

**5. A byte field that is read early is a local, and its type decides the order of factors.** `0x2051F0` loads `target->numChannels` (`mov cl, [ebx+0Dh]`) in front of a division that
does not need it. A local read there took 48 rows to 5. The rest was `mov eax, edi; imul eax, ebp` with the two factors exchanged, which no order in the source moved. The local as
`RwUInt8`, used as it is in loops and products, gives the game's order.

**6. Equal loads moved in front of a test can follow from a register far behind it.** In `0x2051F0` both arms of an `if` read `target->flags`; ours read it once in front of the test,
the game in each arm. About ten forms of the `if` did not help. With `numChannels` in ECX (rule 5) the two arms get different registers, are no longer equal and stay where they are.
So leave such a row alone until the registers behind it are right.

**7. Small forms.** `place -= 1.0f; frame++;` stores with `fstp` and loads again, the other order keeps the value (`fst`; `0x2051F0`). `shr 4; shl 28; sar 28` needs the nibble in a
variable first, `value = *data >> 4; value = value << 28 >> 28;`; as one expression it becomes `shl 24; sar 28` (`0x206E80`).

## Rules from the stream engine's last function (rwaN)

`stream/rwastreameng.c` is complete: `0x2011B0` (`_rwaStreamEngineAddConverters`) matches in ordinary C, and the link with this file gives the original's image.
With it all 775 functions in `src/renderware/audio/` match. Three causes, each on its own:

**1. A test of a value that is always 0 is a flag whose `= TRUE` was jumped past.** The game has `xor eax, eax; cmp eax, ebx; je` twice in a row (`0x201336`, `0x201342`; EBX
holds 0). That had been read as the results of two inlined functions, tested again, and about 33,000 variants went that way. The source is one flag for both loops:

```c
found = FALSE;
do {
    cls = EngineFindNextVoiceClass(classes, cost);
    if (cls) {
        ..
        for (j = 0; j < pins->numFormats; j++) {
            ..
            if (_rwaStreamEngineFindConverters(..)) { found = TRUE; break; }
        }
    }
} while (cls && !found);
if (!found) { .. return FALSE; }
```

What the compiler does with it, seen in the intermediate code in front of every pass: jump threading sends `found = TRUE; break;` behind both tests and deletes the assignment.
From there on `found` can only be 0, but no later pass puts that into the two compares. It is still a variable when the registers are given out, and it gets none. A variable
whose one value is a constant is not stored on the stack then; the constant is set again in front of each use. That is the `xor`.

The form of the outer loop decides whether the tests stay:

| Form | Bytes | Tests |
|---|---|---|
| `do { .. } while (cls && !found);` | 752 (the game) | both |
| `while (!found && (cls = ..) != NULL)`; a loop with `if (found) break;`; two inlined functions with a result | 736 | none |
| `!found` also in the inner loop's condition | 776 or 784 | the flag is in memory |

In the second row the same threading happens, and the same pass then folds both compares. In the first row the code behind `found = TRUE` meets the test of `cls` first, so it is
threaded past `!found` only in a second round over the blocks, and nothing is folded behind that round. (That is what a log of all edges shows; the code that folds was not read.)
So look for a loop condition that tests something else in front of the flag.

Go by the size first. The right form had the game's 752 bytes while 31 rows still differed.

**2. In a loop that moves nodes to another list, the step to the next node can stand between taking out and putting in.** The game computes `node + 4Ch` again where ours used
`link`. With `node = link - 4Ch` the compiler folds the sum back to `link`, but only while `link` has not been set again. So the order is
`next = link->next; remove(link); link = next; add(list, &node->link);`: 54 rows to 38.

**3. EAX, ECX and EDX one step off from some point on: a temporary too many or too few in front of it.** A value that is read once is a temporary and takes the next register of
the ring. A value with a name that is read twice gets its register by rank and takes no step. In the inlined `EngineFindNextVoiceClass`, `((RwaNodePins *)cls->pinTable)->pad10`
was read once into a local. With `pins = (RwaNodePins *)cls->pinTable;` and `pins->pad10` read twice, in the test and for `lowest`, 31 rows went to 0. The order of the two
assignments counts too (2 rows).

**Jump threading** (read in C2.Dll, base `0x10700000`; the pass is `0x10766AFB`, called at `0x1075F94B`):

- It visits the blocks in layout order (`0x10761D9E`) and looks at each successor (`0x10761984`). Unless the first real instruction there is a compare, nothing happens (`0x10761AE5`).
- The compare is worked out with the constants known at the end of the block it comes from (`0x10761F11`). If the result is known, the block jumps past the compare. In `0x2011B0`
  only the block with `found = TRUE` has a known value; the `found = FALSE` in front of the loop is not known at the end of the blocks inside it.
- An earlier round goes from the last block to the first and takes only blocks that end in a conditional jump on the same variable (`0x1076328B`).

**Not found: a natural form for `0x2010E0`.** `GraphEndNodeCreate` keeps its two equal branches, marked `ONLY-MATCHING`. Only `0x2010E0` needs them; `0x2011B0` matches with the
plain function too. About 3,200 more forms were tried, among them one creation function with `from` and `to` that is expanded with `to` = NULL, filling the node in a second function,
results through a variable, and a flag in the loop. The best of them has 39 rows. A needless test of `list` in front of the insertion brings it to 4, so again only ranks are
missing: the counter `i` has 26, `list` has 34, and both want EBP.

**Method.** When a test, a load or a jump is there in the game and not in ours, look at which pass removes it before you try more spellings. A dump of the intermediate code in front of
each of about 60 passes, compared from pass to pass, answers that in one run. Here it showed that the tests go in the pass with the jump threading, so the question became which form
survives that pass: 224 variants, not 33,000.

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
