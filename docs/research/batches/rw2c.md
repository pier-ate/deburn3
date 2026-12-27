rw2c: RenderWare package C, the Xbox driver
===========================================

Result: 99 of 101 functions match in rwmatch.py, 25,212 of 27,043 bytes; 5 of 7 files are complete.
A match is evidence per function and file only. No link was made (rwlink.py was not run).

file                        functions  bytes          state
driver/xbox/xbcache.c       8/8        3341 of 3341   complete, no ORDER line, own data equal
driver/xbox/xbrendst.c      24/24      5388 of 5388   complete, no ORDER line, own data equal
driver/xbox/xbraster.c      22/22      4679 of 4679   complete, no ORDER line, own data equal
driver/xbox/xbmemory.c      12/12      3040 of 3040   complete, no ORDER line, own data equal
driver/xbox/xb2drend.c      8/8        2753 of 2753   complete, no ORDER line, own data equal
driver/xbox/xbdevice.c      16/17      4449 of 4736   1 marked NONMATCHING, own data equal
driver/xbox/xbsprite.c      9/10       1562 of 3106   1 marked NONMATCHING, no ORDER or DATA line

va         | size | state       | note
0x001DD7F0 | 287  | NONMATCHING | setCameraTarget: same length; the last call's `lea; push` uses EDX, the game EAX.
           |      |             | Tried (about 20 turns, last run 108 forms): inline and plain D3D calls in every
           |      |             | combination, all ways to fill the viewport, order of locals, surface variables.
0x001E6EB0 | 1544 | NONMATCHING | drawSprite: same length; in four sums the game adds rect->y and then the height, this
           |      |             | code the height first. Tried (about 20 turns): every order and grouping, casts, locals,
           |      |             | inline functions, one macro per quad, reads through a pointer, parameter orders.
all others |      | MATCH       |

The code of both does the same as the original's.

New files
---------
src/renderware/driver/xbox/{xbcache,xbrendst,xbraster,xbdevice,xbmemory,xb2drend,xbsprite}.c
include/renderware/rwrender.h     render states and their values, primitive types, raster formats and flags
include/renderware/xbdriver.h     what the driver's files share

Shared headers changed
----------------------
include/renderware/rxpipe.h       its copies of six enums removed, includes rwrender.h
include/renderware/rwcore.h       struct RwTexture defined (0x58)
include/renderware/xbdriver.h     another agent added the prototypes of the four public raster functions
                                  (0x1DC3C0, 0x1DC900, 0x1DC940, 0x1DCED0); they agree with xbraster.c.

Docs: section "Rules from the Xbox driver (rw2c)" in docs/research/renderware-matching.md.

Rules that decided the last functions
-------------------------------------
- Parameter order of a static callee: lockLevel (0x1DBD90) matches with two orders, its caller 0x1DBDE0 only with flags last.
- D3D's inline Create functions: test the returned pointer, not FAILED(result) (0x1DC940, 0x1DCB00).
- xgraphics.h needs _XBOX defined for XGSetPaletteHeader (else an implicit __cdecl declaration, 0x1DC9B0).
- The rest is in the docs section.

For the owner of xbconvrt.c (package D)
---------------------------------------
0x001E4770 is public (`RwInt32 _rwXbFindHighestBit(RwInt32)` in xbconvrt.c); xbraster.c calls it twice (0x1DCBA9, 0x1DCBB4) and uses
that name through a declaration of its own. A prototype in xbdriver.h would be cleaner.

