Batch rw2d: RenderWare package D "formats and pipelines"
90 of 100 functions match (the map's 101st, 0x1F3EC0, is not a function). Checked with tools/rwmatch.py; the five complete files also with
rwlink.py --check: each links into the image with 0 bytes different.

FILES (src/renderware/world/pipe/p2/xbox/ unless a folder is given)
  driver/xbox/xbconvrt.c          30/30  complete
  native.c                         8/8   complete
  xbpixelshader.c                  6/6   complete
  nodeXBoxWorldSectorAllInOne.c    5/5   complete
  xbpipe.c                         4/4   complete
  xbvtxfmt.c                      23/27
  nodeXBoxAtomicAllInOne.c         5/7
  src/pipe/p2/xbox/nodeXBoxSubmitNoLight.c  3/4
  driver/xbox/xbtexdic.c           2/3
  xblights.c                       2/3
  xbrender.c                       2/3   the unnamed last object (0x1F4EA0..); the file name is my guess

va         | size | status      | tries | note
0x001E67B0 |  675 | NONMATCHING |  ~800 | one instruction: `sub ebx, 12` in the game, `add ebx, -12` in ours
0x001EB9F0 | 1130 | NONMATCHING |  ~100 | right size; place of `inc edx` in two loops
0x001F2540 |   84 | NONMATCHING |  ~150 | the game puts alpha into DH
0x001F25A0 | 1376 | NONMATCHING | ~30000 | 16 rows (was 189): edge2.x computed later in the game; one product's operands
0x001F2B00 | 1375 | NONMATCHING | ~8000 | right size, 14 rows (was 171): only the place of edge2.x, as above
0x001F34F0 |  669 | NONMATCHING |  ~700 | 652 bytes, 35 rows (was 138): header->vertexBuffer kept in EBP, then `format` loaded again
0x001F3D40 |  630 | NONMATCHING |  ~700 | right size, 7 rows: load order of four stack slots behind the ambient sum
0x001F43B0 |  612 | NONMATCHING | ~4000 | static, takes `geometry` in ESI without saving it; ours in EAX
0x001F46B0 |   82 | NONMATCHING |     - | caller of 0x1F43B0, follows from it
0x001F5190 | 1240 | NONMATCHING |   ~30 | 1235 bytes, 12 real rows: scratch registers behind _rxXbSetMaterial, one more `mov eax, 1`
The tries count compiled spellings. In all ten the meaning was compared by reading only. All other functions of the package: MATCH.

RULES (docs/research/renderware-matching.md, "Rules from the formats and pipelines (rw2d)")
  - a spilled variable takes the stack place of a parameter that is dead by then: 0x1F4710 matched by moving one line
  - brackets around the first product alone: 0x1F1E00 matched; brackets around an inline function's argument count, too
  - one vector pointer used in turn is not two pointers; `t = &a[i]; t->z -= x` is not `a[i].z -= x`
  The brackets rw2a put into rwplcore.h cost these files nothing.

MAP CORRECTIONS (address,name,file,evidence)
  0x001F3EC0,(remove row),world/pipe/p2/xbox/xblights.c,lies inside 0x1F3D40; that function is 630 bytes (rwmatch says 383 because of it)
  0x001F3D40,_rpXbLightsSetGlobal,world/pipe/p2/xbox/xblights.c,adds the world's directional and ambient lights (guess)
  0x001F3FC0,_rpXbLightSetLocal,world/pipe/p2/xbox/xblights.c,fills one light of the device from a point or spot light (guess)
  0x001F1770,_rpXbInstanceV3d,world/pipe/p2/xbox/xbvtxfmt.c,writes one V3d stream only; the map calls it _rpXbVertexFormatInstance (guess)
  0x001F3980,RpXbMaterialSetPixelShader,world/pipe/p2/xbox/xbpixelshader.c,sets the material's plugin field and counts references (guess)
  0x001F4A50,_rxXbMeshGetVertexRange,world/pipe/p2/xbox/xbpipe.c,lowest index and number of vertices of a mesh (guess)
  0x001F4B40,_rxXbInstance,world/pipe/p2/xbox/xbpipe.c,makes the resource entry and its index buffers (guess)
  The other names in the sources are guesses of the same kind; where a function has no known name the source's name can go into the map.

UNCHECKED
  - 0x1F30D0 (static in xbvtxfmt.c) is referred to from 0x3A90D8, 0x3A9314, 0x3A9554 and 3 more places: public, or equal functions folded.
  - Nothing was run in the game.
  - In 0x1F3260 the original moves the shader table's later entries only when the table did not have to grow. Written as the game has it.

FOR HEADER OWNERS
  - struct RxPipelineNodeParam and the pool in nodeXBoxSubmitNoLight.c are the same data as RwIm3DPool in baim3d.c: could go into rxpipe.h.
  - RwRealMAXVAL is defined in xbrender.c only; it belongs into rwplcore.h.
  - _rpXbInstanceVertexNormals, _rpXbInstanceTangents, _rpXbInstanceTangentsPacked and the _rpXbVertexFormat* helpers are public in
    xbvtxfmt.c and have no prototype in rpxbox.h (no other file calls them).

NEW FILES
  include/renderware/rwxbox.h, include/renderware/rpxbox.h
  src/renderware/driver/xbox/{xbconvrt,xbtexdic}.c, src/renderware/src/pipe/p2/xbox/nodeXBoxSubmitNoLight.c
  src/renderware/world/pipe/p2/xbox/{native,xbvtxfmt,xbpixelshader,nodeXBoxWorldSectorAllInOne,xblights,nodeXBoxAtomicAllInOne,xbpipe,xbrender}.c
CHANGED FILES
  include/renderware/{xbdriver,rwplcore,rwcore,rpworld,rwmath}.h (additions), src/renderware/src/plcore/baresour.c (struct and macro moved to
  rwcore.h), docs/research/renderware-matching.md (one section)

SYMBOLS: no rows proposed for config/symbols.csv; the names above are guesses.
