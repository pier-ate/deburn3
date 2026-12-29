# sc4: second reading of sb4 (RenderWare), first reading of small RenderWare Audio files

Evidence: `build/coord/second_sc4.json` (44 files), `build/coord/reviews_sc4.json` (22 files). `tools/rwmatch.py`: every function of the 12 changed files matches. No full link was run. No credit line changed (`git diff`).

## Second reading

FIXED 5 (the table), HOLDS 39 (all other files of sb4), OPEN none.

| File | Said | Is so |
|---|---|---|
| xbconvrt.c, 0x1E5AE0 | "the pixels' format is the image's" | only for textures; a normal raster gets it joined by OR with the format asked for (0x1E5B59..0x1E5B61) |
| xb2drend.c, shader words and SETSCREENOFFSET | the shaders add constant 0 to the position | they add it to x and y, and multiply z and 1/rhw with it (instruction 0x006C001B adds, 0x004C001B multiplies) |
| batextur.c, 0x1E2930 | "averages of the largest" level | each level is made from the one before it |
| baworobj.c, 0x1F01B0 | only a light without a place goes on a list of the world | both kinds do, on two lists |
| baworobj.c, 0x1F0200 (sb4's own) | the missing hint "only notes an error" | the place holds 0x24B90 (0x1DE38F), which only returns 0 |
| xbrender.c, macro at line 38 | nothing | the material's pointer to the pixel shader is itself D3D's handle (0x1F52BD..0x1F52D7) |

## sb4's possible mistakes

The game reaches none of the seven: it draws no atomics, worlds or images, and the driver's image and sprite functions have no caller. Four were read in the disassembly all the same, all CONFIRMED. Rows for original-bugs.md, "RenderWare (graphics)":

| Address | Function | What the code does | Probably meant | What a player would see | Sure |
|---|---|---|---|---|---|
| 0x1F43B0 | _rxXbAtomicReinstanceMorphed | Fills the vertices of a shape that changes, also in new memory (0x1F4417), but never their tangents; it ends after the texture coordinates (0x1F460D) | The tangents too | Nothing: the game draws no atomics | read in the code |
| 0x1F4710 | _rxXbAtomicAllInOneNode | The first atomic drawn clears the "changed" marks of a geometry that several share (0x1F47B5); with morphing each has its own vertices, and the others miss the change | Marks for each atomic | Nothing: the game draws no atomics | read in the code |
| 0x1F4B40 | _rxXbInstance | For an owner of unknown kind it takes 0x55555555 triangles, and times 3 plus 3 (0x1F4C94) that becomes 2, so its strips always become lists | A number without overflow | Nothing: there is no such owner | read in the code |
| 0x1EF950 | WorldAttachAtomicSphere | Writes into the link between atomic and sector (0x1EFA1E) without testing whether there was memory for it | A test | Nothing: the game has no atomics | read in the code |
| (new) 0x1E5F80, 0x1E60B0, 0x1E6250, 0x1E6490, 0x1E6EB0 | _rwXbIm2DRenderLine and the three others, drawSprite | Move the corners to the place of a part of the picture; the shaders' constant 0 adds the viewport's corner, which is the same place (0x1E5D11, 0x355770) | One of the two | Nothing: the game does not call them | probably |

Not checked for a mistake: 0x1F34F0, 0x1EFBC0, 0x1E6EB0. 0x1E5AE0 joins the two formats as sb4 says; whether that is a mistake is UNCLEAR.

## First reading: RenderWare Audio
Recorded (22): core rwacore, rwaendian, rwaextn, rwafreelist, rwaheap, rwaid, rwaiflistener, rwaifphyslistener, rwainterface, rwalist, rwalowbit, rwamemory, rwanullwave, rwaobjectref, rwatimer, rwatype, rwatypelist; stream rwaifnode, rwaifstreamsource, rwaifwavesource; xbox rwaplatform, rwathread.

Corrected: rwatype.c (the bool's range has a place of its own), rwaplatform.c ("the same" as what), rwaid.c (the library's mistake, not the game's), rwacore.c (`0x800` is `rwaTYPEKIND800`). Added: what an empty name (rwaextn.c), an empty list (rwalist.c) and missing tables (rwainterface.c) do.

Read, waiting for a rename: rwaifvoice.c, rwaif3dvoice.c, rwaifsound.c, rwaifxboxvoice.c (`rwaUUIDVoiceSetOutput`/`GetOutput` -> `..MixLevels`, rv17), rwaifxboxdevice.c (`rwaUUIDDeviceSet5` -> `..Set4`, rv17), stream/rwaringbuffer.c (`RwaRingEntry.pad00[0..4]` -> `words`: it is the five words of a request). Read once, not recorded: core/rwafile.c (`pad08`, `pad20`, not small). Not read: rwawmasource.c.

Possible mistakes, not in original-bugs.md, rows for "RenderWare Audio":

| Address | Function | What the code does | Probably meant | What a player would see | Sure |
|---|---|---|---|---|---|
| 0x1FE420 | _rwaStrnicmp | Tests the second text with <= 'A' instead of >= 'A' (0x1FE44C), so digits in it never equal those of the first | >= 'A' | Nothing: only the endings of stream files are compared | read in the code |
| 0x1FD480 | RwaInterfaceSetAttributes | Without tables it allocates them but does not note how long they are, like 0x1F8B70 | The two numbers stored | Nothing: every interface brings its tables | read in the code |
