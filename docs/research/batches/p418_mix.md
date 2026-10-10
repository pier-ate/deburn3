p418_mix report

va | size | status | attempts | note
0x00120880 | 0x101 | MATCH | 1 | DampRowVelocity1(a=ECX,b=EAX): FixSideVelocity shape, matrix row[1], scale 2.0
0x00120990 | 0x101 | MATCH | 1 | DampRowVelocity2: row[2], scale 1.5
0x001AD350 | 0x150 | MATCH | 2 | EntityMgr_DrawMeshLists(CMeshRenderer*, mode) stdcall ret 8; reload Field(renderer,4) in each switch arm
0x001AB650 | 0x1C4 | MATCH | 4 | EntityMgr_AddDebugQuad stdcall ret 0x1c, this=EDI buffer, ECX=colour0

TU results: traffic_001 8/12 (was 6/10), entitymgr 22/27 (was 20/25); no regressions (progress.py with TU filters).

New matching rules
- 0x1AB650: four CRGBA locals reuse dead stack-arg slots (no sub esp) only when no local's address is taken. An array of pointers to them (const CRGBA *col[6]) forced fresh slots; a macro expanding each vertex store (not a helper) matched. A __forceinline helper stays OUT of line under #pragma inline_depth(0) (needed to keep CRGBA::Set 0x11F10 out of line), so use a macro there.
- 0x1AB650: with p3 landing in EAX (scratch) while the game keeps it on the stack, CONV_STACK(p3) fixed it (core/conv.h).
- 0x1AD350: `char *world = renderer->field` hoisted before a switch gave different load order; the game reloads [renderer+4] in each arm.

Split corrections: none.

Merge items (headers, additions only)
- include/traffic/carview.h: added DampRowVelocity1/2 declarations.
- src/debug/entitymgr.cpp now includes core/conv.h and has local forward decls of g_lightVolume and LightDraw before 0x1AD350 (same declarations as later in the file).
- harness/debug/entitymgr.drv.cpp: added declarations of the two new functions and calls; harness/traffic/traffic_001.drv.cpp: two calls.

Proposed symbols.csv rows
0x00120880,DampRowVelocity1,function,custom(ecx=a;eax=b),medium,p418_mix,FixSideVelocity twin for matrix row 1 x2.0
0x00120990,DampRowVelocity2,function,custom(ecx=a;eax=b),medium,p418_mix,FixSideVelocity twin for matrix row 2 x1.5
0x001AD350,EntityMgr_DrawMeshLists,function,stdcall,medium,p418_mix,draws mesh groups of g_meshRenderer lists selected by mode 0/1/2 (type!=2 -> SetTypeB + LightDraw)
0x001AB650,EntityMgr_AddDebugQuad,function,custom(edi=buf;ecx=colour0)+stack ret 0x1c,medium,p418_mix,appends 2 coloured triangles (6 verts) to debug triangle buffer at +0x1500 count +0x24C4

Context pack gaps: none significant (the pack did not say CRGBA::Set takes a CVec4 pointer in ECX and dest in ESI; read from colour.h).
