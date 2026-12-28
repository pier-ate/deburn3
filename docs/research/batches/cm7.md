# cm7: comments of RenderWare Graphics compared with the code

Read in full: all 67 `.c` files of `src/renderware` except `audio`, and the 15 headers directly in `include/renderware`. Nothing left out.
About 42 wrong or misleading comments corrected; 30 functions got a description. `commentcheck.py`: only comments changed.

## Wrong or doubtful names (not changed)
- `rwID_CLUMP` / `rwID_ATOMIC` (`baclump.c` 0x1ED6C0): exchanged for the two free lists; the same in 3.7, so the original's.
- `E_RW_STREAMACCESSDENIED` (0x80000008): RwImageGammaCorrect 0x1DF910 reports it for a wrong image depth.
- `E_RW_PLUGINALREADYREGISTERED`: 0x1E18F0 also reports it when an engine is open.
- `formatConstructor` (`xbvtxfmt.c`) is also registered as the destructor. `CACHEDADDRESS` (`xbmemory.c`): the pages are allocated PAGE_WRITECOMBINE; 0x80000000 is only the virtual view of the memory.
- `CLEARDEPTH` (`xbdevice.c` 0x1DDB40): the corners' `w`, not a depth; the depth is `z` = 1.
- `RwXbDrawIndexedPrimitive`, parameter `numVertices`: the caller 0x1EB9F0 passes the number of indices.

## Likely mistakes of the original (read from the code, none tested in the game)
- World pipelines: 0x1F3260: the full table of 128 vertex shaders grows without moving the later entries. 0x1F4B40: failed instancing leaves
  the owner's pointer to the freed entry; a strip of fewer than 2 indices underflows. 0x1F1310 / 0x1F1250: a failed read or write leaves a
  half filled entry / index pointers that are still relative.
- World: 0x1EFDB0: a destroyed light stays on the world's list. 0x1EE0D0: assumes that a texture has a raster.
- Images, textures: 0x1DF8C0: RwImageCopy crashes on a conversion that is not supported. 0x1E2930, 0x1E2390, 0x1E2480: leaks when palettizing
  fails. 0x1E3140: automipmapped textures are neither gamma corrected nor palettized. 0x1E5470: result image leaked if the palette search
  does not start. 0x1E5870: a failed palette lock leaves the raster locked. 0x1E9E60: when no box can be cut, the rest of the palette comes
  from memory that was never set.
- Frames: 0x1DD330 / 0x1DD200: destroyed frames keep links to root and parent.
- Memory, plugins: 0x1E0BF0: RwFreeListPurge returns freed blocks times the size of an entry, not of a block. 0x1E18B0: compares the plugin's
  size alone with the maximum for the whole object.
- Pipelines: 0x1EAE60: compares the node's outputs, not the number of nodes, with the maximum. 0x1EB320: a failed dependency chase leaves the
  pipeline packed but locked. 0x1EC0B0: when an entry is deleted in the loop, the one moved into its place is skipped. 0x1E83A0: sorting data
  shifted from the first node on; outputs that name a deleted last node stay. 0x1E8640: destroying a locked pipeline skips nodes. 0x1E8B10,
  0x1E8C10: a failed unlock loses the pipeline. 0x1E8B80: at close the global names the default pipeline that is then destroyed.
  0x1EB9F0: `primTypes` has no entry for point lists (6).
- Driver: 0x1DDB40: the colour write mask is set to ALL afterwards, not to its former value. 0x1DD3D0: no depth for A1R5G5B5. 0x1DBDE0: a
  lock only for writing hands out a copy that was never filled and goes back whole, so for a sub raster the rest of the texture is lost; a
  raw lock of a sub raster fails with the lock left on. 0x1DC760: the header's allocation is not checked. 0x1E7790: clearing a camera's
  raster clears the current render target. 0x1E67B0: a texture without raster has a size, but writing it crashes. 0x1E6A60: failed reads
  leak the raster.

## Unclear
- What the 8 of device request `rwDEVICESYSTEMGETMETRICBLOCK + 1` means (`xbdevice.c`); the source of `xb2drend.c`'s vertex shader words.
- `RwIm3DVertex` +0x0C: a normal? No code in the game reads it.
