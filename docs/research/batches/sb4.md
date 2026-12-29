# sb4: readability review of RenderWare, the world, the pipelines, images and drawing

44 files reviewed (evidence in `build/coord/reviews_sb4.json`): all 21 sources of `src/renderware/world`, the 10 of `src/pipe/p2`, `baimage.c`,
`batextur.c`, `baresamp.c`, 4 of the driver, 6 headers. Comments, and two error numbers in `xbsprite.c` that got their names. `tools/rwmatch.py`:
1376 of 1376 functions match. No full link was run. The credits are unchanged.

The game itself draws no atomics, worlds, images or RenderWare lights: it uses the cameras, frames, rasters and the driver's `RwXb*` functions.

## Read, not recorded

| File | What it needs |
|---|---|
| include/renderware/rwcore.h | the table of standard functions and the smaller parts compared with their users; images and textures are done |
| include/renderware/rwrender.h | the values compared with all users |

## Not read

- audio: no unreviewed file of `audio/core`, `audio/stream` and `audio/xbox` was read, nor their headers. Of them only these ten wait for
  renames (rv17.md, rwd.md): `rwastream`, `rwaifstream`, `rwaifdevice`, `rwadevice`, `rwastreamsource`, `rwastreambuf`, `rwasound`,
  `rwavoice`, `rwafilestream`, `rwastreamparse`. The others can be read now.
- `driver/xbox/xbmemory.c` waits for `CACHEDADDRESS` (rv16.md); there are no other wishes for renames. `palquant` was reviewed already.

## False or missing things corrected

| Where | Was | Is |
|---|---|---|
| nodeXBoxAtomicAllInOne.c, 0x1F4710 | an entry with morph targets "is filled again each time" | only after a change of the interpolator or the geometry |
| xbtexdic.c, 0x1E6A60 | an address that "does not cache" | the program's view of a physical address |
| xbconvrt.c, 0x1E59F0 | alpha "if a pixel has some" | if one is not opaque |
| xbpipe.c, 0x1F4B40 | lists sorted "for the vertex cache" | probably for that |
| xblights.c, 0x1F3D40 | "the ambient ones among them", without saying of what | the world's lights without a place |
| rpworld.h | `minusCosAngle` "of the cone" | of half the cone's angle |
| nodeXBoxSubmitNoLight.c | the vertex's layout described above an unrelated constant | at the function |
| bameshop.c, xbsprite.c | not said | nothing in the game uses them (MeshopStatic: address searched in the XBE; xbsprite.c: searched in the source) |

## Possible original mistakes, not in original-bugs.md

All only read in the code. A player sees none of them: the game does not use these functions.

| Address | What it does | Probably meant | How sure |
|---|---|---|---|
| 0x1F43B0 | instances morphed vertices without the tangents, also into fresh memory | tangents too, or none with morphing | sure of the code |
| 0x1F4710 | the first atomic that is drawn clears the shared geometry's "changed" flags; others with an entry of their own (morphing) miss the change | flags per entry | sure |
| 0x1F34F0 | tangents are not made anew when only the texture coordinates change | anew | sure of the code, not of the intent |
| 0x1F4B40 | `0x55555555 * 3 + 3` overflows to 2, so a strip of an unknown owner always becomes a list | never a list | sure; no such owner exists |
| 0x1EF950, 0x1EFBC0 | write into a tie without testing that there was memory for it | a test | sure |
| 0x1E6EB0 | a source in rows: half a texel is added to the left and top coordinates, not to the right and bottom | all four or none | fairly |
| 0x1E5AE0 | a normal raster: the format asked for and the image's are joined with OR, which mixes two numbers | one of them | fairly |
