Batch rw3c: open functions of RenderWare's Xbox pipelines and formats

RESULT: 8 of 10 assigned functions match. Four files are complete and each passes rwlink.py --check on its own (image SHA-1
2b25b18c759f72386917b711291cf2fb79da5d5c; everything outside our file is copied from the original), run after the last header change:
  driver/xbox/xbtexdic.c, src/pipe/p2/xbox/nodeXBoxSubmitNoLight.c, world/pipe/p2/xbox/nodeXBoxAtomicAllInOne.c, world/pipe/p2/xbox/xbrender.c
Not complete, one function each: world/pipe/p2/xbox/xbvtxfmt.c (26/27), world/pipe/p2/xbox/xblights.c (2/3).

OPEN
0x001F3D40 |  630 | NONMATCHING | right size, 7 rows (4 real): load order of four stack slots. A pointer to light->color leaves only two loads exchanged. About 900,000 variants.
0x001F34F0 |  669 | NONMATCHING | source unchanged, 652 bytes, 35 rows. A form with dead statements reaches 16 rows and the game's registers; it is described at the function, not used.

SHARED HEADER CHANGED
  include/renderware/rwxbox.h: RwXbSetStageStateMacro is a plain { } block instead of do .. while (0). All 7 other files that use the header's
  macros were compared before and after: nothing lost. A use as the only statement of an `if` with an `else` behind it would not compile now.

MAP CORRECTIONS (config/renderware_*.csv, generated, not edited; also in rw2d's list)
  0x001F3EC0,(remove row),world/pipe/p2/xbox/xblights.c,lies inside 0x1F3D40; that function is 630 bytes. rwlink --check of xblights may fail until this is done.

FOR OTHERS
  xbvtxfmt.c had become worse through the corrected bracket forms in rwplcore.h (0x1F25A0 16 -> 44 rows, 0x1F2B00 14 -> 51). Both match now.
  Other files with private copies of RwV3d macros are worth another look.

FULL RUN at the end (tools/rwmatch.py): 1270 of 1318 functions match, 32 marked NONMATCHING. The 16 that differ without a mark are all in the
audio files (0x1F90F0 .. 0x20E370), which another agent is working on. I have no count from before my changes to compare with.

UNCHECKED
  - Nothing was run in the game. The four files were linked one at a time, not together.
  - tools/gate.py was not run.
  - Names of locals and macros are mine; that the original was written so is likely, not known.

NEW RULES: docs/research/renderware-matching.md, "Rules from the Xbox pipelines (rw3c)".
FILES: the six .c files above, include/renderware/rwxbox.h, docs/research/renderware-matching.md. Scratch and search tools: build/agent_rw3c/
(srch.py random search, mini.py takes the choices of a match back, ex.py every combination of some places; the first two could go to tools/).

va         | size | status      | note
0x001E67B0 |  675 | MATCH       | the size goes straight into bytesLeft (&bytesLeft), not through `written`: file complete, rwlink --check: image is the original's
0x001EB9F0 | 1130 | MATCH      | the vertex buffer as DWORD array with an index of its own (n += 6 behind vertex++): file complete, rwlink --check: image is the original's
0x001F43B0 |  612 | MATCH       | pointers for the calls in locals (startVerts, endVerts, verts, preLitLum, texCoords, component)
0x001F2540 |   84 | MATCH       | the colour built in steps through a pointer to source[i], but alpha &= source[i].alpha
0x001F25A0 | 1376 | MATCH      | pointers to the three corners (positions), edge components in plain order, only .x for the other axes; NORMALIZE through a const pointer, last line of the cross product bracketed as a whole
0x001F2B00 | 1375 | MATCH       | the same first loop; RwV3dCrossProductMacro in the second
0x001F5190 | 1240 | MATCH      | RwXbSetStageStateMacro (rwxbox.h) is a plain { } block, not do .. while (0); RwXbSetVertexShader(instance->vertexShader): file complete, rwlink --check: image is the original's
0x001F46B0 |   82 | MATCH      | follows from 0x1F43B0: file complete, rwlink --check: image is the original's
