# rwp1: the PC version runs on the original RenderWare source (graphics half)

**Now original, unchanged:** all 67 C files of `src/renderware/` outside `audio/`. `port/rw/*.cpp`, `rwport.h`, `driver/`, `pipe/`, `plcore/`, `world/` are deleted.
src/ and include/ are untouched. How it is compiled: pc-port.md "RenderWare from the original source".

**Overridden** (`port/src/renderware/src/plcore/`, the original with one function replaced):
| File | Function | Why |
|---|---|---|
| bafsys.c | `_rwFileSystemOpen` | the console's disc paths lead into the game folder or a disc image |
| baerr.c | `RwErrorSet` | also writes the error to the log |
| bamemory.c | `_rwMemoryOpen` | memory on 16-byte borders (the matrix code needs it) and zero-filled (the game reads audio members it never set) |

**Still ours in port/rw:** `names.cpp` (the game's second names for functions, functions that the linker had folded, the hook for interpolated frames);
`os/xbox/osfile.cpp` (belongs to the audio half); `audio/` (next job, `rwp2-plan.md`). Below RenderWare, `port/xd3d` stands in for the console's D3D.

**Mistakes and simplifications of ours that are gone** (none changed a tested picture)
- Pipelines, Im3D and the world library were empty stand-ins; render state calls, 2D drawing, image and raster conversion, raster locks and native textures stopped
  the game with a trap if called; so did finding, reading and naming mipmaps of textures, and destroying a texture dictionary that was not empty.
- The driver answered TRUE to four requests that the original refuses (init pipeline, texture memory size, pipeline request, metrics).
- The video memory manager was replaced by one allocation per request; the purge of resources was missing; the stream module only opened its free list.
- Matrix product, inverse and frustum planes calculated in another order or with an exact root instead of the original's fast one; the view matrix lacked its flags.
- The text comparison without case called texts of different length equal. Errors before the error module was open were dropped.
- The original's own slip in its table of standard functions was not reproduced; fields of the Xbox raster had wrong names.

**Traps:** the 13 of the graphics half are bound; 138 are left, all of RenderWare Audio (0x1F56C0 and up). In the whole program: src 750 -> 766, port 134 -> 131.

**Tests** (`build/port/deburn3_online.exe`, hidden, muted)
| Test | Before | After |
|---|---|---|
| porttest full, against both | 13/13 run; EXACT 65, CLOSE 87, FAIL 16 (own old baseline), KNOWN 3; 0 FAIL against xemu | the same; all 106 rows have the same numbers |
| pictures, byte by byte | | 430 of 430 equal |
| options / saves / online race | pass | 7 EXACT / 11 of 11 / PASS |
| `--noasm` build | | same 106 rows |
| frame time p50 / p95 / p99, 2 runs | 5.77-5.79 / 6.69 / 7.44-7.45 ms | 5.69-5.71 / 6.59-6.66 / 7.53-7.60 ms |
| structure sizes stated in the headers | | 32 of 32 right with the PC compiler |

**Console behaviour not imitated or not known**
- CopyRects from or into a picture that the graphics card drew: not done, reported once in the log. Memory to memory works.
- Fixed-function lighting: such a draw is unlit and reported once. Neither message appeared in the full test.
- Fences and "is this resource busy" always answer no, because a draw copies its data at once. The half-pixel offset with anti-aliasing on is not in
  `GetViewportOffsetAndScale`.
- RenderWare gives freed video memory out again. A later texture at the address of an old render target could show the old picture (`port/xd3d` forgets a target
  only when D3D destroys it). Not seen in the tests; the place to look if a wrong picture turns up.

**Not tested, not done**
- Much of the new code is only linked: the tests do not show that the game reaches the world library's drawing, Im3D or the texture conversions.
- No long soak run, no check on a real Xbox, no look at the picture by a person.
- **Web build:** it stopped before this work, at a layout fix for `include/ai/aidriver.h` in `tools/webbuild.py` that no longer finds its text (types round).
  I added the C files' handling there, untested; the names in names.cpp made with `/alternatename` still need forwarding functions in `port/web/platform/srcaliases.cpp`.
- `portnoasm.py --diff`: 13 of its text patterns are stale since the renames, so it stops. I ran the two new functions on their own: equal bit for bit.