Map corrections (config/renderware_functions.csv, not edited): address,name,file,evidence
------------------------------------------------------------------------------------------
Names are descriptive, taken from what the code does, unless the evidence says otherwise.
0x001D7D10,RwXbDrawIndexedPrimitive,xbcache.c,already so in the map; game code calls it "LightDraw" (see below)
0x001D9D40,RwXbSetTexture,xbrendst.c,sets a stage's texture and its states from a raster
0x001DA140,_rwXbRenderStateSetTextureRaster,xbrendst.c,called with a raster by the camera and sprite code
0x001DA160,_rwXbRenderStateRasterDestroyed,xbrendst.c,called by the raster destroy function 0x1DCDC0 with the raster
0x001DBD90,lockLevel,xbraster.c,static; LockRect of a texture's or cube map's level
0x001DC3C0,_rwXbRasterSetFormat,xbraster.c,type; format and depth from the flags
0x001DC760,createTexture,xbraster.c,static; texture header and memory for all levels
0x001DC900,_rwXbRasterCreateTexture,xbraster.c,public because its caller is in another file
0x001DC940,_rwXbRasterCreateCubeTexture,xbraster.c,calls D3DDevice_CreateTexture2 for a cube map
0x001DC9B0,createRasterTexture,xbraster.c,static; palette and texture of a raster
0x001DCB00,createDepthSurface,xbraster.c,static; the text "Failed to create depth stencil surface" is its error
0x001DCED0,_rwXbRasterGetLevelSize,xbraster.c,bytes of one mipmap level; called from 0x1E6710 and 0x1E67B0
0x001DD3D0,getFormatDepth,xbdevice.c,static; bits per pixel of a D3D format (_rwXbFormatFlags is wrong)
0x001DD420,getRasterFormat,xbdevice.c,static; raster format of a D3D format (_rwXbModeFormatDepth is wrong)
0x001DD490,_rwXbGetDefaultVideoMode,xbdevice.c,fills one mode with the default; enumerates nothing (_rwXbEnumAdapterMode is wrong)
0x001DD760,_rwDeviceRegisterPlugin,xbdevice.c,public name; declared in rwmodule.h (package A) (_rwXbDeviceRegisterPlugins is wrong)
0x001DD7F0,setCameraTarget,xbdevice.c,static; takes the camera in EAX
0x001DDB40,clearWithRectangle,xbdevice.c,static; clears a part of a texture by drawing
0x001E3E60,RwXbVertexBufferDestroy,xbmemory.c,removes a vertex buffer from the driver's list and frees it
0x001E3EC0,_rwXbVertexBuffersClose,xbmemory.c,frees all of them; called at the device's end
0x001E3F70,_rwXbVertexBuffersFree,xbmemory.c,frees those the GPU has finished with until a size is reached
0x001E40A0,_rwXbVertexBufferAppend,xbmemory.c,appends one to the list
0x001E4100,RwXbVertexBufferSetStreamSource,xbmemory.c,D3DDevice_SetStreamSource(0; dynamic buffer; stride)
0x001E4460,RwXbVertexBufferCreate,xbmemory.c,creates a vertex buffer from the driver's memory
0x001E44E0,RwXbVertexBufferLockDynamic,xbmemory.c,space for one drawing call's vertices
0x001E46D0,RwXbVertexBufferLockDiscard,xbmemory.c,new memory for a buffer that the GPU may still read
0x001E4770,_rwXbFindHighestBit,xbconvrt.c,number of the highest bit; -1 for 0; called from xbraster.c so not static
0x001E5CD0,_rwXbIm2DSetVertexShader,xb2drend.c,also called by xbsprite.c
0x001E5D70,setShaders,xb2drend.c,static; vertex and pixel shader for the current states
0x001E6EB0,drawSprite,xbsprite.c,static; a raster as a quad through the push buffer
0x001E74C0,_rwXbRasterCopy,xbsprite.c,CopyRects
0x001E75F0,renderRaster,xbsprite.c,static; common body of the three RasterRender functions
0x001E7790,_rwXbRasterClearPixels,xbsprite.c,fills a rectangle of the raster context (one function; Ghidra splits it at 0x1E7820)
0x00024B90,standardNotSupported,xbdevice.c,EXTERN: `return 0` folded with an equal function of the game

Game code
---------
No game file was edited. 0x001D7D10 is declared in game code under the name "LightDraw" with int arguments (src/debug/entitymgr.cpp,
src/render/radialblur.cpp, render_004.cpp, render_010.cpp). It is the driver's indexed draw: (primitive type, number of vertices,
indices pointer). Better one declaration from the RenderWare header.

Unchecked
---------
- The five const tables of D3D8.h (D3DDIRTYFROMTEXTURESTATE and others) show as "no address" in --data for these files. I take them for
  tables of the header that the linker drops or shares; nothing here proves it, and the link will show it.
- Names of structure members in xbdriver.h come from how the code uses them, not from an original header.
- 0x1DCED0 reads width and height through a pointer to width. That is the only form found that matches, not proof of the original's text.
- Not run: gate.py, progress.py, any link.
- Last whole run of rwmatch.py, after all edits: 61 files, 526 of 561 functions, every file compiles. The open functions outside my files
  are in files of the other packages and in bacamera.c and bamemory.c; I did not look into them.
