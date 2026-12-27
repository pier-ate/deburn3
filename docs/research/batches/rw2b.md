rw2b: RenderWare package B "pipeline and world"
109 of 113 functions match in tools/rwmatch.py (bytes and relocation targets), 4 are marked NONMATCHING. No ORDER line; every variable's
contents are equal (--data).

file        functions  state
baim3d.c    4/4        complete; rwlink --check: the image keeps the original's SHA-1 with this file in it
p2define.c  14/14      complete, same check (flags /O2 /Ob1 /G6 /arch:SSE)
bamesh.c    7/7        complete, same check
baworobj.c  40/40      complete, same check
p2dep.c     12/13      open 0x1ECB20
p2resort.c  2/3        open 0x1ECF90
baclump.c   21/22      open 0x1ED410
bameshop.c  9/10       open 0x1EE0D0

va         | size | state        | attempts       | note
0x1ECB20   | 614  | NONMATCHING  | ~60 spellings  | 2 instructions: packet size (n-1)*0x1C+0x30 is folded in ours
0x1ECF90   | 235  | NONMATCHING  | ~2,300         | 25 rows, same size: EBX/EBP exchanged, swap loop led by the other pointer
0x1ED410   | 341  | NONMATCHING  | see the file   | 8 rows, 337 bytes: XMM2/XMM3 exchanged, register of the last sum
0x1EE0D0   | 338  | NONMATCHING  | ~1,200         | 34 rows, 335 bytes: order of four comparisons, one register, movzx instead of xor/mov
The meaning of these four was compared with the disassembly by reading only.

One volatile: WorldSyncCamera 0x1EFDC0 reads the sign of `left` through a volatile pointer the second time. Without it 1 byte differs (a
jump target; same behaviour). 50 forms tried; marked ONLY-MATCHING in the source. Decide whether that is acceptable.

New files: src/renderware/src/pipe/p2/{baim3d,p2define,p2dep,p2resort}.c, src/renderware/world/{baclump,bamesh,bameshop,baworobj}.c
Changed headers: include/renderware/rxpipe.h (cluster and packet types, prototypes), include/renderware/rpworld.h (clump section, struct
RpClump; RpMeshGlobals is 0x30 bytes: meshFlagsToPrimType[0x20], primTypeToMeshFlags[6]; mesh header flags; _rpMeshDestroy returns
RwBool). Full rwmatch.py run afterwards: 477 of 509 in 59 files, no file outside the ones in work lost a match; bageomet.c 6/6,
xbpipe.c 4/4 (they use the changed parts).
Docs: docs/research/renderware-matching.md, "Rules from the pipeline and world files (rw2b)", and the flags line (p2define.c).

Map corrections (address,name,file,evidence); config/*.csv not edited
0x001EC040,_ScopeTraceMerge (guess),p2dep.c,joins two scope traces (csv: _ReqCreateFromClusters)
0x001EC9C0,_ForAllPipelineClusters (guess),p2dep.c,enumerates/counts clusters with a callback and is called twice (csv: .._collect)
0x001ECA20,_CountInputRequirements (guess),p2dep.c,counts the entries that the next function writes
0x001ECA60,_WriteInputRequirements (guess),p2dep.c,writes the input requirements into the unlocked pipeline
0x001ECF10,_insertionSort (guess),p2resort.c,insertion sort of a short range (csv: _swap_or_partition)
0x001EF8F0,WorldDetachAtomic (guess),baworobj.c,loop over an atomic's ties (csv: _rpTieDestroy)
0x001EFB60,WorldDetachLight (guess),baworobj.c,the same for a light's ties (csv: clearLinks)
0x001F0310,WorldAddClumpAtomic (guess),baworobj.c,callback of RpClumpForAllAtomics with (atomic; world); returns the atomic (csv: RpWorldAddAtomic)
0x001F0350,WorldAddClumpLight (guess),baworobj.c,callback of RpClumpForAllLights (csv: RpWorldAddLight a second time; 0x001F01B0 is the real one)
0x001F03A0,WorldAddClumpCamera (guess),baworobj.c,callback of RpClumpForAllCameras (csv: RpWorldAddCamera)
0x003C0E30..0x003C0E48,MeshopStatic,bameshop.c,24 bytes of .data: an empty RpMeshHeader; RpBuildMeshGenerateDefaultTriStrip; NULL (contents equal; name from 3.7)
0x003C0E48,?,?,one dword (1) between bameshop's and baworobj's data that no function of either file uses

Unchecked
- Who owns 0x003C0E48. rwlink passes for baworobj.c without it; it may matter when bameshop.c is complete.
- MeshopStatic is not used by any function in the game (its users were dropped by the linker), so only contents and position support it.
- p2define.c's /Ob1 may stand in for something else, like resmem.c's.
- Strips are allocated and copied with 4 bytes per 2-byte index (the game does that too); no effect on the result was found or looked for.
- No error in game code was found through a RenderWare signature; it was not searched for.
